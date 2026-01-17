#ifndef CONFIGMODEL_H
#define CONFIGMODEL_H

#include <QObject>
#include <QString>

// 系统参数配置结构体
struct SystemConfigData
{
    int id = 1;
    QString configName = "默认配置";
    int abSegmentSamplingFreq = 4000;    // AB段采样频率(Hz)
    int aSectionRecordingTime = 1000;    // A段录波时间(ms)
    int bSectionRecordingTime = 9000;    // B段录波时间(ms)
    int steadyStateSamplingFreq = 200;   // 稳态采样频率(Hz)
    int steadyStateRecordingTime = 1000; // 稳态录波时间(ms)

    bool operator==(const SystemConfigData& other) const
    {
        return id == other.id &&
               configName == other.configName &&
               abSegmentSamplingFreq == other.abSegmentSamplingFreq &&
               aSectionRecordingTime == other.aSectionRecordingTime &&
               bSectionRecordingTime == other.bSectionRecordingTime &&
               steadyStateSamplingFreq == other.steadyStateSamplingFreq &&
               steadyStateRecordingTime == other.steadyStateRecordingTime;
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
