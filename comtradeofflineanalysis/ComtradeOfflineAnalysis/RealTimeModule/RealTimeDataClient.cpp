//
// Created by HP on 2026/8/11.
//
#include "RealTimeDataClient.h"
#include <QDebug>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>

#include "DataValueType.h"
#include "MonitorWidgets/MonitorDataType.h"
#include "Database/databasemanager.h"

// 匿名命名空间，封装解析协议用到的纯净工具函数
namespace {
    qint64 readTimestampUs(const QJsonObject &obj) {
        if (obj.contains("timestamp_us")) return obj.value("timestamp_us").toVariant().toLongLong();
        if (obj.contains("timestamp_ns")) return obj.value("timestamp_ns").toVariant().toLongLong() / 1000;
        if (obj.contains("first_timestamp_us")) return obj.value("first_timestamp_us").toVariant().toLongLong();
        if (obj.contains("firstTimestamp")) return obj.value("firstTimestamp").toVariant().toLongLong();
        if (obj.contains("t")) {
            const qint64 raw = obj.value("t").toVariant().toLongLong();
            if (raw > 100000000000000000LL) return raw / 1000;
            if (raw > 100000000000000LL) return raw;
            if (raw > 100000000000LL) return raw * 1000;
            return raw;
        }
        return 0;
    }

    bool hasTimestampField(const QJsonObject &obj) {
        return obj.contains("timestamp_us") || obj.contains("timestamp_ns") ||
               obj.contains("first_timestamp_us") || obj.contains("firstTimestamp") || obj.contains("t");
    }

    int readSampleRateField(const QJsonObject &obj) {
        const QStringList names = {
            "sample_rate", "sampleRate", "accepted_sample_rate", "actual_sample_rate",
            "confirmed_sample_rate", "effective_sample_rate", "server_sample_rate"
        };
        for (const QString &name: names) {
            if (obj.contains(name)) {
                const int value = obj.value(name).toInt();
                if (value > 0) return value;
            }
        }
        return 0;
    }

    qint64 readPacketSequence(const QJsonObject &obj) {
        const QStringList names = {"packet_seq", "packetSeq", "sequence", "seq", "packet_id", "packetId"};
        for (const QString &name: names) {
            if (obj.contains(name)) return obj.value(name).toVariant().toLongLong();
        }
        return -1;
    }

    QString normalizeChannelType(QString type) {
        if (type == "digital" || type == "Digital") return QStringLiteral("开关量");
        return type;
    }
}

RealTimeDataClient::RealTimeDataClient(QObject *parent) : QObject(parent) {
    qRegisterMetaType<ChannelInfo>("ChannelInfo");
    qRegisterMetaType<QList<ChannelInfo> >("QList<ChannelInfo>");

    m_rateTimer = new QTimer(this);
    connect(m_rateTimer, &QTimer::timeout, this, &RealTimeDataClient::onRateTimerTimeout);
}

RealTimeDataClient::~RealTimeDataClient() {
    disconnectFromServer();
}

void RealTimeDataClient::connectToServer(const QString &url, bool longRecordEnabled) {
    disconnectFromServer();

    m_longRecordEnabled = longRecordEnabled;
    m_isConnected = false;

    m_ws = new WebSocketManager(url, this);
    connect(m_ws, &WebSocketManager::connected, this, &RealTimeDataClient::onWsConnected);
    connect(m_ws, &WebSocketManager::disconnected, this, &RealTimeDataClient::onWsDisconnected);
    // connect(m_ws, &WebSocketManager::textMessageReceived, this, &RealTimeDataClient::onWsDataReceived);

    // 使用二进制序列
    connect(m_ws, &WebSocketManager::binaryMessageReceived, this, [this](const QByteArray &message) {

        // 1. 在收到的第一时间获取高精度时间戳 (毫秒或微秒)
        qint64 receiveTimeMs = QDateTime::currentMSecsSinceEpoch();

        // 2. 打印原始报文大小和接收时间戳（不管你的 JSON 格式怎么变，这里都能打印）
        qDebug() << "[WS原始接收] 收到数据包 | 时间戳:" << receiveTimeMs
                 << "ms | 字节大小:" << message.size() << "bytes";

        // 3. 继续走后面的业务解析
        onWsDataReceived(QString::fromUtf8(message));
    });

    connect(m_ws, &WebSocketManager::errorOccurred, this, [this](const QString &error) {
        qDebug() << "WebSocket error occurred:" << error;
    });

    m_ws->connectToServer();
}

void RealTimeDataClient::disconnectFromServer() {
    if (m_ws) {
        m_ws->disconnectFromServer();
        m_ws->deleteLater();
        m_ws = nullptr;
    }
    m_isConnected = false;
    m_rateTimer->stop();
    emit connectionStateChanged(false);
}

void RealTimeDataClient::sendCommand(const QJsonObject &cmd) {
    if (m_ws && m_isConnected) {
        m_ws->sendMessage(QJsonDocument(cmd).toJson(QJsonDocument::Compact));
    }
}

void RealTimeDataClient::setLongRecordEnabled(bool enabled) {
    m_longRecordEnabled = enabled;
    if (m_isConnected) {
        QJsonObject cmd{
            {"type", "long_record_config"},
            {"timestamp_ns", getCurrentTimeNs()},
            {"seq", ++m_seq},
            {"enabled", m_longRecordEnabled},
            {"long_record_enabled", m_longRecordEnabled}
        };
        sendCommand(cmd);
    }
}

void RealTimeDataClient::resetStatistics() {
    m_statistics.reset();
    m_lastTimestampByChannel.clear();
    m_lastPacketSequence = -1;
    m_detectedSampleRate = 0;
    m_effectiveSampleRate = effectiveSampleRate();
}

void RealTimeDataClient::subscribe(const QSet<ChannelKey> &channelKeys, int sampleRate,
                                   const QString &requestDataType, const QString &requestValueType) {
    m_sampleRate = sampleRate;
    if (!m_isConnected) return;

    if (channelKeys.isEmpty()) {
        unsubscribe();
        return;
    }

    QJsonObject cmd;
    cmd["type"] = "subscribe";
    cmd["timestamp_ns"] = getCurrentTimeNs();
    cmd["seq"] = ++m_seq;
    cmd["sample_rate"] = m_sampleRate;
    cmd["request_data_type"] = requestDataType;
    cmd["request_value_type"] = requestValueType;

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

void RealTimeDataClient::unsubscribe() {
    if (!m_isConnected) return;
    QJsonObject cmd{
        {"type", "unsubscribe"},
        {"timestamp_ns", getCurrentTimeNs()},
        {"seq", ++m_seq}
    };
    sendCommand(cmd);
}

void RealTimeDataClient::onWsConnected() {
    m_isConnected = true;
    m_seq = 0;
    m_rateTimer->start(1000);
    emit connectionStateChanged(true);

    // 发送握手
    QJsonObject handshake{
        {"type", "handshake"},
        {"timestamp_ns", getCurrentTimeNs()},
        {"seq", ++m_seq},
        {"client_id", "ComtradeOfflineAnalysis"},
        {"protocol_ver", 1},
        {"long_record_enabled", m_longRecordEnabled}
    };
    sendCommand(handshake);
}

void RealTimeDataClient::onWsDisconnected() {
    m_isConnected = false;
    m_rateTimer->stop();
    m_serverId.clear();
    m_serverSampleRate = 0;
    m_detectedSampleRate = 0;
    m_effectiveSampleRate = effectiveSampleRate();
    emit connectionStateChanged(false);
}

void RealTimeDataClient::onWsDataReceived(const QString &message) {
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8(), &error);
    if (doc.isNull()) {
        qDebug() << "JSON parse error:" << error.errorString() << "at offset" << error.offset;
    }

    // 2. 检查解析出来的内容是否真的是一个 JSON 对象
    if (doc.isObject()) {
        // 3. 转换为 QJsonObject
        const QJsonObject obj = doc.object();

        const QString type = obj.value("type").toString();

        if (type == "handshake_ack") processHandshakeAck(obj);
        else if (type == "channel_list") processChannelList(obj);
        else if (type == "subscribe_ack") processSubscribeAck(obj);
        else if (type == "error") emit errorOccurred(obj.value("message").toString());
        else {
            qDebug() << "Unknown message type:" << type << ", content:" << message;
        }
    } else if (doc.isArray()) {
        QJsonArray rootArray = doc.array();

        for (const QJsonValue &value: rootArray) {
            if (value.isObject()) {
                QJsonObject obj = value.toObject();

                // 判断接收到的数组的数据类型
                // 1. 解析 value_type (一次值/二次值)
                // const auto valueType = DataValueType::fromString(obj.value("value_type").toString().toStdString());

                // 2. 解析 data_type (采样值/有效值/相量等)，返回的是 std::optional
                const auto monitorTypeOpt =
                        MonitorDataType::fromEnglishString(obj.value("data_type").toString().toStdString());

                if (!monitorTypeOpt) {
                    qWarning() << "Unknown data_type:" << obj.value("data_type").toString();
                }

                // 3. 确保成功解析后再进入 switch
                switch (monitorTypeOpt.value()) {
                    case MonitorDataType::Sample:
                        processSample(obj);
                        break;
                    case MonitorDataType::RMS:
                        processRms(obj);
                        break;
                    case MonitorDataType::Phase:
                        processPhasor(obj);
                        break;
                    // 如果需要处理其他枚举，可以在下面继续添加 case
                    // case MonitorDataType::Power:
                    //     break;
                    default:
                        // 处理其他尚未实现具体 process 逻辑的类型
                        break;
                }
            } else {
                qDebug() << "数组中的元素不是对象，而是:" << value;
            }
        }


        // 如果需要处理数组，可以使用 doc.array()
    } else if (doc.isNull()) {
        qDebug() << "解析失败，内容为空。";
    }
}

void RealTimeDataClient::onRateTimerTimeout() {
    emit statisticsUpdated(m_statistics, m_pointsReceived, m_packetsReceived,
                           m_serverSampleRate, m_detectedSampleRate, m_effectiveSampleRate);
    m_pointsReceived = 0;
    m_packetsReceived = 0;
}

void RealTimeDataClient::processHandshakeAck(const QJsonObject &obj) {
    if (obj.value("status").toString() != "ok") {
        emit errorOccurred("Handshake failed: " + obj.value("message").toString("Unknown error"));
        return;
    }

    m_serverId = obj.value("server_id").toString();
    emit handshakeSuccessful(m_serverId, obj.value("protocol_ver").toInt());

    applyServerSampleRate(readSampleRateField(obj));
    processChannelList(obj); // handshake_ack 也包含 channels
}

void RealTimeDataClient::processChannelList(const QJsonObject &obj) {
    QJsonArray channelsArr = obj.value("channels").toArray();
    if (channelsArr.isEmpty()) return;

    QList<ChannelInfo> channels;
    QMap<QString, int> typeDisplayCounter;

    for (int i = 0; i < channelsArr.size(); ++i) {
        QJsonObject ch = channelsArr[i].toObject();
        ChannelInfo info;
        info.key.type = normalizeChannelType(ch.value("type").toString("电流"));
        info.key.id = ch.value("id").toInt();
        info.name = ch.value("name").toString();
        info.unit = ch.value("unit").toString();
        info.isDigital = (info.key.type == "开关量" || guessDigitalFromName(info.name));

        info.displayId = typeDisplayCounter.value(info.key.type, 0);
        typeDisplayCounter[info.key.type] = info.displayId + 1;

        channels.append(info);
    }

    emit channelListReceived(channels);
}

void RealTimeDataClient::processSubscribeAck(const QJsonObject &obj) {
    int confirmedSampleRate = readSampleRateField(obj);
    applyServerSampleRate(confirmedSampleRate);
}

void RealTimeDataClient::processSample(const QJsonObject &obj) {
    applyServerSampleRate(readSampleRateField(obj));

    QString typeStr = normalizeChannelType(obj.value("type").toString());
    if (typeStr == "sample")
        typeStr = normalizeChannelType(
            obj.value("channel_type").toString(obj.value("data_type").toString()));

    ChannelKey key{typeStr, obj.contains("channel_id") ? obj.value("channel_id").toInt() : obj.value("id").toInt()};
    QJsonArray samples = obj.value("samples").toArray();

    bool generatedTimestamps = false;
    bool hasExplicitTimestamp = false;

    // 如果是 values 简写模式，补齐为标准 samples
    if (samples.isEmpty() && obj.contains("values")) {
        QJsonArray values = obj.value("values").toArray();
        qint64 firstTimestampUs = readTimestampUs(obj);
        int frameSampleRate = qMax(readSampleRateField(obj),
                                   m_serverSampleRate > 0 ? m_serverSampleRate : m_sampleRate);
        double intervalUs = frameSampleRate > 0 ? 1000000.0 / frameSampleRate : 0.0;
        hasExplicitTimestamp = firstTimestampUs > 0 && hasTimestampField(obj);
        generatedTimestamps = true;

        for (int i = 0; i < values.size(); ++i) {
            QJsonObject s;
            s["timestamp_us"] = static_cast<double>(firstTimestampUs + qRound64(intervalUs * i));
            s["value"] = values[i].toDouble();
            samples.append(s);
        }
    }

    if (samples.isEmpty()) return;

    QVector<qint64> times;
    QVector<double> vals;
    times.reserve(samples.size());
    vals.reserve(samples.size());

    qint64 newestTimestampUs = 0;

    for (int i = 0; i < samples.size(); ++i) {
        QJsonObject s = samples[i].toObject();
        qint64 ts = readTimestampUs(s);
        if (ts <= 0) continue;

        times.append(ts);
        vals.append(s.contains("value") ? s.value("value").toDouble() : s.value("v").toDouble());

        recordSampleStatistics(key, ts, !generatedTimestamps && hasExplicitTimestamp && hasTimestampField(s));
        newestTimestampUs = qMax(newestTimestampUs, ts);
    }

    m_pointsReceived += times.size();
    m_packetsReceived++;
    recordPacketStatistics(obj, times.size(), newestTimestampUs, hasExplicitTimestamp);

    // 把纯净的数据发射给 UI
    if (!times.isEmpty()) {
        emit waveformDataParsed(key, times, vals);
    }
}

void RealTimeDataClient::processRms(const QJsonObject &obj) {
    qint64 timestampUs = readTimestampUs(obj);
    QJsonArray values = obj.value("values").toArray();
    if (values.isEmpty() || timestampUs <= 0) return;

    for (int i = 0; i < values.size(); ++i) {
        QJsonObject val = values[i].toObject();
        ChannelKey key{normalizeChannelType(val.value("type").toString()), val.value("id").toInt()};

        QVector<qint64> times = {timestampUs};
        QVector<double> vals = {val.value("rms").toDouble()};

        // 发射 RMS 数据信号
        emit rmsDataParsed(key, times, vals);
    }
}

void RealTimeDataClient::processPhasor(const QJsonObject &obj) {
    // 获取采样值对象
    QJsonArray values = obj.value("samples").toArray();
    if (values.isEmpty()) {
        qDebug() << "Phasor data received but 'samples' array is empty.";
        return;
    }


    const auto typeStr = obj.value("type").toString(); // 类型字段
    auto type = (typeStr == "电流" || typeStr == "current") ? PhasorType::Current : PhasorType::Voltage;

    const auto channelId = obj.value("channel_id").toInt();

    QString phaseFlag; // 查询数据库或其他数据源以获取通道的单位和其他信息
    QString channelName;
    if (type == PhasorType::Current) {
        const auto currentObject = DatabaseManager::instance()->loadCurrentModuleChannelConfig(channelId);
        phaseFlag = currentObject.phase.toUpper();
        channelName = currentObject.channelName;
    } else {
        const auto voltageObject = DatabaseManager::instance()->loadVoltageModuleChannelConfig(channelId);
        phaseFlag = voltageObject.phase.toUpper();
        channelName = voltageObject.channelName;
    }

    QVector<PhasorItemData> phasors;
    QVector<PhasorItemData> sequences;
    double maxAmplitude = 0.0; // 在 processPhasor 的循环里顺便找最大值
    for (int i = 0; i < values.size(); ++i) {
        QJsonObject val = values[i].toObject();
        PhasorItemData item;

        item.name = channelName; // 通道名称
        item.type = type; // 标识当前点的类型
        item.angle = val.value("angle").toDouble(); // 相角
        item.rms = val.value("amplitude").toDouble(); // 幅值

        // 维护最大幅值
        if (item.rms > maxAmplitude) {
            maxAmplitude = item.rms;
        }


        if (phaseFlag.contains("A") || item.name.contains("A")) {
            item.color = Qt::yellow;
        } else if (phaseFlag.contains("B") || item.name.contains("B")) {
            item.color = Qt::green;
        } else if (phaseFlag.contains("C") || item.name.contains("C")) {
            item.color = Qt::red;
        } else {
            item.color = Qt::gray; // 默认或者未分配相别的颜色
        }

        // TODO : 支持序分量相关内容处理
        phasors.append(item);
    }

    // 发射相量数据信号 (携带组装好的数据)
    double finalMaxMag = (maxAmplitude == 0 ? 5.0 : maxAmplitude) * 1.1;
    emit phasorDataParsed(phasors, sequences, finalMaxMag);
}

// ---------------- 辅助函数实现 ----------------

qint64 RealTimeDataClient::getCurrentTimeNs() const {
    return QDateTime::currentDateTime().toMSecsSinceEpoch() * 1000000;
}

int RealTimeDataClient::guessDigitalFromName(const QString &name) const {
    QString lower = name.toLower();
    return (lower.contains("digital") || lower.contains("di") || lower.contains("do") ||
            lower.contains("开关") || lower.contains("状态") || lower.contains("bool"))
               ? 1
               : 0;
}

void RealTimeDataClient::applyServerSampleRate(int sampleRate) {
    if (sampleRate > 0 && sampleRate != m_serverSampleRate) {
        m_serverSampleRate = sampleRate;
        m_effectiveSampleRate = effectiveSampleRate();
    }
}

int RealTimeDataClient::detectedSampleRate() const {
    if (m_statistics.intervalCount <= 0 || m_statistics.intervalSumUs <= 0.0) return 0;
    double avgIntervalUs = m_statistics.intervalSumUs / m_statistics.intervalCount;
    return avgIntervalUs > 0.0 ? qMax(1, static_cast<int>(qRound(1000000.0 / avgIntervalUs))) : 0;
}

int RealTimeDataClient::effectiveSampleRate() const {
    return qMax(m_sampleRate, qMax(m_serverSampleRate, m_detectedSampleRate));
}

void RealTimeDataClient::recordPacketStatistics(const QJsonObject &obj, int sampleCount, qint64 newestTimestampUs,
                                                bool hasExplicitTimestamp) {
    if (sampleCount <= 0) return;

    m_statistics.packetCount++;
    m_statistics.lastPacketSampleCount = sampleCount;
    m_statistics.maxPacketSampleCount = qMax(m_statistics.maxPacketSampleCount, sampleCount);
    m_statistics.packetSampleCountSum += sampleCount;

    qint64 sequence = readPacketSequence(obj);
    if (sequence >= 0) {
        if (m_lastPacketSequence >= 0) {
            if (sequence <= m_lastPacketSequence) m_statistics.outOfOrderPackets++;
            else if (sequence > m_lastPacketSequence + 1)
                m_statistics.droppedPackets += sequence - m_lastPacketSequence - 1;
        }
        m_lastPacketSequence = sequence;
    }

    if (hasExplicitTimestamp && newestTimestampUs > 0) {
        double latencyMs = (QDateTime::currentMSecsSinceEpoch() * 1000.0 - newestTimestampUs) / 1000.0;
        if (latencyMs >= 0.0) {
            m_statistics.latencyCount++;
            m_statistics.lastLatencyMs = latencyMs;
            m_statistics.latencySumMs += latencyMs;
            if (latencyMs > m_statistics.maxLatencyMs) m_statistics.maxLatencyMs = latencyMs;
        }
    }
}

void RealTimeDataClient::recordSampleStatistics(const ChannelKey &key, qint64 timestampUs, bool hasExplicitTimestamp) {
    m_statistics.receivedPoints++;
    hasExplicitTimestamp ? m_statistics.serverTimestampPoints++ : m_statistics.estimatedTimestampPoints++;

    if (m_lastTimestampByChannel.contains(key)) {
        qint64 deltaUs = timestampUs - m_lastTimestampByChannel.value(key);
        if (deltaUs <= 0) {
            m_statistics.outOfOrderPoints++;
            if (deltaUs < 0) m_statistics.timeRollbackPoints++;
        } else {
            double expectedUs = m_effectiveSampleRate > 0 ? 1000000.0 / m_effectiveSampleRate : 0.0;
            m_statistics.intervalCount++;
            m_statistics.intervalSumUs += deltaUs;
            if (m_statistics.minIntervalUs == 0.0 || deltaUs < m_statistics.minIntervalUs)
                m_statistics.minIntervalUs = deltaUs;
            if (deltaUs > m_statistics.maxIntervalUs) m_statistics.maxIntervalUs = deltaUs;
            if (expectedUs > 0.0 && deltaUs > expectedUs * 1.5) {
                m_statistics.droppedPoints += qMax<qint64>(0, qRound(deltaUs / expectedUs) - 1);
            }

            int detected = detectedSampleRate();
            if (detected > m_detectedSampleRate) {
                m_detectedSampleRate = detected;
                m_effectiveSampleRate = effectiveSampleRate();
            }
        }
    }
    m_lastTimestampByChannel[key] = timestampUs;
}
