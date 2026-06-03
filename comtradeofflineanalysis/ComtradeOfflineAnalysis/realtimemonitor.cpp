#include "realtimemonitor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QScrollBar>
#include <QWheelEvent>
#include <QDebug>
#include <QByteArray>
#include <QSettings>
#include <QUrl>
#include <algorithm>

ChannelKey RealTimeMonitor::itemDataToChannelKey(const QVariant &data)
{
    ChannelKey key;
    QByteArray ba = data.toByteArray();
    QDataStream in(&ba, QIODevice::ReadOnly);
    in >> key;
    return key;
}

QVariant RealTimeMonitor::channelKeyToItemData(const ChannelKey &key)
{
    QByteArray ba;
    QDataStream out(&ba, QIODevice::WriteOnly);
    out << key;
    return ba;
}

RealTimeMonitor::RealTimeMonitor(QWidget *parent)
    : QWidget(parent)
    , m_ws(nullptr)
    , m_judgmentNotifier(nullptr)
    , m_isConnected(false)
    , m_paused(false)
    , m_isConnecting(false)
    , m_manualDisconnect(true)
    , m_connectionConfigReady(false)
    , m_timeWindowSeconds(10)
    , m_autoScaleY(true)
    , m_legendVisible(true)
    , m_longRecordEnabled(true)
    , m_pointsReceived(0)
    , m_plotTimer(nullptr)
    , m_rateTimer(nullptr)
    , m_connectionRestartTimer(nullptr)
    , m_seq(0)
    , m_sampleRate(64)
    , m_baseTimeNs(0)
{
    setupUI();
    connect(this, &RealTimeMonitor::openRecordingFileRequested,
            this, &RealTimeMonitor::onOpenRecordingFileRequested);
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
    loadConnectionSettings();
    updateConnectionControls(false);
    mainLayout->addWidget(m_toolBar);

    // 水平分割
    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);
    mainLayout->addWidget(splitter, 1);

    // 左侧通道列表面板
    QWidget *leftPanel = new QWidget(splitter);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(5, 5, 5, 5);
    leftLayout->setSpacing(5);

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
    m_scrollLayout = new QVBoxLayout(m_scrollWidget);
    m_scrollLayout->setContentsMargins(0, 0, 0, 0);
    m_scrollLayout->setSpacing(5);  // 子图间距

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

    m_plotTimer = new QTimer(this);
    connect(m_plotTimer, &QTimer::timeout, this, &RealTimeMonitor::updatePlots);
    m_plotTimer->start(50);
    m_rateTimer = new QTimer(this);
    connect(m_rateTimer, &QTimer::timeout, this, &RealTimeMonitor::updateDataRate);
    m_rateTimer->start(1000);

    setMouseTracking(true);
    setupChannelListPlaceholder();
    m_connectionConfigReady = true;
}

void RealTimeMonitor::setupToolBar()
{
    m_toolBar = new QToolBar(this);
    m_toolBar->setIconSize(QSize(24, 24));
    m_toolBar->setStyleSheet("QToolBar { border: none; background: #f0f0f0; spacing: 5px; }");

    m_toolBar->addWidget(new QLabel("服务端IP: "));
    m_wsIpEdit = new QLineEdit(this);
    m_wsIpEdit->setPlaceholderText("172.17.76.155");
    m_wsIpEdit->setMinimumWidth(120);
    m_wsIpEdit->setMaximumWidth(150);
    m_toolBar->addWidget(m_wsIpEdit);

    m_toolBar->addWidget(new QLabel("端口: "));
    m_wsPortSpin = new QSpinBox(this);
    m_wsPortSpin->setRange(1, 65535);
    m_wsPortSpin->setValue(9010);
    m_wsPortSpin->setMaximumWidth(90);
    m_toolBar->addWidget(m_wsPortSpin);

    m_connectButton = new QPushButton("连接", this);
    m_connectButton->setMinimumWidth(70);
    connect(m_connectButton, &QPushButton::clicked, this, &RealTimeMonitor::onConnectButtonClicked);
    m_toolBar->addWidget(m_connectButton);

    m_disconnectButton = new QPushButton("断开", this);
    m_disconnectButton->setMinimumWidth(70);
    connect(m_disconnectButton, &QPushButton::clicked, this, &RealTimeMonitor::onDisconnectButtonClicked);
    m_toolBar->addWidget(m_disconnectButton);
    m_toolBar->addSeparator();

    m_connectionRestartTimer = new QTimer(this);
    m_connectionRestartTimer->setSingleShot(true);
    m_connectionRestartTimer->setInterval(1000);
    connect(m_connectionRestartTimer, &QTimer::timeout,
            this, &RealTimeMonitor::connectToConfiguredServer);
    connect(m_wsIpEdit, &QLineEdit::textChanged,
            this, &RealTimeMonitor::onConnectionConfigChanged);
    connect(m_wsPortSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &RealTimeMonitor::onConnectionConfigChanged);

    m_pauseAction = m_toolBar->addAction("⏸ 暂停");
    m_pauseAction->setCheckable(true);
    connect(m_pauseAction, &QAction::triggered, this, &RealTimeMonitor::onPauseResume);
    m_toolBar->addSeparator();

    m_toolBar->addWidget(new QLabel("时间窗口: "));
    m_timeWindowCombo = new QComboBox(this);
    m_timeWindowCombo->addItems({"0.5 秒", "1 秒", "2 秒", "5 秒", "10 秒", "30 秒", "60 秒"});
    m_timeWindowCombo->setCurrentIndex(4); // 默认10秒
    connect(m_timeWindowCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &RealTimeMonitor::onTimeWindowChanged);
    m_toolBar->addWidget(m_timeWindowCombo);
    m_toolBar->addSeparator();

    m_toolBar->addWidget(new QLabel("采样率: "));
    m_sampleRateCombo = new QComboBox(this);
    m_sampleRateCombo->addItems({"64 Hz", "128 Hz", "256 Hz", "512 Hz", "1024 Hz"});
    m_sampleRateCombo->setCurrentIndex(0);
    connect(m_sampleRateCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &RealTimeMonitor::onSampleRateChanged);
    m_toolBar->addWidget(m_sampleRateCombo);
    m_toolBar->addSeparator();

    m_toolBar->addWidget(new QLabel("数据类型: "));
    m_dataTypeCombo = new QComboBox(this);
    m_dataTypeCombo->addItems({"采样值", "有效值"});
    m_dataTypeCombo->setCurrentIndex(0);
    connect(m_dataTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &RealTimeMonitor::onDataTypeChanged);
    m_toolBar->addWidget(m_dataTypeCombo);
    m_toolBar->addSeparator();

    m_autoScaleAction = m_toolBar->addAction("📈 自适应Y轴");
    m_autoScaleAction->setCheckable(true);
    m_autoScaleAction->setChecked(true);
    connect(m_autoScaleAction, &QAction::triggered, this, &RealTimeMonitor::onAutoScaleY);

    m_toolBar->addSeparator();
    QAction *debugAction = m_toolBar->addAction("🔧 调试管理");
    connect(debugAction, &QAction::triggered, this, [this](){
        DebugManagerDialog dlg(this, this);
        dlg.exec();
    });

//    m_legendAction = m_toolBar->addAction("📊 隐藏图例");
//    m_legendAction->setCheckable(true);
//    m_legendAction->setChecked(true);
//    connect(m_legendAction, &QAction::triggered, this, &RealTimeMonitor::onToggleLegend);
}

void RealTimeMonitor::setupChannelListPlaceholder()
{
    m_channelList->clear();
    QListWidgetItem *placeholder = new QListWidgetItem("等待通道信息...");
    placeholder->setFlags(Qt::NoItemFlags);
    m_channelList->addItem(placeholder);
    clearAllSubplots();
    QLabel *label = new QLabel("等待通道信息...");
    label->setAlignment(Qt::AlignCenter);
    m_scrollLayout->addWidget(label);
    m_scrollWidget->setMinimumHeight(200);
}

void RealTimeMonitor::clearAllSubplots()
{
    for(auto it = m_channelPlots.begin(); it != m_channelPlots.end(); ++it){
        if(it.value()) delete it.value();
    }

    m_channelPlots.clear();
    m_channelGraphs.clear();
    m_channelAxisRects.clear();

    QLayoutItem *child;
    while ((child = m_scrollLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
}

void RealTimeMonitor::start()
{
    qDebug() << "RealTimeMonitor::start() called";
    updateConnectionStatus(false);
    m_manualDisconnect = false;
    connectToConfiguredServer();
}

void RealTimeMonitor::loadConnectionSettings()
{
    QSettings settings("ComtradeOfflineAnalysis", "RealTimeMonitor");
    m_wsIpEdit->setText(settings.value("websocket/ip", "172.17.76.155").toString());
    m_wsPortSpin->setValue(settings.value("websocket/port", 9010).toInt());
    m_longRecordEnabled = settings.value("debug/long_record_enabled", true).toBool();
}

void RealTimeMonitor::saveConnectionSettings() const
{
    QSettings settings("ComtradeOfflineAnalysis", "RealTimeMonitor");
    settings.setValue("websocket/ip", m_wsIpEdit->text().trimmed());
    settings.setValue("websocket/port", m_wsPortSpin->value());
    settings.setValue("debug/long_record_enabled", m_longRecordEnabled);
}

QString RealTimeMonitor::buildWebSocketUrl() const
{
    QString host = m_wsIpEdit->text().trimmed();
    if (host.isEmpty()) {
        host = "172.17.76.155";
    }

    if (host.startsWith("ws://") || host.startsWith("wss://")) {
        QUrl url(host);
        url.setPort(m_wsPortSpin->value());
        return url.toString();
    }

    return QString("ws://%1:%2").arg(host).arg(m_wsPortSpin->value());
}

void RealTimeMonitor::connectToConfiguredServer()
{
    if (m_manualDisconnect) {
        return;
    }

    QString url = buildWebSocketUrl();
    saveConnectionSettings();
    qDebug() << "Creating WebSocketManager with URL:" << url;

    cleanupWebSocket();
    if (m_judgmentNotifier) {
        m_judgmentNotifier->deleteLater();
        m_judgmentNotifier = nullptr;
    }

    m_isConnected = false;
    m_isConnecting = true;
    m_ws = new WebSocketManager(url, this);
    qDebug() << "Connecting signals...";
    connect(m_ws, &WebSocketManager::connected, this, &RealTimeMonitor::onConnected);
    connect(m_ws, &WebSocketManager::disconnected, this, &RealTimeMonitor::onDisconnected);
    connect(m_ws, &WebSocketManager::textMessageReceived, this, &RealTimeMonitor::onDataReceived);
    connect(m_ws, &WebSocketManager::errorOccurred, this, [this](const QString &error) {
        qWarning() << "RealTimeMonitor: WebSocket error:" << error;
        if (!m_isConnected) {
            m_isConnecting = false;
            m_connStatusLabel->setText(QString("连接状态: 重连中 %1").arg(buildWebSocketUrl()));
            m_connStatusLabel->setStyleSheet("color: orange;");
            updateConnectionControls(false);
        }
    });
    qDebug() << "Creating JudgmentNotificationManager...";
    m_judgmentNotifier = new JudgmentNotificationManager(DatabaseManager::instance(), m_ws, this);
    qDebug() << "Calling connectToServer()...";
    m_connectButton->setEnabled(false);
    m_connectButton->setText("连接中...");
    m_disconnectButton->setEnabled(true);
    m_connStatusLabel->setText(QString("连接状态: 连接中 %1").arg(url));
    m_connStatusLabel->setStyleSheet("color: orange;");
    updateConnectionControls(false);
    m_ws->connectToServer();
    qDebug() << "connectToServer() returned";
}

void RealTimeMonitor::disconnectFromServer()
{
    cleanupWebSocket();
    onDisconnected();
}

void RealTimeMonitor::cleanupWebSocket()
{
    if (!m_ws) {
        return;
    }

    m_ws->disconnect(this);
    m_ws->disconnectFromServer();
    m_ws->deleteLater();
    m_ws = nullptr;
}

void RealTimeMonitor::scheduleReconnectToConfiguredServer()
{
    if (m_connectionRestartTimer) {
        m_connectionRestartTimer->stop();
        m_connectionRestartTimer->start(1000);
    }
    m_connStatusLabel->setText(QString("连接状态: 1秒后重连 %1").arg(buildWebSocketUrl()));
    m_connStatusLabel->setStyleSheet("color: orange;");
    updateConnectionControls(false);
}

void RealTimeMonitor::onConnectButtonClicked()
{
    m_manualDisconnect = false;
    connectToConfiguredServer();
}

void RealTimeMonitor::onDisconnectButtonClicked()
{
    m_manualDisconnect = true;
    if (m_connectionRestartTimer) {
        m_connectionRestartTimer->stop();
    }
    disconnectFromServer();
}

void RealTimeMonitor::onConnectionConfigChanged()
{
    if (!m_connectionConfigReady) {
        return;
    }

    saveConnectionSettings();
    if (m_manualDisconnect) {
        m_manualDisconnect = false;
    }
    m_isConnected = false;
    m_isConnecting = true;
    scheduleReconnectToConfiguredServer();
}

void RealTimeMonitor::onConnected()
{
    qDebug() << "RealTimeMonitor: WebSocket connected";
    m_isConnected = true;
    m_isConnecting = false;
    m_manualDisconnect = false;
    m_seq = 0;
    updateConnectionStatus(true);
    updateConnectionControls(true);

    // 延迟 200ms 发送握手请求，确保 WebSocket 完全就绪
    QTimer::singleShot(200, this, [this]() {
        if (!m_isConnected) {
            qDebug() << "RealTimeMonitor: Connection lost, skipping handshake";
            return;
        }
        // 发送握手请求
        QJsonObject handshake;
        handshake["type"] = "handshake";
        handshake["timestamp_ns"] = getCurrentTimeNs();
        handshake["seq"] = ++m_seq;
        handshake["client_id"] = "ComtradeOfflineAnalysis";
        handshake["protocol_ver"] = 1;
        handshake["long_record_enabled"] = m_longRecordEnabled;
        QString msg = QJsonDocument(handshake).toJson(QJsonDocument::Compact);
        qDebug() << "RealTimeMonitor: Sending handshake:" << msg;
        sendCommand(handshake);
    });
}

void RealTimeMonitor::onDisconnected()
{
//    qDebug() << "RealTimeMonitor: WebSocket disconnected";
    m_isConnected = false;
    m_isConnecting = false;
    m_seq = 0;
    m_serverId.clear();
    if (m_manualDisconnect) {
        updateConnectionStatus(false);
    } else {
        m_connStatusLabel->setText(QString("连接状态: 重连中 %1").arg(buildWebSocketUrl()));
        m_connStatusLabel->setStyleSheet("color: orange;");
    }
    updateConnectionControls(false);
    clearAllData();
    clearAllSubplots();
    m_rmsDataBuffer.clear();
    m_rmsMaxTime.clear();
    setupChannelListPlaceholder();
}

void RealTimeMonitor::onDataReceived(const QString &message)
{
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) return;
    QJsonObject obj = doc.object();
    QString type = obj.value("type").toString();

    if (type == "sample" || type == "电流" || type == "电压" || type == "开关量") {
        processSample(obj);
    } else if (type == "handshake_ack") {
        processHandshakeAck(obj);
    } else if (type == "channel_list") {
        processChannelList(obj);
    } else if (type == "rms") {
        processRms(obj);
    } else if (type == "subscribe_ack") {
        // 订阅确认消息，V2.0 协议可选，收到后不做特殊处理
        qDebug() << "[onDataReceived] subscribe_ack received";
    } else if (type == "unsubscribe_ack") {
        // 取消订阅确认消息，V2.0 协议可选，收到后不做特殊处理
        qDebug() << "[onDataReceived] unsubscribe_ack received";
    }
}

void RealTimeMonitor::processHandshakeAck(const QJsonObject &obj)
{
    QString status = obj.value("status").toString();
    if (status != "ok") {
        QString message = obj.value("message").toString("未知错误");
        qWarning() << "握手失败:" << message;
        return;
    }

    m_serverId = obj.value("server_id").toString();
    int protocolVer = obj.value("protocol_ver").toInt();
    qDebug() << "握手成功 - server_id:" << m_serverId << "protocol_ver:" << protocolVer;
    sendLongRecordConfig();

    // 处理通道列表（V2.0: type + id 组合唯一确定通道）
    QJsonArray channels = obj.value("channels").toArray();
    m_channels.clear();
    m_channelKeyToIndex.clear();

    // displayId 按 type 分开计数
    QMap<QString, int> typeDisplayCounter;
    for (int i = 0; i < channels.size(); ++i) {
        QJsonObject ch = channels[i].toObject();
        ChannelInfo info;
        info.key.type = ch.value("type").toString();
        info.key.id = ch.value("id").toInt();
        info.name = ch.value("name").toString();
        info.unit = ch.value("unit").toString();
        // isDigital 由 type 决定
        QString typeStr = info.key.type;
        if (typeStr == "开关量") {
            info.isDigital = true;
        } else if (typeStr == "digital" || typeStr == "Digital") {
            info.isDigital = true;
            info.key.type = "开关量";  // 标准化
        } else {
            info.isDigital = (guessDigitalFromName(info.name) == 1);
        }
        // displayId：同 type 下从 0 开始递增
        info.displayId = typeDisplayCounter.value(info.key.type, 0);
        typeDisplayCounter[info.key.type] = info.displayId + 1;
        m_channels.append(info);
        m_channelKeyToIndex[info.key] = i;
    }

    // 重置基准时间
    m_baseTimeNs = 0;

    // 统计通道类型
    int analogCount = 0, digitalCount = 0;
    QList<ChannelKey> analogKeys, digitalKeys;
    for (const auto &ch : m_channels) {
        if (ch.isDigital) {
            digitalKeys.append(ch.key);
            digitalCount++;
        } else {
            analogKeys.append(ch.key);
            analogCount++;
        }
    }

    // 性能限制常量
    const int MAX_DEFAULT_ANALOG = 12;
    const int MAX_DEFAULT_DIGITAL = 8;
    const int MAX_TOTAL_WARNING = 20;

    // 默认选中前 N 个模拟量和开关量
    QSet<ChannelKey> defaultSelectedKeys;
    for (int i = 0; i < qMin(analogCount, MAX_DEFAULT_ANALOG); ++i) {
        defaultSelectedKeys.insert(analogKeys[i]);
    }
    for (int i = 0; i < qMin(digitalCount, MAX_DEFAULT_DIGITAL); ++i) {
        defaultSelectedKeys.insert(digitalKeys[i]);
    }

    // 更新通道列表UI
    m_channelList->clear();
    for (const auto &ch : m_channels) {
        // 显示格式：displayId - 通道名称 [type]
        QString text = QString("%1 - %2").arg(ch.displayId).arg(ch.name);
        if (!ch.unit.isEmpty()) text += QString(" (%1)").arg(ch.unit);
        QListWidgetItem *item = new QListWidgetItem(text);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(defaultSelectedKeys.contains(ch.key) ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, channelKeyToItemData(ch.key));
        m_channelList->addItem(item);
    }

    // 如果通道总数超过警告阈值，显示提示
    if (m_channels.size() > MAX_TOTAL_WARNING) {
        QMessageBox::information(this, tr("通道数量提示"),
            tr("服务端共有 %1 个通道。\n"
               "默认选中 %2 个通道（模拟量前 %3 个，开关量前 %4 个）。\n\n"
               "如需查看更多通道，请手动勾选。\n"
               "注意：选择过多通道可能影响显示性能。")
                .arg(m_channels.size())
                .arg(defaultSelectedKeys.size())
                .arg(qMin(analogCount, MAX_DEFAULT_ANALOG))
                .arg(qMin(digitalCount, MAX_DEFAULT_DIGITAL)));
    }

    // 只订阅默认选中的通道
    subscribeChannels(defaultSelectedKeys);
}

void RealTimeMonitor::onChannelCheckStateChanged(QListWidgetItem *item)
{
    if (!item) return;

    // 在全局暂停模式下，跳过订阅更新，保持当前状态不变
    if (m_paused) {
        qDebug() << "[onChannelCheckStateChanged] paused mode, ignoring channel toggle";
        return;
    }

    ChannelKey channelKey = itemDataToChannelKey(item->data(Qt::UserRole));
    bool checked = (item->checkState() == Qt::Checked);

    int analogCount = 0, digitalCount = 0;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        if (it == item) continue;
        if (it->checkState() == Qt::Checked) {
            ChannelKey key = itemDataToChannelKey(it->data(Qt::UserRole));
            const auto &info = m_channels[m_channelKeyToIndex[key]];
            if (info.isDigital) digitalCount++;
            else analogCount++;
        }
    }
    if (checked) {
        const auto &info = m_channels[m_channelKeyToIndex[channelKey]];
        if (info.isDigital) digitalCount++;
        else analogCount++;
    }

    // 软限制：只显示警告，不阻止用户选择
    const int MAX_WARNING_THRESHOLD = 20;
    if (checked && (analogCount + digitalCount) > MAX_WARNING_THRESHOLD) {
        QMessageBox::information(this, "性能提示",
                             QString("已选择 %1 个通道。\n选择过多通道可能影响显示性能。")
                             .arg(analogCount + digitalCount));
    }

    QSet<ChannelKey> selectedKeys;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        if (it->checkState() == Qt::Checked) {
            selectedKeys.insert(itemDataToChannelKey(it->data(Qt::UserRole)));
        }
    }
    subscribeChannels(selectedKeys);
}

void RealTimeMonitor::onSelectAll()
{
    // 在全局暂停模式下，跳过全选操作
    if (m_paused) {
        qDebug() << "[onSelectAll] paused mode, ignoring select all";
        return;
    }

    // 全选：勾选所有通道（不做限制）
    disconnect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);
    for (int i = 0; i < m_channelList->count(); ++i) {
        m_channelList->item(i)->setCheckState(Qt::Checked);
    }
    connect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);

    // 统计并提示
    int totalCount = m_channelList->count();
    if (totalCount > 20) {
        QMessageBox::information(this, "性能提示",
                             QString("已全选 %1 个通道。\n选择过多通道可能影响显示性能。")
                             .arg(totalCount));
    }

    // 订阅所有通道
    QSet<ChannelKey> selectedKeys;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        if (it->checkState() == Qt::Checked) {
            selectedKeys.insert(itemDataToChannelKey(it->data(Qt::UserRole)));
        }
    }
    subscribeChannels(selectedKeys);
}

void RealTimeMonitor::onDeselectAll()
{
    // 在全局暂停模式下，跳过反选操作
    if (m_paused) {
        qDebug() << "[onDeselectAll] paused mode, ignoring deselect all";
        return;
    }

    // 反选：反转每个通道的选中状态，先断开信号避免多次触发
    disconnect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        it->setCheckState(it->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
    }
    connect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);

    // 最后调用一次订阅
    QSet<ChannelKey> selectedKeys;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        if (it->checkState() == Qt::Checked) {
            selectedKeys.insert(itemDataToChannelKey(it->data(Qt::UserRole)));
        }
    }
    subscribeChannels(selectedKeys);
}

void RealTimeMonitor::onPauseResume()
{
    m_paused = m_pauseAction->isChecked();
    m_pauseAction->setText(m_paused ? "▶ 恢复" : "⏸ 暂停");
    if (!m_paused) {
        m_pausedChannels.clear();
    }

    // 暂停时禁用图形交互，防止点击触发选中效果
    QCP::Interactions interactions = m_paused ? QCP::iNone : QCP::iSelectPlottables;
    for (auto it = m_channelPlots.begin(); it != m_channelPlots.end(); ++it) {
        if (it.value()) {
            it.value()->setInteractions(interactions);
        }
    }
}

void RealTimeMonitor::onTimeWindowChanged(int index)
{
    switch (index) {
        case 0: m_timeWindowSeconds = 0.5; break;  // 0.5秒
        case 1: m_timeWindowSeconds = 1; break;     // 1秒
        case 2: m_timeWindowSeconds = 2; break;     // 2秒
        case 3: m_timeWindowSeconds = 5; break;     // 5秒
        case 4: m_timeWindowSeconds = 10; break;    // 10秒
        case 5: m_timeWindowSeconds = 30; break;    // 30秒
        case 6: m_timeWindowSeconds = 60; break;   // 60秒
        default: m_timeWindowSeconds = 10;
    }
    updateAllXAxes();
}

void RealTimeMonitor::onSampleRateChanged(int index)
{
    static const int rates[] = {64, 128, 256, 512, 1024};
    if (index >= 0 && index < 5) {
        m_sampleRate = rates[index];
        qDebug() << "采样率切换为:" << m_sampleRate << "Hz";
        // 重新订阅以应用新采样率
        if (!m_subscribedChannels.isEmpty()) {
            subscribeChannels(m_subscribedChannels);
        }
    }
}

void RealTimeMonitor::onAutoScaleY()
{
    m_autoScaleY = m_autoScaleAction->isChecked();
}

void RealTimeMonitor::onDataTypeChanged(int index)
{
    // 0 = 采样值，1 = 有效值
    m_dataDisplayMode = (index == 0) ? DataDisplayMode::SampleValue : DataDisplayMode::RmsValue;

    // 切换数据类型时通知服务端，让服务端决定是否需要调整推送策略
    QJsonObject cmd;
    cmd["type"] = "data_mode";
    cmd["timestamp_ns"] = getCurrentTimeNs();
    cmd["mode"] = (m_dataDisplayMode == DataDisplayMode::SampleValue) ? "sample" : "rms";
    sendCommand(cmd);

    // 不清空曲线数据，只切换数据来源
    qDebug() << "[onDataTypeChanged]" << (m_dataDisplayMode == DataDisplayMode::SampleValue ? "采样值" : "有效值");
}

void RealTimeMonitor::onToggleLegend()
{
//    m_legendVisible = m_legendAction->isChecked();
//    m_legendAction->setText(m_legendVisible ? "📊 隐藏图例" : "📊 显示图例");
}

void RealTimeMonitor::updatePlots()
{
    if (!m_isConnected || m_paused) return;
    if (m_subscribedChannels.isEmpty()) {
        return;
    }

    bool dataUpdated = false;
    int totalDequeued = 0;
    {
        QMutexLocker locker(&m_bufferMutex);

        if (m_dataDisplayMode == DataDisplayMode::SampleValue) {
            // ===== 采样值模式 =====
            for (const ChannelKey &channelKey : m_subscribedChannels) {
                if (m_pausedChannels.contains(channelKey)) {
                    continue;
                }

                if (!m_dataBuffer.contains(channelKey)) continue;
                auto &queue = m_dataBuffer[channelKey];
                if (queue.isEmpty()) continue;

                QVector<double> times, values;
                int deqCount = 0;
                while (!queue.isEmpty()) {
                    QPointF p = queue.dequeue();
                    times.append(p.x());
                    values.append(p.y());
                    deqCount++;
                }
                totalDequeued += deqCount;
                QCPGraph *graph = m_channelGraphs.value(channelKey);
                if (graph && !times.isEmpty()) {
                    graph->addData(times, values);
                    double keepTime = m_maxTime - qMax(3.0 * 1e9, m_timeWindowSeconds * 2.0 * 1e9);
                    if (keepTime > 0.01) {
                        graph->data()->removeBefore(keepTime);
                    }
                    dataUpdated = true;
                }
            }
        } else {
            // ===== 有效值模式 =====
            for (const ChannelKey &channelKey : m_subscribedChannels) {
                if (m_pausedChannels.contains(channelKey)) {
                    continue;
                }

                if (!m_rmsDataBuffer.contains(channelKey)) continue;
                auto &queue = m_rmsDataBuffer[channelKey];
                if (queue.isEmpty()) continue;

                QVector<double> times, values;
                while (!queue.isEmpty()) {
                    QPointF p = queue.dequeue();
                    times.append(p.x());
                    values.append(p.y());
                }
                totalDequeued += times.size();
                QCPGraph *graph = m_channelGraphs.value(channelKey);
                if (graph && !times.isEmpty()) {
                    graph->addData(times, values);
                    // RMS 数据点稀疏，保留更长时间窗口（60秒）
                    double keepTime = m_maxTime - qMax(60.0 * 1e9, m_timeWindowSeconds * 2.0 * 1e9);
                    if (keepTime > 0.01) {
                        graph->data()->removeBefore(keepTime);
                    }
                    dataUpdated = true;
                }
            }
        }
    }

    if (dataUpdated) {
        updateAllXAxes();
        if (m_autoScaleY) {
            for (const ChannelKey &channelKey : m_subscribedChannels) {
                const auto &info = m_channels[m_channelKeyToIndex[channelKey]];
                if (!info.isDigital) {
                    QCPAxisRect *rect = m_channelAxisRects.value(channelKey);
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
        for (auto it = m_channelPlots.begin(); it != m_channelPlots.end(); ++it) {
            if (it.value()) it.value()->replot(QCustomPlot::rpQueuedReplot);
        }
    }
}

void RealTimeMonitor::updateAllXAxes()
{
    if (m_maxTime <= 0) return;
    double xMin, xMax;

    // 时间窗口转换：秒 -> 纳秒
    double timeWindowNs = m_timeWindowSeconds * 1e9;

    // 始终让最新数据在右边缘，波形从右向左滚动
    xMax = m_maxTime;
    xMin = m_maxTime - timeWindowNs;

    // 防止 xMin 为负
    if (xMin < 0) {
        xMin = 0;
        xMax = timeWindowNs;
    }

    // 确保范围有效（至少1纳秒）
    if (xMax - xMin < 1.0) {
        xMax = xMin + 1.0;
    }

    // 创建专业时间刻度生成器，根据时间窗口自动调整格式和刻度间隔
    QSharedPointer<ProfessionalTimeTicker> ticker(new ProfessionalTimeTicker);
    ticker->setTimeWindowSeconds(m_timeWindowSeconds);
    ticker->setTickCount(5);  // 5个刻度
    ticker->setTickStepStrategy(QCPAxisTicker::tssReadability);

    // 根据时间窗口设置合适的刻度间隔（秒）
    double tickStepSec;
    if (m_timeWindowSeconds <= 0.5) {
        tickStepSec = 0.1;      // 0.5秒窗口：每0.1秒
    } else if (m_timeWindowSeconds <= 1.0) {
        tickStepSec = 0.2;      // 1秒窗口：每0.2秒
    } else if (m_timeWindowSeconds <= 2.0) {
        tickStepSec = 0.5;      // 2秒窗口：每0.5秒
    } else if (m_timeWindowSeconds <= 5.0) {
        tickStepSec = 1.0;      // 5秒窗口：每1秒
    } else if (m_timeWindowSeconds <= 10.0) {
        tickStepSec = 2.0;       // 10秒窗口：每2秒
    } else if (m_timeWindowSeconds <= 30.0) {
        tickStepSec = 6.0;       // 30秒窗口：每6秒
    } else if (m_timeWindowSeconds <= 60.0) {
        tickStepSec = 12.0;      // 60秒窗口：每12秒
    } else if (m_timeWindowSeconds <= 300.0) {
        tickStepSec = 60.0;      // 5分钟窗口：每60秒
    } else {
        tickStepSec = 120.0;     // 10分钟以上：每120秒
    }
    ticker->setTickStepSeconds(tickStepSec);

    for (auto it = m_channelAxisRects.begin(); it != m_channelAxisRects.end(); ++it) {
        QCPAxisRect *rect = it.value();
        if (rect) {
            QCPAxis *xAxis = rect->axis(QCPAxis::atBottom);
            xAxis->setRange(xMin, xMax);
            xAxis->setTicker(ticker);
        }
    }
}

void RealTimeMonitor::rebuildSubplots()
{
    if (m_subscribedChannels.isEmpty()) return;

    // 保存已有的数据缓冲（避免 clearAllData 丢失数据）
    QMap<ChannelKey, QQueue<QPointF>> savedBuffers = m_dataBuffer;
    QMap<ChannelKey, QQueue<QPointF>> savedRmsBuffers = m_rmsDataBuffer;
    double savedMaxTime = m_maxTime;

    clearAllSubplots();

    QList<ChannelKey> sortedKeys = m_subscribedChannels.toList();
    std::sort(sortedKeys.begin(), sortedKeys.end());

    for (const ChannelKey &channelKey : sortedKeys) {
        const auto &info = m_channels[m_channelKeyToIndex[channelKey]];
        bool isDigital = info.isDigital;
        int desiredHeight = 100;  // 统一高度

        QCustomPlot *plot = new QCustomPlot(m_scrollWidget);
        plot->setOpenGl(false);  // 禁用 OpenGL，避免窗口调整时上下文丢失
        plot->setInteractions(m_paused ? QCP::iNone : QCP::iSelectPlottables);
        plot->setBackground(QBrush(Qt::white));
        plot->setMinimumHeight(desiredHeight);
        plot->setMaximumHeight(desiredHeight);
        plot->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        plot->installEventFilter(this);  // 安装事件过滤器，用于滚轮滚动
        connect(plot, &QCustomPlot::plottableClick, this, &RealTimeMonitor::onPlottableClick);

        // X轴：显示专业时间格式（根据时间窗口自动调整）
        plot->xAxis->setLabel("");
        plot->xAxis->setTickLabels(true);
        // 使用专业时间刻度生成器
        QSharedPointer<ProfessionalTimeTicker> ticker(new ProfessionalTimeTicker);
        ticker->setTimeWindowSeconds(m_timeWindowSeconds);
        ticker->setTickCount(5);
        ticker->setTickStepStrategy(QCPAxisTicker::tssReadability);
        // 根据时间窗口设置刻度间隔
        double tickStepSec = getTickStepForWindow(m_timeWindowSeconds);
        ticker->setTickStepSeconds(tickStepSec);
        plot->xAxis->setTicker(ticker);
        QFont tickFont = plot->xAxis->tickLabelFont();
        tickFont.setPointSize(8);
        plot->xAxis->setTickLabelFont(tickFont);

        // Y轴标签字体
        QFont labelFont = plot->yAxis->labelFont();
        labelFont.setPointSize(9);
        plot->yAxis->setLabelFont(labelFont);
        // Y轴显示：显示用ID - 通道名称 [type]
        plot->yAxis->setLabel(QString("%1 - %2 [%3]").arg(info.displayId).arg(info.name).arg(info.key.type));

        QCPGraph *graph = plot->addGraph();
        if (isDigital) {
            plot->yAxis->setRange(0, 1);
            graph->setLineStyle(QCPGraph::lsStepLeft);
            graph->setScatterStyle(QCPScatterStyle::ssNone);
            QColor color = getChannelColor(channelKey);
            color = color.toHsv();
            color.setHsv(color.hue(), 255, 220);
            graph->setPen(QPen(color, 2));
        } else {
            // 模拟通道：默认设置较宽的 Y 轴范围，数据到达后 autoScale 会自动调整
            // 避免因默认 [0,1] 范围太小导致大数值数据完全不可见
            plot->yAxis->setRange(-100, 100);
            graph->setLineStyle(QCPGraph::lsLine);
            graph->setScatterStyle(QCPScatterStyle::ssNone);
            // 根据采样率设置专业线宽：64/128Hz用2px，256/512Hz用1.5px，1024Hz用1px
            double lineWidth = getProfessionalLineWidth(m_sampleRate);
            graph->setPen(QPen(getChannelColor(channelKey), lineWidth));
        }
        graph->setName(info.name);

        // 如果之前已有缓冲数据，立即加载到图形
        // 注意：使用 addData 而不是 setData，避免 updatePlots 再次 dequeue 重复数据
        if (savedBuffers.contains(channelKey)) {
            const QQueue<QPointF> &oldQueue = savedBuffers[channelKey];
            if (!oldQueue.isEmpty()) {
                QVector<double> times, values;
                times.reserve(oldQueue.size());
                values.reserve(oldQueue.size());
                for (const QPointF &p : oldQueue) {
                    times.append(p.x());
                    values.append(p.y());
                }
                graph->addData(times, values);
                qDebug() << "[rebuildSubplots] restored" << oldQueue.size()
                         << "points for channel" << channelKey.type << channelKey.id;
            }
        }

        m_channelPlots[channelKey] = plot;
        m_channelGraphs[channelKey] = graph;
        m_channelAxisRects[channelKey] = plot->axisRect();

        m_scrollLayout->addWidget(plot);
    }

    // 恢复缓冲数据（只保留还在订阅的通道）
    for (auto it = savedBuffers.begin(); it != savedBuffers.end(); ++it) {
        if (m_subscribedChannels.contains(it.key())) {
            m_dataBuffer[it.key()] = it.value();
        }
    }
    for (auto it = savedRmsBuffers.begin(); it != savedRmsBuffers.end(); ++it) {
        if (m_subscribedChannels.contains(it.key())) {
            m_rmsDataBuffer[it.key()] = it.value();
        }
    }

    int totalHeight = sortedKeys.size() * 100 + (sortedKeys.size() - 1) * 5;
    m_scrollWidget->setMinimumHeight(totalHeight);

    // 恢复 maxTime 和 baseTimeNs（避免 X 轴范围被重置）
    m_maxTime = savedMaxTime;
    updateAllXAxes();

    // 清空已恢复到图形的队列数据，避免 updatePlots 再次 dequeue 导致重复
    for (const ChannelKey &channelKey : m_subscribedChannels) {
        if (m_dataBuffer.contains(channelKey)) {
            m_dataBuffer[channelKey].clear();
        }
        if (m_rmsDataBuffer.contains(channelKey)) {
            m_rmsDataBuffer[channelKey].clear();
        }
    }
}

bool RealTimeMonitor::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::Wheel) {
        QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);
        QScrollBar *vScrollBar = m_scrollArea->verticalScrollBar();
        if (vScrollBar) {
            int delta = wheelEvent->angleDelta().y();
            int newValue = vScrollBar->value() - delta / 8;  // 调整灵敏度
            vScrollBar->setValue(newValue);
            return true;  // 事件已处理
        }
    }
    return QWidget::eventFilter(obj, event);
}

void RealTimeMonitor::requestChannelList()
{
    QJsonObject cmd;
    cmd["cmd"] = "get_channels";
    sendCommand(cmd);
}

void RealTimeMonitor::subscribeChannels(const QSet<ChannelKey> &channelKeys)
{
    if (!m_isConnected) return;

    // 如果在全局暂停模式下，只更新订阅列表，不清空数据和重建子图
    if (m_paused) {
        m_subscribedChannels = channelKeys;
        updateChannelCount();
        return;
    }

    m_subscribedChannels = channelKeys;
    clearAllData();
    rebuildSubplots();

    // 如果没有订阅通道，发送 unsubscribe 消息让服务端停止推送
    if (channelKeys.isEmpty()) {
        QJsonObject cmd;
        cmd["type"] = "unsubscribe";
        cmd["timestamp_ns"] = getCurrentTimeNs();
        cmd["seq"] = ++m_seq;
        sendCommand(cmd);
        updateChannelCount();
        return;
    }

    // 发送 V2.0 格式订阅消息：channels 数组包含 {type, id} 对象
    QJsonObject cmd;
    cmd["type"] = "subscribe";
    cmd["timestamp_ns"] = getCurrentTimeNs();
    cmd["seq"] = ++m_seq;
    cmd["sample_rate"] = m_sampleRate;
    QJsonArray arr;
    for (const ChannelKey &key : channelKeys) {
        QJsonObject chObj;
        chObj["type"] = key.type;
        chObj["id"] = key.id;
        arr.append(chObj);
    }
    cmd["channels"] = arr;
    sendCommand(cmd);
    updateChannelCount();
}

void RealTimeMonitor::clearAllData()
{
    QMutexLocker locker(&m_bufferMutex);
    for (auto &queue : m_dataBuffer) queue.clear();
    for (auto &queue : m_rmsDataBuffer) queue.clear();
    m_rmsMaxTime.clear();
    m_maxTime = 0;
    m_baseTimeNs = 0;
    for (auto graph : m_channelGraphs) {
            if (graph) graph->data()->clear();
    }
}

void RealTimeMonitor::sendCommand(const QJsonObject &cmd)
{
    if (m_ws) {
        QJsonDocument doc(cmd);
        m_ws->sendMessage(doc.toJson(QJsonDocument::Compact));
    }
}

QColor RealTimeMonitor::getChannelColor(const ChannelKey &key) const
{
    // 颜色分配：基于 type 的哈希和 id 组合
    uint hueBase = qHash(key.type);
    int hue = (static_cast<int>(hueBase) + key.id * 37) % 360;
    return QColor::fromHsv(hue, 255, 200);
}

void RealTimeMonitor::sendLongRecordConfig()
{
    if (!m_isConnected) {
        return;
    }

    QJsonObject cmd;
    cmd["type"] = "long_record_config";
    cmd["timestamp_ns"] = getCurrentTimeNs();
    cmd["seq"] = ++m_seq;
    cmd["enabled"] = m_longRecordEnabled;
    cmd["long_record_enabled"] = m_longRecordEnabled;
    sendCommand(cmd);
    qDebug() << "Sent long record config, enabled:" << m_longRecordEnabled;
}

void RealTimeMonitor::updateConnectionStatus(bool connected)
{
    m_connStatusLabel->setText(connected ? "连接状态: 已连接" : "连接状态: 未连接");
    m_connStatusLabel->setStyleSheet(connected ? "color: green;" : "color: red;");
}

void RealTimeMonitor::updateConnectionControls(bool connected)
{
    if (!m_connectButton || !m_disconnectButton || !m_wsIpEdit || !m_wsPortSpin) {
        return;
    }

    bool autoConnecting = !m_manualDisconnect;
    m_connectButton->setText(m_isConnecting ? "连接中..." : "连接");
    m_connectButton->setEnabled(m_manualDisconnect && !connected && !m_isConnecting);
    m_disconnectButton->setEnabled(autoConnecting || connected || m_isConnecting);
    m_wsIpEdit->setEnabled(true);
    m_wsPortSpin->setEnabled(true);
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
    QWidget::mouseMoveEvent(event);
}

void RealTimeMonitor::onPlottableClick(QCPAbstractPlottable *plottable, int dataIndex, QMouseEvent *event)
{
    // 暂停状态下禁用所有鼠标点击响应
    if (m_paused) {
        return;
    }

    QCPGraph *graph = qobject_cast<QCPGraph *>(plottable);
    if (!graph) return;

    ChannelKey clickedChannelKey;
    bool found = false;
    for (auto it = m_channelGraphs.begin(); it != m_channelGraphs.end(); ++it) {
        if (it.value() == graph) {
            clickedChannelKey = it.key();
            found = true;
            break;
        }
    }

    if (!found) return;

    if (m_pausedChannels.contains(clickedChannelKey)) {
        m_pausedChannels.remove(clickedChannelKey);
        qDebug() << "[onPlottableClick] channel" << clickedChannelKey.type << clickedChannelKey.id << "resumed";
    } else {
        m_pausedChannels.insert(clickedChannelKey);
        qDebug() << "[onPlottableClick] channel" << clickedChannelKey.type << clickedChannelKey.id << "paused";
    }
}

// 兼容旧协议的 channel_list 消息（简化版，不再解析 scale/offset）
void RealTimeMonitor::processChannelList(const QJsonObject &obj)
{
    QJsonArray channels = obj.value("channels").toArray();
    m_channels.clear();
    m_channelKeyToIndex.clear();

    // displayId 按 type 分开计数
    QMap<QString, int> typeDisplayCounter;
    for (int i = 0; i < channels.size(); ++i) {
        QJsonObject ch = channels[i].toObject();
        ChannelInfo info;
        // 尝试从 JSON 读取 type 和 id
        if (ch.contains("type")) {
            info.key.type = ch.value("type").toString();
        } else {
            info.key.type = "电流";  // 默认
        }
        info.key.id = ch.value("id").toInt();
        info.name = ch.value("name").toString();
        info.unit = ch.value("unit").toString();
        if (ch.contains("type")) {
            QString typeStr = ch.value("type").toString();
            if (typeStr == "开关量") {
                info.isDigital = true;
            } else if (typeStr == "digital" || typeStr == "Digital") {
                info.isDigital = true;
                info.key.type = "开关量";  // 标准化
            } else {
                info.isDigital = (guessDigitalFromName(info.name) == 1);
            }
        } else {
            info.isDigital = (guessDigitalFromName(info.name) == 1);
        }
        // displayId：同 type 下从 0 开始递增
        info.displayId = typeDisplayCounter.value(info.key.type, 0);
        typeDisplayCounter[info.key.type] = info.displayId + 1;
        m_channels.append(info);
        m_channelKeyToIndex[info.key] = i;
    }
    // 重置基准时间
    m_baseTimeNs = 0;
    m_channelList->clear();

    // 统计通道类型
    int analogCount = 0;
    int digitalCount = 0;
    QList<ChannelKey> analogKeys;
    QList<ChannelKey> digitalKeys;
    for (const auto &ch : m_channels) {
        if (ch.isDigital) {
            digitalKeys.append(ch.key);
            digitalCount++;
        } else {
            analogKeys.append(ch.key);
            analogCount++;
        }
    }

    // 性能限制常量
    const int MAX_DEFAULT_ANALOG = 12;   // 默认选中最大模拟量数
    const int MAX_DEFAULT_DIGITAL = 8;  // 默认选中最大开关量数
    const int MAX_TOTAL_WARNING = 20;    // 超过此数量提示警告

    QSet<ChannelKey> defaultSelectedKeys;
    // 默认选中前 N 个模拟量和开关量
    for (int i = 0; i < qMin(analogCount, MAX_DEFAULT_ANALOG); ++i) {
        defaultSelectedKeys.insert(analogKeys[i]);
    }
    for (int i = 0; i < qMin(digitalCount, MAX_DEFAULT_DIGITAL); ++i) {
        defaultSelectedKeys.insert(digitalKeys[i]);
    }

    // 创建通道列表项
    for (const auto &ch : m_channels) {
        QString text = QString("%1 - %2").arg(ch.displayId).arg(ch.name);
        if (!ch.unit.isEmpty()) text += QString(" (%1)").arg(ch.unit);
        QListWidgetItem *item = new QListWidgetItem(text);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(defaultSelectedKeys.contains(ch.key) ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, channelKeyToItemData(ch.key));
        m_channelList->addItem(item);
    }

    // 如果通道总数超过警告阈值，显示提示
    if (m_channels.size() > MAX_TOTAL_WARNING) {
        int selectedCount = defaultSelectedKeys.size();
        QMessageBox::information(this, tr("通道数量提示"),
            tr("服务端共有 %1 个通道。\n"
               "默认选中 %2 个通道（模拟量前 %3 个，开关量前 %4 个）。\n\n"
               "如需查看更多通道，请手动勾选。\n"
               "注意：选择过多通道可能影响显示性能。")
                .arg(m_channels.size())
                .arg(selectedCount)
                .arg(qMin(analogCount, MAX_DEFAULT_ANALOG))
                .arg(qMin(digitalCount, MAX_DEFAULT_DIGITAL)));
    }

    // 只订阅默认选中的通道
    subscribeChannels(defaultSelectedKeys);
}

// 处理 V2.0 协议的 sample 消息
// 数据格式：{ type: "电压", channel_id: 1, samples: [{v: 值, t: 纳秒时间戳}, ...] }
// type 字段标识通道类型，channel_id 只表示 id
void RealTimeMonitor::processSample(const QJsonObject &obj)
{
    // 优先从 type 字段读取通道类型
    QString typeStr = obj.value("type").toString();
    int channelId = obj.value("channel_id").toInt();
    ChannelKey key;
    key.type = typeStr;
    key.id = channelId;

    // 标准化开关量 type
    if (typeStr == "digital" || typeStr == "Digital") {
        key.type = "开关量";
    }

    QJsonArray samples = obj.value("samples").toArray();
    if (samples.isEmpty()) return;

    m_pointsReceived += samples.size();
    if (!m_subscribedChannels.contains(key)) {
        return;
    }

    // 每个数据点使用相对纳秒的整数（用于绘图和显示格式"000000000"）
    QMutexLocker locker(&m_bufferMutex);

    // 如果图形还不存在但有订阅通道，先强制创建子图
    if (!m_channelGraphs.contains(key)) {
        locker.unlock();
        QTimer::singleShot(0, this, [this]() {
            rebuildSubplots();
        });
        return;
    }

    auto &queue = m_dataBuffer[key];
    int addedCount = 0;
    for (int i = 0; i < samples.size(); ++i) {
        QJsonObject sample = samples[i].toObject();
        qint64 tNs = sample.value("t").toVariant().toLongLong();
        double value = sample.value("v").toDouble();

        // 记录第一个数据点的时间作为基准
        if (m_baseTimeNs == 0) {
            m_baseTimeNs = tNs;
        }

        // 相对纳秒（整数，用于绘图）
        double timeNs = (tNs - m_baseTimeNs);
        queue.enqueue(QPointF(timeNs, value));
        addedCount++;
        if (timeNs > m_maxTime) m_maxTime = timeNs;
    }

    // 缓冲区大小：保证至少能存储 3 秒的数据，防止小窗口时数据被过快丢弃
    int maxPoints = m_sampleRate * qMax(3.0, m_timeWindowSeconds * 2.0);
    if (maxPoints < 256) maxPoints = 256;  // 最小256点
    if (queue.size() > maxPoints) {
        while (queue.size() > maxPoints) queue.dequeue();
    }
}

// 处理 rms 有效值消息
// 数据格式：{ type: "rms", timestamp_ns: N, values: [{type, id, rms, unit}, ...] }
void RealTimeMonitor::processRms(const QJsonObject &obj)
{
    qint64 timestampNs = obj.value("timestamp_ns").toVariant().toLongLong();
    QJsonArray values = obj.value("values").toArray();
    if (values.isEmpty()) return;

    QMutexLocker locker(&m_bufferMutex);

    for (int i = 0; i < values.size(); ++i) {
        QJsonObject val = values[i].toObject();
        QString typeStr = val.value("type").toString();
        int channelId = val.value("id").toInt();
        double rms = val.value("rms").toDouble();

        ChannelKey key;
        key.type = typeStr;
        key.id = channelId;

        if (!m_subscribedChannels.contains(key)) {
            continue;
        }

        // 如果图形还不存在但有订阅通道，先强制创建子图
        if (!m_channelGraphs.contains(key)) {
            locker.unlock();
            QTimer::singleShot(0, this, [this]() {
                rebuildSubplots();
            });
            return;
        }

        // 使用 timestamp_ns 作为基准计算相对时间（与采样值共用 m_baseTimeNs）
        double timeNs;
        if (m_baseTimeNs == 0) {
            m_baseTimeNs = timestampNs;
            timeNs = 0;
        } else {
            timeNs = timestampNs - m_baseTimeNs;
        }

        auto &queue = m_rmsDataBuffer[key];
        queue.enqueue(QPointF(timeNs, rms));

        if (timeNs > m_rmsMaxTime[key]) {
            m_rmsMaxTime[key] = timeNs;
        }

        // 同步更新全局 m_maxTime（用于 X 轴范围，与采样值共用）
        if (timeNs > m_maxTime) {
            m_maxTime = timeNs;
        }

        // RMS 数据缓冲区限制（按数据点数量，允许存储约 60 秒数据）
        const int MAX_RMS_POINTS = 256;
        if (queue.size() > MAX_RMS_POINTS) {
            queue.dequeue();
        }
    }
}

qint64 RealTimeMonitor::getCurrentTimeNs()
{
    return QDateTime::currentDateTime().toMSecsSinceEpoch() * 1000000;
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

// 根据时间窗口获取刻度间隔（秒）
double RealTimeMonitor::getTickStepForWindow(double timeWindowSec)
{
    if (timeWindowSec <= 0.5) {
        return 0.1;      // 0.5秒窗口：每0.1秒
    } else if (timeWindowSec <= 1.0) {
        return 0.2;      // 1秒窗口：每0.2秒
    } else if (timeWindowSec <= 2.0) {
        return 0.5;      // 2秒窗口：每0.5秒
    } else if (timeWindowSec <= 5.0) {
        return 1.0;      // 5秒窗口：每1秒
    } else if (timeWindowSec <= 10.0) {
        return 2.0;       // 10秒窗口：每2秒
    } else if (timeWindowSec <= 30.0) {
        return 6.0;       // 30秒窗口：每6秒
    } else if (timeWindowSec <= 60.0) {
        return 12.0;      // 60秒窗口：每12秒
    } else if (timeWindowSec <= 300.0) {
        return 60.0;      // 5分钟窗口：每60秒
    } else {
        return 120.0;     // 10分钟以上：每120秒
    }
}
// ========== 调试管理接口实现 ==========
QList<RealTimeMonitor::ChannelInfoSimple> RealTimeMonitor::getChannelList() const
{
    QList<ChannelInfoSimple> list;
    for (const auto &ch : m_channels) {
        ChannelInfoSimple simple;
        simple.key = ch.key;
        simple.displayId = ch.displayId;
        simple.name = ch.name;
        simple.unit = ch.unit;
        simple.isDigital = ch.isDigital;
        list.append(simple);
    }
    return list;
}

bool RealTimeMonitor::isWebSocketConnected() const
{
    return m_isConnected;
}

void RealTimeMonitor::setLongRecordEnabled(bool enabled)
{
    if (m_longRecordEnabled == enabled) {
        return;
    }

    m_longRecordEnabled = enabled;
    saveConnectionSettings();
    sendLongRecordConfig();
}

void RealTimeMonitor::sendDebugCommand(const QString &json)
{
    if (m_ws) {
        m_ws->sendMessage(json);
    }
}

void RealTimeMonitor::onOpenRecordingFileRequested(const QString &cfgPath)
{
    // 通过父窗口（MainWindow）打开文件
    MainWindow *mw = qobject_cast<MainWindow*>(parent());
    if (mw) {
        QString fileName = cfgPath.left(cfgPath.size() - 4);
        mw->openExternalFile(fileName);
    }
}
