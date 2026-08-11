#pragma once

#include <QObject>
#include <QTimer>
#include <QList>
#include <QMap>


#include "ChannelKey.h"
#include "MonitorWidgets/PhasorMonitorWidget/PhasorItemData.h"
#include "DataStatisticsWidget/DataStatisticsWidget.h"
#include "../WebsocketManager/websocketmanager.h"

// 独立出来的通道信息结构体
struct ChannelInfo {
    ChannelKey key; // 唯一标识（type + id）
    int displayId{}; // 显示用 ID（同 type 下的序号）
    QString name; // 通道名称
    QString unit; // 单位
    bool isDigital{}; // 是否为开关量

    // 显式声明默认构造函数、拷贝构造函数和析构函数
    ChannelInfo() = default;

    ChannelInfo(const ChannelInfo &) = default;

    ~ChannelInfo() = default;
};

// 宏必须在全局作用域（namespace 外），同时注册单个类型和 QList 容器类型
Q_DECLARE_METATYPE(ChannelInfo)
Q_DECLARE_METATYPE(QList<ChannelInfo>) // 修复信号中 QList<ChannelInfo> 的识别问题


class RealTimeDataClient : public QObject {
    Q_OBJECT

public:
    explicit RealTimeDataClient(QObject *parent = nullptr);

    ~RealTimeDataClient() override;

    // --- 控制接口 ---
    void connectToServer(const QString &url, bool longRecordEnabled);

    void disconnectFromServer();

    void sendCommand(const QJsonObject &cmd);

    // 发送订阅指令，附带所需的数据格式 (requestDataType 可为 "sample", "rms", "phasor")
    void subscribe(const QSet<ChannelKey> &channelKeys, int sampleRate, const QString &requestDataType,
                   const QString &requestValueType);

    void unsubscribe();

    void setLongRecordEnabled(bool enabled);

    void resetStatistics();

    // --- 状态获取接口 ---
    [[nodiscard]] bool isConnected() const { return m_isConnected; }
    [[nodiscard]] int getDetectedSampleRate() const { return m_detectedSampleRate; }
    [[nodiscard]] int getServerSampleRate() const { return m_serverSampleRate; }
    [[nodiscard]] int getEffectiveSampleRate() const { return m_effectiveSampleRate; }

signals:
    // --- 网络状态信号 ---
    void connectionStateChanged(bool connected);

    void errorOccurred(const QString &error);

    // --- 协议配置与通道信号 ---
    void handshakeSuccessful(const QString &serverId, int protocolVer);

    void channelListReceived(const QList<ChannelInfo> &channels);

    // --- 核心业务数据信号 (UI 监听这些来写入缓存) ---
    // 1. 采样值到达 (波形数据)
    void waveformDataParsed(const ChannelKey &key, const QVector<qint64> &timestampsUs, const QVector<double> &values);

    // 2. 有效值到达 (RMS波形数据)
    void rmsDataParsed(const ChannelKey &key, const QVector<qint64> &timestampsUs, const QVector<double> &values);

    // 3. 相量数据到达
    void phasorDataParsed(const QVector<PhasorItemData> &phasors, const QVector<PhasorItemData> &sequences,
                          double maxMagnitude);

    // --- 统计数据刷新信号 ---
    void statisticsUpdated(const DataStatistics &stats, int pointsPerSecond, int packetsPerSecond,
                           int serverSampleRate, int detectedSampleRate, int effectiveSampleRate);

private slots:
    void onWsConnected();

    void onWsDisconnected();

    void onWsDataReceived(const QString &message);

    void onRateTimerTimeout();

private:
    // JSON 解析子函数
    void processHandshakeAck(const QJsonObject &obj);

    void processChannelList(const QJsonObject &obj);

    void processSubscribeAck(const QJsonObject &obj);

    void processSample(const QJsonObject &obj);

    void processRms(const QJsonObject &obj);

    void processPhasor(const QJsonObject &obj);

    // 辅助工具与统计
    [[nodiscard]] qint64 getCurrentTimeNs() const;

    void recordPacketStatistics(const QJsonObject &obj, int sampleCount, qint64 newestTimestampUs,
                                bool hasExplicitTimestamp);

    void recordSampleStatistics(const ChannelKey &key, qint64 timestampUs, bool hasExplicitTimestamp);

    void applyServerSampleRate(int sampleRate);

    [[nodiscard]] int detectedSampleRate() const;

    [[nodiscard]] int effectiveSampleRate() const;

    [[nodiscard]] int guessDigitalFromName(const QString &name) const;

private:
    WebSocketManager *m_ws = nullptr;

    // 连接状态
    bool m_isConnected = false;
    bool m_longRecordEnabled = true;
    QString m_serverId;
    int m_seq = 0;
    int m_sampleRate = 256;

    // 采样率统计
    int m_serverSampleRate = 0;
    int m_detectedSampleRate = 0;
    int m_effectiveSampleRate = 256;

    // 数据流统计
    DataStatistics m_statistics;
    QMap<ChannelKey, qint64> m_lastTimestampByChannel;
    qint64 m_lastPacketSequence = -1;
    qint64 m_latestTimestampUs = 0;

    int m_pointsReceived = 0;
    int m_packetsReceived = 0;

    QTimer *m_rateTimer = nullptr;
};
