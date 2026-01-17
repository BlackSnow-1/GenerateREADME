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

    bool operator==(const SystemConfigData& other) const
    {
        return id == other.id &&
               configName == other.configName &&
               ABSegmentSamplingFrequency == other.ABSegmentSamplingFrequency &&
               ASectionRecordingTime == other.ASectionRecordingTime &&
               BSectionRecordingTime == other.BSectionRecordingTime &&
               SteadyStateSamplingFrequency == other.SteadyStateSamplingFrequency &&
               SteadyStateRecordingTime == other.SteadyStateRecordingTime;
    }

    bool operator!=(const SystemConfigData& other) const
    {
        return !(*this == other);
    }
};

class ConfigModel : public QObject
{
    Q_OBJECT

    Q_PROPERTY(SystemConfigData systemConfig READ systemConfig WRITE setSystemConfig NOTIFY systemConfigChanged)

public:
    explicit ConfigModel(QObject *parent = nullptr);

    SystemConfigData systemConfig() const;
    void setSystemConfig(const SystemConfigData& config);

    bool loadSystemConfig(int id = 1);
    bool saveSystemConfig();

signals:
    void systemConfigChanged();

private:
    SystemConfigData m_systemConfig;
};

#endif // CONFIGMODEL_H
