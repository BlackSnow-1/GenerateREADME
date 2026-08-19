#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QVariant>
#include <QList>
#include <QMap>

// 电流模拟量通道配置结构体
struct CurrentAnalogChannelConfig {
    int id = 0;
    int channelId;                 // 对应CurrentModuleChannelConfigTable的id
    QString channelName;           // 通道名称（从CurrentModuleChannelConfigTable读取）
    QString phase;                 // 相别（从模块配置同步）

    double highLimitValue = 6.0;
    int highLimitEnabled = 0;     // 默认不启用
    double lowLimitValue = 0.1;
    int lowLimitEnabled = 0;      // 默认不启用
    double suddenChangeValue = 0.5;
    int suddenChangeEnabled = 0;  // 默认不启用
    double currentDifferenceValue = 0.2;
    int currentDifferenceEnabled = 0;  // 默认不启用

    bool operator==(const CurrentAnalogChannelConfig& other) const;
};

// 开关量通道配置结构体
struct DigitalChannelConfig {
    int id = 0;
    int channelId;                 // 对应DigitalModuleChannelConfigTable的id
    QString channelName;           // 通道名称（从DigitalModuleChannelConfigTable读取）

    int enabled = 0;              // 默认不启用
    int triggerMode = 3;

    bool operator==(const DigitalChannelConfig& other) const;
};

// 通道引用信息结构体
struct ChannelReference {
    QString tableName;      // 引用的表名
    QString channelName;    // 通道名称
    QString judgmentType;   // 判据类型
    QString stationName;    // 站点名称
    QString recDevId;      // 录波设备ID
    int recordId;           // 记录ID
};

// 电压模拟量通道配置结构体
struct VoltageAnalogChannelConfig {
    int id = 0;
    int channelId;                 // 对应VoltageModuleChannelConfigTable的id
    QString channelName;
    QString phase;                 // 相别（从模块配置同步）

    double highLimitValue = 120.0;
    int highLimitEnabled = 0;    // 默认不启用
    double lowLimitValue = 80.0;
    int lowLimitEnabled = 0;     // 默认不启用
    double suddenChangeValue = 0.1;
    int suddenChangeEnabled = 0;  // 默认不启用
    double harmonic2ndValue = 0.1;
    int harmonic2ndEnabled = 0;   // 默认不启用
    double harmonic3rdValue = 0.1;
    int harmonic3rdEnabled = 0;   // 默认不启用
    double harmonic5thValue = 0.1;
    int harmonic5thEnabled = 0;   // 默认不启用
    double harmonic7thValue = 0.1;
    int harmonic7thEnabled = 0;    // 默认不启用

    bool operator==(const VoltageAnalogChannelConfig& other) const;
};

// Kafka电流模块通道配置结构体
struct CurrentModuleChannelConfig {
    int id = 0;
    int deviceChannelNumber = 0;      // 设备内通道号
    QString channelName;
    QString channelType = "电流";
    QString phase;
    QString kafkaTopicName;
    int kafkaChannelNumber = 0;
    double conversionCoefficient = 1.0;       // 二次值转换系数
    double primaryConversionCoefficient = 1.0; // 一次值转换系数
    double scaleFactor = 1.0;                 // 标度因子

    bool operator==(const CurrentModuleChannelConfig& other) const;
};

// Kafka电压模块通道配置结构体
struct VoltageModuleChannelConfig {
    int id = 0;
    int deviceChannelNumber = 0;      // 设备内通道号
    QString channelName;
    QString channelType = "电压";
    QString phase;
    QString kafkaTopicName;
    int kafkaChannelNumber = 0;
    double conversionCoefficient = 1.0;       // 二次值转换系数
    double primaryConversionCoefficient = 1.0; // 一次值转换系数
    double scaleFactor = 1.0;                 // 标度因子

    bool operator==(const VoltageModuleChannelConfig& other) const;
};

// Kafka开关量模块通道配置结构体
struct DigitalModuleChannelConfig {
    int id = 0;
    int deviceChannelNumber = 0;      // 设备内通道号
    QString channelName;
    QString channelType = "开关量";
    QString phase;
    QString kafkaTopicName;
    int kafkaChannelNumber = 0;

    bool operator==(const DigitalModuleChannelConfig& other) const;
};


class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    static DatabaseManager* instance();
    bool initialize(const QString& dbPath = "system_recorder.db");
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

    // 电流模块通道配置相关
    bool createCurrentModuleChannelConfigTable();
    bool saveCurrentModuleChannelConfig(const CurrentModuleChannelConfig& config);
    bool updateCurrentModuleChannelConfig(const CurrentModuleChannelConfig& config);
    bool deleteCurrentModuleChannelConfig(int id);
    CurrentModuleChannelConfig loadCurrentModuleChannelConfig(int id);
    QList<CurrentModuleChannelConfig> getAllCurrentModuleChannelConfigs();
    QList<CurrentModuleChannelConfig> getCurrentModuleChannelConfigsByTopic(const QString& topicName);
    QList<ChannelReference> getCurrentModuleChannelReferences(int channelId);
    bool deleteCurrentModuleChannelWithReferences(int channelId, const QList<int>& analogConfigIds = QList<int>());

    // 电压模块通道配置相关
    bool createVoltageModuleChannelConfigTable();
    bool saveVoltageModuleChannelConfig(const VoltageModuleChannelConfig& config);
    bool updateVoltageModuleChannelConfig(const VoltageModuleChannelConfig& config);
    bool deleteVoltageModuleChannelConfig(int id);
    VoltageModuleChannelConfig loadVoltageModuleChannelConfig(int id);
    QList<VoltageModuleChannelConfig> getAllVoltageModuleChannelConfigs();
    QList<VoltageModuleChannelConfig> getVoltageModuleChannelConfigsByTopic(const QString& topicName);
    QList<ChannelReference> getVoltageModuleChannelReferences(int channelId);
    bool deleteVoltageModuleChannelWithReferences(int channelId, const QList<int>& analogConfigIds = QList<int>());

    // 开关量模块通道配置相关
    bool createDigitalModuleChannelConfigTable();
    bool saveDigitalModuleChannelConfig(const DigitalModuleChannelConfig& config);
    bool updateDigitalModuleChannelConfig(const DigitalModuleChannelConfig& config);
    bool deleteDigitalModuleChannelConfig(int id);
    DigitalModuleChannelConfig loadDigitalModuleChannelConfig(int id);
    QList<DigitalModuleChannelConfig> getAllDigitalModuleChannelConfigs();
    QList<DigitalModuleChannelConfig> getDigitalModuleChannelConfigsByTopic(const QString& topicName);
    QList<ChannelReference> getDigitalModuleChannelReferences(int channelId);
    bool deleteDigitalModuleChannelWithReferences(int channelId, const QList<int>& channelConfigIds = QList<int>());

    // 电压模拟量通道配置相关
    bool createVoltageAnalogChannelConfigTable();
    bool saveVoltageAnalogChannelConfig(const VoltageAnalogChannelConfig& config);
    bool updateVoltageAnalogChannelConfig(const VoltageAnalogChannelConfig& config);
    bool deleteVoltageAnalogChannelConfig(int id);
    VoltageAnalogChannelConfig loadVoltageAnalogChannelConfig(int id);
    VoltageAnalogChannelConfig loadVoltageAnalogChannelConfigByChannelId(int channelId);
    QList<VoltageAnalogChannelConfig> getAllVoltageAnalogChannelConfigs();
    QList<VoltageAnalogChannelConfig> getVoltageAnalogChannelConfigsByTopic(const QString& topicName);

    // 电流模拟量通道配置相关
    bool createCurrentAnalogChannelConfigTable();
    bool saveCurrentAnalogChannelConfig(const CurrentAnalogChannelConfig& config);
    bool updateCurrentAnalogChannelConfig(const CurrentAnalogChannelConfig& config);
    bool deleteCurrentAnalogChannelConfig(int id);
    CurrentAnalogChannelConfig loadCurrentAnalogChannelConfig(int id);
    CurrentAnalogChannelConfig loadCurrentAnalogChannelConfigByChannelId(int channelId);
    QList<CurrentAnalogChannelConfig> getAllCurrentAnalogChannelConfigs();

    // 开关量通道配置相关
    bool createDigitalChannelConfigTable();
    bool saveDigitalChannelConfig(const DigitalChannelConfig& config);
    bool updateDigitalChannelConfig(const DigitalChannelConfig& config);
    bool deleteDigitalChannelConfig(int id);
    DigitalChannelConfig loadDigitalChannelConfig(int id);
    DigitalChannelConfig loadDigitalChannelConfigByChannelId(int channelId);
    QList<DigitalChannelConfig> getAllDigitalChannelConfigs();


    bool createJudgmentTypeDefinitionTable();
    bool syncJudgmentConfigs(const QString& sourceTable, const QString& stationName = "", const QString& recDevId = "");

    // 同步方法
    bool syncCurrentAnalogChannelsFromModuleConfig();
    bool syncDigitalChannelsFromModuleConfig();
    bool syncVoltageAnalogChannelsFromModuleConfig();
    // 母线判据同步
    bool syncBusJudgmentConfigs(const QString &stationName = "", const QString &recDevId = "");


    // 一次元件相关表
    bool createPrimaryComponentTable();
    bool createBusConfigTable();
    bool createBusVoltageGroupTable();

    // 保存/加载一次元件
    bool savePrimaryComponent(const QVariantMap& component);
    QVariantMap loadPrimaryComponent(int id);
    QList<QVariantMap> getAllPrimaryComponents();
    bool deletePrimaryComponent(int id);

    // 保存/加载母线配置
    bool saveBusConfig(const QVariantMap& busConfig);
    QVariantMap loadBusConfig(int componentId);
    QList<QVariantMap> getAllBusConfigs();
    bool deleteBusConfig(int componentId);

    // 母线电压组配置
    bool saveBusVoltageGroup(int componentId, const QVariantMap& config);
    QVariantMap loadBusVoltageGroup(int componentId);
    bool deleteBusVoltageGroup(int componentId);
    QList<QVariantMap> getAllBusVoltageGroups(); // 可选，用于批量加载

    // 线路配置相关
    bool createLineConfigTable();
    bool createLineCurrentGroupTable();
    bool saveLineConfig(const QVariantMap& config);
    QVariantMap loadLineConfig(int componentId);
    bool deleteLineConfig(int componentId);

    bool saveLineCurrentGroup(int componentId, const QVariantMap& config);
    QVariantMap loadLineCurrentGroup(int componentId);
    bool deleteLineCurrentGroup(int componentId);
    QList<QVariantMap> getAllLineCurrentGroups(); // 用于批量加载

    // 线路判据同步
    bool syncLineJudgmentConfigs(const QString &stationName = "", const QString &recDevId = "");

    // 发电机配置相关
    bool createGeneratorConfigTable();
    bool migrateGeneratorConfigBranchCurrents();
    bool createGeneratorProtectionTable();
    bool saveGeneratorConfig(const QVariantMap& config);
    QVariantMap loadGeneratorConfig(int componentId);
    bool deleteGeneratorConfig(int componentId);

    bool saveGeneratorProtection(int componentId, const QVariantMap& config);
    QVariantMap loadGeneratorProtection(int componentId);
    bool deleteGeneratorProtection(int componentId);
    QList<QVariantMap> getAllGeneratorProtections(); // 用于批量加载

    // 发电机判据同步
    bool syncGeneratorJudgmentConfigs(const QString &stationName = "", const QString &recDevId = "");

    // 励磁机配置相关
    bool createExciterConfigTable();
    bool createExciterProtectionTable();
    bool upgradeExciterConfigTable();
    bool saveExciterConfig(const QVariantMap& config);
    QVariantMap loadExciterConfig(int componentId);
    bool deleteExciterConfig(int componentId);

    bool saveExciterProtection(int componentId, const QVariantMap& config);
    QVariantMap loadExciterProtection(int componentId);
    bool deleteExciterProtection(int componentId);
    QList<QVariantMap> getAllExciterProtections();

    bool syncExciterJudgmentConfigs(const QString &stationName = "", const QString &recDevId = "");

    // ==================== 变压器配置相关 ====================
    bool createTransformerConfigTable();
    bool createTransformerProtectionTable();
    bool saveTransformerConfig(const QVariantMap& config);
    QVariantMap loadTransformerConfig(int componentId);
    bool deleteTransformerConfig(int componentId);

    bool saveTransformerProtection(int componentId, const QVariantMap& config);
    QVariantMap loadTransformerProtection(int componentId);
    bool deleteTransformerProtection(int componentId);
    QList<QVariantMap> getAllTransformerProtections();

    bool syncTransformerJudgmentConfigs(const QString &stationName = "", const QString &recDevId = "");

    // 重置表的auto_increment值
    bool resetAutoIncrement(const QString& tableName);
    bool beginTransaction();
    bool commitTransaction();
    void rollbackTransaction();
    bool hasReferencesTo(const QString& referencedTable, int referencedId) const;

    // 通知判据配置已更新（供外部/内部调用以触发 WebSocket 广播）
    void notifyJudgmentConfigUpdated(const QString& sourceTable);

    // ========== 配置备份与版本管理 ==========
    struct BackupVersionInfo {
        int id;
        QString backupTime;
        QString description;
        QString filePath;       // 备份.db文件路径
        QString createdBy;
        bool isProtected;
        int fileSize;           // 文件大小（字节）
    };

    // 创建立定全库快照（直接复制.db文件）
    // description: 备份描述
    // isProtected: 是否保护（防止手动误删）
    // 返回新版本ID，失败返回-1
    int createFullBackup(const QString& description = "", bool isProtected = false);

    // 回滚到指定版本（关闭连接→覆盖db文件→重连）
    // 回滚前会自动创建当前版本的临时备份
    bool rollbackToVersion(int versionId);

    // 获取所有备份版本列表（按时间倒序）
    QList<BackupVersionInfo> getAllBackupVersions();

    // 获取指定版本信息
    BackupVersionInfo getBackupVersionInfo(int versionId);

    // 删除指定版本
    bool deleteBackupVersion(int versionId);

    // 设置/取消版本保护
    bool setVersionProtected(int versionId, bool isProtected);

    // 当前不自动清理备份版本，仅保留统计日志；备份文件只通过手动删除移除
    int cleanupOldBackups();

    // 清理失效的备份记录（文件不存在但数据库记录还在）
    void cleanupStaleBackupRecords();

    // 获取当前备份版本数量
    int getBackupVersionCount();

    // ========== 配置备份与版本管理（内部建表方法） ==========
    // 这两个方法仅供 initialize() 内部调用，不对外公开
    bool createBackupSettingsTable();
    bool createBackupVersionTable();
    QString getCurrentDbFilePath() const;

    // 获取当前数据库文件路径
    QString getDatabasePath() const { return m_currentDbPath; }
    QString getBackupDirectory() const;

    // 兼容旧版本的保留字段，当前不参与自动清理逻辑
    int getMaxBackupVersions() const;
    void setMaxBackupVersions(int maxVersions);

    // 获取/设置是否自动备份（存储在 BackupSettingsTable 中）
    bool isAutoBackupEnabled() const;
    void setAutoBackupEnabled(bool enabled);

    // 获取当前各配置表的行数统计（用于备份对话框显示）
    QMap<QString, int> getCurrentConfigStats();

signals:
    // 判据配置已更新，通知所有监听者（含 JudgmentNotificationManager）
    void judgmentConfigUpdated(const QString& sourceTable);

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    QString resolveBackupFilePath(const QString& storedFilePath, int versionId = -1, bool updateRecord = false);
    static DatabaseManager* m_instance;
    QSqlDatabase m_database;
    bool m_initialized = false;
    QString m_currentDbPath;   // 当前数据库文件路径（用于回滚时定位目标文件）
    QString m_backupDir;       // 备份文件存储目录
};

#endif // DATABASEMANAGER_H
