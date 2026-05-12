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
KafkaConfigData ConfigModel::kafkaConfig() const
{
    return m_kafkaConfig;
}

void ConfigModel::setKafkaConfig(const KafkaConfigData& config)
{
    if (m_kafkaConfig != config) {
        m_kafkaConfig = config;
        emit kafkaConfigChanged();
    }
}
bool ConfigModel::loadSystemConfig(int id)
{
    QVariantMap data = DatabaseManager::instance()->loadSystemParameterConfig(id);

    if (data.isEmpty()) {
        qDebug() << "Failed to load system config with id:" << id;
        return false;
    }

    SystemConfigData config;
    config.id = data["id"].toInt();
    config.configName = data["config_name"].toString();
    config.ABSegmentSamplingFrequency = data["ABSegmentSamplingFrequency"].toInt();
    config.ASectionRecordingTime = data["ASectionRecordingTime"].toInt();
    config.BSectionRecordingTime = data["BSectionRecordingTime"].toInt();
    config.SteadyStateSamplingFrequency = data["SteadyStateSamplingFrequency"].toInt();
    config.SteadyStateRecordingTime = data["SteadyStateRecordingTime"].toInt();
    config.comtradeFilePath = data["comtradeFilePath"].toString();

    setSystemConfig(config);
    return true;
}

bool ConfigModel::saveSystemConfig()
{
    QVariantMap data;
    data["id"] = m_systemConfig.id;
    data["config_name"] = m_systemConfig.configName;
    data["ABSegmentSamplingFrequency"] = m_systemConfig.ABSegmentSamplingFrequency;
    data["ASectionRecordingTime"] = m_systemConfig.ASectionRecordingTime;
    data["BSectionRecordingTime"] = m_systemConfig.BSectionRecordingTime;
    data["SteadyStateSamplingFrequency"] = m_systemConfig.SteadyStateSamplingFrequency;
    data["SteadyStateRecordingTime"] = m_systemConfig.SteadyStateRecordingTime;
    data["comtradeFilePath"] = m_systemConfig.comtradeFilePath;

    bool success = DatabaseManager::instance()->saveSystemParameterConfig(data);

    if (success) {
        // 更新ID（如果是新增配置）
        if (m_systemConfig.id <= 0) {
            QList<QVariantMap> configs = DatabaseManager::instance()->getAllSystemParameterConfigs();
            if (!configs.isEmpty()) {
                m_systemConfig.id = configs.last()["id"].toInt();
            }
        }
        qDebug() << "System configuration saved successfully";
    } else {
        qDebug() << "Failed to save system configuration";
    }

    return success;
}

bool ConfigModel::loadKafkaConfig(int id)
{
    QVariantMap data = DatabaseManager::instance()->loadKafkaConfig(id);

    if (data.isEmpty()) {
        qDebug() << "Failed to load Kafka config with id:" << id;
        return false;
    }

    KafkaConfigData config;
    config.id = data["id"].toInt();
    config.configName = data["config_name"].toString();
    config.URL = data["URL"].toString();

    setKafkaConfig(config);
    return true;
}

bool ConfigModel::saveKafkaConfig()
{
    QVariantMap data;
    data["id"] = m_kafkaConfig.id;
    data["config_name"] = m_kafkaConfig.configName;
    data["URL"] = m_kafkaConfig.URL;

    bool success = DatabaseManager::instance()->saveKafkaConfig(data);

    if (success) {
        // 更新ID（如果是新增配置）
        if (m_kafkaConfig.id <= 0) {
            QList<QVariantMap> configs = DatabaseManager::instance()->getAllKafkaConfigs();
            if (!configs.isEmpty()) {
                m_kafkaConfig.id = configs.last()["id"].toInt();
            }
        }
        qDebug() << "Kafka configuration saved successfully";
    } else {
        qDebug() << "Failed to save Kafka configuration";
    }

    return success;
}
