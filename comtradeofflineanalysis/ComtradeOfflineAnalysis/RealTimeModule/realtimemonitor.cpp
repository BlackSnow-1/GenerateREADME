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
#include <QDateTime>
#include <QLocale>
#include <QStringList>
#include <QtMath>
#include <QElapsedTimer>
#include <QSignalBlocker>
#include <algorithm>

#include "databasemanager.h"
#include "mainwindow.h"
#include "MonitorWidgets/MonitorDataType.h"

namespace {
    const int kMinSampleRate = 1;
    const int kMaxSampleRate = 12800;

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

        int rate = parsed ? static_cast<int>(qRound(value)) : 0;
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

    QString formatCount(qint64 value) {
        QString text = QLocale().toString(value);
        if (value >= 100000000) {
            text += QString(" (%1亿)").arg(value / 100000000.0, 0, 'f', 2);
        } else if (value >= 10000) {
            text += QString(" (%1万)").arg(value / 10000.0, 0, 'f', 2);
        }
        return text;
    }

    qint64 readTimestampUs(const QJsonObject &obj) {
        if (obj.contains("timestamp_us")) {
            return obj.value("timestamp_us").toVariant().toLongLong();
        }
        if (obj.contains("timestamp_ns")) {
            return obj.value("timestamp_ns").toVariant().toLongLong() / 1000;
        }
        if (obj.contains("first_timestamp_us")) {
            return obj.value("first_timestamp_us").toVariant().toLongLong();
        }
        if (obj.contains("firstTimestamp")) {
            return obj.value("firstTimestamp").toVariant().toLongLong();
        }
        if (obj.contains("t")) {
            const qint64 raw = obj.value("t").toVariant().toLongLong();
            if (raw > 100000000000000000LL) return raw / 1000; // epoch ns
            if (raw > 100000000000000LL) return raw; // epoch us
            if (raw > 100000000000LL) return raw * 1000; // epoch ms
            return raw;
        }
        return 0;
    }

    bool hasTimestampField(const QJsonObject &obj) {
        return obj.contains("timestamp_us") ||
               obj.contains("timestamp_ns") ||
               obj.contains("first_timestamp_us") ||
               obj.contains("firstTimestamp") ||
               obj.contains("t");
    }

    int readSampleRateField(const QJsonObject &obj) {
        const QStringList names = {
            "sample_rate",
            "sampleRate",
            "accepted_sample_rate",
            "acceptedSampleRate",
            "actual_sample_rate",
            "actualSampleRate",
            "confirmed_sample_rate",
            "confirmedSampleRate",
            "effective_sample_rate",
            "effectiveSampleRate",
            "server_sample_rate",
            "serverSampleRate"
        };
        for (const QString &name: names) {
            if (obj.contains(name)) {
                const int value = obj.value(name).toInt();
                if (value > 0) {
                    return value;
                }
            }
        }
        return 0;
    }

    qint64 readPacketSequence(const QJsonObject &obj) {
        const QStringList names = {
            "packet_seq",
            "packetSeq",
            "sequence",
            "seq",
            "packet_id",
            "packetId"
        };
        for (const QString &name: names) {
            if (obj.contains(name)) {
                return obj.value(name).toVariant().toLongLong();
            }
        }
        return -1;
    }

    QString normalizeChannelType(QString type) {
        if (type == "digital" || type == "Digital") {
            return QStringLiteral("开关量");
        }
        return type;
    }
}

void RealtimeRingBuffer::setCapacity(int capacity) {
    capacity = qMax(1, capacity);
    if (capacity == m_points.size()) {
        return;
    }

    QVector<RealtimeSamplePoint> ordered;
    ordered.reserve(qMin(m_count, capacity));
    for (int i = qMax(0, m_count - capacity); i < m_count; ++i) {
        ordered.append(m_points[(m_start + i) % m_points.size()]);
    }

    m_points = QVector<RealtimeSamplePoint>(capacity);
    m_start = 0;
    m_count = ordered.size();
    for (int i = 0; i < ordered.size(); ++i) {
        m_points[i] = ordered[i];
    }
}

void RealtimeRingBuffer::clear() {
    m_start = 0;
    m_count = 0;
}

void RealtimeRingBuffer::append(qint64 timestampUs, double value) {
    if (m_points.isEmpty()) {
        setCapacity(1);
    }

    int index = (m_start + m_count) % m_points.size();
    if (m_count == m_points.size()) {
        index = m_start;
        m_start = (m_start + 1) % m_points.size();
    } else {
        ++m_count;
    }
    RealtimeSamplePoint point;
    point.timestampUs = timestampUs;
    point.value = value;
    m_points[index] = point;
}

qint64 RealtimeRingBuffer::latestTimestampUs() const {
    if (m_count <= 0 || m_points.isEmpty()) {
        return 0;
    }
    const int index = (m_start + m_count - 1) % m_points.size();
    return m_points[index].timestampUs;
}

int RealtimeRingBuffer::countSince(double minEpochSec) const {
    int count = 0;
    for (int i = 0; i < m_count; ++i) {
        const RealtimeSamplePoint &point = m_points[(m_start + i) % m_points.size()];
        if (point.timestampUs / 1000000.0 >= minEpochSec) {
            ++count;
        }
    }
    return count;
}

void RealtimeRingBuffer::toVectors(double minEpochSec, QVector<double> &times, QVector<double> &values) const {
    times.clear();
    values.clear();
    times.reserve(m_count);
    values.reserve(m_count);

    for (int i = 0; i < m_count; ++i) {
        const RealtimeSamplePoint &point = m_points[(m_start + i) % m_points.size()];
        const double epochSec = point.timestampUs / 1000000.0;
        if (epochSec < minEpochSec) {
            continue;
        }
        times.append(epochSec);
        values.append(point.value);
    }
}

void DataStatistics::reset() {
    receivedPoints = 0;
    packetCount = 0;
    droppedPackets = 0;
    outOfOrderPackets = 0;
    packetSampleCountSum = 0;
    serverTimestampPoints = 0;
    estimatedTimestampPoints = 0;
    droppedPoints = 0;
    outOfOrderPoints = 0;
    timeRollbackPoints = 0;
    intervalCount = 0;
    latencyCount = 0;
    lastPacketSampleCount = 0;
    maxPacketSampleCount = 0;
    intervalSumUs = 0.0;
    minIntervalUs = 0.0;
    maxIntervalUs = 0.0;
    lastLatencyMs = 0.0;
    latencySumMs = 0.0;
    maxLatencyMs = 0.0;
}

DataStatisticsWidget::DataStatisticsWidget(QWidget *parent)
    : QGroupBox(QStringLiteral("数据验证"), parent) {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    QGridLayout *layout = new QGridLayout();
    layout->setHorizontalSpacing(12);
    layout->setVerticalSpacing(6);

    auto addRow = [&](int row, const QString &name, QLabel *&valueLabel) {
        QLabel *nameLabel = new QLabel(name, this);
        valueLabel = new QLabel("-", this);
        valueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        layout->addWidget(nameLabel, row, 0);
        layout->addWidget(valueLabel, row, 1);
    };

    addRow(0, QStringLiteral("配置采样率"), m_configuredSampleRateLabel);
    addRow(1, QStringLiteral("服务端采样率"), m_serverSampleRateLabel);
    addRow(2, QStringLiteral("实测采样率"), m_detectedSampleRateLabel);
    addRow(3, QStringLiteral("缓存采样率"), m_effectiveSampleRateLabel);
    addRow(4, QStringLiteral("缓存容量"), m_cacheCapacityLabel);
    addRow(5, QStringLiteral("接收点数"), m_receivedLabel);
    addRow(6, QStringLiteral("理论间隔"), m_theoreticalIntervalLabel);
    addRow(7, QStringLiteral("平均间隔"), m_avgIntervalLabel);
    addRow(8, QStringLiteral("最大间隔"), m_maxIntervalLabel);
    addRow(9, QStringLiteral("最小间隔"), m_minIntervalLabel);
    addRow(10, QStringLiteral("丢点数量"), m_dropLabel);
    addRow(11, QStringLiteral("乱序数量"), m_outOfOrderLabel);
    addRow(12, QStringLiteral("时间回退"), m_rollbackLabel);

    addRow(13, QStringLiteral("每秒接收点数"), m_pointsPerSecondLabel);
    addRow(14, QStringLiteral("窗口绘制点数"), m_plotPointCountLabel);
    addRow(15, QStringLiteral("最近绘图耗时"), m_plotElapsedLabel);
    addRow(16, QStringLiteral("平均绘图耗时"), m_averagePlotElapsedLabel);

    addRow(17, QStringLiteral("通道数"), m_channelCountValueLabel);
    addRow(18, QStringLiteral("每秒数据包数"), m_packetsPerSecondLabel);
    addRow(19, QStringLiteral("总数据包数"), m_packetCountLabel);
    addRow(20, QStringLiteral("单包样本数"), m_packetSamplesLabel);
    addRow(21, QStringLiteral("丢包估算"), m_packetDropLabel);
    addRow(22, QStringLiteral("包乱序"), m_packetOutOfOrderLabel);
    addRow(23, QStringLiteral("网络延迟"), m_latencyLabel);
    addRow(24, QStringLiteral("界面刷新耗时"), m_refreshElapsedLabel);
    addRow(25, QStringLiteral("平均刷新耗时"), m_averageRefreshElapsedLabel);

    mainLayout->addLayout(layout);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setWordWrap(true);
    mainLayout->addWidget(m_statusLabel);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    m_resetButton = new QPushButton(QStringLiteral("重置统计"), this);
    connect(m_resetButton, &QPushButton::clicked, this, &DataStatisticsWidget::resetRequested);
    buttonLayout->addWidget(m_resetButton);
    mainLayout->addLayout(buttonLayout);

    updateStatistics(256, 0, 0, 256, 2560, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, DataStatistics());
}

void DataStatisticsWidget::updateStatistics(int configuredSampleRate,
                                            int serverSampleRate,
                                            int detectedSampleRate,
                                            int effectiveSampleRate,
                                            int cacheCapacity,
                                            int pointsPerSecond,
                                            int packetsPerSecond,
                                            int channelCount,
                                            int plottedPointCount,
                                            double lastPlotElapsedMs,
                                            double averagePlotElapsedMs,
                                            double lastRefreshElapsedMs,
                                            double averageRefreshElapsedMs,
                                            const DataStatistics &stats) {
    const double theoreticalMs = effectiveSampleRate > 0 ? 1000.0 / effectiveSampleRate : 0.0;
    const double avgMs = stats.intervalCount > 0 ? (stats.intervalSumUs / stats.intervalCount) / 1000.0 : 0.0;
    const double minMs = stats.intervalCount > 0 ? stats.minIntervalUs / 1000.0 : 0.0;
    const double maxMs = stats.intervalCount > 0 ? stats.maxIntervalUs / 1000.0 : 0.0;
    const double avgPacketSamples = stats.packetCount > 0
                                        ? static_cast<double>(stats.packetSampleCountSum) / stats.packetCount
                                        : 0.0;
    const double avgLatencyMs = stats.latencyCount > 0
                                    ? stats.latencySumMs / stats.latencyCount
                                    : 0.0;

    m_configuredSampleRateLabel->setText(QString("%1 Hz").arg(configuredSampleRate));
    m_serverSampleRateLabel->setText(serverSampleRate > 0 ? QString("%1 Hz").arg(serverSampleRate) : "-");
    m_detectedSampleRateLabel->setText(detectedSampleRate > 0 ? QString("%1 Hz").arg(detectedSampleRate) : "-");
    m_effectiveSampleRateLabel->setText(QString("%1 Hz").arg(effectiveSampleRate));
    if (m_channelCountValueLabel) {
        m_channelCountValueLabel->setText(QString::number(channelCount));
    }
    m_pointsPerSecondLabel->setText(QString("%1 点/秒").arg(formatCount(pointsPerSecond)));
    if (m_packetsPerSecondLabel) {
        m_packetsPerSecondLabel->setText(QString("%1 包/秒").arg(formatCount(packetsPerSecond)));
    }
    if (m_packetCountLabel) {
        m_packetCountLabel->setText(formatCount(stats.packetCount));
    }
    if (m_packetSamplesLabel) {
        m_packetSamplesLabel->setText(stats.packetCount > 0
                                          ? QString("最近 %1 / 平均 %2 / 最大 %3")
                                          .arg(stats.lastPacketSampleCount)
                                          .arg(avgPacketSamples, 0, 'f', 1)
                                          .arg(stats.maxPacketSampleCount)
                                          : "-");
    }
    m_plotPointCountLabel->setText(formatCount(plottedPointCount));
    m_plotElapsedLabel->setText(QString("%1 ms").arg(lastPlotElapsedMs, 0, 'f', 2));
    m_averagePlotElapsedLabel->setText(QString("%1 ms").arg(averagePlotElapsedMs, 0, 'f', 2));
    if (m_refreshElapsedLabel) {
        m_refreshElapsedLabel->setText(QString("%1 ms").arg(lastRefreshElapsedMs, 0, 'f', 2));
    }
    if (m_averageRefreshElapsedLabel) {
        m_averageRefreshElapsedLabel->setText(QString("%1 ms").arg(averageRefreshElapsedMs, 0, 'f', 2));
    }
    m_cacheCapacityLabel->setText(QString("%1 点/通道").arg(formatCount(cacheCapacity)));
    m_receivedLabel->setText(formatCount(stats.receivedPoints));
    m_theoreticalIntervalLabel->setText(QString("%1 ms").arg(theoreticalMs, 0, 'f', 5));
    m_avgIntervalLabel->setText(stats.intervalCount > 0 ? QString("%1 ms").arg(avgMs, 0, 'f', 5) : "-");
    m_maxIntervalLabel->setText(stats.intervalCount > 0 ? QString("%1 ms").arg(maxMs, 0, 'f', 5) : "-");
    m_minIntervalLabel->setText(stats.intervalCount > 0 ? QString("%1 ms").arg(minMs, 0, 'f', 5) : "-");
    m_dropLabel->setText(QString::number(stats.droppedPoints));
    if (m_packetDropLabel) {
        m_packetDropLabel->setText(QString::number(stats.droppedPackets));
    }
    if (m_packetOutOfOrderLabel) {
        m_packetOutOfOrderLabel->setText(QString::number(stats.outOfOrderPackets));
    }
    m_outOfOrderLabel->setText(QString::number(stats.outOfOrderPoints));
    m_rollbackLabel->setText(QString::number(stats.timeRollbackPoints));
    if (m_latencyLabel) {
        m_latencyLabel->setText(stats.latencyCount > 0
                                    ? QString("最近 %1 ms / 平均 %2 ms / 最大 %3 ms")
                                    .arg(stats.lastLatencyMs, 0, 'f', 1)
                                    .arg(avgLatencyMs, 0, 'f', 1)
                                    .arg(stats.maxLatencyMs, 0, 'f', 1)
                                    : "-");
    }

    QStringList statusItems;
    if (serverSampleRate > 0 && qAbs(serverSampleRate - configuredSampleRate) > qMax(1, configuredSampleRate / 20)) {
        statusItems.append(QString("服务端采样率与配置采样率不一致，客户端已按 %1 Hz 扩展缓存。").arg(effectiveSampleRate));
    }
    if (detectedSampleRate > 0 && qAbs(detectedSampleRate - configuredSampleRate) >
        qMax(1, configuredSampleRate / 20)) {
        statusItems.append(QString("实测采样率与配置采样率不一致，客户端已按 %1 Hz 扩展缓存。").arg(effectiveSampleRate));
    }
    if (statusItems.isEmpty()) {
        statusItems.append(QStringLiteral("采样率匹配状态正常。"));
    }
    if (stats.estimatedTimestampPoints > 0) {
        statusItems.append(QString("服务端未给出逐点时间戳的点数: %1；这部分只能按帧采样率估算。")
            .arg(formatCount(stats.estimatedTimestampPoints)));
    }
    if (stats.serverTimestampPoints == 0 && stats.receivedPoints > 0) {
        statusItems.append(QStringLiteral("当前没有服务端逐点时间戳，不能严谨证明服务端真实采样率。"));
    }
    m_statusLabel->setText(statusItems.join("\n"));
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
      , m_ws(nullptr)
      , m_judgmentNotifier(nullptr)
      , m_isConnected(false)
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
      , m_seq(0)
      , m_sampleRate(256)
      , m_serverSampleRate(0)
      , m_detectedSampleRate(0)
      , m_effectiveSampleRate(256)
      , m_latestTimestampUs(0)
      , m_lastPacketSequence(-1)
      , m_autoScaleFrameCounter(0)
      , m_pointsReceived(0)
      , m_packetsReceived(0)
      , m_lastPointsPerSecond(0)
      , m_lastPacketsPerSecond(0)
      , m_lastPlottedPointCount(0)
      , m_lastPlotElapsedMs(0.0)
      , m_averagePlotElapsedMs(0.0)
      , m_lastRefreshElapsedMs(0.0)
      , m_averageRefreshElapsedMs(0.0)
      , m_rateTimer(nullptr)
      , m_plotTimer(nullptr) {
    setupUI();
    connect(this, &RealTimeMonitor::openRecordingFileRequested,
            this, &RealTimeMonitor::onOpenRecordingFileRequested);
}

RealTimeMonitor::~RealTimeMonitor() {
    if (m_plotTimer) m_plotTimer->stop();
    if (m_rateTimer) m_rateTimer->stop();
    if (m_ws) m_ws->disconnectFromServer();
    delete m_ws;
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

    // 右侧滚动区
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_scrollWidget = new QWidget(m_scrollArea);
    m_scrollLayout = new QVBoxLayout(m_scrollWidget);
    m_scrollLayout->setContentsMargins(0, 0, 0, 0);
    m_scrollLayout->setSpacing(5); // 子图间距

    m_scrollArea->setWidget(m_scrollWidget);
    // ================= 新增：引入 QStackedWidget =================
    m_rightStackedWidget = new QStackedWidget(splitter);

    // 将默认的波形面板加入堆叠容器
    m_rightStackedWidget->addWidget(m_scrollArea);

    // 将堆叠容器加入分割器，替换掉原来的 m_scrollArea
    splitter->addWidget(m_rightStackedWidget);
    // ==========================================================

    splitter->setStretchFactor(1, 1);

    // 状态栏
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
    QVBoxLayout *statisticsLayout = new QVBoxLayout(m_statisticsDialog);
    m_statisticsWidget = new DataStatisticsWidget(m_statisticsDialog);
    connect(m_statisticsWidget, &DataStatisticsWidget::resetRequested,
            this, &RealTimeMonitor::onResetStatistics);
    statisticsLayout->addWidget(m_statisticsWidget);

    m_plotTimer = new QTimer(this);
    connect(m_plotTimer, &QTimer::timeout, this, &RealTimeMonitor::updatePlots);
    m_plotTimer->start(50);
    m_rateTimer = new QTimer(this);
    connect(m_rateTimer, &QTimer::timeout, this, &RealTimeMonitor::updateDataRate);
    m_rateTimer->start(1000);

    setMouseTracking(true);
    setupChannelListPlaceholder();
    updateStatisticsWidget();
    m_connectionConfigReady = true;
}

void RealTimeMonitor::setupToolBar() {
    m_toolBar = new QToolBar(this);
    m_toolBar->setIconSize(QSize(24, 24));
    m_toolBar->setStyleSheet("QToolBar { border: none; background: #f0f0f0; spacing: 5px; }");


    {
        m_toolBar->addWidget(new QLabel("服务端IP: "));
        m_wsIpEdit = new QLineEdit(this);
        m_wsIpEdit->setPlaceholderText("172.17.76.155");
        m_wsIpEdit->setMinimumWidth(120);
        m_wsIpEdit->setMaximumWidth(150);
        m_toolBar->addWidget(m_wsIpEdit);
    }


    {
        m_toolBar->addWidget(new QLabel("端口: "));
        m_wsPortSpin = new QSpinBox(this);
        m_wsPortSpin->setRange(1, 65535);
        m_wsPortSpin->setValue(9010);
        m_wsPortSpin->setMaximumWidth(90);
        m_toolBar->addWidget(m_wsPortSpin);
    }

    {
        m_connectButton = new QPushButton("连接", this);
        m_connectButton->setMinimumWidth(70);
        connect(m_connectButton, &QPushButton::clicked, this, &RealTimeMonitor::onConnectButtonClicked);
        m_toolBar->addWidget(m_connectButton);
    }


    {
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
    }

    {
        m_pauseAction = m_toolBar->addAction("⏸ 暂停");
        m_pauseAction->setCheckable(true);
        connect(m_pauseAction, &QAction::triggered, this, &RealTimeMonitor::onPauseResume);
        m_toolBar->addSeparator();
    }

    // 增加监视数据类型显示
    {
        m_toolBar->addWidget(new QLabel("监视的数据类型: ", this));

        m_monitorDataTypeCombo = new QComboBox(this);

        m_monitorDataTypeCombo->addItems(MonitorDataType::allDisplayStrings());
        m_monitorDataTypeCombo->setCurrentIndex(0); // 默认波形数据

        // TODO : 功率监视、差流监视、谐波监视、模拟量监视、开关量监视、装置工况
        auto *model = qobject_cast<QStandardItemModel *>(m_monitorDataTypeCombo->model());
        if (model) {
            // 索引 0: 波形数据, 1: 相量数据 保持正常
            // 索引 2 及之后为 TODO 项，将其置灰且不可选中
            for (int i = 2; i < m_monitorDataTypeCombo->count(); ++i) {
                QStandardItem *item = model->item(i);
                if (item) {
                    // 移除 ItemIsEnabled 标志，选项会变灰且无法通过鼠标或键盘选中
                    item->setFlags(item->flags() & ~Qt::ItemIsEnabled & ~Qt::ItemIsSelectable);
                }
            }
        }

        m_toolBar->addWidget(m_monitorDataTypeCombo);

        // 连接信号槽...
        connect(m_monitorDataTypeCombo, &QComboBox::currentTextChanged, this,
                // 根据用户选择的想要监视的值选择右侧的绘制画面
                &RealTimeMonitor::onChangeMonitorValueType);
    }


    {
        m_toolBar->addWidget(new QLabel("时间窗口: ", this));
        m_timeWindowCombo = new QComboBox(this);
        m_timeWindowCombo->addItems({"10 秒", "30 秒", "1 分钟", "5 分钟", "10 分钟"});
        m_timeWindowCombo->setCurrentIndex(0); // 默认10秒
        connect(m_timeWindowCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &RealTimeMonitor::onTimeWindowChanged);
        m_toolBar->addWidget(m_timeWindowCombo);
        m_toolBar->addSeparator();
    }


    {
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
    }


    // 处理采样值和有效值
    {
        m_toolBar->addWidget(new QLabel("数据类型: ", this));
        m_dataTypeCombo = new QComboBox(this);
        m_dataTypeCombo->addItems({"采样值", "有效值"});
        m_dataTypeCombo->setCurrentIndex(0);

        connect(m_dataTypeCombo, &QComboBox::currentIndexChanged,
                this, &RealTimeMonitor::onUserSelectedDisplayMode);

        m_toolBar->addWidget(m_dataTypeCombo);
    }


    // 加载一次值还是二次值 按钮
    {
        // 增加 一次值还是二次值 按钮
        m_toolBar->addWidget(new QLabel(u8"值类型: ", this));

        m_dataTypeCombo = new QComboBox(this);
        m_dataTypeCombo->addItems({"一次值", "二次值"});
        m_dataTypeCombo->setCurrentIndex(0);

        m_toolBar->addWidget(m_dataTypeCombo);

        connect(m_dataTypeCombo, &QComboBox::currentTextChanged,
                this, &RealTimeMonitor::onUserSelectedValueType);

        /* 添加分隔符 */
        m_toolBar->addSeparator();
    }

    {
        m_autoScaleAction = m_toolBar->addAction("📈 自适应Y轴");
        m_autoScaleAction->setCheckable(true);
        m_autoScaleAction->setChecked(true);
        connect(m_autoScaleAction, &QAction::triggered, this, &RealTimeMonitor::onAutoScaleY);
    }

    {
        m_toolBar->addSeparator();
        m_statisticsAction = m_toolBar->addAction("数据验证");
        connect(m_statisticsAction, &QAction::triggered, this, &RealTimeMonitor::onShowStatistics);
    }
}


void RealTimeMonitor::onChangeMonitorValueType(const QString &text) {
    auto selectedType = MonitorDataType::fromDisplayString(text.toUtf8().data()); // 默认值

    // 防御性编程 考虑异常情况
    if (!selectedType) {
        qWarning() << "[onChangeMonitorValueType] 未知的监视数据类型:" << text;
        return;
    }

    if (selectedType.value() != MonitorDataType::Waveform &&
        selectedType.value() != MonitorDataType::Phasor) {
        qWarning() << "[onChangeMonitorValueType] 模块暂未开放，忽略切换请求:" << text;

        // 【可选操作】如果有人通过代码错误地将 Combo 切换到了灰色项，
        // 这里可以强行把它拽回上一个合法状态（比如波形数据），防止 UI 悬空：

        QSignalBlocker blocker(m_monitorDataTypeCombo); // 阻止再次触发信号死循环
        m_monitorDataTypeCombo->setCurrentIndex(MonitorDataType::Waveform);
        m_rightStackedWidget->setCurrentWidget(m_scrollArea);

        return;
    }
    qDebug() << "[onChangeMonitorValueType] 切换右侧监视面板至:" << text;

    // 确保堆叠容器存在
    if (!m_rightStackedWidget) return;

    // 根据用户的不用选择绘制不同的界面信息
    switch (*selectedType) {
        case MonitorDataType::Waveform:
            // 1. 切换到波形数据面板 (原有的 m_scrollArea)
            m_rightStackedWidget->setCurrentWidget(m_scrollArea);
            break;

        case MonitorDataType::Phasor:
            // 2. 切换到相量数据面板 (懒加载模式)
            if (!m_phasorWidget) {
                // 假设你之前写的类叫 PhasorMonitorWidget
                m_phasorWidget = new PhasorMonitorWidget(this);
                m_rightStackedWidget->addWidget(m_phasorWidget);
            }
            m_rightStackedWidget->setCurrentWidget(m_phasorWidget);

            // TODO: 这里可以主动触发一次服务端数据请求，或者强制重绘相量图
            break;

        case MonitorDataType::Differential: // 3. 差流监视面板
        case MonitorDataType::Harmonic: // 4. 谐波监视面板
        case MonitorDataType::Power:
        case MonitorDataType::Analog:
        case MonitorDataType::Digital:
        case MonitorDataType::DeviceStatus:
        default:
            qDebug() << "该面板功能尚未接入:" << text;
            break;
    }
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
    qDebug() << "RealTimeMonitor::start() called";
    updateConnectionStatus(false);
    m_manualDisconnect = false;
    connectToConfiguredServer();
}

void RealTimeMonitor::setRealtimePageActive(bool active) {
    if (m_realtimePageActive == active) {
        return;
    }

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

void RealTimeMonitor::connectToConfiguredServer() {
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

void RealTimeMonitor::disconnectFromServer() {
    cleanupWebSocket();
    onDisconnected();
}

void RealTimeMonitor::cleanupWebSocket() {
    if (!m_ws) {
        return;
    }

    if (!m_ws->disconnect(this)) {
        return;
    }

    m_ws->disconnectFromServer();
    m_ws->deleteLater();
    m_ws = nullptr;
}

void RealTimeMonitor::scheduleReconnectToConfiguredServer() {
    if (m_connectionRestartTimer) {
        m_connectionRestartTimer->stop();
        m_connectionRestartTimer->start(1000);
    }
    m_connStatusLabel->setText(QString("连接状态: 1秒后重连 %1").arg(buildWebSocketUrl()));
    m_connStatusLabel->setStyleSheet("color: orange;");
    updateConnectionControls(false);
}

void RealTimeMonitor::onConnectButtonClicked() {
    m_manualDisconnect = false;
    connectToConfiguredServer();
}

void RealTimeMonitor::onDisconnectButtonClicked() {
    m_manualDisconnect = true;
    if (m_connectionRestartTimer) {
        m_connectionRestartTimer->stop();
    }
    disconnectFromServer();
}

void RealTimeMonitor::onConnectionConfigChanged() {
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

void RealTimeMonitor::onConnected() {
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

void RealTimeMonitor::onDisconnected() {
    //    qDebug() << "RealTimeMonitor: WebSocket disconnected";
    m_isConnected = false;
    m_isConnecting = false;
    m_seq = 0;
    m_serverId.clear();
    m_serverSampleRate = 0;
    m_detectedSampleRate = 0;
    m_effectiveSampleRate = effectiveSampleRate();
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
    setupChannelListPlaceholder();
}

void RealTimeMonitor::onDataReceived(const QString &message) {
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) return;
    QJsonObject obj = doc.object();
    QString type = obj.value("type").toString();
    if (type == "subscribe_ack") {
        processSubscribeAck(obj);
        return;
    }
    if ((!m_realtimePageActive || m_subscriptionSuspendedByPage) &&
        type != "handshake_ack" &&
        type != "channel_list" &&
        type != "subscribe_ack" &&
        type != "unsubscribe_ack" &&
        type != "error") {
        return;
    }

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

void RealTimeMonitor::processHandshakeAck(const QJsonObject &obj) {
    QString status = obj.value("status").toString();
    if (status != "ok") {
        QString message = obj.value("message").toString("未知错误");
        qWarning() << "握手失败:" << message;
        return;
    }

    m_serverId = obj.value("server_id").toString();
    int protocolVer = obj.value("protocol_ver").toInt();
    applyServerSampleRate(readSampleRateField(obj));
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
            info.key.type = "开关量"; // 标准化
        } else {
            info.isDigital = (guessDigitalFromName(info.name) == 1);
        }
        // displayId：同 type 下从 0 开始递增
        info.displayId = typeDisplayCounter.value(info.key.type, 0);
        typeDisplayCounter[info.key.type] = info.displayId + 1;
        m_channels.append(info);
        m_channelKeyToIndex[info.key] = i;
    }

    // 统计通道类型
    int analogCount = 0, digitalCount = 0;
    QList<ChannelKey> analogKeys, digitalKeys;
    for (const auto &ch: m_channels) {
        if (ch.isDigital) {
            digitalKeys.append(ch.key);
            digitalCount++;
        } else {
            analogKeys.append(ch.key);
            analogCount++;
        }
    }

    // 性能限制常量
    const int MAX_DEFAULT_ANALOG = 0;
    const int MAX_DEFAULT_DIGITAL = 0;
    const int MAX_TOTAL_WARNING = 16;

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
    for (const auto &ch: m_channels) {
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
    if (defaultSelectedKeys.size() > MAX_TOTAL_WARNING) {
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

void RealTimeMonitor::onChannelCheckStateChanged(QListWidgetItem *item) {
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
    const int MAX_WARNING_THRESHOLD = 16;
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

void RealTimeMonitor::onSelectAll() {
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
    if (totalCount > 16) {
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

void RealTimeMonitor::onDeselectAll() {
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

void RealTimeMonitor::onClearSelection() {
    if (m_paused) {
        qDebug() << "[onClearSelection] paused mode, ignoring clear selection";
        return;
    }

    disconnect(m_channelList, &QListWidget::itemChanged, this, &RealTimeMonitor::onChannelCheckStateChanged);
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *it = m_channelList->item(i);
        if (it->flags() & Qt::ItemIsUserCheckable) {
            it->setCheckState(Qt::Unchecked);
        }
    }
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
    QMutexLocker locker(&m_bufferMutex);
    m_statistics.reset();
    m_lastTimestampByChannel.clear();
    m_lastPacketSequence = -1;
    m_dirtyChannels.clear();
    m_detectedSampleRate = 0;
    m_effectiveSampleRate = effectiveSampleRate();
    updateRingBufferCapacities();
    updateStatisticsWidget();
}

void RealTimeMonitor::onPauseResume() {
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
    if (index < 0 || !m_sampleRateCombo) {
        return;
    }

    bool ok = false;
    int sampleRate = m_sampleRateCombo->itemData(index).toInt(&ok);
    if (!ok) {
        sampleRate = parseSampleRateText(m_sampleRateCombo->itemText(index), &ok);
    }
    if (!ok) {
        return;
    }

    applySampleRate(sampleRate, true);
}

void RealTimeMonitor::onSampleRateEditingFinished() {
    if (!m_sampleRateCombo) {
        return;
    }

    bool ok = false;
    const int sampleRate = parseSampleRateText(m_sampleRateCombo->currentText(), &ok);
    if (!ok) {
        updateSampleRateComboText();
        if (m_statusBar) {
            m_statusBar->showMessage(QStringLiteral("采样率范围为 1-12800 Hz"), 3000);
        }
        return;
    }

    applySampleRate(sampleRate, true);
}

void RealTimeMonitor::onAutoScaleY() {
    m_autoScaleY = m_autoScaleAction->isChecked();
}

void RealTimeMonitor::onUserSelectedDisplayMode(int index) {
    // 1. 安全边界检查
    if (index < 0 || index > 1) {
        qWarning() << "[onUserSelectedDisplayMode] 无效的索引值:" << index;
        return;
    }

    // 2. 状态更新 (直接映射 index 到枚举)
    m_dataDisplayMode = (index == 0)
                            ? DataDisplayMode::SampleValue
                            : DataDisplayMode::RmsValue;

    // 3. 构建服务端 V2.0 协议指令 (使用初始化列表更直观)
    const QJsonObject cmd{
        {"type", "switch_value_type"},
        {"timestamp_ns", getCurrentTimeNs()},
        {"request_data_type", QString::fromLatin1(m_dataDisplayMode.toString().data())},
        {"request_value_type", QString::fromLatin1(m_dataType.toString().data())}
    };

    // 4. 发送指令
    sendCommand(cmd);

    // 5. 打印日志 (不清空曲线数据，只切换数据来源)
    qDebug() << "[onUserSelectedDisplayMode] 切换数据来源至:"
            << (m_dataDisplayMode == DataDisplayMode::SampleValue ? "采样值" : "有效值");
}

// 读取用户选中的是一次值还是二次值
void RealTimeMonitor::onUserSelectedValueType(const QString &text) {
    // 1. 根据 UI 文本更新状态
    if (text == "一次值") {
        m_dataType = DataValueType::Primary;
    } else if (text == "二次值") {
        m_dataType = DataValueType::Secondary;
    } else {
        qWarning() << "[onUserSelectedValueType] 未知的数据类型:" << text;
        return;
    }

    // 2. 构建服务端 V2.0 协议指令 (使用初始化列表更直观)
    const QJsonObject cmd{
        {"type", "switch_value_type"},
        {"timestamp_ns", getCurrentTimeNs()},
        {"request_data_type", (m_dataDisplayMode == DataDisplayMode::SampleValue) ? "sample" : "rms"},
        {"request_value_type", (m_dataType == DataValueType::Primary) ? "primary" : "secondary"}
    };

    // 3. 发送数据
    sendCommand(cmd);

    // 4. 打印日志
    qDebug() << "[onUserSelectedValueType] 切换数据类型至:" << text;
}

bool RealTimeMonitor::isLongRecordEnabled() const {
    return m_longRecordEnabled;
}


void RealTimeMonitor::onToggleLegend() {
}

void RealTimeMonitor::updatePlots() {
    if (!m_isConnected || m_paused) return;
    if (m_subscribedChannels.isEmpty()) {
        return;
    }

    QElapsedTimer plotTimer;
    plotTimer.start();
    bool dataUpdated = false;
    int plottedPointCount = 0;
    const double xMin = m_maxTime > 0 ? m_maxTime - m_timeWindowSeconds : 0.0;
    QSet<ChannelKey> dirtyChannels;
    {
        QMutexLocker locker(&m_bufferMutex);
        if (m_dirtyChannels.isEmpty()) {
            return;
        }
        dirtyChannels = m_dirtyChannels;
        m_dirtyChannels.clear();

        if (m_dataDisplayMode == DataDisplayMode::SampleValue) {
            // ===== 采样值模式 =====
            for (const ChannelKey &channelKey: dirtyChannels) {
                if (!m_subscribedChannels.contains(channelKey)) {
                    continue;
                }
                if (m_pausedChannels.contains(channelKey)) {
                    continue;
                }

                if (!m_dataBuffer.contains(channelKey)) continue;
                const auto &buffer = m_dataBuffer[channelKey];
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
        } else {
            // ===== 有效值模式 =====
            for (const ChannelKey &channelKey: dirtyChannels) {
                if (!m_subscribedChannels.contains(channelKey)) {
                    continue;
                }
                if (m_pausedChannels.contains(channelKey)) {
                    continue;
                }

                if (!m_rmsDataBuffer.contains(channelKey)) continue;
                const auto &buffer = m_rmsDataBuffer[channelKey];
                if (buffer.isEmpty()) continue;

                QVector<double> &times = m_plotTimeScratch[channelKey];
                QVector<double> &values = m_plotValueScratch[channelKey];
                buffer.toVectors(xMin, times, values);
                plottedPointCount += times.size();
                QCPGraph *graph = m_channelGraphs.value(channelKey);
                if (graph) {
                    graph->setData(times, values, true);
                    // RMS 数据点稀疏，保留更长时间窗口（60秒）
                    dataUpdated = true;
                }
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
                if (!m_subscribedChannels.contains(channelKey)) {
                    continue;
                }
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
        for (const ChannelKey &channelKey: dirtyChannels) {
            QCustomPlot *plot = m_channelPlots.value(channelKey, nullptr);
            if (plot) {
                plot->replot(QCustomPlot::rpQueuedReplot);
            }
        }
        m_lastPlottedPointCount = plottedPointCount;
        m_lastRefreshElapsedMs = refreshTimer.nsecsElapsed() / 1000000.0;
        if (m_averagePlotElapsedMs <= 0.0) {
            m_averagePlotElapsedMs = m_lastPlotElapsedMs;
        } else {
            m_averagePlotElapsedMs = m_averagePlotElapsedMs * 0.85 + m_lastPlotElapsedMs * 0.15;
        }
        if (m_averageRefreshElapsedMs <= 0.0) {
            m_averageRefreshElapsedMs = m_lastRefreshElapsedMs;
        } else {
            m_averageRefreshElapsedMs = m_averageRefreshElapsedMs * 0.85 + m_lastRefreshElapsedMs * 0.15;
        }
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

    // 始终让最新数据在右边缘，波形从右向左滚动
    xMax = m_maxTime;
    xMin = m_maxTime - timeWindowSec;

    // 防止 xMin 为负
    if (xMin < 0) {
        xMin = 0;
        xMax = timeWindowSec;
    }

    // 确保范围有效
    if (xMax - xMin < 1.0) {
        xMax = xMin + 1.0;
    }

    // 创建专业时间刻度生成器，根据时间窗口自动调整格式和刻度间隔
    QSharedPointer<RealTimeAxisTicker> ticker(new RealTimeAxisTicker);
    ticker->setTimeWindowSeconds(m_timeWindowSeconds);
    ticker->setTickCount(5); // 5个刻度
    ticker->setTickStepStrategy(QCPAxisTicker::tssReadability);

    // 根据时间窗口设置合适的刻度间隔（秒）
    double tickStepSec;
    if (m_timeWindowSeconds <= 0.5) {
        tickStepSec = 0.1; // 0.5秒窗口：每0.1秒
    } else if (m_timeWindowSeconds <= 1.0) {
        tickStepSec = 0.2; // 1秒窗口：每0.2秒
    } else if (m_timeWindowSeconds <= 2.0) {
        tickStepSec = 0.5; // 2秒窗口：每0.5秒
    } else if (m_timeWindowSeconds <= 5.0) {
        tickStepSec = 1.0; // 5秒窗口：每1秒
    } else if (m_timeWindowSeconds <= 10.0) {
        tickStepSec = 2.0; // 10秒窗口：每2秒
    } else if (m_timeWindowSeconds <= 30.0) {
        tickStepSec = 6.0; // 30秒窗口：每6秒
    } else if (m_timeWindowSeconds <= 60.0) {
        tickStepSec = 12.0; // 60秒窗口：每12秒
    } else if (m_timeWindowSeconds <= 300.0) {
        tickStepSec = 60.0; // 5分钟窗口：每60秒
    } else {
        tickStepSec = 120.0; // 10分钟以上：每120秒
    }
    ticker->setTickStepSeconds(tickStepSec);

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

    // 保存已有的数据缓冲（避免 clearAllData 丢失数据）
    QMap<ChannelKey, RealtimeRingBuffer> savedBuffers = m_dataBuffer;
    QMap<ChannelKey, RealtimeRingBuffer> savedRmsBuffers = m_rmsDataBuffer;
    double savedMaxTime = m_maxTime;

    clearAllSubplots();

    QList<ChannelKey> sortedKeys = m_subscribedChannels.values();
    std::sort(sortedKeys.begin(), sortedKeys.end());

    for (const ChannelKey &channelKey: sortedKeys) {
        const auto &info = m_channels[m_channelKeyToIndex[channelKey]];
        bool isDigital = info.isDigital;
        int desiredHeight = 100; // 统一高度

        QCustomPlot *plot = new QCustomPlot(m_scrollWidget);
        plot->setOpenGl(false); // 禁用 OpenGL，避免窗口调整时上下文丢失
        plot->setInteractions(m_paused ? QCP::iNone : QCP::iSelectPlottables);
        plot->setBackground(QBrush(Qt::white));
        plot->setMinimumHeight(desiredHeight);
        plot->setMaximumHeight(desiredHeight);
        plot->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        plot->setMouseTracking(true);
        plot->installEventFilter(this); // 安装事件过滤器，用于滚轮滚动
        connect(plot, &QCustomPlot::plottableClick, this, &RealTimeMonitor::onPlottableClick);

        // X轴：显示专业时间格式（根据时间窗口自动调整）
        plot->xAxis->setLabel("");
        plot->xAxis->setTickLabels(m_latestTimestampUs > 0);
        // 使用专业时间刻度生成器
        QSharedPointer<RealTimeAxisTicker> ticker(new RealTimeAxisTicker);
        ticker->setTimeWindowSeconds(m_timeWindowSeconds);
        ticker->setTickCount(5);
        ticker->setTickStepStrategy(QCPAxisTicker::tssReadability);
        // 根据时间窗口设置刻度间隔
        double tickStepSec = getTickStepForWindow(m_timeWindowSeconds);
        ticker->setTickStepSeconds(tickStepSec);
        plot->xAxis->setTicker(ticker);
        if (m_latestTimestampUs <= 0) {
            plot->xAxis->setRange(0, m_timeWindowSeconds);
        }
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

        // 如果之前已有缓冲数据，立即按当前时间窗口加载到图形
        if (savedBuffers.contains(channelKey)) {
            const RealtimeRingBuffer &oldBuffer = savedBuffers[channelKey];
            if (!oldBuffer.isEmpty()) {
                QVector<double> times, values;
                oldBuffer.toVectors(m_maxTime - m_timeWindowSeconds, times, values);
                graph->setData(times, values, true);
                qDebug() << "[rebuildSubplots] restored" << oldBuffer.size()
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

    // 恢复最新真实采样时间，避免 X 轴范围被重置
    m_maxTime = savedMaxTime;
    updateAllXAxes();

    updateRingBufferCapacities();
}

bool RealTimeMonitor::eventFilter(QObject *obj, QEvent *event) {
    if (event->type() == QEvent::Wheel) {
        QWheelEvent *wheelEvent = static_cast<QWheelEvent *>(event);
        QScrollBar *vScrollBar = m_scrollArea->verticalScrollBar();
        if (vScrollBar) {
            int delta = wheelEvent->angleDelta().y();
            int newValue = vScrollBar->value() - delta / 8; // 调整灵敏度
            vScrollBar->setValue(newValue);
            return true; // 事件已处理
        }
    }
    if (event->type() == QEvent::MouseMove) {
        QCustomPlot *plot = qobject_cast<QCustomPlot *>(obj);
        QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
        if (plot && mouseEvent) {
            if (m_latestTimestampUs <= 0) {
                m_mousePosLabel->setText(QStringLiteral("等待数据"));
                return QWidget::eventFilter(obj, event);
            }
            const double x = plot->xAxis->pixelToCoord(mouseEvent->pos().x());
            const double y = plot->yAxis->pixelToCoord(mouseEvent->pos().y());
            const qint64 us = static_cast<qint64>(x * 1000000.0);
            const QDateTime dt = QDateTime::fromMSecsSinceEpoch(us / 1000);
            const int micro = static_cast<int>(qAbs(us % 1000000));
            m_mousePosLabel->setText(QString("时间: %1.%2  数值: %3")
                .arg(dt.toString("yyyy-MM-dd HH:mm:ss"))
                .arg(micro, 6, 10, QChar('0'))
                .arg(y, 0, 'f', 6));
        }
    }
    return QWidget::eventFilter(obj, event);
}

void RealTimeMonitor::requestChannelList() {
    QJsonObject cmd;
    cmd["cmd"] = "get_channels";
    sendCommand(cmd);
}

void RealTimeMonitor::subscribeChannels(const QSet<ChannelKey> &channelKeys) {
    QSet<ChannelKey> desiredChannelKeys = channelKeys;
    if (m_subscriptionSuspendedByPage && !m_suspendedSubscribedChannels.isEmpty()) {
        desiredChannelKeys = m_suspendedSubscribedChannels;
    }
    if (!m_channelKeyToIndex.isEmpty()) {
        QSet<ChannelKey> validChannelKeys;
        for (const ChannelKey &key: desiredChannelKeys) {
            if (m_channelKeyToIndex.contains(key)) {
                validChannelKeys.insert(key);
            }
        }
        desiredChannelKeys = validChannelKeys;
    }

    m_subscribedChannels = desiredChannelKeys;
    updateChannelCount();

    if (!m_realtimePageActive || m_subscriptionSuspendedByPage) {
        return;
    }

    if (!m_isConnected) return;

    // 如果在全局暂停模式下，只更新订阅列表，不清空数据和重建子图
    if (m_paused) {
        m_subscribedChannels = desiredChannelKeys;
        updateChannelCount();
        return;
    }

    m_subscribedChannels = desiredChannelKeys;
    clearAllData();
    rebuildSubplots();

    // 如果没有订阅通道，发送 unsubscribe 消息让服务端停止推送
    if (desiredChannelKeys.isEmpty()) {
        sendUnsubscribeCommand();
        updateChannelCount();
        return;
    }

    // 发送 V2.0 格式订阅消息：channels 数组包含 {type, id} 对象
    sendSubscribeCommand(desiredChannelKeys);
    updateChannelCount();
}

void RealTimeMonitor::suspendRealtimeSubscription() {
    if (m_subscriptionSuspendedByPage) {
        return;
    }

    m_subscriptionSuspendedByPage = true;
    m_suspendedSubscribedChannels = m_subscribedChannels;
    m_lastPointsPerSecond = m_pointsReceived;
    m_lastPacketsPerSecond = m_packetsReceived;
    if (m_sampleRateStatusLabel) {
        m_sampleRateStatusLabel->setText(QString("采样率: 请求 %1 Hz / 确认 %2 / 实测 %3")
            .arg(m_sampleRate)
            .arg(m_serverSampleRate > 0 ? QString("%1 Hz").arg(m_serverSampleRate) : QString("-"))
            .arg(m_detectedSampleRate > 0 ? QString("%1 Hz").arg(m_detectedSampleRate) : QString("-")));
    }
    if (m_plotCostStatusLabel) {
        m_plotCostStatusLabel->setText(QString("绘图: %1 ms").arg(m_lastRefreshElapsedMs, 0, 'f', 2));
    }
    m_pointsReceived = 0;
    m_packetsReceived = 0;
    updateStatisticsWidget();

    if (m_plotTimer) {
        m_plotTimer->stop();
    }
    if (m_rateTimer) {
        m_rateTimer->stop();
    }

    sendUnsubscribeCommand();
}

void RealTimeMonitor::resumeRealtimeSubscription() {
    if (m_plotTimer && !m_plotTimer->isActive()) {
        m_plotTimer->start(50);
    }
    if (m_rateTimer && !m_rateTimer->isActive()) {
        m_rateTimer->start(1000);
    }

    if (!m_subscriptionSuspendedByPage) {
        return;
    }

    m_subscriptionSuspendedByPage = false;
    m_subscribedChannels = m_suspendedSubscribedChannels;
    m_suspendedSubscribedChannels.clear();
    if (!m_channelKeyToIndex.isEmpty()) {
        QSet<ChannelKey> validChannelKeys;
        for (const ChannelKey &key: m_subscribedChannels) {
            if (m_channelKeyToIndex.contains(key)) {
                validChannelKeys.insert(key);
            }
        }
        m_subscribedChannels = validChannelKeys;
    }

    if (m_channelList) {
        const bool wasBlocked = m_channelList->blockSignals(true);
        for (int i = 0; i < m_channelList->count(); ++i) {
            QListWidgetItem *item = m_channelList->item(i);
            if (!item || !(item->flags() & Qt::ItemIsUserCheckable)) {
                continue;
            }
            const ChannelKey key = itemDataToChannelKey(item->data(Qt::UserRole));
            item->setCheckState(m_subscribedChannels.contains(key) ? Qt::Checked : Qt::Unchecked);
        }
        m_channelList->blockSignals(wasBlocked);
    }

    if (m_paused) {
        if (!m_subscribedChannels.isEmpty() && m_channelGraphs.isEmpty()) {
            rebuildSubplots();
        }
        if (m_subscribedChannels.isEmpty()) {
            sendUnsubscribeCommand();
        } else {
            sendSubscribeCommand(m_subscribedChannels);
        }
        updateChannelCount();
        return;
    }

    subscribeChannels(m_subscribedChannels);
}

void RealTimeMonitor::sendSubscribeCommand(const QSet<ChannelKey> &channelKeys) {
    if (!m_isConnected) {
        return;
    }
    if (channelKeys.isEmpty()) {
        sendUnsubscribeCommand();
        return;
    }

    QJsonObject cmd;
    cmd["type"] = "subscribe";
    cmd["timestamp_ns"] = getCurrentTimeNs();
    cmd["seq"] = ++m_seq;
    cmd["sample_rate"] = m_sampleRate;
    QJsonArray arr;
    for (const ChannelKey &key: channelKeys) {
        QJsonObject chObj;
        chObj["type"] = key.type;
        chObj["id"] = key.id;
        arr.append(chObj);
    }
    cmd["channels"] = arr;
    sendCommand(cmd);
}

void RealTimeMonitor::sendUnsubscribeCommand() {
    if (!m_isConnected) {
        return;
    }

    QJsonObject cmd;
    cmd["type"] = "unsubscribe";
    cmd["timestamp_ns"] = getCurrentTimeNs();
    cmd["seq"] = ++m_seq;
    sendCommand(cmd);
}

void RealTimeMonitor::clearAllData() {
    QMutexLocker locker(&m_bufferMutex);
    for (auto &buffer: m_dataBuffer) buffer.clear();
    for (auto &buffer: m_rmsDataBuffer) buffer.clear();
    m_maxTime = 0;
    m_latestTimestampUs = 0;
    m_statistics.reset();
    m_lastTimestampByChannel.clear();
    m_lastPacketSequence = -1;
    m_dirtyChannels.clear();
    m_detectedSampleRate = 0;
    m_effectiveSampleRate = effectiveSampleRate();
    m_mousePosLabel->setText(QStringLiteral("等待数据"));
    updateStatisticsWidget();
    updateRingBufferCapacities();
    for (auto graph: m_channelGraphs) {
        if (graph) graph->data()->clear();
    }
}

void RealTimeMonitor::sendCommand(const QJsonObject &cmd) {
    if (m_ws) {
        QJsonDocument doc(cmd);
        m_ws->sendMessage(doc.toJson(QJsonDocument::Compact));
    }
}

QColor RealTimeMonitor::getChannelColor(const ChannelKey &key) const {
    // 颜色分配：基于 type 的哈希和 id 组合
    uint hueBase = qHash(key.type);
    int hue = (static_cast<int>(hueBase) + key.id * 37) % 360;
    return QColor::fromHsv(hue, 255, 200);
}

void RealTimeMonitor::sendLongRecordConfig() {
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

void RealTimeMonitor::updateConnectionStatus(bool connected) {
    m_connStatusLabel->setText(connected ? "连接状态: 已连接" : "连接状态: 未连接");
    m_connStatusLabel->setStyleSheet(connected ? "color: green;" : "color: red;");
}

void RealTimeMonitor::updateConnectionControls(bool connected) {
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

void RealTimeMonitor::updateDataRate() {
    m_lastPointsPerSecond = m_pointsReceived;
    m_lastPacketsPerSecond = m_packetsReceived;
    if (m_sampleRateStatusLabel) {
        m_sampleRateStatusLabel->setText(QString("采样率: 请求 %1 Hz / 确认 %2 / 实测 %3")
            .arg(m_sampleRate)
            .arg(m_serverSampleRate > 0 ? QString("%1 Hz").arg(m_serverSampleRate) : QString("-"))
            .arg(m_detectedSampleRate > 0 ? QString("%1 Hz").arg(m_detectedSampleRate) : QString("-")));
    }
    if (m_plotCostStatusLabel) {
        m_plotCostStatusLabel->setText(QString("绘图: %1 ms").arg(m_lastRefreshElapsedMs, 0, 'f', 2));
    }
    m_dataRateLabel->setText(QString("数据速率: %1 点/秒").arg(m_pointsReceived));
    m_pointsReceived = 0;
    m_packetsReceived = 0;
    updateStatisticsWidget();
}

void RealTimeMonitor::updateChannelCount() {
    m_channelCountLabel->setText(QString("通道数: %1").arg(m_subscribedChannels.size()));
}

int RealTimeMonitor::currentRingBufferCapacity() const {
    const int sampleRate = qMax(1, m_effectiveSampleRate > 0 ? m_effectiveSampleRate : effectiveSampleRate());
    return qMax(1, static_cast<int>(qCeil(sampleRate * m_timeWindowSeconds * 1.2)));
}

void RealTimeMonitor::updateRingBufferCapacities() {
    const int capacity = currentRingBufferCapacity();
    for (auto it = m_dataBuffer.begin(); it != m_dataBuffer.end(); ++it) {
        it.value().setCapacity(capacity);
    }
    for (auto it = m_rmsDataBuffer.begin(); it != m_rmsDataBuffer.end(); ++it) {
        it.value().setCapacity(capacity);
    }
}

int RealTimeMonitor::detectedSampleRate() const {
    if (m_statistics.intervalCount <= 0 || m_statistics.intervalSumUs <= 0.0) {
        return 0;
    }
    const double avgIntervalUs = m_statistics.intervalSumUs / m_statistics.intervalCount;
    if (avgIntervalUs <= 0.0) {
        return 0;
    }
    return qMax(1, static_cast<int>(qRound(1000000.0 / avgIntervalUs)));
}

int RealTimeMonitor::effectiveSampleRate() const {
    return qMax(m_sampleRate, qMax(m_serverSampleRate, m_detectedSampleRate));
}

void RealTimeMonitor::applyServerSampleRate(int sampleRate) {
    if (sampleRate <= 0) {
        return;
    }
    if (sampleRate != m_serverSampleRate) {
        m_serverSampleRate = sampleRate;
        m_effectiveSampleRate = effectiveSampleRate();
        updateRingBufferCapacities();
        updateStatisticsWidget();
    }
}

void RealTimeMonitor::processSubscribeAck(const QJsonObject &obj) {
    const int confirmedSampleRate = readSampleRateField(obj);
    applyServerSampleRate(confirmedSampleRate);
    qDebug() << "[onDataReceived] subscribe_ack received, confirmed sample_rate:" << confirmedSampleRate;
}

void RealTimeMonitor::applySampleRate(int sampleRate, bool resendSubscription) {
    sampleRate = qBound(kMinSampleRate, sampleRate, kMaxSampleRate);
    if (sampleRate == m_sampleRate) {
        updateSampleRateComboText();
        if (resendSubscription) {
            resendCurrentSubscription();
        }
        return;
    }

    m_sampleRate = sampleRate;
    m_serverSampleRate = 0;
    m_detectedSampleRate = 0;
    m_effectiveSampleRate = effectiveSampleRate();
    m_statistics.reset();
    m_lastTimestampByChannel.clear();
    m_lastPacketSequence = -1;
    m_dirtyChannels.clear();
    m_lastPointsPerSecond = 0;
    m_lastPacketsPerSecond = 0;
    m_pointsReceived = 0;
    m_packetsReceived = 0;

    updateSampleRateComboText();
    updateRingBufferCapacities();
    updateStatisticsWidget();

    if (m_statusBar) {
        m_statusBar->showMessage(QString("采样率已请求 %1 Hz").arg(m_sampleRate), 2000);
    }
    if (resendSubscription) {
        resendCurrentSubscription();
    }
}

void RealTimeMonitor::updateSampleRateComboText() {
    if (!m_sampleRateCombo) {
        return;
    }

    QSignalBlocker blocker(m_sampleRateCombo);
    int index = m_sampleRateCombo->findData(m_sampleRate);
    if (index >= 0) {
        m_sampleRateCombo->setCurrentIndex(index);
    }
    m_sampleRateCombo->setEditText(formatSampleRateText(m_sampleRate));
}

void RealTimeMonitor::resendCurrentSubscription() {
    if (!m_isConnected || !m_realtimePageActive || m_subscriptionSuspendedByPage) {
        return;
    }
    if (m_subscribedChannels.isEmpty()) {
        sendUnsubscribeCommand();
        return;
    }
    sendSubscribeCommand(m_subscribedChannels);
}

void RealTimeMonitor::recordPacketStatistics(const QJsonObject &obj, int sampleCount, qint64 newestTimestampUs,
                                             bool hasExplicitTimestamp) {
    if (sampleCount <= 0) {
        return;
    }

    m_statistics.packetCount++;
    m_statistics.lastPacketSampleCount = sampleCount;
    m_statistics.maxPacketSampleCount = qMax(m_statistics.maxPacketSampleCount, sampleCount);
    m_statistics.packetSampleCountSum += sampleCount;

    const qint64 sequence = readPacketSequence(obj);
    if (sequence >= 0) {
        if (m_lastPacketSequence >= 0) {
            if (sequence <= m_lastPacketSequence) {
                m_statistics.outOfOrderPackets++;
            } else if (sequence > m_lastPacketSequence + 1) {
                m_statistics.droppedPackets += sequence - m_lastPacketSequence - 1;
            }
        }
        m_lastPacketSequence = sequence;
    }

    if (hasExplicitTimestamp && newestTimestampUs > 0) {
        const double latencyMs = (QDateTime::currentMSecsSinceEpoch() * 1000.0 - newestTimestampUs) / 1000.0;
        if (latencyMs >= 0.0) {
            m_statistics.latencyCount++;
            m_statistics.lastLatencyMs = latencyMs;
            m_statistics.latencySumMs += latencyMs;
            if (latencyMs > m_statistics.maxLatencyMs) {
                m_statistics.maxLatencyMs = latencyMs;
            }
        }
    }
}

void RealTimeMonitor::recordSampleStatistics(const ChannelKey &key, qint64 timestampUs, bool hasExplicitTimestamp) {
    if (timestampUs <= 0) {
        return;
    }

    m_statistics.receivedPoints++;
    if (hasExplicitTimestamp) {
        m_statistics.serverTimestampPoints++;
    } else {
        m_statistics.estimatedTimestampPoints++;
    }
    if (m_lastTimestampByChannel.contains(key)) {
        const qint64 previous = m_lastTimestampByChannel.value(key);
        const qint64 deltaUs = timestampUs - previous;
        if (deltaUs <= 0) {
            m_statistics.outOfOrderPoints++;
            if (deltaUs < 0) {
                m_statistics.timeRollbackPoints++;
            }
        } else {
            const double expectedUs = m_effectiveSampleRate > 0 ? 1000000.0 / m_effectiveSampleRate : 0.0;
            m_statistics.intervalCount++;
            m_statistics.intervalSumUs += deltaUs;
            if (m_statistics.minIntervalUs == 0.0 || deltaUs < m_statistics.minIntervalUs) {
                m_statistics.minIntervalUs = deltaUs;
            }
            if (deltaUs > m_statistics.maxIntervalUs) {
                m_statistics.maxIntervalUs = deltaUs;
            }
            if (expectedUs > 0.0 && deltaUs > expectedUs * 1.5) {
                m_statistics.droppedPoints += qMax<qint64>(0, qRound(deltaUs / expectedUs) - 1);
            }

            const int detected = detectedSampleRate();
            if (detected > m_detectedSampleRate) {
                m_detectedSampleRate = detected;
                const int nextEffective = effectiveSampleRate();
                if (nextEffective != m_effectiveSampleRate) {
                    m_effectiveSampleRate = nextEffective;
                    updateRingBufferCapacities();
                }
            }
        }
    }
    m_lastTimestampByChannel[key] = timestampUs;
}

void RealTimeMonitor::updateStatisticsWidget() {
    if (m_statisticsWidget) {
        m_statisticsWidget->updateStatistics(m_sampleRate,
                                             m_serverSampleRate,
                                             m_detectedSampleRate,
                                             m_effectiveSampleRate > 0
                                                 ? m_effectiveSampleRate
                                                 : effectiveSampleRate(),
                                             currentRingBufferCapacity(),
                                             m_lastPointsPerSecond,
                                             m_lastPacketsPerSecond,
                                             m_subscribedChannels.size(),
                                             m_lastPlottedPointCount,
                                             m_lastPlotElapsedMs,
                                             m_averagePlotElapsedMs,
                                             m_lastRefreshElapsedMs,
                                             m_averageRefreshElapsedMs,
                                             m_statistics);
    }
}

void RealTimeMonitor::mouseMoveEvent(QMouseEvent *event) {
    QWidget::mouseMoveEvent(event);
}

void RealTimeMonitor::onPlottableClick(QCPAbstractPlottable *plottable, int dataIndex, QMouseEvent *event) {
    Q_UNUSED(dataIndex);
    Q_UNUSED(event);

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
void RealTimeMonitor::processChannelList(const QJsonObject &obj) {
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
            info.key.type = "电流"; // 默认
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
                info.key.type = "开关量"; // 标准化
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
    m_channelList->clear();

    // 统计通道类型
    int analogCount = 0;
    int digitalCount = 0;
    QList<ChannelKey> analogKeys;
    QList<ChannelKey> digitalKeys;
    for (const auto &ch: m_channels) {
        if (ch.isDigital) {
            digitalKeys.append(ch.key);
            digitalCount++;
        } else {
            analogKeys.append(ch.key);
            analogCount++;
        }
    }

    // 性能限制常量
    const int MAX_DEFAULT_ANALOG = 0; // channels are displayed unchecked after connection
    const int MAX_DEFAULT_DIGITAL = 0;
    const int MAX_TOTAL_WARNING = 16;

    QSet<ChannelKey> defaultSelectedKeys;
    // 默认选中前 N 个模拟量和开关量
    for (int i = 0; i < qMin(analogCount, MAX_DEFAULT_ANALOG); ++i) {
        defaultSelectedKeys.insert(analogKeys[i]);
    }
    for (int i = 0; i < qMin(digitalCount, MAX_DEFAULT_DIGITAL); ++i) {
        defaultSelectedKeys.insert(digitalKeys[i]);
    }

    // 创建通道列表项
    for (const auto &ch: m_channels) {
        QString text = QString("%1 - %2").arg(ch.displayId).arg(ch.name);
        if (!ch.unit.isEmpty()) text += QString(" (%1)").arg(ch.unit);
        QListWidgetItem *item = new QListWidgetItem(text);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(defaultSelectedKeys.contains(ch.key) ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, channelKeyToItemData(ch.key));
        m_channelList->addItem(item);
    }

    // 如果通道总数超过警告阈值，显示提示
    if (defaultSelectedKeys.size() > MAX_TOTAL_WARNING) {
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

// 处理实时采样消息。时间字段必须来自服务端真实采样时标，客户端只做兼容解析。
// 支持 samples: [{timestamp_us, value}]、旧格式 samples: [{t, v}]，
// 以及 values + firstTimestamp/first_timestamp_us + sampleRate 帧格式。
// type 字段标识通道类型，channel_id/id 只表示 id
void RealTimeMonitor::processSample(const QJsonObject &obj) {
    applyServerSampleRate(readSampleRateField(obj));

    // 优先从 type 字段读取通道类型
    QString typeStr = obj.value("type").toString();
    if (typeStr == "sample") {
        typeStr = obj.value("channel_type").toString(obj.value("data_type").toString());
    }
    int channelId = obj.contains("channel_id")
                        ? obj.value("channel_id").toInt()
                        : obj.value("id").toInt();
    ChannelKey key;
    key.type = normalizeChannelType(typeStr);
    key.id = channelId;

    // 标准化开关量 type
    if (typeStr == "digital" || typeStr == "Digital") {
        key.type = "开关量";
    }

    QJsonArray samples = obj.value("samples").toArray();
    bool hasExplicitTimestamp = false;
    bool generatedTimestamps = false;
    for (const QJsonValue &sampleValue: samples) {
        if (sampleValue.isObject() && hasTimestampField(sampleValue.toObject())) {
            hasExplicitTimestamp = true;
            break;
        }
    }
    if (samples.isEmpty() && obj.contains("values")) {
        const QJsonArray values = obj.value("values").toArray();
        const qint64 firstTimestampUs = readTimestampUs(obj);
        const int packetSampleRate = readSampleRateField(obj);
        const int frameSampleRate = packetSampleRate > 0
                                        ? packetSampleRate
                                        : (m_serverSampleRate > 0 ? m_serverSampleRate : m_sampleRate);
        const double intervalUs = frameSampleRate > 0 ? 1000000.0 / frameSampleRate : 0.0;
        hasExplicitTimestamp = firstTimestampUs > 0 && hasTimestampField(obj);
        generatedTimestamps = true;
        for (int i = 0; i < values.size(); ++i) {
            QJsonObject sample;
            sample["timestamp_us"] = static_cast<double>(firstTimestampUs + qRound64(intervalUs * i));
            sample["value"] = values[i].toDouble();
            samples.append(sample);
        }
    }
    if (samples.isEmpty()) return;

    m_pointsReceived += samples.size();
    m_packetsReceived++;
    if (!m_subscribedChannels.contains(key)) {
        return;
    }

    QMutexLocker locker(&m_bufferMutex);

    // 如果图形还不存在但有订阅通道，先强制创建子图
    if (!m_channelGraphs.contains(key)) {
        locker.unlock();
        QTimer::singleShot(0, this, [this]() {
            rebuildSubplots();
        });
        return;
    }

    auto &buffer = m_dataBuffer[key];
    buffer.setCapacity(currentRingBufferCapacity());
    int addedCount = 0;
    qint64 newestTimestampUs = 0;
    for (int i = 0; i < samples.size(); ++i) {
        QJsonObject sample = samples[i].toObject();
        qint64 timestampUs = readTimestampUs(sample);
        double value = sample.contains("value")
                           ? sample.value("value").toDouble()
                           : sample.value("v").toDouble();

        if (timestampUs <= 0) {
            continue;
        }

        buffer.append(timestampUs, value);
        recordSampleStatistics(key, timestampUs,
                               !generatedTimestamps && hasExplicitTimestamp && hasTimestampField(sample));
        addedCount++;
        newestTimestampUs = qMax(newestTimestampUs, timestampUs);
        if (timestampUs > m_latestTimestampUs) {
            m_latestTimestampUs = timestampUs;
            m_maxTime = timestampUs / 1000000.0;
        }
    }

    recordPacketStatistics(obj, addedCount, newestTimestampUs, hasExplicitTimestamp);
    if (addedCount > 0) {
        m_dirtyChannels.insert(key);
    }
    updateStatisticsWidget();
}

// 处理 rms 有效值消息
// 数据格式：{ type: "rms", timestamp_us/timestamp_ns: N, values: [{type, id, rms, unit}, ...] }
void RealTimeMonitor::processRms(const QJsonObject &obj) {
    qint64 timestampUs = readTimestampUs(obj);
    QJsonArray values = obj.value("values").toArray();
    if (values.isEmpty() || timestampUs <= 0) return;

    QMutexLocker locker(&m_bufferMutex);

    for (int i = 0; i < values.size(); ++i) {
        QJsonObject val = values[i].toObject();
        QString typeStr = val.value("type").toString();
        int channelId = val.value("id").toInt();
        double rms = val.value("rms").toDouble();

        ChannelKey key;
        key.type = normalizeChannelType(typeStr);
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

        auto &buffer = m_rmsDataBuffer[key];
        buffer.setCapacity(currentRingBufferCapacity());
        buffer.append(timestampUs, rms);

        const double epochSec = timestampUs / 1000000.0;
        // 同步更新全局 m_maxTime（用于 X 轴真实时间范围）
        if (timestampUs > m_latestTimestampUs) {
            m_latestTimestampUs = timestampUs;
            m_maxTime = epochSec;
        }
        m_dirtyChannels.insert(key);
    }
}

qint64 RealTimeMonitor::getCurrentTimeNs() {
    return QDateTime::currentDateTime().toMSecsSinceEpoch() * 1000000;
}

int RealTimeMonitor::guessDigitalFromName(const QString &name) const {
    QString lower = name.toLower();
    if (lower.contains("digital") || lower.contains("di") || lower.contains("do") ||
        lower.contains("开关") || lower.contains("状态") || lower.contains("bool")) {
        return 1;
    }
    return 0;
}

// 根据时间窗口获取刻度间隔（秒）
double RealTimeMonitor::getTickStepForWindow(double timeWindowSec) {
    if (timeWindowSec <= 0.5) {
        return 0.1; // 0.5秒窗口：每0.1秒
    } else if (timeWindowSec <= 1.0) {
        return 0.2; // 1秒窗口：每0.2秒
    } else if (timeWindowSec <= 2.0) {
        return 0.5; // 2秒窗口：每0.5秒
    } else if (timeWindowSec <= 5.0) {
        return 1.0; // 5秒窗口：每1秒
    } else if (timeWindowSec <= 10.0) {
        return 2.0; // 10秒窗口：每2秒
    } else if (timeWindowSec <= 30.0) {
        return 6.0; // 30秒窗口：每6秒
    } else if (timeWindowSec <= 60.0) {
        return 12.0; // 60秒窗口：每12秒
    } else if (timeWindowSec <= 300.0) {
        return 60.0; // 5分钟窗口：每60秒
    } else {
        return 120.0; // 10分钟以上：每120秒
    }
}

// ========== 调试管理接口实现 ==========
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
    return m_isConnected;
}

void RealTimeMonitor::setLongRecordEnabled(bool enabled) {
    if (m_longRecordEnabled == enabled) {
        return;
    }

    m_longRecordEnabled = enabled;
    saveConnectionSettings();
    sendLongRecordConfig();
}

void RealTimeMonitor::sendDebugCommand(const QString &json) {
    if (m_ws) {
        m_ws->sendMessage(json);
    }
}

void RealTimeMonitor::onOpenRecordingFileRequested(const QString &cfgPath) {
    // 通过父窗口（MainWindow）打开文件
    auto *mw = qobject_cast<MainWindow *>(parent());
    if (mw) {
        QString fileName = cfgPath.left(cfgPath.size() - 4);
        mw->openExternalFile(fileName);
    }
}
