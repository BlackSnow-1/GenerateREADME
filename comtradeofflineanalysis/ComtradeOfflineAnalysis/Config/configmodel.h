#ifndef CONFIGMODEL_H
#define CONFIGMODEL_H

#include <QObject>
#include <QString>

// 系统参数配置结构体
struct SystemConfigData
{
    int id = 1;
    QString configName = "默认配置";
    int ABSegmentSamplingFrequency = 12800;    // AB段采样频率(Hz)
    int ASectionRecordingTime = 100;          // A段录波时间(ms)
    int BSectionRecordingTime = 1000;         // B段录波时间(ms)
    int SteadyStateSamplingFrequency = 12800; // 稳态采样频率(Hz)
    int SteadyStateRecordingTime = 168;       // 稳态录波时间(h)
    QString comtradeFilePath = "";            // 录波文件存储路径，为空表示使用可执行文件所在目录

    bool operator==(const SystemConfigData& other) const
    {
        return id == other.id &&
               configName == other.configName &&
               ABSegmentSamplingFrequency == other.ABSegmentSamplingFrequency &&
               ASectionRecordingTime == other.ASectionRecordingTime &&
               BSectionRecordingTime == other.BSectionRecordingTime &&
               SteadyStateSamplingFrequency == other.SteadyStateSamplingFrequency &&
               SteadyStateRecordingTime == other.SteadyStateRecordingTime &&
               comtradeFilePath == other.comtradeFilePath;
    }

    bool operator!=(const SystemConfigData& other) const
    {
        return !(*this == other);
    }
};
// Kafka配置结构体
struct KafkaConfigData
{
    int id = 1;
    QString configName = "默认Kafka配置";
    QString URL = "192.168.1.1:9094";  // Kafka服务器地址和端口

    bool operator==(const KafkaConfigData& other) const
    {
        return id == other.id &&
               configName == other.configName &&
               URL == other.URL;
    }

    bool operator!=(const KafkaConfigData& other) const
    {
        return !(*this == other);
    }
};

class ConfigModel : public QObject
{
    Q_OBJECT

    Q_PROPERTY(SystemConfigData systemConfig READ systemConfig WRITE setSystemConfig NOTIFY systemConfigChanged)
    Q_PROPERTY(KafkaConfigData kafkaConfig READ kafkaConfig WRITE setKafkaConfig NOTIFY kafkaConfigChanged)
public:
    explicit ConfigModel(QObject *parent = nullptr);

    SystemConfigData systemConfig() const;
    void setSystemConfig(const SystemConfigData& config);
    bool loadSystemConfig(int id = 1);
    bool saveSystemConfig();

    KafkaConfigData kafkaConfig() const;
    void setKafkaConfig(const KafkaConfigData& config);
    bool loadKafkaConfig(int id = 1);
    bool saveKafkaConfig();

signals:
    void systemConfigChanged();
    void kafkaConfigChanged();

private:
    SystemConfigData m_systemConfig;
    KafkaConfigData m_kafkaConfig;
};

#endif // CONFIGMODEL_H
