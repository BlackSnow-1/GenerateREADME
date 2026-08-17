#include "realtimemonitor.h"
#include <QMessageBox>
#include <QSettings>
#include <QUrl>
#include <QDateTime>
#include <QtMath>
#include <QElapsedTimer>
#include <QSignalBlocker>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>

#include "databasemanager.h"
#include "mainwindow.h"
#include "MonitorWidgets/MonitorDataType.h"

namespace {
    constexpr int kMinSampleRate = 1;
    constexpr int kMaxSampleRate = 12800;

    QList<int> supportedSampleRates() {
        return QList<int>() << 64 << 128 << 256 << 512 << 1024 << 2048 << 4096 << 6400 << 12800;
    }

    int parseSampleRateText(QString text, bool *ok) {
        text = text.trimmed().toLower();
        text.remove(' ');
        bool multiplierK = false;
        if (text.endsWith("khz")) {
            multiplierK = true;
            text.chop(3);
        } else if (text.endsWith('k')) {
            multiplierK = true;
            text.chop(1);
        } else if (text.endsWith("hz")) {
            text.chop(2);
        }

        bool parsed = false;
        double value = text.toDouble(&parsed);
        if (multiplierK) {
            value *= 1000.0;
        }

        int rate = parsed ? qRound(value) : 0;
        if (!parsed || rate < kMinSampleRate || rate > kMaxSampleRate) {
            if (ok) *ok = false;
            return 0;
        }

        if (ok) *ok = true;
        return rate;
    }

    QString formatSampleRateText(int sampleRate) {
        return QString("%1 Hz").arg(sampleRate);
    }
}

ChannelKey RealTimeMonitor::itemDataToChannelKey(const QVariant &data) {
    ChannelKey key;
    QByteArray ba = data.toByteArray();
    QDataStream in(&ba, QIODevice::ReadOnly);
    in >> key;
    return key;
}

QVariant RealTimeMonitor::channelKeyToItemData(const ChannelKey &key) {
    QByteArray ba;
    QDataStream out(&ba, QIODevice::WriteOnly);
    out << key;
    return ba;
}

RealTimeMonitor::RealTimeMonitor(QWidget *parent)
    : QWidget(parent)
      , m_connectionRestartTimer(nullptr)
      , m_paused(false)
      , m_isConnecting(false)
      , m_manualDisconnect(true)
      , m_connectionConfigReady(false)
      , m_realtimePageActive(true)
      , m_subscriptionSuspendedByPage(false)
      , m_timeWindowSeconds(10)
      , m_autoScaleY(true)
      , m_legendVisible(true)
      , m_longRecordEnabled(true)
      , m_sampleRate(256)
      , m_serverSampleRate(0)
      , m_detectedSampleRate(0)
      , m_effectiveSampleRate(256)
      , m_latestTimestampUs(0)
      , m_lastPointsPerSecond(0)
      , m_lastPacketsPerSecond(0)
      , m_lastPlottedPointCount(0)
      , m_lastPlotElapsedMs(0.0)
      , m_averagePlotElapsedMs(0.0)
      , m_lastRefreshElapsedMs(0.0)
      , m_averageRefreshElapsedMs(0.0)
      , m_plotTimer(nullptr) {
    setupUI();
    connect(this, &RealTimeMonitor::openRecordingFileRequested,
            this, &RealTimeMonitor::onOpenRecordingFileRequested);
}

RealTimeMonitor::~RealTimeMonitor() {
    if (m_dataClient) {
        disconnect(m_dataClient, &RealTimeDataClient::connectionStateChanged,
                   this, &RealTimeMonitor::onClientConnectionStateChanged);
    }

    if (m_plotTimer) { m_plotTimer->stop(); }
    if (m_dataClient) {
        m_dataClient->disconnectFromServer();
        m_dataClient->deleteLater();
    }
}

void RealTimeMonitor::setupUI() {
    setObjectName("RealTimeMonitor");
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    setupToolBar();
    loadConnectionSettings();
    updateConnectionControls(false);
    mainLayout->addWidget(m_toolBar);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);
    mainLayout->addWidget(splitter, 1);

    QWidget *leftPanel = new QWidget(splitter);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(5, 5, 5, 5);
    leftLayout->setSpacing(5);

    QHBoxLayout *titleLayout = new QHBoxLayout();
    m_selectAllBtn = new QPushButton("全选", leftPanel);
    m_deselectAllBtn = new QPushButton("反选", leftPanel);
    m_clearSelectionBtn = new QPushButton("取消全部", leftPanel);
    connect(m_selectAllBtn, &QPushButton::clicked, this, &RealTimeMonitor::onSelectAll);
    connect(m_deselectAllBtn, &QPushButton::clicked, this, &RealTimeMonitor::onDeselectAll);
    connect(m_clearSelectionBtn, &QPushButton::clicked, this, &RealTimeMonitor::onClearSelection);
    titleLayout->addStretch();
    titleLayout->addWidget(m_selectAllBtn);
    titleLayout->addWidget(m_deselectAllBtn);
    titleLayout->addWidget(m_clearSelectionBtn);
    leftLayout->addLayout(titleLayout);

    m_channelList = new QListWidget(leftPanel);
    m_channelList->setSelectionMode(QAbstractItemView::NoSelection);
    connect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);
    leftLayout->addWidget(m_channelList);

    splitter->addWidget(leftPanel);
    splitter->setStretchFactor(0, 0);
    splitter->setSizes({200, 500});

    // 波形展示面板 (使用新提取的独立绘图控件)
    m_waveformWidget = new WaveformPlotWidget(this);

    connect(m_waveformWidget, &WaveformPlotWidget::visibleChannelsChanged,
            this, &RealTimeMonitor::onVisibleChannelsChanged);

    // 【新增绑定】：当图表滚入屏幕被创建时，响应回填数据的请求
    connect(m_waveformWidget, &WaveformPlotWidget::plotBecameVisible, this, [this](const ChannelKey &key) {
        QMutexLocker locker(&m_bufferMutex);
        auto &targetBuffer = (m_dataDisplayMode == DataDisplayMode::SampleValue) ? m_dataBuffer : m_rmsDataBuffer;
        if (targetBuffer.contains(key) && !targetBuffer[key].isEmpty()) {
            QVector<double> times, vals;
            targetBuffer[key].toVectors(m_maxTime - m_timeWindowSeconds, times, vals);
            m_waveformWidget->setInitialData(key, times, vals);
        }
    });

    // 接收鼠标悬浮状态
    connect(m_waveformWidget, &WaveformPlotWidget::mouseHovered, this, [this](qint64 us, double y) {
        if (us <= 0) m_mousePosLabel->setText("等待数据");
        else
            m_mousePosLabel->setText(QString("时间: %1.%2  数值: %3")
                .arg(QDateTime::fromMSecsSinceEpoch(us / 1000).toString("yyyy-MM-dd HH:mm:ss"))
                .arg(static_cast<int>(qAbs(us % 1000000)), 6, 10, QChar('0'))
                .arg(y, 0, 'f', 6));
    });

    // 接收图表绘制性能指标，用于统计面板展示
    connect(m_waveformWidget, &WaveformPlotWidget::renderMetricsCalculated, this,
            [this](int points, double plotMs, double refreshMs) {
                m_lastPlottedPointCount = points;
                m_lastPlotElapsedMs = plotMs;
                m_lastRefreshElapsedMs = refreshMs;
                m_averagePlotElapsedMs = m_averagePlotElapsedMs <= 0.0
                                             ? plotMs
                                             : m_averagePlotElapsedMs * 0.85 + plotMs * 0.15;
                m_averageRefreshElapsedMs = m_averageRefreshElapsedMs <= 0.0
                                                ? refreshMs
                                                : m_averageRefreshElapsedMs * 0.85 + refreshMs * 0.15;
                updateStatisticsWidget();
            });

    m_rightStackedWidget = new QStackedWidget(splitter);
    m_rightStackedWidget->addWidget(m_waveformWidget);
    splitter->addWidget(m_rightStackedWidget);
    splitter->setStretchFactor(1, 1);

    m_statusBar = new QStatusBar(this);
    m_statusBar->setMaximumHeight(28);
    m_statusBar->setSizeGripEnabled(false);
    m_connStatusLabel = new QLabel("连接状态: 未连接");
    m_connStatusLabel->setStyleSheet("color: red;");
    m_dataRateLabel = new QLabel("数据速率: 0 点/秒");
    m_dataRateLabel->setFixedWidth(130);
    m_sampleRateStatusLabel = new QLabel(QStringLiteral("采样率: 请求 256 Hz / 实测 -"), this);
    m_sampleRateStatusLabel->setFixedWidth(210);
    m_plotCostStatusLabel = new QLabel(QStringLiteral("绘图: 0.00 ms"), this);
    m_plotCostStatusLabel->setFixedWidth(120);
    m_channelCountLabel = new QLabel("通道数: 0");
    m_channelCountLabel->setFixedWidth(80);
    m_mousePosLabel = new QLabel("");
    m_mousePosLabel->setFixedWidth(400);
    m_statusBar->addWidget(m_connStatusLabel);
    m_statusBar->addWidget(new QWidget(), 1);
    m_statusBar->addPermanentWidget(m_dataRateLabel);
    m_statusBar->addPermanentWidget(m_sampleRateStatusLabel);
    m_statusBar->addPermanentWidget(m_plotCostStatusLabel);
    m_statusBar->addPermanentWidget(m_channelCountLabel);
    m_statusBar->addPermanentWidget(m_mousePosLabel);
    mainLayout->addWidget(m_statusBar);

    m_statisticsDialog = new QDialog(this);
    m_statisticsDialog->setWindowTitle(QStringLiteral("数据验证"));
    m_statisticsDialog->resize(360, 430);
    auto *statisticsLayout = new QVBoxLayout(m_statisticsDialog);
    m_statisticsWidget = new DataStatisticsWidget(m_statisticsDialog);
    connect(m_statisticsWidget, &DataStatisticsWidget::resetRequested,
            this, &RealTimeMonitor::onResetStatistics);
    statisticsLayout->addWidget(m_statisticsWidget);

    // ================= 实例化 DataClient 并连接信号 =================
    m_dataClient = new RealTimeDataClient(this);

    connect(m_dataClient, &RealTimeDataClient::connectionStateChanged,
            this, &RealTimeMonitor::onClientConnectionStateChanged);

    connect(m_dataClient, &RealTimeDataClient::errorOccurred, this, [this](const QString &err) {
        qWarning() << "WebSocket 接收到非法报文:";

        if (!m_dataClient->isConnected()) {
            m_isConnecting = false;
            m_connStatusLabel->setText(QString("连接状态: 重连中 %1").arg(buildWebSocketUrl()));
            m_connStatusLabel->setStyleSheet("color: orange;");
            updateConnectionControls(false);
        }
    });

    connect(m_dataClient, &RealTimeDataClient::channelListReceived,
            this, &RealTimeMonitor::onClientChannelListReceived);

    connect(m_dataClient, &RealTimeDataClient::waveformDataParsed,
            this, &RealTimeMonitor::onClientWaveformDataParsed); // 绘制采样值

    connect(m_dataClient, &RealTimeDataClient::rmsDataParsed,
            this, &RealTimeMonitor::onClientRmsDataParsed); // 绘制有效值

    connect(m_dataClient, &RealTimeDataClient::phasorDataParsed,
            this, &RealTimeMonitor::onClientPhasorDataParsed); // 绘制相量图

    connect(m_dataClient, &RealTimeDataClient::statisticsUpdated,
            this, &RealTimeMonitor::onClientStatisticsUpdated);
    // ================================================================

    m_plotTimer = new QTimer(this);
    connect(m_plotTimer, &QTimer::timeout, this, &RealTimeMonitor::onPlotTimerTimeout);
    m_plotTimer->start(50);

    setMouseTracking(true);
    setupChannelListPlaceholder();
    updateStatisticsWidget();
    m_connectionConfigReady = true;
}

void RealTimeMonitor::setupToolBar() {
    m_toolBar = new QToolBar(this);
    m_toolBar->setIconSize(QSize(24, 24));
    m_toolBar->setStyleSheet("QToolBar { border: none; background: #f0f0f0; spacing: 5px; }");

    m_toolBar->addWidget(new QLabel("服务端IP: "));
    m_wsIpEdit = new QLineEdit(this);
    m_wsIpEdit->setPlaceholderText("127.0.0.1");
    m_wsIpEdit->setMinimumWidth(120);
    m_wsIpEdit->setMaximumWidth(150);
    m_toolBar->addWidget(m_wsIpEdit);

    m_toolBar->addWidget(new QLabel("端口: "));
    m_wsPortSpin = new QSpinBox(this);
    m_wsPortSpin->setRange(1, 65535);
    m_wsPortSpin->setValue(9010);
    m_wsPortSpin->setMaximumWidth(90);
    m_toolBar->addWidget(m_wsPortSpin);

    m_connectButton = new QPushButton(QIcon(":/FaultRecorderSystem/res/FaultRecorderSystemIcons/Connect.ico"),"连接", this);
    m_connectButton->setMinimumWidth(70);
    connect(m_connectButton, &QPushButton::clicked, this, &RealTimeMonitor::onConnectButtonClicked);
    m_toolBar->addWidget(m_connectButton);

    m_disconnectButton = new QPushButton(QIcon(":/FaultRecorderSystem/res/FaultRecorderSystemIcons/Disconnect.ico"),"断开", this);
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

    m_pauseAction = m_toolBar->addAction(QIcon(":/FaultRecorderSystem/res/FaultRecorderSystemIcons/PauseMonitoring.ico"), "暂停");

    m_toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_pauseAction->setCheckable(true);
    connect(m_pauseAction, &QAction::triggered, this, &RealTimeMonitor::onPauseResume);
    m_toolBar->addSeparator();

    m_toolBar->addWidget(new QLabel("监视的数据类型: ", this));
    m_monitorDataTypeCombo = new QComboBox(this);
    m_monitorDataTypeCombo->addItems(MonitorDataType::allDisplayStrings());
    m_monitorDataTypeCombo->setCurrentIndex(0);

    auto *model = qobject_cast<QStandardItemModel *>(m_monitorDataTypeCombo->model());
    if (model) {
        for (int i = 3; i < m_monitorDataTypeCombo->count(); ++i) {
            QStandardItem *item = model->item(i);
            if (item) item->setFlags(item->flags() & ~Qt::ItemIsEnabled & ~Qt::ItemIsSelectable);
        }
    }
    m_toolBar->addWidget(m_monitorDataTypeCombo);
    connect(m_monitorDataTypeCombo, &QComboBox::currentTextChanged, this, &RealTimeMonitor::onChangeMonitorValueType);

    m_toolBar->addWidget(new QLabel("时间窗口: ", this));
    m_timeWindowCombo = new QComboBox(this);
    m_timeWindowCombo->addItems({"10 秒", "30 秒", "1 分钟", "5 分钟", "10 分钟"});
    m_timeWindowCombo->setCurrentIndex(0);
    connect(m_timeWindowCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &RealTimeMonitor::onTimeWindowChanged);
    m_toolBar->addWidget(m_timeWindowCombo);
    m_toolBar->addSeparator();

    m_toolBar->addWidget(new QLabel("采样率: "));
    m_sampleRateCombo = new QComboBox(this);
    for (int rate: supportedSampleRates()) {
        m_sampleRateCombo->addItem(formatSampleRateText(rate), rate);
    }
    m_sampleRateCombo->setEditable(true);
    m_sampleRateCombo->setMinimumWidth(110);
    m_sampleRateCombo->setMaximumWidth(130);
    m_sampleRateCombo->setInsertPolicy(QComboBox::NoInsert);
    if (m_sampleRateCombo->lineEdit()) {
        m_sampleRateCombo->lineEdit()->setPlaceholderText(QStringLiteral("1-12800 Hz"));
        connect(m_sampleRateCombo->lineEdit(), &QLineEdit::editingFinished,
                this, &RealTimeMonitor::onSampleRateEditingFinished);
    }
    m_sampleRateCombo->setCurrentIndex(2);
    connect(m_sampleRateCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &RealTimeMonitor::onSampleRateChanged);
    m_toolBar->addWidget(m_sampleRateCombo);
    m_toolBar->addSeparator();

    // m_toolBar->addWidget(new QLabel("数据类型: ", this));
    // m_dataTypeCombo = new QComboBox(this);
    // m_dataTypeCombo->addItems({"采样值", "有效值"});
    // m_dataTypeCombo->setCurrentIndex(0);
    // connect(m_dataTypeCombo, &QComboBox::currentIndexChanged,
    //         this, &RealTimeMonitor::onUserSelectedDisplayMode);
    // m_toolBar->addWidget(m_dataTypeCombo);

    m_toolBar->addWidget(new QLabel(u8"值类型: ", this));
    QComboBox *valueTypeCombo = new QComboBox(this);

    valueTypeCombo->addItem(QIcon(":/FaultRecorderSystem/res/FaultRecorderSystemIcons/DisplayPrimaryValue.ico"), u8"一次值");
    valueTypeCombo->addItem(QIcon(":/FaultRecorderSystem/res/FaultRecorderSystemIcons/DisplaySecondaryValue.ico"), u8"二次值");

    // 将下拉框内的图标放大到 20x20
    valueTypeCombo->setIconSize(QSize(20, 20));

    valueTypeCombo->setCurrentIndex(0);
    m_toolBar->addWidget(valueTypeCombo);
    connect(valueTypeCombo, &QComboBox::currentTextChanged,
            this, &RealTimeMonitor::onUserSelectedValueType);
    m_toolBar->addSeparator();

    m_autoScaleAction = m_toolBar->addAction("📈 自适应Y轴");
    m_autoScaleAction->setCheckable(true);
    m_autoScaleAction->setChecked(true);
    connect(m_autoScaleAction, &QAction::triggered, this, &RealTimeMonitor::onAutoScaleY);

    m_toolBar->addSeparator();
    m_statisticsAction = m_toolBar->addAction("数据验证");
    connect(m_statisticsAction, &QAction::triggered, this, &RealTimeMonitor::onShowStatistics);
}

void RealTimeMonitor::onChangeMonitorValueType(const QString &text) {
    auto selectedType = MonitorDataType::fromDisplayString(text.toUtf8().data());

    if (!selectedType) {
        qWarning() << "[onChangeMonitorValueType] 未知的监视数据类型:" << text;
        return;
    }

    if (selectedType.value() != MonitorDataType::Sample &&
        selectedType.value() != MonitorDataType::RMS &&
        selectedType.value() != MonitorDataType::Phase) {
        qWarning() << "[onChangeMonitorValueType] 模块暂未开放，忽略切换请求:" << text;
        QSignalBlocker blocker(m_monitorDataTypeCombo);
        m_monitorDataTypeCombo->setCurrentIndex(MonitorDataType::Phase);
        m_rightStackedWidget->setCurrentWidget(m_waveformWidget);
        return;
    }

    if (!m_rightStackedWidget) return;

    switch (*selectedType) {
        case MonitorDataType::Sample:
        case MonitorDataType::RMS:
            m_rightStackedWidget->setCurrentWidget(m_waveformWidget);
            break;
        case MonitorDataType::Phase:
            if (!m_phasorWidget) {
                m_phasorWidget = new PhasorMonitorWidget(this);
                m_rightStackedWidget->addWidget(m_phasorWidget);
            }
            m_rightStackedWidget->setCurrentWidget(m_phasorWidget);
            break;
        default:
            break;
    }

    clearAllData();
    resendCurrentSubscription();
}

void RealTimeMonitor::setupChannelListPlaceholder() {
    m_channelList->clear();
    QListWidgetItem *placeholder = new QListWidgetItem("等待通道信息...");
    placeholder->setFlags(Qt::NoItemFlags);
    m_channelList->addItem(placeholder);

    if (m_waveformWidget) {
        m_waveformWidget->updateLayout(QList<ChannelInfo>(), QSet<ChannelKey>(), m_sampleRate, m_timeWindowSeconds,
                                       m_paused);
    }
}

void RealTimeMonitor::start() {
    updateConnectionStatus(false);
    m_manualDisconnect = false;
    connectToConfiguredServer();
}

void RealTimeMonitor::setRealtimePageActive(bool active) {
    if (m_realtimePageActive == active) return;

    m_realtimePageActive = active;
    if (active) {
        resumeRealtimeSubscription();
    } else {
        suspendRealtimeSubscription();
    }
}

void RealTimeMonitor::loadConnectionSettings() {
    QSettings settings("ComtradeOfflineAnalysis", "RealTimeMonitor");
    m_wsIpEdit->setText(settings.value("websocket/ip", "172.17.76.155").toString());
    m_wsPortSpin->setValue(settings.value("websocket/port", 9010).toInt());
    m_longRecordEnabled = settings.value("debug/long_record_enabled", true).toBool();
}

void RealTimeMonitor::saveConnectionSettings() const {
    QSettings settings("ComtradeOfflineAnalysis", "RealTimeMonitor");
    settings.setValue("websocket/ip", m_wsIpEdit->text().trimmed());
    settings.setValue("websocket/port", m_wsPortSpin->value());
    settings.setValue("debug/long_record_enabled", m_longRecordEnabled);
}

QString RealTimeMonitor::buildWebSocketUrl() const {
    QString host = m_wsIpEdit->text().trimmed();
    if (host.isEmpty()) host = "172.17.76.155";
    if (host.startsWith("ws://") || host.startsWith("wss://")) {
        QUrl url(host);
        url.setPort(m_wsPortSpin->value());
        return url.toString();
    }
    return QString("ws://%1:%2").arg(host).arg(m_wsPortSpin->value());
}

void RealTimeMonitor::connectToConfiguredServer() {
    if (m_manualDisconnect) return;
    saveConnectionSettings();

    m_isConnecting = true;
    m_connectButton->setEnabled(false);
    m_connectButton->setText("连接中...");
    m_disconnectButton->setEnabled(true);
    m_connStatusLabel->setText(QString("连接状态: 连接中 %1").arg(buildWebSocketUrl()));
    m_connStatusLabel->setStyleSheet("color: orange;");
    updateConnectionControls(false);

    m_dataClient->connectToServer(buildWebSocketUrl(), m_longRecordEnabled);
}

void RealTimeMonitor::disconnectFromServer() {
    m_dataClient->disconnectFromServer();
}

void RealTimeMonitor::onConnectButtonClicked() {
    m_manualDisconnect = false;
    connectToConfiguredServer();
}

void RealTimeMonitor::onDisconnectButtonClicked() {
    m_manualDisconnect = true;
    if (m_connectionRestartTimer) m_connectionRestartTimer->stop();
    disconnectFromServer();
}

void RealTimeMonitor::onConnectionConfigChanged() {
    if (!m_connectionConfigReady) return;
    saveConnectionSettings();
    if (m_manualDisconnect) m_manualDisconnect = false;
    m_isConnecting = true;

    if (m_connectionRestartTimer) {
        m_connectionRestartTimer->stop();
        m_connectionRestartTimer->start(1000);
    }
    m_connStatusLabel->setText(QString("连接状态: 1秒后重连 %1").arg(buildWebSocketUrl()));
    m_connStatusLabel->setStyleSheet("color: orange;");
    updateConnectionControls(false);
}

// =================== Client Signal Receivers ===================

void RealTimeMonitor::onClientConnectionStateChanged(bool connected) {
    // 打印连接状态改变信息
    qDebug() << "WebSocket connection state changed:" << (connected ? "connected" : "disconnected");

    m_isConnecting = false;
    if (connected) {
        m_manualDisconnect = false;
        updateConnectionStatus(true);
        updateConnectionControls(true);
        return;
    }

    if (m_manualDisconnect) {
        // 用户主动断开：无错误，打印提示
        qDebug() << "Manual disconnect, no error.";
        updateConnectionStatus(false);
    } else {
        m_connStatusLabel->setText(QString("连接状态: 重连中 %1").arg(buildWebSocketUrl()));
        m_connStatusLabel->setStyleSheet("color: orange;");

        // 尝试获取 QWebSocket 对象并打印错误码和具体原因
        if (auto *socket = qobject_cast<QWebSocket *>(sender())) {
            qDebug() << "Socket error code:" << socket->error()
                    << "Error string:" << socket->errorString();
        } else {
            qDebug() << "Cannot retrieve QWebSocket from sender, error info unavailable.";
        }
    }
    // 断开后的通用处理：更新控件状态、清理数据、清空波形、设置占位符
    updateConnectionControls(false);
    clearAllData();
    if (m_waveformWidget) {
        m_waveformWidget->clearAllSubplots();
    }
    setupChannelListPlaceholder();
}

void RealTimeMonitor::onClientChannelListReceived(const QList<ChannelInfo> &channels) {
    m_channels = channels;
    m_channelKeyToIndex.clear();

    int analogCount = 0;
    int digitalCount = 0;
    QList<ChannelKey> analogKeys;
    QList<ChannelKey> digitalKeys;

    for (int i = 0; i < m_channels.size(); ++i) {
        m_channelKeyToIndex[m_channels[i].key] = i;
        if (m_channels[i].isDigital) {
            digitalKeys.append(m_channels[i].key);
            digitalCount++;
        } else {
            analogKeys.append(m_channels[i].key);
            analogCount++;
        }
    }

    m_channelList->clear();
    const int MAX_DEFAULT_ANALOG = 0;
    const int MAX_DEFAULT_DIGITAL = 0;
    QSet<ChannelKey> defaultSelectedKeys;

    for (int i = 0; i < qMin(analogCount, MAX_DEFAULT_ANALOG); ++i) defaultSelectedKeys.insert(analogKeys[i]);
    for (int i = 0; i < qMin(digitalCount, MAX_DEFAULT_DIGITAL); ++i) defaultSelectedKeys.insert(digitalKeys[i]);

    for (const auto &ch: m_channels) {
        QString text = QString("%1 - %2").arg(ch.displayId).arg(ch.name);
        if (!ch.unit.isEmpty()) text += QString(" (%1)").arg(ch.unit);
        QListWidgetItem *item = new QListWidgetItem(text);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(defaultSelectedKeys.contains(ch.key) ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, channelKeyToItemData(ch.key));
        m_channelList->addItem(item);
    }

    const int MAX_TOTAL_WARNING = 16;
    if (defaultSelectedKeys.size() > MAX_TOTAL_WARNING) {
        QMessageBox::information(this, tr("通道数量提示"),
                                 tr("服务端共有 %1 个通道。\n默认选中 %2 个通道。如需查看更多通道，请手动勾选。")
                                 .arg(m_channels.size()).arg(defaultSelectedKeys.size()));
    }

    subscribeChannels(defaultSelectedKeys);
}

void RealTimeMonitor::onClientWaveformDataParsed(const ChannelKey &key, const QVector<qint64> &times,
                                                 const QVector<double> &vals) {
    if (!m_subscribedChannels.contains(key)) return;
    QMutexLocker locker(&m_bufferMutex);

    auto &buffer = m_dataBuffer[key];
    buffer.setCapacity(currentRingBufferCapacity());

    QVector<double> plotTimes;
    plotTimes.reserve(times.size());

    for (int i = 0; i < times.size(); ++i) {
        buffer.append(times[i], vals[i]);
        plotTimes.append(times[i] / 1000000.0);
        if (times[i] > m_latestTimestampUs) {
            m_latestTimestampUs = times[i];
            m_maxTime = static_cast<double>(m_latestTimestampUs) / 1000000.0;
        }
    }

    // 【关键】：这里绝对不要再判断或者触发 rebuild，直接交给绘图层！图表在屏幕外没创建？绘图层自己会无视它！
    if (m_dataDisplayMode == DataDisplayMode::SampleValue && m_waveformWidget) {
        m_waveformWidget->appendData(key, plotTimes, vals);
    }

    m_dirtyChannels.insert(key);
}

void RealTimeMonitor::onClientRmsDataParsed(const ChannelKey &key, const QVector<qint64> &times,
                                            const QVector<double> &vals) {
    if (!m_subscribedChannels.contains(key)) return;
    QMutexLocker locker(&m_bufferMutex);

    auto &buffer = m_rmsDataBuffer[key];
    buffer.setCapacity(currentRingBufferCapacity());

    QVector<double> plotTimes;
    plotTimes.reserve(times.size());

    for (int i = 0; i < times.size(); ++i) {
        buffer.append(times[i], vals[i]);
        plotTimes.append(times[i] / 1000000.0);
        if (times[i] > m_latestTimestampUs) {
            m_latestTimestampUs = times[i];
            m_maxTime = static_cast<double>(m_latestTimestampUs) / 1000000.0;
        }
    }

    // 【关键】：这里绝对不要再判断或者触发 rebuild，直接交给绘图层！图表在屏幕外没创建？绘图层自己会无视它！
    if (m_dataDisplayMode == DataDisplayMode::RmsValue && m_waveformWidget) {
        m_waveformWidget->appendData(key, plotTimes, vals);
    }

    m_dirtyChannels.insert(key);
}

void RealTimeMonitor::onClientPhasorDataParsed(const QVector<PhasorItemData> &phasors,
                                               const QVector<PhasorItemData> &seqs, double maxMag) {
    QMutexLocker locker(&m_bufferMutex);
    m_latestPhasors = phasors;
    m_latestSequences = seqs;
    m_latestPhasorMaxMagnitude = maxMag;
    m_phasorDirty = true;
}

void RealTimeMonitor::onClientStatisticsUpdated(const DataStatistics &stats, int pointsPerSec, int packetsPerSec,
                                                int serverSampleRate, int detectedSampleRate, int effectiveSampleRate) {
    m_statistics = stats;
    m_lastPointsPerSecond = pointsPerSec;
    m_lastPacketsPerSecond = packetsPerSec;

    if (serverSampleRate != m_serverSampleRate || effectiveSampleRate != m_effectiveSampleRate) {
        m_serverSampleRate = serverSampleRate;
        m_effectiveSampleRate = effectiveSampleRate;
        updateRingBufferCapacities();
    }
    m_detectedSampleRate = detectedSampleRate;

    if (m_dataRateLabel) m_dataRateLabel->setText(QString("数据速率: %1 点/秒").arg(pointsPerSec));
    if (m_sampleRateStatusLabel) {
        m_sampleRateStatusLabel->setText(QString("采样率: 请求 %1 Hz / 确认 %2 / 实测 %3")
            .arg(m_sampleRate)
            .arg(m_serverSampleRate > 0 ? QString("%1 Hz").arg(m_serverSampleRate) : QString("-"))
            .arg(m_detectedSampleRate > 0 ? QString("%1 Hz").arg(m_detectedSampleRate) : QString("-")));
    }
    if (m_plotCostStatusLabel) {
        m_plotCostStatusLabel->setText(QString("绘图: %1 ms").arg(m_lastRefreshElapsedMs, 0, 'f', 2));
    }
    updateStatisticsWidget();
}

// =================== End Client Signal Receivers ===================


void RealTimeMonitor::onChannelCheckStateChanged(QListWidgetItem *item) {
    if (!item || m_paused) return;

    ChannelKey channelKey = itemDataToChannelKey(item->data(Qt::UserRole));
    bool checked = (item->checkState() == Qt::Checked);

    int analogCount = 0, digitalCount = 0;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        if (it == item) continue;
        if (it->checkState() == Qt::Checked) {
            ChannelKey key = itemDataToChannelKey(it->data(Qt::UserRole));
            if (m_channels[m_channelKeyToIndex[key]].isDigital) digitalCount++;
            else analogCount++;
        }
    }
    if (checked) {
        if (m_channels[m_channelKeyToIndex[channelKey]].isDigital) digitalCount++;
        else analogCount++;
    }

    if (checked && (analogCount + digitalCount) > 16) {
        QMessageBox::information(this, "性能提示", QString("已选择 %1 个通道。\n选择过多通道可能影响显示性能。").arg(analogCount + digitalCount));
    }

    QSet<ChannelKey> selectedKeys;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        if (it->checkState() == Qt::Checked) selectedKeys.insert(itemDataToChannelKey(it->data(Qt::UserRole)));
    }
    subscribeChannels(selectedKeys);
}

void RealTimeMonitor::onSelectAll() {

    if (m_paused) return;

    // 防止多次触发性能提示框
    disconnect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);

    for (int i = 0; i < m_channelList->count(); ++i) { m_channelList->item(i)->setCheckState(Qt::Checked);}

    // 设置过后重新连接
    connect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);

    QSet<ChannelKey> selectedKeys;
    for (int i = 0; i < m_channelList->count(); ++i) {
        selectedKeys.insert(itemDataToChannelKey(m_channelList->item(i)->data(Qt::UserRole)));
    }

    qDebug() << "[全选调试] 触发全选，当前勾选通道数:" << selectedKeys.size();

    subscribeChannels(selectedKeys);
}

void RealTimeMonitor::onDeselectAll() {
    if (m_paused) return;
    disconnect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        it->setCheckState(it->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
    }
    connect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);

    QSet<ChannelKey> selectedKeys;
    for (int i = 0; i < m_channelList->count(); ++i) {
        if (m_channelList->item(i)->checkState() == Qt::Checked)
            selectedKeys.insert(itemDataToChannelKey(m_channelList->item(i)->data(Qt::UserRole)));
    }
    subscribeChannels(selectedKeys);
}

void RealTimeMonitor::onClearSelection() {
    if (m_paused) return;
    disconnect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);
    for (int i = 0; i < m_channelList->count(); ++i) m_channelList->item(i)->setCheckState(Qt::Unchecked);
    connect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);
    subscribeChannels(QSet<ChannelKey>());
}

void RealTimeMonitor::onShowStatistics() {
    updateStatisticsWidget();
    if (m_statisticsDialog) {
        m_statisticsDialog->show();
        m_statisticsDialog->raise();
        m_statisticsDialog->activateWindow();
    }
}

void RealTimeMonitor::onResetStatistics() {
    if (m_dataClient) m_dataClient->resetStatistics();
}

void RealTimeMonitor::onPauseResume() {
    m_paused = m_pauseAction->isChecked();
    m_pauseAction->setText(m_paused ? "▶ 恢复" : "⏸ 暂停");

    // 委托给波形控件设置悬浮/点击等交互状态
    if (m_waveformWidget) {
        m_waveformWidget->setInteractions(m_paused);
    }
}

void RealTimeMonitor::onTimeWindowChanged(int index) {
    switch (index) {
        case 0: m_timeWindowSeconds = 10;
            break;
        case 1: m_timeWindowSeconds = 30;
            break;
        case 2: m_timeWindowSeconds = 60;
            break;
        case 3: m_timeWindowSeconds = 300;
            break;
        case 4: m_timeWindowSeconds = 600;
            break;
        default: m_timeWindowSeconds = 10;
    }
    updateRingBufferCapacities();
    if (m_waveformWidget) {
        m_waveformWidget->updateAllXAxes(m_maxTime, m_timeWindowSeconds, m_latestTimestampUs);
    }
}

void RealTimeMonitor::onSampleRateChanged(int index) {
    if (index < 0 || !m_sampleRateCombo) return;
    bool ok = false;
    int sampleRate = m_sampleRateCombo->itemData(index).toInt(&ok);
    if (!ok) sampleRate = parseSampleRateText(m_sampleRateCombo->itemText(index), &ok);
    if (!ok) return;
    applySampleRate(sampleRate, true);
}

void RealTimeMonitor::onSampleRateEditingFinished() {
    if (!m_sampleRateCombo) return;
    bool ok = false;
    const int sampleRate = parseSampleRateText(m_sampleRateCombo->currentText(), &ok);
    if (!ok) {
        updateSampleRateComboText();
        if (m_statusBar) m_statusBar->showMessage(QStringLiteral("采样率范围为 1-12800 Hz"), 3000);
        return;
    }
    applySampleRate(sampleRate, true);
}

void RealTimeMonitor::onAutoScaleY() {
    m_autoScaleY = m_autoScaleAction->isChecked();
}

void RealTimeMonitor::onUserSelectedDisplayMode(int index) {
    if (index < 0 || index > 1) return;
    m_dataDisplayMode = (index == 0) ? DataDisplayMode::SampleValue : DataDisplayMode::RmsValue;

    // 切换模式时清空原界面的图表数据，防止采样和有效值波形混叠
    if (m_waveformWidget) m_waveformWidget->clearData();

    resendCurrentSubscription();
}

void RealTimeMonitor::onUserSelectedValueType(const QString &text) {
    if (text == "一次值") m_dataType = DataValueType::Primary;
    else if (text == "二次值") m_dataType = DataValueType::Secondary;
    else return;
    resendCurrentSubscription();
}

void RealTimeMonitor::onPlotTimerTimeout() {
    if (!m_dataClient || !m_dataClient->isConnected() || m_paused) return;

    QWidget *currentWidget = m_rightStackedWidget->currentWidget();

    if (currentWidget == m_waveformWidget) {
        updatePlots();
    } else if (currentWidget == m_phasorWidget && m_phasorWidget) {
        QMutexLocker locker(&m_bufferMutex);
        if (m_phasorDirty) {
            m_phasorWidget->updateMonitorData(m_latestPhasors,
                                              QVector<PhasorItemData>(),
                                              m_latestPhasorMaxMagnitude);
            m_phasorDirty = false;
        }
    }
}

void RealTimeMonitor::updatePlots() {
    if (m_subscribedChannels.isEmpty() || !m_waveformWidget) return;

    QSet<ChannelKey> dirtyChannels;
    {
        QMutexLocker locker(&m_bufferMutex);
        if (m_dirtyChannels.isEmpty()) return;
        dirtyChannels = m_dirtyChannels;
        m_dirtyChannels.clear();
    }

    // 1. 让绘图控件自己处理 X轴刷新
    m_waveformWidget->updateAllXAxes(m_maxTime, m_timeWindowSeconds, m_latestTimestampUs);

    // 2. 委托界外老数据清理与自适应重绘
    const double xMin = m_maxTime > 0 ? m_maxTime - m_timeWindowSeconds : 0.0;
    m_waveformWidget->updatePlots(dirtyChannels, xMin, m_timeWindowSeconds, m_autoScaleY);
}

void RealTimeMonitor::rebuildSubplots() {
    if (m_subscribedChannels.isEmpty() || !m_waveformWidget) return;

    // 让绘图类重建图表布局
    m_waveformWidget->updateLayout(m_channels, m_subscribedChannels, m_sampleRate, m_timeWindowSeconds, m_paused);

    // 【核心修复】：加上互斥锁
    {
        QMutexLocker locker(&m_bufferMutex);
        auto &targetBuffer = (m_dataDisplayMode == DataDisplayMode::SampleValue) ? m_dataBuffer : m_rmsDataBuffer;
        for (const ChannelKey &key: m_subscribedChannels) {
            if (targetBuffer.contains(key) && !targetBuffer[key].isEmpty()) {
                QVector<double> times, vals;
                targetBuffer[key].toVectors(m_maxTime - m_timeWindowSeconds, times, vals);
                m_waveformWidget->setInitialData(key, times, vals);
            }
        }
    }
    m_waveformWidget->updateAllXAxes(m_maxTime, m_timeWindowSeconds, m_latestTimestampUs);
}

void RealTimeMonitor::subscribeChannels(const QSet<ChannelKey> &channelKeys) {

    qDebug() << "channelKeys : " << channelKeys.size();
    QSet<ChannelKey> desiredChannelKeys = channelKeys;

    if (!m_channelKeyToIndex.isEmpty()) {
        QSet<ChannelKey> validChannelKeys;
        for (const ChannelKey &key: desiredChannelKeys) {
            if (m_channelKeyToIndex.contains(key)) validChannelKeys.insert(key);
        }
        desiredChannelKeys = validChannelKeys;
    }

    // 分离出：哪些是取消的通道，哪些是新勾选的通道
    QSet<ChannelKey> removedChannels = m_subscribedChannels - desiredChannelKeys;
    qDebug() << "removedChannels :" << removedChannels.size();

    QSet<ChannelKey> addedChannels = desiredChannelKeys - m_subscribedChannels;
    qDebug() << "addedChannels :" << addedChannels.size();

    if (!removedChannels.isEmpty()) {
        QMutexLocker locker(&m_bufferMutex);
        for (const auto &key: removedChannels) {
            m_dataBuffer.remove(key);
            m_rmsDataBuffer.remove(key);
        }
    }

    m_subscribedChannels = desiredChannelKeys;
    updateChannelCount();

    if (m_waveformWidget) {

        // ==========================================================
        // 【新增的核心过滤逻辑】：动态决定右侧展示哪些通道
        // ==========================================================
        QList<ChannelInfo> displayChannelInfos;
        QSet<ChannelKey> displayChannelKeys;

        // int maxDisplayCount = 16; // 假设你的动态策略是：最多只展示前 10 个被勾选的通道
        // int currentCount = 0;

        for (const auto& ch : m_channels) {
            // 过滤条件：必须是当前已勾选的通道
            if (m_subscribedChannels.contains(ch.key)) {
                displayChannelInfos.append(ch);
                displayChannelKeys.insert(ch.key);
                // currentCount++;
            }
        }

        // 调用 updateLayout 会自动触发 WaveformPlotWidget 内部的 updateVisiblePlots
        // 进而发射 visibleChannelsChanged 信号，网络命令在那边统一处理！
        m_waveformWidget->updateLayout(
            displayChannelInfos,
            displayChannelKeys,
            m_sampleRate, m_timeWindowSeconds, m_paused);
    }

    if (!m_realtimePageActive || m_subscriptionSuspendedByPage) return;
    if (!m_dataClient || !m_dataClient->isConnected()) return;

    // 👇【新增这段代码】👇
    // 如果当前不是波形模式，波形控件不会/不应接管订阅逻辑，我们需要主动发送订阅
    if (m_rightStackedWidget->currentWidget() != m_waveformWidget) {
        resendCurrentSubscription();
    }
}

void RealTimeMonitor::suspendRealtimeSubscription() {
    if (m_subscriptionSuspendedByPage) return;
    m_subscriptionSuspendedByPage = true;
    m_activeServerSubscription.clear(); // 清空服务端的活跃记录

    if (m_plotCostStatusLabel)
        m_plotCostStatusLabel->setText(
            QString("绘图: %1 ms").arg(m_lastRefreshElapsedMs, 0, 'f', 2));
    updateStatisticsWidget();

    if (m_plotTimer) m_plotTimer->stop();
    sendUnsubscribeCommand();
}

void RealTimeMonitor::resumeRealtimeSubscription() {
    if (!m_subscriptionSuspendedByPage) return;
    m_subscriptionSuspendedByPage = false;

    if (m_plotTimer && !m_plotTimer->isActive()) m_plotTimer->start(50);

    // 页面恢复了，直接触发一次计算，它会自动对比视口和用户的勾选，发送正确的订阅
    resendCurrentSubscription();
}

void RealTimeMonitor::sendSubscribeCommand(const QSet<ChannelKey> &channelKeys) const {
    if (!m_dataClient || !m_dataClient->isConnected()) return;

    QString requestDataType = "sample";
    if (m_monitorDataTypeCombo) {
        auto selectedType = MonitorDataType::fromDisplayString(m_monitorDataTypeCombo->currentText().toUtf8().data());

        if (!selectedType) {
            qWarning() << "未知的监控数据类型:" << m_monitorDataTypeCombo->currentText();
            return;
        }
        requestDataType = QString::fromUtf8(selectedType.value().toEnglishString());
    }

    // 发送订阅命令 根据值类型 以及 数据类型
    m_dataClient->subscribe(channelKeys, m_sampleRate, requestDataType, QString::fromUtf8(m_dataType.toString()));
}

void RealTimeMonitor::sendUnsubscribeCommand() const {
    if (m_dataClient) m_dataClient->unsubscribe();
}

void RealTimeMonitor::clearAllData() {
    QMutexLocker locker(&m_bufferMutex);
    for (auto &buffer: m_dataBuffer) buffer.clear();
    for (auto &buffer: m_rmsDataBuffer) buffer.clear();

    m_latestPhasors.clear();
    m_phasorDirty = false;

    m_maxTime = 0;
    m_latestTimestampUs = 0;
    m_statistics.reset();
    m_dirtyChannels.clear();
    m_mousePosLabel->setText(QStringLiteral("等待数据"));

    updateStatisticsWidget();
    updateRingBufferCapacities();

    if (m_waveformWidget) {
        m_waveformWidget->clearData();
    }
}

void RealTimeMonitor::sendCommand(const QJsonObject &cmd) {
    if (m_dataClient) m_dataClient->sendCommand(cmd);
}

void RealTimeMonitor::updateConnectionStatus(bool connected) {
    m_connStatusLabel->setText(connected ? "连接状态: 已连接" : "连接状态: 未连接");
    m_connStatusLabel->setStyleSheet(connected ? "color: green;" : "color: red;");
}

void RealTimeMonitor::updateConnectionControls(bool connected) {
    if (!m_connectButton || !m_disconnectButton || !m_wsIpEdit || !m_wsPortSpin) return;
    bool autoConnecting = !m_manualDisconnect;
    m_connectButton->setText(m_isConnecting ? "连接中..." : "连接");
    m_connectButton->setEnabled(m_manualDisconnect && !connected && !m_isConnecting);
    m_disconnectButton->setEnabled(autoConnecting || connected || m_isConnecting);
    m_wsIpEdit->setEnabled(true);
    m_wsPortSpin->setEnabled(true);
}

void RealTimeMonitor::updateChannelCount() {
    m_channelCountLabel->setText(QString("通道数: %1").arg(m_subscribedChannels.size()));
}

int RealTimeMonitor::currentRingBufferCapacity() const {
    const int sr = qMax(1, m_effectiveSampleRate > 0 ? m_effectiveSampleRate : m_sampleRate);
    return qMax(1, static_cast<int>(qCeil(sr * m_timeWindowSeconds * 1.2)));
}

void RealTimeMonitor::updateRingBufferCapacities() {
    const int capacity = currentRingBufferCapacity();
    for (auto it = m_dataBuffer.begin(); it != m_dataBuffer.end(); ++it) it.value().setCapacity(capacity);
    for (auto it = m_rmsDataBuffer.begin(); it != m_rmsDataBuffer.end(); ++it) it.value().setCapacity(capacity);
}

void RealTimeMonitor::applySampleRate(int sampleRate, bool resendSubscription) {
    sampleRate = qBound(kMinSampleRate, sampleRate, kMaxSampleRate);
    if (sampleRate == m_sampleRate) {
        updateSampleRateComboText();
        if (resendSubscription) resendCurrentSubscription();
        return;
    }
    m_sampleRate = sampleRate;
    m_serverSampleRate = 0;
    m_detectedSampleRate = 0;
    m_effectiveSampleRate = qMax(m_sampleRate, qMax(m_serverSampleRate, m_detectedSampleRate));

    if (m_dataClient) m_dataClient->resetStatistics();
    m_dirtyChannels.clear();

    updateSampleRateComboText();
    updateRingBufferCapacities();
    updateStatisticsWidget();

    if (m_statusBar) m_statusBar->showMessage(QString("采样率已请求 %1 Hz").arg(m_sampleRate), 2000);
    if (resendSubscription) resendCurrentSubscription();
}

void RealTimeMonitor::updateSampleRateComboText() const {
    if (!m_sampleRateCombo) return;
    QSignalBlocker blocker(m_sampleRateCombo);
    int index = m_sampleRateCombo->findData(m_sampleRate);
    if (index >= 0) m_sampleRateCombo->setCurrentIndex(index);
    m_sampleRateCombo->setEditText(formatSampleRateText(m_sampleRate));
}

void RealTimeMonitor::resendCurrentSubscription() {
    if (!m_dataClient || !m_dataClient->isConnected() || !m_realtimePageActive || m_subscriptionSuspendedByPage) return;

    if (m_subscribedChannels.isEmpty()) {
        sendUnsubscribeCommand();
        return;
    }

    // 路由分发：判断当前处于哪个监控界面
    QWidget *currentWidget = m_rightStackedWidget->currentWidget();

    if (currentWidget == m_waveformWidget) {
        // 【波形模式】：严格使用视口动态订阅列表，保护性能
        if (m_activeServerSubscription.isEmpty()) {
            sendUnsubscribeCommand();
        } else {
            sendSubscribeCommand(m_activeServerSubscription);
        }
    } else {
        // 【相量模式 (或其它模式)】：直接使用用户实际勾选的列表 (m_subscribedChannels)
        // 因为只需展示单一/少量通道，直接下发不会造成网络和渲染负担
        sendSubscribeCommand(m_subscribedChannels);

        // 补充说明：如果你想在底层代码级别强制只请求 1 个通道，也可以这样写：
        // QSet<ChannelKey> singleChannel;
        // singleChannel.insert(*m_subscribedChannels.begin());
        // sendSubscribeCommand(singleChannel);
    }
}

void RealTimeMonitor::updateStatisticsWidget() {
    if (m_statisticsWidget) {
        UiMetrics metrics;
        metrics.configuredSampleRate = m_sampleRate;
        metrics.serverSampleRate = m_serverSampleRate;
        metrics.detectedSampleRate = m_detectedSampleRate;
        metrics.effectiveSampleRate = m_effectiveSampleRate > 0 ? m_effectiveSampleRate : m_sampleRate;
        metrics.cacheCapacity = currentRingBufferCapacity();
        metrics.pointsPerSecond = m_lastPointsPerSecond;
        metrics.packetsPerSecond = m_lastPacketsPerSecond;
        metrics.channelCount = static_cast<int>(m_subscribedChannels.size());
        metrics.plottedPointCount = m_lastPlottedPointCount;
        metrics.lastPlotElapsedMs = m_lastPlotElapsedMs;
        metrics.averagePlotElapsedMs = m_averagePlotElapsedMs;
        metrics.lastRefreshElapsedMs = m_lastRefreshElapsedMs;
        metrics.averageRefreshElapsedMs = m_averageRefreshElapsedMs;

        m_statisticsWidget->updateStatistics(metrics, m_statistics);
    }
}

QList<RealTimeMonitor::ChannelInfoSimple> RealTimeMonitor::getChannelList() const {
    QList<ChannelInfoSimple> list;
    for (const auto &ch: m_channels) {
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

bool RealTimeMonitor::isWebSocketConnected() const {
    return m_dataClient && m_dataClient->isConnected();
}

void RealTimeMonitor::setLongRecordEnabled(const bool enabled) {
    if (m_longRecordEnabled == enabled) return;
    m_longRecordEnabled = enabled;
    saveConnectionSettings();
    if (m_dataClient) m_dataClient->setLongRecordEnabled(enabled);
}

bool RealTimeMonitor::getLongRecordEnabled() const {
    return m_longRecordEnabled;
}

void RealTimeMonitor::sendDebugCommand(const QString &json) {
    if (m_dataClient) {
        m_dataClient->sendCommand(QJsonDocument::fromJson(json.toUtf8()).object());
    }
}

void RealTimeMonitor::onOpenRecordingFileRequested(const QString &cfgPath) {
    auto *mw = qobject_cast<MainWindow *>(parent());
    if (mw) {
        QString fileName = cfgPath.left(cfgPath.size() - 4);
        mw->openExternalFile(fileName);
    }
}

void RealTimeMonitor::onVisibleChannelsChanged(const QSet<ChannelKey> &visibleKeys) {
    if (m_paused || m_subscriptionSuspendedByPage || !m_dataClient || !m_dataClient->isConnected()) {
        return;
    }

    // 👇【新增这段代码】👇
    // 如果在相量等其他模式下，立刻忽略波形界面发来的可视区域变更事件！
    // 否则它会把你本来要看的所有相量通道给错误地过滤掉！
    if (m_rightStackedWidget->currentWidget() != m_waveformWidget) {
        return;
    }

    // 核心逻辑：真实要订阅的内容 = 用户勾选的列表 ∩ 屏幕当前正在显示的列表
    QSet<ChannelKey> targetSubscription = m_subscribedChannels & visibleKeys;

    // 如果目标订阅列表和当前活跃订阅不一致，向服务器发起切换
    if (targetSubscription != m_activeServerSubscription) {
        m_activeServerSubscription = targetSubscription;

        if (m_activeServerSubscription.isEmpty()) {
            sendUnsubscribeCommand();
        } else {
            sendSubscribeCommand(m_activeServerSubscription);
        }

        qDebug() << "动态订阅更新，当前向服务器请求的通道数：" << m_activeServerSubscription.size();
    }
}
