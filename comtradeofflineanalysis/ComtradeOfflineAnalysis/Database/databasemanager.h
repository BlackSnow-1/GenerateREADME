#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QList>
#include <QMap>


// 电流模拟量通道配置结构体
struct CurrentAnalogChannelConfig {
    int id = 0;
    int channelId;                 // 对应CurrentModuleChannelConfigTable的id
    QString channelName;           // 通道名称（从CurrentModuleChannelConfigTable读取）

    // 高越限配置
    double highLimitValue = 6.0;
    int highLimitEnabled = 1;      // 0-不投入，1-投入

    // 低越限配置
    double lowLimitValue = 0.1;
    int lowLimitEnabled = 0;       // 0-不投入，1-投入

    // 突变量配置
    double suddenChangeValue = 0.5;
    int suddenChangeEnabled = 1;   // 0-不投入，1-投入

    // 电流变差配置
    double currentDifferenceValue = 0.2;
    int currentDifferenceEnabled = 1;   // 0-不投入，1-投入

    bool operator==(const CurrentAnalogChannelConfig& other) const {
        return id == other.id &&
               channelId == other.channelId &&
               channelName == other.channelName &&
               highLimitValue == other.highLimitValue &&
               highLimitEnabled == other.highLimitEnabled &&
               lowLimitValue == other.lowLimitValue &&
               lowLimitEnabled == other.lowLimitEnabled &&
               suddenChangeValue == other.suddenChangeValue &&
               suddenChangeEnabled == other.suddenChangeEnabled &&
               currentDifferenceValue == other.currentDifferenceValue &&
               currentDifferenceEnabled == other.currentDifferenceEnabled;
    }
};

// 开关量通道配置结构体
struct DigitalChannelConfig {
    int id = 0;
    int channelId;                 // 对应DigitalModuleChannelConfigTable的id
    QString channelName;           // 通道名称（从DigitalModuleChannelConfigTable读取）

    int enabled = 1;               // 是否投入此判据，0-不投入，1-投入
    int triggerMode = 3;           // 触发方式：1:0变1触发, 2:1变0触发, 3:变化触发

    bool operator==(const DigitalChannelConfig& other) const {
        return id == other.id &&
               channelId == other.channelId &&
               channelName == other.channelName &&
               enabled == other.enabled &&
               triggerMode == other.triggerMode;
    }
};

// 电压模拟量通道配置结构体
struct VoltageAnalogChannelConfig {
    int id = 0;
    int channelId;                 // 对应VoltageModuleChannelConfigTable的id
    QString channelName;           // 通道名称（从VoltageModuleChannelConfigTable读取）

    // 高越限配置
    double highLimitValue = 120.0;
    int highLimitEnabled = 1;      // 0-不投入，1-投入

    // 低越限配置
    double lowLimitValue = 80.0;
    int lowLimitEnabled = 1;       // 0-不投入，1-投入

    // 突变量配置
    double suddenChangeValue = 0.1;
    int suddenChangeEnabled = 1;   // 0-不投入，1-投入

    // 2次谐波配置
    double harmonic2ndValue = 0.1;
    int harmonic2ndEnabled = 0;    // 0-不投入，1-投入

    // 3次谐波配置
    double harmonic3rdValue = 0.1;
    int harmonic3rdEnabled = 0;    // 0-不投入，1-投入

    // 5次谐波配置
    double harmonic5thValue = 0.1;
    int harmonic5thEnabled = 0;    // 0-不投入，1-投入

    // 7次谐波配置
    double harmonic7thValue = 0.1;
    int harmonic7thEnabled = 0;    // 0-不投入，1-投入

    bool operator==(const VoltageAnalogChannelConfig& other) const {
        return id == other.id &&
               channelId == other.channelId &&
               channelName == other.channelName &&
               highLimitValue == other.highLimitValue &&
               highLimitEnabled == other.highLimitEnabled &&
               lowLimitValue == other.lowLimitValue &&
               lowLimitEnabled == other.lowLimitEnabled &&
               suddenChangeValue == other.suddenChangeValue &&
               suddenChangeEnabled == other.suddenChangeEnabled &&
               harmonic2ndValue == other.harmonic2ndValue &&
               harmonic2ndEnabled == other.harmonic2ndEnabled &&
               harmonic3rdValue == other.harmonic3rdValue &&
               harmonic3rdEnabled == other.harmonic3rdEnabled &&
               harmonic5thValue == other.harmonic5thValue &&
               harmonic5thEnabled == other.harmonic5thEnabled &&
               harmonic7thValue == other.harmonic7thValue &&
               harmonic7thEnabled == other.harmonic7thEnabled;
    }
};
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

    // 电压模拟量通道配置相关方法
    bool createVoltageAnalogChannelConfigTable();
    bool saveVoltageAnalogChannelConfig(const VoltageAnalogChannelConfig& config);
    bool updateVoltageAnalogChannelConfig(const VoltageAnalogChannelConfig& config);
    bool deleteVoltageAnalogChannelConfig(int id);
    VoltageAnalogChannelConfig loadVoltageAnalogChannelConfig(int id);
    VoltageAnalogChannelConfig loadVoltageAnalogChannelConfigByChannelId(int channelId);
    QList<VoltageAnalogChannelConfig> getAllVoltageAnalogChannelConfigs();
    QList<VoltageAnalogChannelConfig> getVoltageAnalogChannelConfigsByTopic(const QString& topicName);

    // 电流模拟量通道配置相关方法
    bool createCurrentAnalogChannelConfigTable();
    bool saveCurrentAnalogChannelConfig(const CurrentAnalogChannelConfig& config);
    bool updateCurrentAnalogChannelConfig(const CurrentAnalogChannelConfig& config);
    bool deleteCurrentAnalogChannelConfig(int id);
    CurrentAnalogChannelConfig loadCurrentAnalogChannelConfig(int id);
    CurrentAnalogChannelConfig loadCurrentAnalogChannelConfigByChannelId(int channelId);
    QList<CurrentAnalogChannelConfig> getAllCurrentAnalogChannelConfigs();

    // 开关量通道配置相关方法
    bool createDigitalChannelConfigTable();
    bool saveDigitalChannelConfig(const DigitalChannelConfig& config);
    bool updateDigitalChannelConfig(const DigitalChannelConfig& config);
    bool deleteDigitalChannelConfig(int id);
    DigitalChannelConfig loadDigitalChannelConfig(int id);
    DigitalChannelConfig loadDigitalChannelConfigByChannelId(int channelId);
    QList<DigitalChannelConfig> getAllDigitalChannelConfigs();

   // 同步方法：从VoltageModuleChannelConfigTable初始化VoltageAnalogChannelConfigTable
    bool syncCurrentAnalogChannelsFromModuleConfig();
    bool syncDigitalChannelsFromModuleConfig();
    bool syncVoltageAnalogChannelsFromModuleConfig();


private:
    explicit DatabaseManager(QObject *parent = nullptr);
    static DatabaseManager* m_instance;
    QSqlDatabase m_database;
    bool m_initialized = false;
};

#endif // DATABASEMANAGER_H
