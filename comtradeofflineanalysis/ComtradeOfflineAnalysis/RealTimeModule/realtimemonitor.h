#ifndef REALTIMEMONITOR_H
#define REALTIMEMONITOR_H

#include <QWidget>
#include <QVBoxLayout>
#include <QPointer>
#include <QToolBar>
#include <QStatusBar>
#include <QListWidget>
#include <QPushButton>
#include <QDialog>
#include <QLabel>
#include <QAction>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QStackedWidget>

#include "ChannelKey.h"
#include "DataDisplayMode.h"
#include "DataValueType.h"
#include "DataStatisticsWidget/DataStatisticsWidget.h"
#include "MonitorWidgets/PhasorMonitorWidget/PhasorMonitorWidget.h"
#include "Utils/RealtimeRingBuffer.h"
#include "RealTimeDataClient.h"
#include "MonitorWidgets/WaveformPlotWidget/WaveformPlotWidget.h" // 确保路径正确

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
    void onClientPhasorDataParsed(const QVector<PhasorItemData> &phasors, const QVector<PhasorItemData> &seqs, double maxMag);
    void onClientStatisticsUpdated(const DataStatistics &stats, int pointsPerSec, int packetsPerSec,
                                   int serverSampleRate, int detectedSampleRate, int effectiveSampleRate);
    void onVisibleChannelsChanged(const QSet<ChannelKey>& visibleKeys);
private:
    // UI 组件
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
    QTimer *m_connectionRestartTimer{};
    QComboBox *m_monitorDataTypeCombo = nullptr;
    QStackedWidget *m_rightStackedWidget = nullptr;
    PhasorMonitorWidget *m_phasorWidget = nullptr;
    WaveformPlotWidget *m_waveformWidget = nullptr; // 独家接管波形展示

    // 核心数据客户端
    RealTimeDataClient *m_dataClient = nullptr;

    // 数据类型切换
    DataDisplayMode m_dataDisplayMode = DataDisplayMode::SampleValue;
    DataValueType m_dataType = DataValueType::Primary;

    // 通道信息
    QList<ChannelInfo> m_channels;
    QMap<ChannelKey, int> m_channelKeyToIndex;
    QSet<ChannelKey> m_subscribedChannels;
    // QSet<ChannelKey> m_suspendedSubscribedChannels;
    QSet<ChannelKey> m_activeServerSubscription;  // 【你需要新增的】：记录当前真正发给服务端的通道

    // --- 数据缓冲区 ---
    QMutex m_bufferMutex;
    QMap<ChannelKey, RealtimeRingBuffer> m_dataBuffer;    // 采样波形缓冲
    QMap<ChannelKey, RealtimeRingBuffer> m_rmsDataBuffer; // 有效值波形缓冲
    QSet<ChannelKey> m_dirtyChannels;                     // 标记需要重绘的通道

    QVector<PhasorItemData> m_latestPhasors;   // 相量快照缓冲
    QVector<PhasorItemData> m_latestSequences; // 序量快照缓冲
    double m_latestPhasorMaxMagnitude = 5.0;
    bool m_phasorDirty = false;

    // 绘图时间状态
    QTimer *m_plotTimer{};
    double m_maxTime{};
    qint64 m_latestTimestampUs{};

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
    void updateRingBufferCapacities();
    [[nodiscard]] int currentRingBufferCapacity() const;
    void updateSampleRateComboText() const;
    void resendCurrentSubscription();
    void updateStatisticsWidget();
    void sendLongRecordConfig();
    void sendCommand(const QJsonObject &cmd);
    void updateConnectionStatus(bool connected);
    void updateChannelCount();

    static ChannelKey itemDataToChannelKey(const QVariant &data);
    static QVariant channelKeyToItemData(const ChannelKey &key);
};

#endif // REALTIMEMONITOR_H