#ifndef REALTIMEMONITOR_H
#define REALTIMEMONITOR_H

#include <QVBoxLayout>

#include "ChannelKey.h"
#include "DataDisplayMode.h"
#include "DataValueType.h"
#include "../WebsocketManager/qcustomplot.h"
#include "DataStatisticsWidget/DataStatisticsWidget.h"
#include "MonitorWidgets/PhasorMonitorWidget/PhasorMonitorWidget.h"
#include "Utils/RealtimeRingBuffer.h"

// 引入我们新建的客户端类
#include "RealTimeDataClient.h"

class RealTimeAxisTicker : public QCPAxisTickerDateTime {
public:
    RealTimeAxisTicker() {
        setDateTimeFormat("HH:mm:ss");
    }

    void setTimeWindowSeconds(const double seconds) { m_timeWindowSec = seconds; }
    void setTickStepSeconds(const double stepSec) { m_tickStepSec = stepSec; }

    QString getTickLabel(double tick, const QLocale &locale, QChar formatChar, int precision) override {
        Q_UNUSED(locale);
        Q_UNUSED(formatChar);
        Q_UNUSED(precision);
        const QDateTime dt = QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(tick * 1000.0));
        return m_timeWindowSec <= 60.0 ? dt.toString("HH:mm:ss") : dt.toString("HH:mm");
    }

protected:
    double getTickStep(const QCPRange &range) override {
        if (m_tickStepSec > 0) return m_tickStepSec;
        return QCPAxisTickerDateTime::getTickStep(range);
    }

private:
    double m_timeWindowSec = 10.0;
    double m_tickStepSec = 0.0;
};

inline double getProfessionalLineWidth(int sampleRate) {
    if (sampleRate <= 128) return 2.0;

    if (sampleRate <= 256) return 1.5;
    return 1.0;
}

class RealTimeMonitor : public QWidget {
    Q_OBJECT

public:
    explicit RealTimeMonitor(QWidget *parent = nullptr);

    ~RealTimeMonitor() override;

    void start();

    // 调试管理接口
    struct ChannelInfoSimple {
        ChannelKey key;
        int displayId;
        QString name;
        QString unit;
        bool isDigital;
    };

    [[nodiscard]] QList<ChannelInfoSimple> getChannelList() const;

    [[nodiscard]] bool isWebSocketConnected() const;

    void sendDebugCommand(const QString &json);

    void setRealtimePageActive(bool active);

    void setLongRecordEnabled(bool enabled);

    [[nodiscard]] bool getLongRecordEnabled() const;

    QPointer<RealTimeDataClient> getRealTimeDataClient() const { return m_dataClient; }


signals:
    void recordingComplete(const QString &recordingId, const QString &filePath);

    void webSocketError(const QString &error);

    void openRecordingFileRequested(const QString &cfgPath);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

    void mouseMoveEvent(QMouseEvent *event) override;

private slots:
    // UI 交互槽函数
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

    void onUserSelectedDisplayMode(int index);

    void onUserSelectedValueType(const QString &text);

    void onConnectButtonClicked();

    void onDisconnectButtonClicked();

    void onConnectionConfigChanged();

    void onOpenRecordingFileRequested(const QString &cfgPath);

    void onPlottableClick(QCPAbstractPlottable *plottable, int dataIndex, QMouseEvent *event);

    void onShowStatistics();

    void onResetStatistics();

    void onChangeMonitorValueType(const QString &text);

    void onPlotTimerTimeout();

    void applySampleRate(int sampleRate, bool resendSubscription);

    // --- 接收 DataClient 数据的槽函数 ---
    void onClientConnectionStateChanged(bool connected);

    void onClientChannelListReceived(const QList<ChannelInfo> &channels);

    void onClientWaveformDataParsed(const ChannelKey &key, const QVector<qint64> &times, const QVector<double> &vals);

    void onClientRmsDataParsed(const ChannelKey &key, const QVector<qint64> &times, const QVector<double> &vals);

    void onClientPhasorDataParsed(const QVector<PhasorItemData> &phasors, const QVector<PhasorItemData> &seqs,
                                  double maxMag);

    void onClientStatisticsUpdated(const DataStatistics &stats, int pointsPerSec, int packetsPerSec,
                                   int serverSampleRate, int detectedSampleRate, int effectiveSampleRate);

private:
    // UI 组件
    QScrollArea *m_scrollArea{};
    QWidget *m_scrollWidget{};
    QVBoxLayout *m_scrollLayout{};
    QToolBar *m_toolBar{};
    QStatusBar *m_statusBar{};
    QListWidget *m_channelList{};
    QPushButton *m_selectAllBtn{};
    QPushButton *m_deselectAllBtn{};
    QPushButton *m_clearSelectionBtn{};
    DataStatisticsWidget *m_statisticsWidget{};
    QDialog *m_statisticsDialog{};
    QLabel *m_connStatusLabel{};
    QLabel *m_dataRateLabel{};
    QLabel *m_sampleRateStatusLabel{};
    QLabel *m_plotCostStatusLabel{};
    QLabel *m_channelCountLabel{};
    QLabel *m_mousePosLabel{};
    QAction *m_pauseAction{};
    QAction *m_autoScaleAction{};
    QAction *m_statisticsAction{};
    QComboBox *m_timeWindowCombo{};
    QComboBox *m_sampleRateCombo{};
    QComboBox *m_dataTypeCombo{};
    QLineEdit *m_wsIpEdit{};
    QSpinBox *m_wsPortSpin{};
    QPushButton *m_connectButton{};
    QPushButton *m_disconnectButton{};
    QTimer *m_connectionRestartTimer;
    QComboBox *m_monitorDataTypeCombo = nullptr;
    QStackedWidget *m_rightStackedWidget = nullptr;
    PhasorMonitorWidget *m_phasorWidget = nullptr;

    // 核心数据客户端
    RealTimeDataClient *m_dataClient = nullptr;

    // 数据类型切换
    DataDisplayMode m_dataDisplayMode = DataDisplayMode::SampleValue;
    DataValueType m_dataType = DataValueType::Primary;

    // 通道信息
    QList<ChannelInfo> m_channels;
    QMap<ChannelKey, int> m_channelKeyToIndex;
    QSet<ChannelKey> m_subscribedChannels;
    QSet<ChannelKey> m_pausedChannels;
    QSet<ChannelKey> m_suspendedSubscribedChannels;

    // 图表对象
    QMap<ChannelKey, QCustomPlot *> m_channelPlots;
    QMap<ChannelKey, QCPAxisRect *> m_channelAxisRects;
    QMap<ChannelKey, QCPGraph *> m_channelGraphs;

    // --- 数据缓冲区 ---
    QMutex m_bufferMutex;
    QMap<ChannelKey, RealtimeRingBuffer> m_dataBuffer; // 采样波形缓冲
    QMap<ChannelKey, RealtimeRingBuffer> m_rmsDataBuffer; // 有效值波形缓冲
    QSet<ChannelKey> m_dirtyChannels;

    QVector<PhasorItemData> m_latestPhasors; // 相量快照缓冲
    QVector<PhasorItemData> m_latestSequences; // 序量快照缓冲
    double m_latestPhasorMaxMagnitude = 5.0;
    bool m_phasorDirty = false;

    // 绘图临时变量与状态
    QMap<ChannelKey, QVector<double> > m_plotTimeScratch;
    QMap<ChannelKey, QVector<double> > m_plotValueScratch;
    QTimer *m_plotTimer;
    double m_maxTime{};
    qint64 m_latestTimestampUs;
    int m_autoScaleFrameCounter;

    // 状态机控制
    bool m_paused;
    bool m_isConnecting;
    bool m_manualDisconnect;
    bool m_connectionConfigReady;
    bool m_realtimePageActive;
    bool m_subscriptionSuspendedByPage;
    int m_timeWindowSeconds;
    bool m_autoScaleY;
    bool m_legendVisible;
    bool m_longRecordEnabled;

    // 用于界面显示的统计信息留存
    int m_sampleRate;
    int m_serverSampleRate;
    int m_detectedSampleRate;
    int m_effectiveSampleRate;
    DataStatistics m_statistics;
    int m_lastPointsPerSecond;
    int m_lastPacketsPerSecond;
    int m_lastPlottedPointCount;
    double m_lastPlotElapsedMs;
    double m_averagePlotElapsedMs;
    double m_lastRefreshElapsedMs;
    double m_averageRefreshElapsedMs;

    // 辅助函数
    void setupUI();

    void setupToolBar();

    void setupChannelListPlaceholder();

    void loadConnectionSettings();

    void saveConnectionSettings() const;

    QString buildWebSocketUrl() const;

    void connectToConfiguredServer();

    void disconnectFromServer();

    void scheduleReconnectToConfiguredServer();

    void updateConnectionControls(bool connected);

    void requestChannelList();

    void subscribeChannels(const QSet<ChannelKey> &channelKeys);

    void suspendRealtimeSubscription();

    void resumeRealtimeSubscription();

    void sendSubscribeCommand(const QSet<ChannelKey> &channelKeys) const;

    void sendUnsubscribeCommand() const;

    void clearAllData();

    void rebuildSubplots();

    void clearAllSubplots();

    void updateAllXAxes();

    void updateRingBufferCapacities();

    int currentRingBufferCapacity() const;

    void updateSampleRateComboText() const;

    void resendCurrentSubscription();

    void updateStatisticsWidget();

    void sendLongRecordConfig();

    void sendCommand(const QJsonObject &cmd);

    [[nodiscard]] QColor getChannelColor(const ChannelKey &key) const;

    void updateConnectionStatus(bool connected);

    void updateChannelCount();

    static double getTickStepForWindow(double timeWindowSec);

    static ChannelKey itemDataToChannelKey(const QVariant &data);

    static QVariant channelKeyToItemData(const ChannelKey &key);
};

#endif // REALTIMEMONITOR_H
