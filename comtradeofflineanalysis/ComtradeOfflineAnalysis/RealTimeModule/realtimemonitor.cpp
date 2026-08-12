#include "realtimemonitor.h"
#include <QVBoxLayout>
#include <QMessageBox>
#include <QScrollBar>
#include <QWheelEvent>
#include <QDebug>
#include <QByteArray>
#include <QSettings>
#include <QUrl>
#include <QDateTime>
#include <QStringList>
#include <QtMath>
#include <QElapsedTimer>
#include <QSignalBlocker>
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
      , m_autoScaleFrameCounter(0)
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
    if (m_plotTimer) m_plotTimer->stop();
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

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_scrollWidget = new QWidget(m_scrollArea);
    m_scrollLayout = new QVBoxLayout(m_scrollWidget);
    m_scrollLayout->setContentsMargins(0, 0, 0, 0);
    m_scrollLayout->setSpacing(5);
    m_scrollArea->setWidget(m_scrollWidget);

    m_rightStackedWidget = new QStackedWidget(splitter);
    m_rightStackedWidget->addWidget(m_scrollArea);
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
        qWarning() << "WebSocket 错误:" << err;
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

    m_toolBar->addWidget(new QLabel("数据类型: ", this));
    m_dataTypeCombo = new QComboBox(this);
    m_dataTypeCombo->addItems({"采样值", "有效值"});
    m_dataTypeCombo->setCurrentIndex(0);
    connect(m_dataTypeCombo, &QComboBox::currentIndexChanged,
            this, &RealTimeMonitor::onUserSelectedDisplayMode);
    m_toolBar->addWidget(m_dataTypeCombo);

    m_toolBar->addWidget(new QLabel(u8"值类型: ", this));
    QComboBox *valueTypeCombo = new QComboBox(this);
    valueTypeCombo->addItems({"一次值", "二次值"});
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
        m_rightStackedWidget->setCurrentWidget(m_scrollArea);
        return;
    }

    if (!m_rightStackedWidget) return;

    switch (*selectedType) {
        case MonitorDataType::Sample:
            m_rightStackedWidget->setCurrentWidget(m_scrollArea);
            break;
        case MonitorDataType::RMS:
            m_rightStackedWidget->setCurrentWidget(m_scrollArea);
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
    clearAllSubplots();
    QLabel *label = new QLabel("等待通道信息...");
    label->setAlignment(Qt::AlignCenter);
    m_scrollLayout->addWidget(label);
    m_scrollWidget->setMinimumHeight(200);
}

void RealTimeMonitor::clearAllSubplots() {
    for (auto it = m_channelPlots.begin(); it != m_channelPlots.end(); ++it) {
        if (it.value()) delete it.value();
    }

    m_channelPlots.clear();
    m_channelGraphs.clear();
    m_channelAxisRects.clear();
    m_plotTimeScratch.clear();
    m_plotValueScratch.clear();
    m_dirtyChannels.clear();

    QLayoutItem *child;
    while ((child = m_scrollLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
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
    m_isConnecting = false;
    if (connected) {
        m_manualDisconnect = false;
        updateConnectionStatus(true);
        updateConnectionControls(true);
    } else {
        if (m_manualDisconnect) {
            updateConnectionStatus(false);
        } else {
            m_connStatusLabel->setText(QString("连接状态: 重连中 %1").arg(buildWebSocketUrl()));
            m_connStatusLabel->setStyleSheet("color: orange;");
        }
        updateConnectionControls(false);
        clearAllData();
        clearAllSubplots();
        setupChannelListPlaceholder();
    }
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
    if (!m_channelGraphs.contains(key)) {
        locker.unlock();
        QTimer::singleShot(0, this, [this]() { rebuildSubplots(); });
        return;
    }
    auto &buffer = m_dataBuffer[key]; // 取出对应的环形缓冲区
    buffer.setCapacity(currentRingBufferCapacity());
    for (int i = 0; i < times.size(); ++i) {
        buffer.append(times[i], vals[i]); // 将数据存入缓冲区
        if (times[i] > m_latestTimestampUs) {
            m_latestTimestampUs = times[i];
            m_maxTime = static_cast<double>(m_latestTimestampUs) / 1000000.0;
        }
    }
    m_dirtyChannels.insert(key);
}

void RealTimeMonitor::onClientRmsDataParsed(const ChannelKey &key, const QVector<qint64> &times,
                                            const QVector<double> &vals) {
    if (!m_subscribedChannels.contains(key)) return;
    QMutexLocker locker(&m_bufferMutex);
    if (!m_channelGraphs.contains(key)) {
        locker.unlock();
        QTimer::singleShot(0, this, [this]() { rebuildSubplots(); });
        return;
    }
    auto &buffer = m_rmsDataBuffer[key]; // 取出对应的环形缓冲区
    buffer.setCapacity(currentRingBufferCapacity());
    for (int i = 0; i < times.size(); ++i) {
        buffer.append(times[i], vals[i]); // 将数据存入缓冲区
        if (times[i] > m_latestTimestampUs) {
            m_latestTimestampUs = times[i];
            m_maxTime = static_cast<double>(m_latestTimestampUs) / 1000000.0;
        }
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
    disconnect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);
    for (int i = 0; i < m_channelList->count(); ++i) m_channelList->item(i)->setCheckState(Qt::Checked);
    connect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);

    QSet<ChannelKey> selectedKeys;
    for (int i = 0; i < m_channelList->count(); ++i)
        selectedKeys.insert(
            itemDataToChannelKey(m_channelList->item(i)->data(Qt::UserRole)));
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
            selectedKeys.insert(
                itemDataToChannelKey(m_channelList->item(i)->data(Qt::UserRole)));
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
    if (!m_paused) m_pausedChannels.clear();

    QCP::Interactions interactions = m_paused ? QCP::iNone : QCP::iSelectPlottables;
    for (auto it = m_channelPlots.begin(); it != m_channelPlots.end(); ++it) {
        if (it.value()) it.value()->setInteractions(interactions);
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
    updateAllXAxes();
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

    if (currentWidget == m_scrollArea) {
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
    if (m_subscribedChannels.isEmpty()) return;

    QElapsedTimer plotTimer;
    plotTimer.start();
    bool dataUpdated = false;
    int plottedPointCount = 0;
    const double xMin = m_maxTime > 0 ? m_maxTime - m_timeWindowSeconds : 0.0;
    QSet<ChannelKey> dirtyChannels;

    {
        QMutexLocker locker(&m_bufferMutex);
        if (m_dirtyChannels.isEmpty()) return;
        dirtyChannels = m_dirtyChannels;
        m_dirtyChannels.clear();

        auto &targetBuffer = (m_dataDisplayMode == DataDisplayMode::SampleValue) ? m_dataBuffer : m_rmsDataBuffer;

        for (const ChannelKey &channelKey: dirtyChannels) {
            if (!m_subscribedChannels.contains(channelKey) || m_pausedChannels.contains(channelKey)) continue;
            if (!targetBuffer.contains(channelKey)) continue;

            const auto &buffer = targetBuffer[channelKey];
            if (buffer.isEmpty()) continue;

            QVector<double> &times = m_plotTimeScratch[channelKey];
            QVector<double> &values = m_plotValueScratch[channelKey];
            buffer.toVectors(xMin, times, values);
            plottedPointCount += times.size();

            QCPGraph *graph = m_channelGraphs.value(channelKey);
            if (graph) {
                graph->setData(times, values, true);
                dataUpdated = true;
            }
        }
    }

    if (dataUpdated) {
        m_lastPlotElapsedMs = plotTimer.nsecsElapsed() / 1000000.0;
        QElapsedTimer refreshTimer;
        refreshTimer.start();
        updateAllXAxes();
        ++m_autoScaleFrameCounter;

        if (m_autoScaleY && (m_autoScaleFrameCounter % 10 == 0)) {
            for (const ChannelKey &channelKey: dirtyChannels) {
                if (!m_subscribedChannels.contains(channelKey)) continue;
                if (!m_channels[m_channelKeyToIndex[channelKey]].isDigital) {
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

        for (const ChannelKey &channelKey: dirtyChannels) {
            QCustomPlot *plot = m_channelPlots.value(channelKey, nullptr);
            if (plot) plot->replot(QCustomPlot::rpQueuedReplot);
        }

        m_lastPlottedPointCount = plottedPointCount;
        m_lastRefreshElapsedMs = refreshTimer.nsecsElapsed() / 1000000.0;
        m_averagePlotElapsedMs = m_averagePlotElapsedMs <= 0.0
                                     ? m_lastPlotElapsedMs
                                     : m_averagePlotElapsedMs * 0.85 + m_lastPlotElapsedMs * 0.15;
        m_averageRefreshElapsedMs = m_averageRefreshElapsedMs <= 0.0
                                        ? m_lastRefreshElapsedMs
                                        : m_averageRefreshElapsedMs * 0.85 + m_lastRefreshElapsedMs * 0.15;
        updateStatisticsWidget();
    }
}

void RealTimeMonitor::updateAllXAxes() {
    if (m_maxTime <= 0 || m_latestTimestampUs <= 0) {
        for (auto it = m_channelAxisRects.begin(); it != m_channelAxisRects.end(); ++it) {
            QCPAxisRect *rect = it.value();
            if (rect) {
                QCPAxis *xAxis = rect->axis(QCPAxis::atBottom);
                xAxis->setRange(0, m_timeWindowSeconds);
                xAxis->setTickLabels(false);
            }
        }
        return;
    }

    double xMin, xMax;
    double timeWindowSec = m_timeWindowSeconds;
    xMax = m_maxTime;
    xMin = m_maxTime - timeWindowSec;
    if (xMin < 0) {
        xMin = 0;
        xMax = timeWindowSec;
    }
    if (xMax - xMin < 1.0) xMax = xMin + 1.0;

    QSharedPointer<RealTimeAxisTicker> ticker(new RealTimeAxisTicker);
    ticker->setTimeWindowSeconds(m_timeWindowSeconds);
    ticker->setTickCount(5);
    ticker->setTickStepStrategy(QCPAxisTicker::tssReadability);
    ticker->setTickStepSeconds(getTickStepForWindow(m_timeWindowSeconds));

    for (auto it = m_channelAxisRects.begin(); it != m_channelAxisRects.end(); ++it) {
        QCPAxisRect *rect = it.value();
        if (rect) {
            QCPAxis *xAxis = rect->axis(QCPAxis::atBottom);
            xAxis->setRange(xMin, xMax);
            xAxis->setTicker(ticker);
            xAxis->setTickLabels(true);
        }
    }
}

void RealTimeMonitor::rebuildSubplots() {
    if (m_subscribedChannels.isEmpty()) return;

    QMap<ChannelKey, RealtimeRingBuffer> savedBuffers = m_dataBuffer;
    QMap<ChannelKey, RealtimeRingBuffer> savedRmsBuffers = m_rmsDataBuffer;
    double savedMaxTime = m_maxTime;

    clearAllSubplots();

    QList<ChannelKey> sortedKeys = m_subscribedChannels.values();
    std::sort(sortedKeys.begin(), sortedKeys.end());

    for (const ChannelKey &channelKey: sortedKeys) {
        const auto &info = m_channels[m_channelKeyToIndex[channelKey]];
        bool isDigital = info.isDigital;
        int desiredHeight = 100;

        QCustomPlot *plot = new QCustomPlot(m_scrollWidget);
        plot->setOpenGl(false);
        plot->setInteractions(m_paused ? QCP::iNone : QCP::iSelectPlottables);
        plot->setBackground(QBrush(Qt::white));
        plot->setMinimumHeight(desiredHeight);
        plot->setMaximumHeight(desiredHeight);
        plot->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        plot->setMouseTracking(true);
        plot->installEventFilter(this);
        connect(plot, &QCustomPlot::plottableClick, this, &RealTimeMonitor::onPlottableClick);

        plot->xAxis->setLabel("");
        plot->xAxis->setTickLabels(m_latestTimestampUs > 0);
        QSharedPointer<RealTimeAxisTicker> ticker(new RealTimeAxisTicker);
        ticker->setTimeWindowSeconds(m_timeWindowSeconds);
        ticker->setTickCount(5);
        ticker->setTickStepStrategy(QCPAxisTicker::tssReadability);
        ticker->setTickStepSeconds(getTickStepForWindow(m_timeWindowSeconds));
        plot->xAxis->setTicker(ticker);
        if (m_latestTimestampUs <= 0) plot->xAxis->setRange(0, m_timeWindowSeconds);

        QFont tickFont = plot->xAxis->tickLabelFont();
        tickFont.setPointSize(8);
        plot->xAxis->setTickLabelFont(tickFont);

        QFont labelFont = plot->yAxis->labelFont();
        labelFont.setPointSize(9);
        plot->yAxis->setLabelFont(labelFont);
        plot->yAxis->setLabel(QString("%1 - %2 [%3]").arg(info.displayId).arg(info.name).arg(info.key.type));

        QCPGraph *graph = plot->addGraph();
        if (isDigital) {
            plot->yAxis->setRange(0, 1);
            graph->setLineStyle(QCPGraph::lsStepLeft);
            graph->setScatterStyle(QCPScatterStyle::ssNone);
            QColor color = getChannelColor(channelKey).toHsv();
            color.setHsv(color.hue(), 255, 220);
            graph->setPen(QPen(color, 2));
        } else {
            plot->yAxis->setRange(-100, 100);
            graph->setLineStyle(QCPGraph::lsLine);
            graph->setScatterStyle(QCPScatterStyle::ssNone);
            graph->setPen(QPen(getChannelColor(channelKey), getProfessionalLineWidth(m_sampleRate)));
        }
        graph->setName(info.name);

        if (savedBuffers.contains(channelKey) && !savedBuffers[channelKey].isEmpty()) {
            QVector<double> times, values;
            savedBuffers[channelKey].toVectors(m_maxTime - m_timeWindowSeconds, times, values);
            graph->setData(times, values, true);
        }

        m_channelPlots[channelKey] = plot;
        m_channelGraphs[channelKey] = graph;
        m_channelAxisRects[channelKey] = plot->axisRect();
        m_scrollLayout->addWidget(plot);
    }

    for (auto it = savedBuffers.begin(); it != savedBuffers.end(); ++it) {
        if (m_subscribedChannels.contains(it.key())) m_dataBuffer[it.key()] = it.value();
    }
    for (auto it = savedRmsBuffers.begin(); it != savedRmsBuffers.end(); ++it) {
        if (m_subscribedChannels.contains(it.key())) m_rmsDataBuffer[it.key()] = it.value();
    }

    m_scrollWidget->setMinimumHeight(sortedKeys.size() * 100 + (sortedKeys.size() - 1) * 5);
    m_maxTime = savedMaxTime;
    updateAllXAxes();
    updateRingBufferCapacities();
}

bool RealTimeMonitor::eventFilter(QObject *obj, QEvent *event) {
    if (event->type() == QEvent::Wheel) {
        const QWheelEvent *wheelEvent = static_cast<QWheelEvent *>(event);
        QScrollBar *vScrollBar = m_scrollArea->verticalScrollBar();
        if (vScrollBar) {
            vScrollBar->setValue(vScrollBar->value() - wheelEvent->angleDelta().y() / 8);
            return true;
        }
    }
    if (event->type() == QEvent::MouseMove) {
        QCustomPlot *plot = qobject_cast<QCustomPlot *>(obj);
        const QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
        if (plot && mouseEvent) {
            if (m_latestTimestampUs <= 0) {
                m_mousePosLabel->setText(QStringLiteral("等待数据"));
                return QWidget::eventFilter(obj, event);
            }
            const double x = plot->xAxis->pixelToCoord(mouseEvent->pos().x());
            const double y = plot->yAxis->pixelToCoord(mouseEvent->pos().y());
            const qint64 us = static_cast<qint64>(x * 1000000.0);
            m_mousePosLabel->setText(QString("时间: %1.%2  数值: %3")
                .arg(QDateTime::fromMSecsSinceEpoch(us / 1000).toString("yyyy-MM-dd HH:mm:ss"))
                .arg(static_cast<int>(qAbs(us % 1000000)), 6, 10, QChar('0'))
                .arg(y, 0, 'f', 6));
        }
    }
    return QWidget::eventFilter(obj, event);
}

void RealTimeMonitor::mouseMoveEvent(QMouseEvent *event) {
    QWidget::mouseMoveEvent(event);
}

void RealTimeMonitor::onPlottableClick(QCPAbstractPlottable *plottable, int dataIndex, QMouseEvent *event) {
    Q_UNUSED(dataIndex);
    Q_UNUSED(event);
    if (m_paused) return;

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
    if (m_pausedChannels.contains(clickedChannelKey)) m_pausedChannels.remove(clickedChannelKey);
    else m_pausedChannels.insert(clickedChannelKey);
}

void RealTimeMonitor::subscribeChannels(const QSet<ChannelKey> &channelKeys) {
    QSet<ChannelKey> desiredChannelKeys = channelKeys;
    if (m_subscriptionSuspendedByPage && !m_suspendedSubscribedChannels.isEmpty()) {
        desiredChannelKeys = m_suspendedSubscribedChannels;
    }
    if (!m_channelKeyToIndex.isEmpty()) {
        QSet<ChannelKey> validChannelKeys;
        for (const ChannelKey &key: desiredChannelKeys) {
            if (m_channelKeyToIndex.contains(key)) validChannelKeys.insert(key);
        }
        desiredChannelKeys = validChannelKeys;
    }

    m_subscribedChannels = desiredChannelKeys;
    updateChannelCount();

    if (!m_realtimePageActive || m_subscriptionSuspendedByPage) return;
    if (!m_dataClient || !m_dataClient->isConnected()) return;

    if (m_paused) {
        m_subscribedChannels = desiredChannelKeys;
        updateChannelCount();
        return;
    }

    m_subscribedChannels = desiredChannelKeys;
    clearAllData();
    rebuildSubplots();

    if (desiredChannelKeys.isEmpty()) {
        sendUnsubscribeCommand();
        updateChannelCount();
        return;
    }

    sendSubscribeCommand(desiredChannelKeys);
    updateChannelCount();
}

void RealTimeMonitor::suspendRealtimeSubscription() {
    if (m_subscriptionSuspendedByPage) return;
    m_subscriptionSuspendedByPage = true;
    m_suspendedSubscribedChannels = m_subscribedChannels;

    if (m_plotCostStatusLabel)
        m_plotCostStatusLabel->setText(
            QString("绘图: %1 ms").arg(m_lastRefreshElapsedMs, 0, 'f', 2));
    updateStatisticsWidget();

    if (m_plotTimer) m_plotTimer->stop();
    sendUnsubscribeCommand();
}

void RealTimeMonitor::resumeRealtimeSubscription() {
    if (m_plotTimer && !m_plotTimer->isActive()) m_plotTimer->start(50);
    if (!m_subscriptionSuspendedByPage) return;

    m_subscriptionSuspendedByPage = false;
    m_subscribedChannels = m_suspendedSubscribedChannels;
    m_suspendedSubscribedChannels.clear();

    if (!m_channelKeyToIndex.isEmpty()) {
        QSet<ChannelKey> validChannelKeys;
        for (const ChannelKey &key: m_subscribedChannels) {
            if (m_channelKeyToIndex.contains(key)) validChannelKeys.insert(key);
        }
        m_subscribedChannels = validChannelKeys;
    }

    if (m_channelList) {
        const bool wasBlocked = m_channelList->blockSignals(true);
        for (int i = 0; i < m_channelList->count(); ++i) {
            QListWidgetItem *item = m_channelList->item(i);
            if (!item || !(item->flags() & Qt::ItemIsUserCheckable)) continue;
            item->setCheckState(m_subscribedChannels.contains(itemDataToChannelKey(item->data(Qt::UserRole)))
                                    ? Qt::Checked
                                    : Qt::Unchecked);
        }
        m_channelList->blockSignals(wasBlocked);
    }

    if (m_paused) {
        if (!m_subscribedChannels.isEmpty() && m_channelGraphs.isEmpty()) rebuildSubplots();
        if (m_subscribedChannels.isEmpty()) sendUnsubscribeCommand();
        else sendSubscribeCommand(m_subscribedChannels);
        updateChannelCount();
        return;
    }
    subscribeChannels(m_subscribedChannels);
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
    for (auto graph: m_channelGraphs) if (graph) graph->data()->clear();
}

void RealTimeMonitor::sendCommand(const QJsonObject &cmd) {
    if (m_dataClient) m_dataClient->sendCommand(cmd);
}

QColor RealTimeMonitor::getChannelColor(const ChannelKey &key) const {
    uint hueBase = qHash(key.type);
    int hue = (static_cast<int>(hueBase) + key.id * 37) % 360;
    return QColor::fromHsv(hue, 255, 200);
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
    // 防御性编程
    if (!m_dataClient || !m_dataClient->isConnected() || !m_realtimePageActive || m_subscriptionSuspendedByPage) return;

    // 取消订阅
    if (m_subscribedChannels.isEmpty()) {
        sendUnsubscribeCommand();
        return;
    }

    // 重新订阅当前通道
    sendSubscribeCommand(m_subscribedChannels);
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

double RealTimeMonitor::getTickStepForWindow(double timeWindowSec) {
    if (timeWindowSec <= 0.5) return 0.1;
    if (timeWindowSec <= 1.0) return 0.2;
    if (timeWindowSec <= 2.0) return 0.5;
    if (timeWindowSec <= 5.0) return 1.0;
    if (timeWindowSec <= 10.0) return 2.0;
    if (timeWindowSec <= 30.0) return 6.0;
    if (timeWindowSec <= 60.0) return 12.0;
    if (timeWindowSec <= 300.0) return 60.0;
    return 120.0;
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
