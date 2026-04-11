#include "realtimemonitor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <algorithm>

RealTimeMonitor::RealTimeMonitor(QWidget *parent)
    : QWidget(parent)
    , m_ws(nullptr)
    , m_plot(nullptr)
    , m_isConnected(false)
    , m_maxTime(0)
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
    if (m_plotTimer) {
        m_plotTimer->stop();
        delete m_plotTimer;
    }
    if (m_rateTimer) {
        m_rateTimer->stop();
        delete m_rateTimer;
    }
    if (m_ws) {
        m_ws->disconnectFromServer();
        delete m_ws;
    }
}

void RealTimeMonitor::setupUI()
{
    setObjectName("RealTimeMonitor");
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    setupToolBar();
    mainLayout->addWidget(m_toolBar);

    // 分割器
    m_splitter = new QSplitter(Qt::Horizontal, this);
    mainLayout->addWidget(m_splitter);

    // 左侧面板
    m_sidebar = new QWidget(m_splitter);
    m_sidebarContent = new QWidget(m_sidebar);
    QVBoxLayout *sidebarLayout = new QVBoxLayout(m_sidebarContent);
    sidebarLayout->setContentsMargins(5, 5, 5, 5);
    sidebarLayout->setSpacing(5);

    // 折叠按钮行
    QHBoxLayout *titleLayout = new QHBoxLayout();
    m_toggleSidebarBtn = new QPushButton("◀", m_sidebarContent);
    m_toggleSidebarBtn->setFixedSize(30, 30);
    m_toggleSidebarBtn->setToolTip("隐藏通道列表");
    connect(m_toggleSidebarBtn, &QPushButton::clicked, this, &RealTimeMonitor::toggleSidebar);
    titleLayout->addWidget(m_toggleSidebarBtn);
    titleLayout->addStretch();
    QPushButton *selectAllBtn = new QPushButton("全选", m_sidebarContent);
    QPushButton *deselectAllBtn = new QPushButton("反选", m_sidebarContent);
    connect(selectAllBtn, &QPushButton::clicked, this, &RealTimeMonitor::onSelectAll);
    connect(deselectAllBtn, &QPushButton::clicked, this, &RealTimeMonitor::onDeselectAll);
    titleLayout->addWidget(selectAllBtn);
    titleLayout->addWidget(deselectAllBtn);
    sidebarLayout->addLayout(titleLayout);

    // 通道列表
    m_channelList = new QListWidget(m_sidebarContent);
    m_channelList->setSelectionMode(QAbstractItemView::NoSelection);
    connect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelSelectionChanged);
    sidebarLayout->addWidget(m_channelList);

    m_sidebarContent->setLayout(sidebarLayout);
    QVBoxLayout *sidebarOuterLayout = new QVBoxLayout(m_sidebar);
    sidebarOuterLayout->setContentsMargins(0, 0, 0, 0);
    sidebarOuterLayout->addWidget(m_sidebarContent);
    m_sidebar->setLayout(sidebarOuterLayout);
    m_sidebar->setMinimumWidth(150);
    m_splitter->addWidget(m_sidebar);

    // 绘图区
    m_plot = new QCustomPlot(m_splitter);
    m_plot->setOpenGl(true);
    m_plot->xAxis->setLabel("Time (s)");
    m_plot->yAxis->setLabel("Voltage / Other");
    m_plot->yAxis->setLabelColor(Qt::blue);
    m_plot->yAxis2->setVisible(true);
    m_plot->yAxis2->setLabel("Current");
    m_plot->yAxis2->setLabelColor(Qt::red);
    m_plot->yAxis2->setTickLabelColor(Qt::red);
    m_plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    m_splitter->addWidget(m_plot);
    m_splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(m_splitter, 1);
    // ========== 状态栏（修正高度）==========
    m_statusBar = new QStatusBar(this);
    m_statusBar->setMaximumHeight(28);          // 限制高度
    m_statusBar->setSizeGripEnabled(false);
    m_statusBar->setStyleSheet("QStatusBar { font-size: 9pt; } QLabel { font-size: 9pt; }");

    m_connStatusLabel = new QLabel("连接状态: 未连接");
    m_connStatusLabel->setStyleSheet("color: red;");
    m_connStatusLabel->setFixedHeight(20);
    m_statusBar->addWidget(m_connStatusLabel);

    // 中间弹性空间
    m_statusBar->addWidget(new QWidget(), 1);

    m_dataRateLabel = new QLabel("数据速率: 0 点/秒");
    m_dataRateLabel->setFixedWidth(130);
    m_dataRateLabel->setFixedHeight(20);
    m_dataRateLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_statusBar->addPermanentWidget(m_dataRateLabel);

    m_channelCountLabel = new QLabel("通道数: 0");
    m_channelCountLabel->setFixedWidth(80);
    m_channelCountLabel->setFixedHeight(20);
    m_channelCountLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_statusBar->addPermanentWidget(m_channelCountLabel);

    m_mousePosLabel = new QLabel("");
    m_mousePosLabel->setFixedWidth(400);
    m_mousePosLabel->setFixedHeight(20);
    m_mousePosLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_statusBar->addPermanentWidget(m_mousePosLabel);
    mainLayout->addWidget(m_statusBar);
    // 定时器
    m_plotTimer = new QTimer(this);
    connect(m_plotTimer, &QTimer::timeout, this, &RealTimeMonitor::updatePlot);
    m_plotTimer->start(50);
    m_rateTimer = new QTimer(this);
    connect(m_rateTimer, &QTimer::timeout, this, &RealTimeMonitor::updateDataRate);
    m_rateTimer->start(1000);

    setMouseTracking(true);
    m_plot->setMouseTracking(true);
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

    QAction *zoomInX = m_toolBar->addAction("X轴放大");
    QAction *zoomOutX = m_toolBar->addAction("X轴缩小");
    QAction *zoomInY = m_toolBar->addAction("Y轴放大");
    QAction *zoomOutY = m_toolBar->addAction("Y轴缩小");
    QAction *zoomReset = m_toolBar->addAction("重置视图");
    connect(zoomInX, &QAction::triggered, this, &RealTimeMonitor::onZoomInX);
    connect(zoomOutX, &QAction::triggered, this, &RealTimeMonitor::onZoomOutX);
    connect(zoomInY, &QAction::triggered, this, &RealTimeMonitor::onZoomInY);
    connect(zoomOutY, &QAction::triggered, this, &RealTimeMonitor::onZoomOutY);
    connect(zoomReset, &QAction::triggered, this, &RealTimeMonitor::onZoomReset);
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
        info.minValue = 1e308;
        info.maxValue = -1e308;
        m_channels.append(info);
        m_channelIdToIndex[info.id] = i;
        if (!m_channelAxis.contains(info.id)) {
            m_channelAxis[info.id] = guessAxisByChannelName(info.name);
        }
    }
    updateChannelListUI();
    updateChannelCount();
    QSet<int> allIds;
    for (const auto &ch : m_channels) allIds.insert(ch.id);
    subscribeChannels(allIds);
}

void RealTimeMonitor::updateChannelListUI()
{
    m_channelList->clear();
    for (const auto &ch : m_channels) {
        QString text = QString("%1 - %2").arg(ch.id).arg(ch.name);
        if (!ch.unit.isEmpty()) text += QString(" (%1)").arg(ch.unit);
        QListWidgetItem *item = new QListWidgetItem(text);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Checked);
        item->setData(Qt::UserRole, ch.id);
        m_channelList->addItem(item);

        QComboBox *axisCombo = new QComboBox(m_channelList);
        axisCombo->addItems({"左轴", "右轴", "隐藏"});
        int axis = m_channelAxis.value(ch.id, 0);
        axisCombo->setCurrentIndex(axis);
        connect(axisCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                [this, chId = ch.id](int idx) { onAxisChanged(chId, idx); });
        m_channelList->setItemWidget(item, axisCombo);
    }
    connect(m_channelList, &QListWidget::itemDoubleClicked,
            this, &RealTimeMonitor::onChannelDoubleClicked);
    m_channelList->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_channelList, &QListWidget::customContextMenuRequested,
            this, &RealTimeMonitor::onCustomContextMenu);
}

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
    // 限制缓冲区大小
    int maxPoints = 30 * 64;
    if (queue.size() > maxPoints) {
        while (queue.size() > maxPoints) queue.dequeue();
    }
    // 更新通道极值
    updateMinMaxFromBuffer(channelId);
}

void RealTimeMonitor::updatePlot()
{
    // 关键修正：未连接、未订阅、无数据时不执行绘图
    if (!m_isConnected || m_subscribedChannels.isEmpty() || m_dataBuffer.isEmpty()) {
        return;
    }
    if (m_paused) return;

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
        if (!graph) {
            QString name;
            for (const auto &ch : m_channels) if (ch.id == channelId) { name = ch.name; break; }
            int axis = m_channelAxis.value(channelId, guessAxisByChannelName(name));
            addChannelCurve(channelId, name, axis);
            graph = m_channelGraph[channelId];
        }
        if (graph && !times.isEmpty()) {
            graph->addData(times, values);
        }
    }
    if (m_maxTime > 0) {
        double xMin = m_maxTime - m_timeWindowSeconds;
        double xMax = m_maxTime;
        m_plot->xAxis->setRange(xMin, xMax);
    }
    if (m_autoScaleY) {
        m_plot->rescaleAxes(true);
        double yMin = m_plot->yAxis->range().lower;
        double yMax = m_plot->yAxis->range().upper;
        double margin = (yMax - yMin) * 0.05;
        m_plot->yAxis->setRange(yMin - margin, yMax + margin);
        // 右轴单独调整
        m_plot->yAxis2->rescale(true);
        double y2Min = m_plot->yAxis2->range().lower;
        double y2Max = m_plot->yAxis2->range().upper;
        double margin2 = (y2Max - y2Min) * 0.05;
        m_plot->yAxis2->setRange(y2Min - margin2, y2Max + margin2);
    }
    m_plot->replot(QCustomPlot::rpQueuedReplot);
}

// ---------- 用户交互槽函数 ----------
void RealTimeMonitor::onChannelSelectionChanged()
{
    QSet<int> selectedIds;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *item = m_channelList->item(i);
        if (item->checkState() == Qt::Checked) {
            selectedIds.insert(item->data(Qt::UserRole).toInt());
        }
    }
    subscribeChannels(selectedIds);
}

void RealTimeMonitor::onSelectAll()
{
    for (int i = 0; i < m_channelList->count(); ++i)
        m_channelList->item(i)->setCheckState(Qt::Checked);
}

void RealTimeMonitor::onDeselectAll()
{
    for (int i = 0; i < m_channelList->count(); ++i)
        m_channelList->item(i)->setCheckState(Qt::Unchecked);
}

void RealTimeMonitor::toggleSidebar()
{
    QList<int> sizes = m_splitter->sizes();
    if (sizes[0] == 0) {
        int lastWidth = m_sidebar->property("lastWidth").toInt();
        if (lastWidth <= 0) lastWidth = 200;
        sizes[0] = lastWidth;
        m_toggleSidebarBtn->setText("◀");
    } else {
        m_sidebar->setProperty("lastWidth", sizes[0]);
        sizes[0] = 0;
        m_toggleSidebarBtn->setText("▶");
    }
    m_splitter->setSizes(sizes);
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
}

void RealTimeMonitor::onAutoScaleY() { m_autoScaleY = m_autoScaleAction->isChecked(); }
void RealTimeMonitor::onToggleLegend()
{
    m_legendVisible = m_legendAction->isChecked();
    m_plot->legend->setVisible(m_legendVisible);
    m_legendAction->setText(m_legendVisible ? "📊 隐藏图例" : "📊 显示图例");
    m_plot->replot();
}
void RealTimeMonitor::onAxisChanged(int channelId, int axisIndex)
{
    if (m_channelAxis[channelId] == axisIndex) return;
    m_channelAxis[channelId] = axisIndex;
    // 重新创建曲线以绑定新轴
    if (m_channelGraph.contains(channelId)) {
        removeChannelCurve(channelId);
        QString name;
        for (const auto &ch : m_channels) if (ch.id == channelId) { name = ch.name; break; }
        addChannelCurve(channelId, name, axisIndex);
    }
}
void RealTimeMonitor::onChannelDoubleClicked(QListWidgetItem *item)
{
    int channelId = item->data(Qt::UserRole).toInt();
    int axis = m_channelAxis.value(channelId, guessAxisByChannelName(
                m_channels[m_channelIdToIndex[channelId]].name));
    adjustAxisRange(axis);
}
void RealTimeMonitor::onCustomContextMenu(const QPoint &pos)
{
    QListWidgetItem *item = m_channelList->itemAt(pos);
    if (!item) return;
    int channelId = item->data(Qt::UserRole).toInt();
    QMenu menu;
    QAction *hideAct = menu.addAction("隐藏曲线");
    QAction *leftAxisAct = menu.addAction("移动到左轴");
    QAction *rightAxisAct = menu.addAction("移动到右轴");
    QAction *autoRangeAct = menu.addAction("自动调整轴范围");
    QAction *result = menu.exec(m_channelList->mapToGlobal(pos));
    if (result == hideAct) onAxisChanged(channelId, 2);
    else if (result == leftAxisAct) onAxisChanged(channelId, 0);
    else if (result == rightAxisAct) onAxisChanged(channelId, 1);
    else if (result == autoRangeAct) {
        int axis = m_channelAxis.value(channelId, guessAxisByChannelName(
                    m_channels[m_channelIdToIndex[channelId]].name));
        adjustAxisRange(axis);
    }
}
void RealTimeMonitor::onZoomInX()
{
    QCPRange range = m_plot->xAxis->range();
    double center = (range.lower + range.upper) / 2;
    double newSize = (range.upper - range.lower) * 0.8;
    m_plot->xAxis->setRange(center - newSize/2, center + newSize/2);
    m_plot->replot();
}
void RealTimeMonitor::onZoomOutX()
{
    QCPRange range = m_plot->xAxis->range();
    double center = (range.lower + range.upper) / 2;
    double newSize = (range.upper - range.lower) * 1.2;
    m_plot->xAxis->setRange(center - newSize/2, center + newSize/2);
    m_plot->replot();
}
void RealTimeMonitor::onZoomInY()
{
    QCPAxis *axis = m_plot->yAxis;
    QCPRange range = axis->range();
    double center = (range.lower + range.upper) / 2;
    double newSize = (range.upper - range.lower) * 0.8;
    axis->setRange(center - newSize/2, center + newSize/2);
    m_plot->replot();
}
void RealTimeMonitor::onZoomOutY()
{
    QCPAxis *axis = m_plot->yAxis;
    QCPRange range = axis->range();
    double center = (range.lower + range.upper) / 2;
    double newSize = (range.upper - range.lower) * 1.2;
    axis->setRange(center - newSize/2, center + newSize/2);
    m_plot->replot();
}
void RealTimeMonitor::onZoomReset()
{
    if (m_maxTime > 0)
        m_plot->xAxis->setRange(m_maxTime - m_timeWindowSeconds, m_maxTime);
    if (m_autoScaleY) {
        m_plot->rescaleAxes(true);
    }
    m_plot->replot();
}

// ---------- 私有辅助函数 ----------
void RealTimeMonitor::requestChannelList()
{
    QJsonObject cmd; cmd["cmd"] = "get_channels";
    sendCommand(cmd);
}
void RealTimeMonitor::subscribeChannels(const QSet<int> &channelIds)
{
    if (!m_isConnected) return;
    m_subscribedChannels = channelIds;
    clearAllData();
    QJsonObject cmd; cmd["cmd"] = "subscribe";
    QJsonArray channelsArray;
    for (int id : channelIds) channelsArray.append(id);
    cmd["channels"] = channelsArray;
    sendCommand(cmd);
    for (int id : channelIds) {
        QString name;
        for (const auto &ch : m_channels) if (ch.id == id) { name = ch.name; break; }
        int axis = m_channelAxis.value(id, guessAxisByChannelName(name));
        addChannelCurve(id, name, axis);
    }
    updateChannelCount();
}
void RealTimeMonitor::clearAllData()
{
    QMutexLocker locker(&m_bufferMutex);
    for (auto &queue : m_dataBuffer) queue.clear();
    m_maxTime = 0;
    for (auto graph : m_channelGraph) if (graph) graph->data()->clear();
}
void RealTimeMonitor::clearChannelData(int channelId)
{
    QMutexLocker locker(&m_bufferMutex);
    if (m_dataBuffer.contains(channelId)) m_dataBuffer[channelId].clear();
    if (m_channelGraph.contains(channelId)) m_channelGraph[channelId]->data()->clear();
}
void RealTimeMonitor::removeChannelCurve(int channelId)
{
    if (m_channelGraph.contains(channelId)) {
        m_plot->removePlottable(m_channelGraph[channelId]);
        m_channelGraph.remove(channelId);
    }
}
void RealTimeMonitor::addChannelCurve(int channelId, const QString &name, int axis)
{
    if (m_channelGraph.contains(channelId)) return;
    QCPAxis *yAxis = (axis == 1) ? m_plot->yAxis2 : m_plot->yAxis;
    QCPGraph *graph = m_plot->addGraph(m_plot->xAxis, yAxis);
    graph->setPen(QPen(getChannelColor(channelId), 1));
    graph->setName(name.isEmpty() ? QString("Ch%1").arg(channelId) : name);
    graph->setLineStyle(QCPGraph::lsLine);
    graph->setScatterStyle(QCPScatterStyle::ssNone);
    m_channelGraph[channelId] = graph;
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
int RealTimeMonitor::guessAxisByChannelName(const QString &name) const
{
    QString lower = name.toLower();
    if (lower.contains("u") || lower.contains("v") || lower.contains("voltage") ||
        lower.contains("kv") || lower.contains("电压")) return 0;
    if (lower.contains("i") || lower.contains("a") || lower.contains("current") ||
        lower.contains("ka") || lower.contains("电流")) return 1;
    return 0;
}
void RealTimeMonitor::adjustAxisRange(int axis)
{
    QCPAxis *yAxis = (axis == 1) ? m_plot->yAxis2 : m_plot->yAxis;
    double minVal = 1e308, maxVal = -1e308;
    bool found = false;
    for (auto it = m_channelGraph.begin(); it != m_channelGraph.end(); ++it) {
        int chId = it.key();
        int chAxis = m_channelAxis.value(chId, guessAxisByChannelName(
                     m_channels[m_channelIdToIndex[chId]].name));
        if (chAxis != axis) continue;
        updateMinMaxFromBuffer(chId);
        const auto &info = m_channels[m_channelIdToIndex[chId]];
        if (info.minValue < minVal) minVal = info.minValue;
        if (info.maxValue > maxVal) maxVal = info.maxValue;
        found = true;
    }
    if (found && maxVal > minVal) {
        double margin = (maxVal - minVal) * 0.05;
        yAxis->setRange(minVal - margin, maxVal + margin);
        m_plot->replot();
    }
}
void RealTimeMonitor::updateMinMaxFromBuffer(int channelId)
{
    if (!m_dataBuffer.contains(channelId)) return;
    double minVal = 1e308, maxVal = -1e308;
    for (const QPointF &p : m_dataBuffer[channelId]) {
        double v = p.y();
        if (v < minVal) minVal = v;
        if (v > maxVal) maxVal = v;
    }
    int idx = m_channelIdToIndex[channelId];
    m_channels[idx].minValue = minVal;
    m_channels[idx].maxValue = maxVal;
}
void RealTimeMonitor::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_plot) return;
    double x = m_plot->xAxis->pixelToCoord(event->pos().x());
    double y = m_plot->yAxis->pixelToCoord(event->pos().y());
    QString text = QString("时间: %1 s, 值: %2").arg(x, 0, 'f', 3).arg(y, 0, 'f', 2);

    // 显示所有曲线在该时间点的值
    for (auto it = m_channelGraph.begin(); it != m_channelGraph.end(); ++it) {
        int chId = it.key();
        if (!m_subscribedChannels.contains(chId)) continue;
        QCPGraph *graph = it.value();
        auto dataIt = graph->data()->findBegin(x, true);
        if (dataIt != graph->data()->constEnd()) {
            double yVal = dataIt->mainValue();   // 使用 -> 并访问 mainValue()
            const auto &info = m_channels[m_channelIdToIndex[chId]];
            text += QString(" | %1: %2 %3").arg(info.name).arg(yVal, 0, 'f', 2).arg(info.unit);
        }
    }
    m_mousePosLabel->setText(text);
    QWidget::mouseMoveEvent(event);
}
