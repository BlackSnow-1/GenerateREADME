#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QList>
#include <QMap>
// Kafka电流模块通道配置结构体
struct CurrentModuleChannelConfig {
    int id = 0;
    QString channelName;
    QString channelType = "电流";
    QString phase;
    QString kafkaTopicName;
    int kafkaChannelNumber = 0;
    double conversionCoefficient = 1.0;

    bool operator==(const CurrentModuleChannelConfig& other) const {
        return id == other.id &&
               channelName == other.channelName &&
               channelType == other.channelType &&
               phase == other.phase &&
               kafkaTopicName == other.kafkaTopicName &&
               kafkaChannelNumber == other.kafkaChannelNumber &&
               conversionCoefficient == other.conversionCoefficient;
    }
};
// Kafka电压模块通道配置结构体
struct VoltageModuleChannelConfig {
    int id = 0;
    QString channelName;
    QString channelType = "电压";
    QString phase;
    QString kafkaTopicName;
    int kafkaChannelNumber = 0;
    double conversionCoefficient = 1.0;

    bool operator==(const VoltageModuleChannelConfig& other) const {
        return id == other.id &&
               channelName == other.channelName &&
               channelType == other.channelType &&
               phase == other.phase &&
               kafkaTopicName == other.kafkaTopicName &&
               kafkaChannelNumber == other.kafkaChannelNumber &&
               conversionCoefficient == other.conversionCoefficient;
    }
};

// Kafka开关量模块通道配置结构体
struct DigitalModuleChannelConfig {
    int id = 0;
    QString channelName;
    QString channelType = "开关量";
    QString phase;
    QString kafkaTopicName;
    int kafkaChannelNumber = 0;

    bool operator==(const DigitalModuleChannelConfig& other) const {
        return id == other.id &&
               channelName == other.channelName &&
               channelType == other.channelType &&
               phase == other.phase &&
               kafkaTopicName == other.kafkaTopicName &&
               kafkaChannelNumber == other.kafkaChannelNumber;
    }
};
class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    static DatabaseManager* instance();
    bool initialize(const QString& dbPath = "fault_recorder.db");
    bool isInitialized() const { return m_initialized; }

    // Kafka配置表操作
    bool createKafkaConfigTable();
    bool saveKafkaConfig(const QVariantMap& config);
    QVariantMap loadKafkaConfig(int id = 1);
    QList<QVariantMap> getAllKafkaConfigs();
    bool deleteKafkaConfig(int id);


    bool createSystemParameterConfigTable();
    bool saveSystemParameterConfig(const QVariantMap& config);
    QVariantMap loadSystemParameterConfig(int id = 1);
    QList<QVariantMap> getAllSystemParameterConfigs();
    bool deleteSystemParameterConfig(int id);

    // Kafka电流模块通道配置相关方法
    bool createCurrentModuleChannelConfigTable();
    bool saveCurrentModuleChannelConfig(const CurrentModuleChannelConfig& config);
    bool updateCurrentModuleChannelConfig(const CurrentModuleChannelConfig& config);
    bool deleteCurrentModuleChannelConfig(int id);
    CurrentModuleChannelConfig loadCurrentModuleChannelConfig(int id);
    QList<CurrentModuleChannelConfig> getAllCurrentModuleChannelConfigs();
    QList<CurrentModuleChannelConfig> getCurrentModuleChannelConfigsByTopic(const QString& topicName);

    // Kafka电压模块通道配置相关方法
    bool createVoltageModuleChannelConfigTable();
    bool saveVoltageModuleChannelConfig(const VoltageModuleChannelConfig& config);
    bool updateVoltageModuleChannelConfig(const VoltageModuleChannelConfig& config);
    bool deleteVoltageModuleChannelConfig(int id);
    VoltageModuleChannelConfig loadVoltageModuleChannelConfig(int id);
    QList<VoltageModuleChannelConfig> getAllVoltageModuleChannelConfigs();
    QList<VoltageModuleChannelConfig> getVoltageModuleChannelConfigsByTopic(const QString& topicName);

    // Kafka开关量模块通道配置相关方法
    bool createDigitalModuleChannelConfigTable();
    bool saveDigitalModuleChannelConfig(const DigitalModuleChannelConfig& config);
    bool updateDigitalModuleChannelConfig(const DigitalModuleChannelConfig& config);
    bool deleteDigitalModuleChannelConfig(int id);
    DigitalModuleChannelConfig loadDigitalModuleChannelConfig(int id);
    QList<DigitalModuleChannelConfig> getAllDigitalModuleChannelConfigs();
    QList<DigitalModuleChannelConfig> getDigitalModuleChannelConfigsByTopic(const QString& topicName);


private:
    explicit DatabaseManager(QObject *parent = nullptr);
    static DatabaseManager* m_instance;
    QSqlDatabase m_database;
    bool m_initialized = false;
};

#endif // DATABASEMANAGER_H
