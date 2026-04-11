#include "realtimemonitor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QScrollBar>
#include <QDebug>
#include <algorithm>

RealTimeMonitor::RealTimeMonitor(QWidget *parent)
    : QWidget(parent)
    , m_ws(nullptr)
    , m_plot(nullptr)
    , m_isConnected(false)
    , m_paused(false)
    , m_timeWindowSeconds(10)
    , m_autoScaleY(true)
    , m_legendVisible(true)
    , m_pointsReceived(0)
    , m_plotTimer(nullptr)
    , m_rateTimer(nullptr)
{
    setupUI();
}

RealTimeMonitor::~RealTimeMonitor()
{
    if (m_plotTimer) m_plotTimer->stop();
    if (m_rateTimer) m_rateTimer->stop();
    if (m_ws) m_ws->disconnectFromServer();
    delete m_ws;
}

void RealTimeMonitor::setupUI()
{
    setObjectName("RealTimeMonitor");
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    setupToolBar();
    mainLayout->addWidget(m_toolBar);

    // 水平分割
    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);
    mainLayout->addWidget(splitter, 1);

    // 左侧通道列表面板（带全选/反选按钮）
    QWidget *leftPanel = new QWidget(splitter);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(5, 5, 5, 5);
    leftLayout->setSpacing(5);

    // 标题行：全选/反选按钮
    QHBoxLayout *titleLayout = new QHBoxLayout();
    m_selectAllBtn = new QPushButton("全选", leftPanel);
    m_deselectAllBtn = new QPushButton("反选", leftPanel);
    connect(m_selectAllBtn, &QPushButton::clicked, this, &RealTimeMonitor::onSelectAll);
    connect(m_deselectAllBtn, &QPushButton::clicked, this, &RealTimeMonitor::onDeselectAll);
    titleLayout->addStretch();
    titleLayout->addWidget(m_selectAllBtn);
    titleLayout->addWidget(m_deselectAllBtn);
    leftLayout->addLayout(titleLayout);

    m_channelList = new QListWidget(leftPanel);
    m_channelList->setSelectionMode(QAbstractItemView::NoSelection);
    connect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);
    leftLayout->addWidget(m_channelList);

    splitter->addWidget(leftPanel);
    splitter->setStretchFactor(0, 0);
    splitter->setSizes({200, 500});

    // 右侧滚动区
    m_scrollArea = new QScrollArea(splitter);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_scrollWidget = new QWidget(m_scrollArea);
    QVBoxLayout *scrollLayout = new QVBoxLayout(m_scrollWidget);
    scrollLayout->setContentsMargins(0, 0, 0, 0);
    scrollLayout->setSpacing(0);

    m_plot = new QCustomPlot(m_scrollWidget);
    m_plot->setOpenGl(true);
    m_plot->setInteractions(QCP::iNone);
    m_plot->setBackground(QBrush(Qt::white));
    scrollLayout->addWidget(m_plot);
    m_scrollArea->setWidget(m_scrollWidget);
    splitter->addWidget(m_scrollArea);
    splitter->setStretchFactor(1, 1);

    // 状态栏
    m_statusBar = new QStatusBar(this);
    m_statusBar->setMaximumHeight(28);
    m_statusBar->setSizeGripEnabled(false);
    m_connStatusLabel = new QLabel("连接状态: 未连接");
    m_connStatusLabel->setStyleSheet("color: red;");
    m_dataRateLabel = new QLabel("数据速率: 0 点/秒");
    m_dataRateLabel->setFixedWidth(130);
    m_channelCountLabel = new QLabel("通道数: 0");
    m_channelCountLabel->setFixedWidth(80);
    m_mousePosLabel = new QLabel("");
    m_mousePosLabel->setFixedWidth(400);
    m_statusBar->addWidget(m_connStatusLabel);
    m_statusBar->addWidget(new QWidget(), 1);
    m_statusBar->addPermanentWidget(m_dataRateLabel);
    m_statusBar->addPermanentWidget(m_channelCountLabel);
    m_statusBar->addPermanentWidget(m_mousePosLabel);
    mainLayout->addWidget(m_statusBar);

    // 定时器
    m_plotTimer = new QTimer(this);
    connect(m_plotTimer, &QTimer::timeout, this, &RealTimeMonitor::updatePlots);
    m_plotTimer->start(50);
    m_rateTimer = new QTimer(this);
    connect(m_rateTimer, &QTimer::timeout, this, &RealTimeMonitor::updateDataRate);
    m_rateTimer->start(1000);

    setMouseTracking(true);
    m_plot->setMouseTracking(true);

    setupChannelListPlaceholder();
}

void RealTimeMonitor::setupToolBar()
{
    m_toolBar = new QToolBar(this);
    m_toolBar->setIconSize(QSize(24, 24));
    m_toolBar->setStyleSheet("QToolBar { border: none; background: #f0f0f0; spacing: 5px; }");

    m_pauseAction = m_toolBar->addAction("⏸ 暂停");
    m_pauseAction->setCheckable(true);
    connect(m_pauseAction, &QAction::triggered, this, &RealTimeMonitor::onPauseResume);
    m_toolBar->addSeparator();

    m_toolBar->addWidget(new QLabel("时间窗口: "));
    m_timeWindowCombo = new QComboBox(this);
    m_timeWindowCombo->addItems({"5 秒", "10 秒", "30 秒"});
    m_timeWindowCombo->setCurrentIndex(1);
    connect(m_timeWindowCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &RealTimeMonitor::onTimeWindowChanged);
    m_toolBar->addWidget(m_timeWindowCombo);
    m_toolBar->addSeparator();

    m_autoScaleAction = m_toolBar->addAction("📈 自适应Y轴");
    m_autoScaleAction->setCheckable(true);
    m_autoScaleAction->setChecked(true);
    connect(m_autoScaleAction, &QAction::triggered, this, &RealTimeMonitor::onAutoScaleY);

    m_legendAction = m_toolBar->addAction("📊 隐藏图例");
    m_legendAction->setCheckable(true);
    m_legendAction->setChecked(true);
    connect(m_legendAction, &QAction::triggered, this, &RealTimeMonitor::onToggleLegend);
}

void RealTimeMonitor::setupChannelListPlaceholder()
{
    m_channelList->clear();
    QListWidgetItem *placeholder = new QListWidgetItem("等待通道信息...");
    placeholder->setFlags(Qt::NoItemFlags);
    m_channelList->addItem(placeholder);
    // 右侧绘图区显示文本
    m_plot->plotLayout()->clear();
    QCPTextElement *textElement = new QCPTextElement(m_plot, "等待通道信息...", QFont("sans", 12));
    m_plot->plotLayout()->addElement(0, 0, textElement);
    m_plot->replot();
}

void RealTimeMonitor::start()
{
    m_ws = new WebSocketManager("ws://172.17.76.155:9002", this);
    connect(m_ws, &WebSocketManager::connected, this, &RealTimeMonitor::onConnected);
    connect(m_ws, &WebSocketManager::disconnected, this, &RealTimeMonitor::onDisconnected);
    connect(m_ws, &WebSocketManager::textMessageReceived, this, &RealTimeMonitor::onDataReceived);
    m_ws->connectToServer();
}

void RealTimeMonitor::onConnected()
{
    qDebug() << "RealTimeMonitor: WebSocket connected";
    m_isConnected = true;
    updateConnectionStatus(true);
    requestChannelList();
}

void RealTimeMonitor::onDisconnected()
{
    qDebug() << "RealTimeMonitor: WebSocket disconnected";
    m_isConnected = false;
    updateConnectionStatus(false);
    clearAllData();
    removeAllSubplots();
    setupChannelListPlaceholder();
}

void RealTimeMonitor::onDataReceived(const QString &message)
{
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) return;
    QJsonObject obj = doc.object();
    QString type = obj.value("type").toString();
    if (type == "channel_list") {
        processChannelList(obj);
    } else if (type == "wave") {
        processWaveData(obj);
    }
}

void RealTimeMonitor::processChannelList(const QJsonObject &obj)
{
    QJsonArray channels = obj.value("channels").toArray();
    m_channels.clear();
    m_channelIdToIndex.clear();
    for (int i = 0; i < channels.size(); ++i) {
        QJsonObject ch = channels[i].toObject();
        ChannelInfo info;
        info.id = ch.value("id").toInt();
        info.name = ch.value("name").toString();
        info.unit = ch.value("unit").toString();
        info.scale = ch.value("scale").toDouble(1.0);
        info.offset = ch.value("offset").toDouble(0.0);
        if (ch.contains("type")) {
            QString typeStr = ch.value("type").toString();
            info.isDigital = (typeStr == "digital" || typeStr == "Digital");
        } else {
            info.isDigital = (guessDigitalFromName(info.name) == 1);
        }
        m_channels.append(info);
        m_channelIdToIndex[info.id] = i;
    }
    // 清空占位，填充真实列表
    m_channelList->clear();
    for (const auto &ch : m_channels) {
        QString text = QString("%1 - %2").arg(ch.id).arg(ch.name);
        if (!ch.unit.isEmpty()) text += QString(" (%1)").arg(ch.unit);
        QListWidgetItem *item = new QListWidgetItem(text);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Checked);
        item->setData(Qt::UserRole, ch.id);
        m_channelList->addItem(item);
    }
    // 默认全选所有通道（受数量限制，需逐项添加并检查）
    QSet<int> allIds;
    for (const auto &ch : m_channels) allIds.insert(ch.id);
    subscribeChannels(allIds);
}

void RealTimeMonitor::onChannelCheckStateChanged(QListWidgetItem *item)
{
    if (!item) return;
    int channelId = item->data(Qt::UserRole).toInt();
    bool checked = (item->checkState() == Qt::Checked);

    // 先计算当前已选中的数量（不包括当前正在操作的项）
    int analogCount = 0, digitalCount = 0;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        if (it == item) continue;
        if (it->checkState() == Qt::Checked) {
            int id = it->data(Qt::UserRole).toInt();
            const auto &info = m_channels[m_channelIdToIndex[id]];
            if (info.isDigital) digitalCount++;
            else analogCount++;
        }
    }
    // 如果要选中，增加计数
    if (checked) {
        const auto &info = m_channels[m_channelIdToIndex[channelId]];
        if (info.isDigital) digitalCount++;
        else analogCount++;
    }
    // 检查限制
    if (checked && (analogCount > 12 || digitalCount > 8)) {
        QMessageBox::warning(this, "限制",
                             QString("最多同时显示12个模拟量通道和8个开关量通道。\n当前模拟量: %1/%2, 开关量: %3/%4")
                             .arg(analogCount).arg(12).arg(digitalCount).arg(8));
        // 阻止勾选：恢复原状态
        item->setCheckState(Qt::Unchecked);
        return;
    }

    // 更新订阅
    QSet<int> selectedIds;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        if (it->checkState() == Qt::Checked) {
            selectedIds.insert(it->data(Qt::UserRole).toInt());
        }
    }
    subscribeChannels(selectedIds);
}

void RealTimeMonitor::onSelectAll()
{
    int totalAnalog = 0, totalDigital = 0;
    for (const auto &ch : m_channels) {
        if (ch.isDigital) totalDigital++;
        else totalAnalog++;
    }
    if (totalAnalog > 12 || totalDigital > 8) {
        QMessageBox::warning(this, "限制",
                             QString("无法全选：模拟量通道共%1个（最多12），开关量通道共%2个（最多8）。请手动选择。")
                             .arg(totalAnalog).arg(totalDigital));
        return;
    }
    for (int i = 0; i < m_channelList->count(); ++i) {
        m_channelList->item(i)->setCheckState(Qt::Checked);
    }
}

void RealTimeMonitor::onDeselectAll()
{
    for (int i = 0; i < m_channelList->count(); ++i) {
        m_channelList->item(i)->setCheckState(Qt::Unchecked);
    }
}

void RealTimeMonitor::onPauseResume()
{
    m_paused = m_pauseAction->isChecked();
    m_pauseAction->setText(m_paused ? "▶ 恢复" : "⏸ 暂停");
}

void RealTimeMonitor::onTimeWindowChanged(int index)
{
    switch (index) {
        case 0: m_timeWindowSeconds = 5; break;
        case 1: m_timeWindowSeconds = 10; break;
        case 2: m_timeWindowSeconds = 30; break;
        default: m_timeWindowSeconds = 10;
    }
    updateAllXAxes();
    m_plot->replot();
}

void RealTimeMonitor::onAutoScaleY()
{
    m_autoScaleY = m_autoScaleAction->isChecked();
}

void RealTimeMonitor::onToggleLegend()
{
    m_legendVisible = m_legendAction->isChecked();
    m_legendAction->setText(m_legendVisible ? "📊 隐藏图例" : "📊 显示图例");
}

// ---------- 数据接收与绘图 ----------
void RealTimeMonitor::processWaveData(const QJsonObject &obj)
{
    int channelId = obj.value("channel_id").toInt();
    double startTime = obj.value("start_time").toDouble();
    double interval = obj.value("sample_interval").toDouble();
    QJsonArray dataArray = obj.value("data").toArray();
    if (dataArray.isEmpty()) return;
    m_pointsReceived += dataArray.size();
    if (!m_subscribedChannels.contains(channelId)) return;

    QMutexLocker locker(&m_bufferMutex);
    auto &queue = m_dataBuffer[channelId];
    for (int i = 0; i < dataArray.size(); ++i) {
        double value = dataArray[i].toDouble();
        double time = startTime + i * interval;
        queue.enqueue(QPointF(time, value));
        if (time > m_maxTime) m_maxTime = time;
    }
    // 限制缓冲区大小（30秒数据）
    int maxPoints = 30 * 64;
    if (queue.size() > maxPoints) {
        while (queue.size() > maxPoints) queue.dequeue();
    }
}

void RealTimeMonitor::updatePlots()
{
    if (!m_isConnected || m_paused) return;
    if (m_subscribedChannels.isEmpty()) return;

    bool dataUpdated = false;
    {
        QMutexLocker locker(&m_bufferMutex);
        for (int channelId : m_subscribedChannels) {
            if (!m_dataBuffer.contains(channelId)) continue;
            auto &queue = m_dataBuffer[channelId];
            if (queue.isEmpty()) continue;

            QVector<double> times, values;
            while (!queue.isEmpty()) {
                QPointF p = queue.dequeue();
                times.append(p.x());
                values.append(p.y());
            }
            QCPGraph *graph = m_channelGraph.value(channelId);
            if (graph && !times.isEmpty()) {
                graph->addData(times, values);
                dataUpdated = true;
            }
        }
    }

    if (dataUpdated) {
        updateAllXAxes();
        if (m_autoScaleY) {
            for (int channelId : m_subscribedChannels) {
                const auto &info = m_channels[m_channelIdToIndex[channelId]];
                if (!info.isDigital) {
                    QCPAxisRect *rect = m_channelAxisRect.value(channelId);
                    if (rect) {
                        QCPAxis *yAxis = rect->axis(QCPAxis::atLeft);
                        yAxis->rescale(true);
                        double yMin = yAxis->range().lower;
                        double yMax = yAxis->range().upper;
                        double margin = (yMax - yMin) * 0.05;
                        yAxis->setRange(yMin - margin, yMax + margin);
                    }
                }
            }
        }
        m_plot->replot(QCustomPlot::rpQueuedReplot);
    }
}

void RealTimeMonitor::updateAllXAxes()
{
    if (m_maxTime <= 0) return;
    double xMin = m_maxTime - m_timeWindowSeconds;
    double xMax = m_maxTime;
    for (auto rect : m_channelAxisRect) {
        rect->axis(QCPAxis::atBottom)->setRange(xMin, xMax);
    }
}

// ---------- 子图管理 ----------
void RealTimeMonitor::rebuildSubplots()
{
    removeAllSubplots();
    m_channelGraph.clear();
    m_channelAxisRect.clear();

    if (m_subscribedChannels.isEmpty()) return;

    int row = 0;
    for (int channelId : m_subscribedChannels) {
        const auto &info = m_channels[m_channelIdToIndex[channelId]];
        bool isDigital = info.isDigital;
        int desiredHeight = isDigital ? 60 : 100;

        QCPAxisRect *axisRect = new QCPAxisRect(m_plot);
        axisRect->setupFullAxesBox(true);
        axisRect->setRangeDragAxes(QList<QCPAxis*>());
        axisRect->setRangeZoomAxes(QList<QCPAxis*>());

        QCPAxis *xAxis = axisRect->axis(QCPAxis::atBottom);
        QCPAxis *yAxis = axisRect->axis(QCPAxis::atLeft);
        xAxis->setTickLabelColor(Qt::black);
        yAxis->setTickLabelColor(Qt::black);

        QString yLabel = info.name;
        if (!info.unit.isEmpty()) yLabel += QString(" [%1]").arg(info.unit);
        yAxis->setLabel(yLabel);
        if (isDigital) yAxis->setRange(0, 1);

        m_plot->plotLayout()->addElement(row, 0, axisRect);
        // 设置固定高度（兼容旧版）
        axisRect->setMinimumSize(QSize(0, desiredHeight));
        axisRect->setMaximumSize(QSize(QWIDGETSIZE_MAX, desiredHeight));

        QCPGraph *graph = m_plot->addGraph(xAxis, yAxis);
        graph->setPen(QPen(getChannelColor(channelId), 1));
        graph->setName(info.name);
        if (isDigital) {
            graph->setLineStyle(QCPGraph::lsStepCenter);
            graph->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, 2));
        } else {
            graph->setLineStyle(QCPGraph::lsLine);
            graph->setScatterStyle(QCPScatterStyle::ssNone);
        }
        m_channelGraph[channelId] = graph;
        m_channelAxisRect[channelId] = axisRect;
        row++;
    }

    // 设置所有行不拉伸
    QList<double> stretches;
    for (int i = 0; i < row; ++i) stretches << 0;
    m_plot->plotLayout()->setRowStretchFactors(stretches);
    m_plot->plotLayout()->setRowSpacing(0);
    updateAllXAxes();
    m_plot->replot();
}

void RealTimeMonitor::removeAllSubplots()
{
    for (auto graph : m_channelGraph) {
        if (graph) m_plot->removePlottable(graph);
    }
    m_plot->plotLayout()->clear();
    QCPAxisRect *defaultRect = new QCPAxisRect(m_plot);
    defaultRect->setupFullAxesBox(true);
    m_plot->plotLayout()->addElement(0, 0, defaultRect);
    m_plot->plotLayout()->simplify();
}

// ---------- 通信辅助 ----------
void RealTimeMonitor::requestChannelList()
{
    QJsonObject cmd;
    cmd["cmd"] = "get_channels";
    sendCommand(cmd);
}

void RealTimeMonitor::subscribeChannels(const QSet<int> &channelIds)
{
    if (!m_isConnected) return;
    m_subscribedChannels = channelIds;
    clearAllData();
    rebuildSubplots();
    QJsonObject cmd;
    cmd["cmd"] = "subscribe";
    QJsonArray arr;
    for (int id : channelIds) arr.append(id);
    cmd["channels"] = arr;
    sendCommand(cmd);
    updateChannelCount();
}

void RealTimeMonitor::clearAllData()
{
    QMutexLocker locker(&m_bufferMutex);
    for (auto &queue : m_dataBuffer) queue.clear();
    m_maxTime = 0;
}

void RealTimeMonitor::sendCommand(const QJsonObject &cmd)
{
    if (m_ws) {
        QJsonDocument doc(cmd);
        m_ws->sendMessage(doc.toJson(QJsonDocument::Compact));
    }
}

QColor RealTimeMonitor::getChannelColor(int channelId) const
{
    int hue = (channelId * 37) % 360;
    return QColor::fromHsv(hue, 255, 255);
}

void RealTimeMonitor::updateConnectionStatus(bool connected)
{
    m_connStatusLabel->setText(connected ? "连接状态: 已连接" : "连接状态: 未连接");
    m_connStatusLabel->setStyleSheet(connected ? "color: green;" : "color: red;");
}

void RealTimeMonitor::updateDataRate()
{
    m_dataRateLabel->setText(QString("数据速率: %1 点/秒").arg(m_pointsReceived));
    m_pointsReceived = 0;
}

void RealTimeMonitor::updateChannelCount()
{
    m_channelCountLabel->setText(QString("通道数: %1").arg(m_subscribedChannels.size()));
}

void RealTimeMonitor::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_plot) return;
    QPoint posInPlot = m_plot->mapFromGlobal(event->globalPos());
    double x = m_plot->xAxis->pixelToCoord(posInPlot.x());
    double y = m_plot->yAxis->pixelToCoord(posInPlot.y());
    QString text = QString("时间: %1 s, 值: %2").arg(x, 0, 'f', 3).arg(y, 0, 'f', 2);
    m_mousePosLabel->setText(text);
    QWidget::mouseMoveEvent(event);
}

int RealTimeMonitor::guessDigitalFromName(const QString &name) const
{
    QString lower = name.toLower();
    if (lower.contains("digital") || lower.contains("di") || lower.contains("do") ||
        lower.contains("开关") || lower.contains("状态") || lower.contains("bool")) {
        return 1;
    }
    return 0;
}
