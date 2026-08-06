#ifndef REALTIMEMONITOR_H
#define REALTIMEMONITOR_H

#include <QWidget>
#include <QMutex>
#include <QTimer>
#include <QMap>
#include <QSet>
#include <QVector>
#include <QListWidget>
#include <QScrollArea>
#include <QPushButton>
#include <QLabel>
#include <QStatusBar>
#include <QToolBar>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QGroupBox>
#include <QGridLayout>
#include <QDialog>
#include "../mainwindow.h"
#include <QAction>

#include "../WebsocketManager/websocketmanager.h"
#include "../WebsocketManager/qcustomplot.h"
#include "../WebsocketManager/debugmanagerdialog.h"
#include "../Database/JudgmentNotificationManager.h"
#include "../Database/databasemanager.h"

// 通道唯一标识：由 type + id 组合确定（V2.0 协议）
struct ChannelKey {
    QString type;  // "电流" / "电压" / "开关量"
    int id;        // 通道编号（在同一 type 下唯一）

    bool operator<(const ChannelKey &other) const {
        if (type != other.type) return type < other.type;
        return id < other.id;
    }
    bool operator==(const ChannelKey &other) const {
        return type == other.type && id == other.id;
    }
};

// ChannelKey 的 qHash 特化（用于 QSet）
inline uint qHash(const ChannelKey &key, uint seed = 0) {
    return qHash(key.type, seed) ^ static_cast<uint>(key.id);
}

// ChannelKey 序列化（用于 QDataStream，QListWidgetItem UserRole）
inline QDataStream& operator<<(QDataStream &out, const ChannelKey &key) {
    out << key.type << key.id;
    return out;
}
inline QDataStream& operator>>(QDataStream &in, ChannelKey &key) {
    in >> key.type >> key.id;
    return in;
}

class RealTimeAxisTicker : public QCPAxisTickerDateTime
{
public:
    void setTimeWindowSeconds(double seconds) { m_timeWindowSec = seconds; }
    void setTickStepSeconds(double stepSec) { m_tickStepSec = stepSec; }

    QString getTickLabel(double tick, const QLocale &locale, QChar formatChar, int precision) override
    {
        Q_UNUSED(locale);
        Q_UNUSED(formatChar);
        Q_UNUSED(precision);

        const QDateTime dt = QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(tick * 1000.0));
        return m_timeWindowSec <= 60.0 ? dt.toString("HH:mm:ss") : dt.toString("HH:mm");
    }

protected:
    double getTickStep(const QCPRange &range) override
    {
        if (m_tickStepSec > 0) {
            return m_tickStepSec;
        }
        return QCPAxisTickerDateTime::getTickStep(range);
    }

private:
    double m_timeWindowSec = 10.0;
    double m_tickStepSec = 0.0;
};

struct RealtimeSamplePoint {
    qint64 timestampUs = 0;
    double value = 0.0;
};

class RealtimeRingBuffer
{
public:
    void setCapacity(int capacity);
    void clear();
    void append(qint64 timestampUs, double value);
    [[nodiscard]] int size() const { return m_count; }
    [[nodiscard]] bool isEmpty() const { return m_count == 0; }
    [[nodiscard]] qint64 latestTimestampUs() const;
    [[nodiscard]] int countSince(double minEpochSec) const;
    void toVectors(double minEpochSec, QVector<double> &times, QVector<double> &values) const;

private:
    QVector<RealtimeSamplePoint> m_points;
    int m_start = 0;
    int m_count = 0;
};

struct DataStatistics {
    void reset();

    qint64 receivedPoints = 0;
    qint64 packetCount = 0;
    qint64 droppedPackets = 0;
    qint64 outOfOrderPackets = 0;
    qint64 packetSampleCountSum = 0;
    qint64 serverTimestampPoints = 0;
    qint64 estimatedTimestampPoints = 0;
    qint64 droppedPoints = 0;
    qint64 outOfOrderPoints = 0;
    qint64 timeRollbackPoints = 0;
    qint64 intervalCount = 0;
    qint64 latencyCount = 0;
    int lastPacketSampleCount = 0;
    int maxPacketSampleCount = 0;
    double intervalSumUs = 0.0;
    double minIntervalUs = 0.0;
    double maxIntervalUs = 0.0;
    double lastLatencyMs = 0.0;
    double latencySumMs = 0.0;
    double maxLatencyMs = 0.0;
};

class DataStatisticsWidget : public QGroupBox
{
    Q_OBJECT
public:
    explicit DataStatisticsWidget(QWidget *parent = nullptr);
    void updateStatistics(int configuredSampleRate,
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
                          const DataStatistics &stats);

signals:
    void resetRequested();

private:
    QLabel *m_configuredSampleRateLabel = nullptr;
    QLabel *m_serverSampleRateLabel = nullptr;
    QLabel *m_detectedSampleRateLabel = nullptr;
    QLabel *m_effectiveSampleRateLabel = nullptr;
    QLabel *m_cacheCapacityLabel = nullptr;
    QLabel *m_channelCountValueLabel = nullptr;
    QLabel *m_pointsPerSecondLabel = nullptr;
    QLabel *m_packetsPerSecondLabel = nullptr;
    QLabel *m_packetCountLabel = nullptr;
    QLabel *m_packetSamplesLabel = nullptr;
    QLabel *m_plotPointCountLabel = nullptr;
    QLabel *m_plotElapsedLabel = nullptr;
    QLabel *m_averagePlotElapsedLabel = nullptr;
    QLabel *m_refreshElapsedLabel = nullptr;
    QLabel *m_averageRefreshElapsedLabel = nullptr;
    QLabel *m_receivedLabel = nullptr;
    QLabel *m_theoreticalIntervalLabel = nullptr;
    QLabel *m_avgIntervalLabel = nullptr;
    QLabel *m_maxIntervalLabel = nullptr;
    QLabel *m_minIntervalLabel = nullptr;
    QLabel *m_dropLabel = nullptr;
    QLabel *m_packetDropLabel = nullptr;
    QLabel *m_packetOutOfOrderLabel = nullptr;
    QLabel *m_outOfOrderLabel = nullptr;
    QLabel *m_rollbackLabel = nullptr;
    QLabel *m_latencyLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_resetButton = nullptr;
};

// 根据采样率返回专业的线宽
// 64Hz: 2px, 128Hz: 2px, 256Hz: 1.5px, 512Hz: 1.5px, 1024Hz: 1px
inline double getProfessionalLineWidth(int sampleRate)
{
    if (sampleRate <= 128) return 2.0;
    else if (sampleRate <= 256) return 1.5;
    else return 1.0;
}
// 数据类型：采样值或有效值
enum class DataDisplayMode {
    SampleValue,  // 采样值（默认）
    RmsValue      // 有效值
};

class RealTimeMonitor : public QWidget
{
    Q_OBJECT
public:
    explicit RealTimeMonitor(QWidget *parent = nullptr);
    ~RealTimeMonitor() override;

    void start();
    // 获取 WebSocketManager，供其他模块发送通知
    WebSocketManager* getWebSocketManager() const { return m_ws; }
    // 调试管理接口
    struct ChannelInfoSimple {
        ChannelKey key;     // 通道唯一标识
        int displayId;      // 显示用 ID（同 type 下的序号，从 0 开始）
        QString name;
        QString unit;
        bool isDigital;
    };
    QList<ChannelInfoSimple> getChannelList() const;
    bool isWebSocketConnected() const;
    void sendDebugCommand(const QString &json);
    bool isLongRecordEnabled() const { return m_longRecordEnabled; }
    void setLongRecordEnabled(bool enabled);
    void setRealtimePageActive(bool active);

signals:
    void recordingComplete(const QString &recordingId, const QString &filePath);
    void webSocketError(const QString &error);
    void openRecordingFileRequested(const QString &cfgPath);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private slots:
    void onConnected();
    void onDisconnected();
    void onDataReceived(const QString &message);
    void updatePlots();
    void onChannelCheckStateChanged(QListWidgetItem *item);
    void onSelectAll();
    void onDeselectAll();
    void onClearSelection();
    void onPauseResume();
    void onTimeWindowChanged(int index);
    void onSampleRateChanged(int index);
    void onSampleRateEditingFinished();
    void onAutoScaleY();
    void onToggleLegend();
    void onUserSelectedDisplayMode(int index); // 处理用户选择 采样值/有效值
    void onUserSelectedValueType(const QString &text); // 处理用户选择 一次值/二次值
    void onConnectButtonClicked();
    void onDisconnectButtonClicked();
    void onConnectionConfigChanged();
    void onOpenRecordingFileRequested(const QString &cfgPath);
    void onPlottableClick(QCPAbstractPlottable *plottable, int dataIndex, QMouseEvent *event);
    void onShowStatistics();
    void onResetStatistics();

private:
    // UI 组件
    QScrollArea *m_scrollArea;
    QWidget *m_scrollWidget;
    QVBoxLayout *m_scrollLayout;
    QToolBar *m_toolBar;
    QStatusBar *m_statusBar;
    QListWidget *m_channelList;
    QPushButton *m_selectAllBtn;
    QPushButton *m_deselectAllBtn;
    QPushButton *m_clearSelectionBtn;
    DataStatisticsWidget *m_statisticsWidget;
    QDialog *m_statisticsDialog;
    QLabel *m_connStatusLabel;
    QLabel *m_dataRateLabel;
    QLabel *m_sampleRateStatusLabel;
    QLabel *m_plotCostStatusLabel;
    QLabel *m_channelCountLabel;
    QLabel *m_mousePosLabel;
    QAction *m_pauseAction;
    QAction *m_autoScaleAction;
    QAction *m_statisticsAction;
//    QAction *m_legendAction;
    QComboBox *m_timeWindowCombo;
    QComboBox *m_sampleRateCombo;
    QComboBox *m_dataTypeCombo;  // 数据类型下拉框：采样值 / 有效值
    QLineEdit *m_wsIpEdit;
    QSpinBox *m_wsPortSpin;
    QPushButton *m_connectButton;
    QPushButton *m_disconnectButton;
    QTimer *m_connectionRestartTimer;

    // 数据类型切换
    DataDisplayMode m_dataDisplayMode = DataDisplayMode::SampleValue;

    // WebSocket
    WebSocketManager *m_ws;
    JudgmentNotificationManager *m_judgmentNotifier;

    // 通道信息（V2.0: ChannelKey 唯一标识）
    struct ChannelInfo {
        ChannelKey key;         // 唯一标识（type + id）
        int displayId;          // 显示用 ID（同 type 下的序号）
        QString name;           // 通道名称
        QString unit;           // 单位
        bool isDigital;         // 是否为开关量
    };
    QList<ChannelInfo> m_channels;
    QMap<ChannelKey, int> m_channelKeyToIndex;        // ChannelKey -> 列表索引
    QMap<ChannelKey, QCPGraph*> m_channelGraphs;      // ChannelKey -> 曲线对象
    QMap<ChannelKey, RealtimeRingBuffer> m_dataBuffer;   // ChannelKey -> ring buffer

    // RMS 有效值数据缓冲（与采样值完全对称）
    QMap<ChannelKey, RealtimeRingBuffer> m_rmsDataBuffer; // ChannelKey -> RMS ring buffer
    QSet<ChannelKey> m_subscribedChannels;             // 当前订阅的通道集合
    QSet<ChannelKey> m_pausedChannels;                // 单个通道暂停刷新的通道集合

    // 子图管理（独立 QCustomPlot）
    QMap<ChannelKey, QCustomPlot*> m_channelPlots;     // ChannelKey -> 独立的 QCustomPlot 控件
    QMap<ChannelKey, QCPAxisRect*> m_channelAxisRects; // ChannelKey -> axisRect（用于同步 X 轴）

    double m_maxTime;
    bool m_isConnected;
    bool m_paused;
    bool m_isConnecting;
    bool m_manualDisconnect;
    bool m_connectionConfigReady;
    bool m_realtimePageActive;
    bool m_subscriptionSuspendedByPage;
    QSet<ChannelKey> m_suspendedSubscribedChannels;
    int m_timeWindowSeconds;
    bool m_autoScaleY;
    bool m_legendVisible;
    bool m_longRecordEnabled;

    // 协议相关
    int m_seq;                    // 消息序号
    int m_sampleRate;             // 采样率（点/秒）
    int m_serverSampleRate;
    int m_detectedSampleRate;
    int m_effectiveSampleRate;
    QString m_serverId;           // 服务端ID
    qint64 m_latestTimestampUs;
    DataStatistics m_statistics;
    QMap<ChannelKey, qint64> m_lastTimestampByChannel;
    QSet<ChannelKey> m_dirtyChannels;
    QMap<ChannelKey, QVector<double>> m_plotTimeScratch;
    QMap<ChannelKey, QVector<double>> m_plotValueScratch;
    qint64 m_lastPacketSequence;
    int m_autoScaleFrameCounter;

    // 数据速率统计
    int m_pointsReceived;
    int m_packetsReceived;
    int m_lastPointsPerSecond;
    int m_lastPacketsPerSecond;
    int m_lastPlottedPointCount;
    double m_lastPlotElapsedMs;
    double m_averagePlotElapsedMs;
    double m_lastRefreshElapsedMs;
    double m_averageRefreshElapsedMs;
    QTimer *m_rateTimer;
    QTimer *m_plotTimer;

    QMutex m_bufferMutex;

    // 辅助函数
    void setupUI();
    void setupToolBar();
    void setupChannelListPlaceholder();
    void loadConnectionSettings();
    void saveConnectionSettings() const;
    QString buildWebSocketUrl() const;
    void connectToConfiguredServer();
    void disconnectFromServer();
    void cleanupWebSocket();
    void scheduleReconnectToConfiguredServer();
    void updateConnectionControls(bool connected);
    void requestChannelList();
    void subscribeChannels(const QSet<ChannelKey> &channelKeys);
    void suspendRealtimeSubscription();
    void resumeRealtimeSubscription();
    void sendSubscribeCommand(const QSet<ChannelKey> &channelKeys);
    void sendUnsubscribeCommand();
    void clearAllData();
    void rebuildSubplots();
    void clearAllSubplots();
    void updateAllXAxes();
    void updateRingBufferCapacities();
    int currentRingBufferCapacity() const;
    int detectedSampleRate() const;
    int effectiveSampleRate() const;
    void applyServerSampleRate(int sampleRate);
    void applySampleRate(int sampleRate, bool resendSubscription);
    void updateSampleRateComboText();
    void resendCurrentSubscription();
    void recordPacketStatistics(const QJsonObject &obj, int sampleCount, qint64 newestTimestampUs, bool hasExplicitTimestamp);
    void recordSampleStatistics(const ChannelKey &key, qint64 timestampUs, bool hasExplicitTimestamp);
    void updateStatisticsWidget();
    void processHandshakeAck(const QJsonObject &obj);
    void processSubscribeAck(const QJsonObject &obj);
    void processChannelList(const QJsonObject &obj);
    void processSample(const QJsonObject &obj);
    void processRms(const QJsonObject &obj);
    void sendLongRecordConfig();
    void sendCommand(const QJsonObject &cmd);
    qint64 getCurrentTimeNs();
    QColor getChannelColor(const ChannelKey &key) const;
    void updateConnectionStatus(bool connected);
    void updateDataRate();
    void updateChannelCount();
    int guessDigitalFromName(const QString &name) const;
    // 根据时间窗口获取刻度间隔（秒）
    static double getTickStepForWindow(double timeWindowSec);
    // 从 Item 的 UserRole 反序列化 ChannelKey
    static ChannelKey itemDataToChannelKey(const QVariant &data);
    static QVariant channelKeyToItemData(const ChannelKey &key);
};

#endif // REALTIMEMONITOR_H
