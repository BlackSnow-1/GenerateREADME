#include "configmodel.h"
#include "../Database/databasemanager.h"
#include <QDebug>

ConfigModel::ConfigModel(QObject *parent) : QObject(parent)
{
}

SystemConfigData ConfigModel::systemConfig() const
{
    return m_systemConfig;
}

void ConfigModel::setSystemConfig(const SystemConfigData& config)
{
    if (m_systemConfig != config) {
        m_systemConfig = config;
        emit systemConfigChanged();
    }
}

bool ConfigModel::loadSystemConfig(int id)
{
    QVariantMap data = DatabaseManager::instance()->loadFaultRecorderConfig(id);

    if (data.isEmpty()) {
        qDebug() << "Failed to load system config with id:" << id;
        return false;
    }

    SystemConfigData config;
    config.id = data["id"].toInt();
    config.configName = data["config_name"].toString();
    config.abSegmentSamplingFreq = data["ab_segment_sampling_freq"].toInt();
    config.aSectionRecordingTime = data["a_section_recording_time"].toInt();
    config.bSectionRecordingTime = data["b_section_recording_time"].toInt();
    config.steadyStateSamplingFreq = data["steady_state_sampling_freq"].toInt();
    config.steadyStateRecordingTime = data["steady_state_recording_time"].toInt();

    setSystemConfig(config);
    return true;
}

bool ConfigModel::saveSystemConfig()
{
    QVariantMap data;
    data["id"] = m_systemConfig.id;
    data["config_name"] = m_systemConfig.configName;
    data["ab_segment_sampling_freq"] = m_systemConfig.abSegmentSamplingFreq;
    data["a_section_recording_time"] = m_systemConfig.aSectionRecordingTime;
    data["b_section_recording_time"] = m_systemConfig.bSectionRecordingTime;
    data["steady_state_sampling_freq"] = m_systemConfig.steadyStateSamplingFreq;
    data["steady_state_recording_time"] = m_systemConfig.steadyStateRecordingTime;

    bool success = DatabaseManager::instance()->saveFaultRecorderConfig(data);

    if (success) {
        // 更新ID（如果是新增配置）
        if (m_systemConfig.id <= 0) {
            QList<QVariantMap> configs = DatabaseManager::instance()->getAllFaultRecorderConfigs();
            if (!configs.isEmpty()) {
                m_systemConfig.id = configs.last()["id"].toInt();
            }
        }
    }

    return success;
}
