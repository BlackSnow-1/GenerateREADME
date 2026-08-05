#include "databasemanager.h"
#include <QDir>
#include <QDebug>
#include <QApplication>
#include <QStandardPaths>
#include <stdexcept>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QProcess>
#include <QUuid>
#include <QSet>
#include <functional>

struct JudgmentMapping {
    QString sourceTable;
    QString judgmentField;
    int strategyId;
    QString strategyName;
    QString parameterTemplate;
    QString parameterField;
    QString channelType;
    QString channelKey;
};
static QList<JudgmentMapping> getJudgmentMappings()
{
    QList<JudgmentMapping> mappings;
    // ========== 电压判据 ==========
    mappings << (JudgmentMapping{
        "VoltageAnalogChannelConfigTable", "high_limit_enabled", 1, "电压越上限",
        "{\"UpperLimit\": %1}", "high_limit_value", "voltage", "phase_%1"
    });
    mappings << (JudgmentMapping{
        "VoltageAnalogChannelConfigTable", "low_limit_enabled", 2, "电压越下限",
        "{\"LowerLimit\": %1}", "low_limit_value", "voltage", "phase_%1"
    });
    mappings << (JudgmentMapping{
        "VoltageAnalogChannelConfigTable", "sudden_change_enabled", 14, "电压正突变量",
        "{\"VoltagePositiveIncrement\": %1}", "sudden_change_value", "voltage", "phase_%1"
    });
    mappings << (JudgmentMapping{
        "VoltageAnalogChannelConfigTable", "harmonic_2nd_enabled", 9, "二次谐波电压越限",
        "{\"SecondHarmonicVoltageLimit\": %1}", "harmonic_2nd_value", "voltage", "phase_%1"
    });
    mappings << (JudgmentMapping{
        "VoltageAnalogChannelConfigTable", "harmonic_3rd_enabled", 10, "三次谐波电压越限",
        "{\"ThirdHarmonicVoltageLimit\": %1}", "harmonic_3rd_value", "voltage", "phase_%1"
    });
    mappings << (JudgmentMapping{
        "VoltageAnalogChannelConfigTable", "harmonic_5th_enabled", 11, "五次谐波电压越限",
        "{\"FifthHarmonicVoltageLimit\": %1}", "harmonic_5th_value", "voltage", "phase_%1"
    });
    mappings << (JudgmentMapping{
        "VoltageAnalogChannelConfigTable", "harmonic_7th_enabled", 12, "七次谐波电压越限",
        "{\"SeventhHarmonicVoltageLimit\": %1}", "harmonic_7th_value", "voltage", "phase_%1"
    });

    // ========== 电流判据 ==========   
    mappings << (JudgmentMapping{
        "CurrentAnalogChannelConfigTable", "high_limit_enabled", 21, "电流越上限",
        "{\"UpperLimit\": %1}", "high_limit_value", "current", "phase_%1"
    });
    mappings << (JudgmentMapping{
        "CurrentAnalogChannelConfigTable", "low_limit_enabled", 22, "电流越下限",
        "{\"LowerLimit\": %1}", "low_limit_value", "current", "phase_%1"
    });
    mappings << (JudgmentMapping{
        "CurrentAnalogChannelConfigTable", "sudden_change_enabled", 16, "电流正突变量",
        "{\"CurrentPositiveIncrement\": %1}", "sudden_change_value", "current", "phase_%1"
    });
    mappings << (JudgmentMapping{
        "CurrentAnalogChannelConfigTable", "current_difference_enabled", 23, "电流变差",
        "{\"Limit\": %1}", "current_difference_value", "current", "phase_%1"
    });

    // ========== 开关量判据 ==========
    mappings << (JudgmentMapping{
        "DigitalChannelConfigTable", "enabled", 18, "开入变位",
        "{\"ChangeStatus\": %1}", "trigger_mode", "digital", "binary"
    });

    return mappings;
}
DatabaseManager* DatabaseManager::m_instance = nullptr;

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent)
{
}

DatabaseManager* DatabaseManager::instance()
{
    if (!m_instance) {
        m_instance = new DatabaseManager();
    }
    return m_instance;
}

bool DatabaseManager::initialize(const QString& dbPath)
{
    if (m_initialized) {
        qDebug() << "Database already initialized";
        return true;
    }

    // 数据库文件生成到执行程序同级目录
    QString dataDir = QApplication::applicationDirPath();

    QDir dir(dataDir);
    if (!dir.exists()) {
        dir.mkpath(dataDir);
    }

    QString fullPath = dir.filePath(dbPath);

    // 保存当前数据库路径
    m_currentDbPath = fullPath;

    // 备份目录改为数据库文件所在目录，确保备份与数据库在同一位置
    // 这样程序重新运行时仍能访问之前的备份
    QFileInfo dbFileInfo(fullPath);
    QString dbDir = dbFileInfo.absolutePath();
    QDir backupParentDir(dbDir);
    m_backupDir = backupParentDir.filePath("backups");

    // 确保备份目录存在
    QDir backupDir(m_backupDir);
    if (!backupDir.exists()) {
        if (!backupDir.mkpath(m_backupDir)) {
            qDebug() << "Failed to create backup directory:" << m_backupDir;
        }
    }

    qDebug() << "Database path:" << fullPath;
    qDebug() << "Backup directory:" << m_backupDir;

    // 使用唯一的连接名避免冲突
    QString connectionName = QString("system_config_connection_%1").arg(QUuid::createUuid().toString());
    m_database = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    m_database.setDatabaseName(fullPath);

    if (!m_database.open()) {
        qDebug() << "Failed to open database:" << m_database.lastError().text();
        return false;
    }
    // 启用外键约束
        QSqlQuery pragmaQuery(m_database);
        if (!pragmaQuery.exec("PRAGMA foreign_keys = ON;")) {
            qDebug() << "Failed to enable foreign keys:" << pragmaQuery.lastError().text();
            // 可根据需要决定是否继续，但外键功能将不可用
        } else {
            qDebug() << "Foreign keys enabled.";
        }
    // 创建表
    if (createSystemParameterConfigTable() &&
        createKafkaConfigTable() &&
        createCurrentModuleChannelConfigTable() &&
        createVoltageModuleChannelConfigTable() &&
        createDigitalModuleChannelConfigTable() &&
        createVoltageAnalogChannelConfigTable() &&
        createCurrentAnalogChannelConfigTable() &&
        createDigitalChannelConfigTable()&&
        createPrimaryComponentTable() &&
        createBusConfigTable() &&
        createBusVoltageGroupTable()&&
        createLineConfigTable() &&
        createLineCurrentGroupTable() &&
        createGeneratorConfigTable() &&
        migrateGeneratorConfigBranchCurrents() &&
        createGeneratorProtectionTable() &&
        createExciterConfigTable() &&
        createExciterProtectionTable() &&
        upgradeExciterConfigTable() &&
        createTransformerConfigTable() &&
        createTransformerProtectionTable() &&
        createJudgmentTypeDefinitionTable() &&
        createBackupSettingsTable() &&
        createBackupVersionTable()) {
        m_initialized = true;
        // 初始化成功后清理失效的备份记录
        cleanupStaleBackupRecords();
        return true;
    }

    return false;
}
bool DatabaseManager::createJudgmentTypeDefinitionTable()
{
    qDebug() << "createJudgmentTypeDefinitionTable" ;
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS JudgmentTypeDefinitionTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            source_table TEXT NOT NULL,
            judgment_field TEXT NOT NULL,
            station_name TEXT DEFAULT '',
            rec_dev_id TEXT DEFAULT '',
            component_id INTEGER,
            strategy_id INTEGER NOT NULL,
            strategy_name TEXT NOT NULL,
            parameter_fields TEXT NOT NULL,
            channel_fields TEXT NOT NULL,
            judgment_type TEXT,
            description TEXT,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )";
    if (!query.exec(sql)) {
        qDebug() << "Failed to create JudgmentTypeDefinitionTable:" << query.lastError().text();
        return false;
    }

    // 如果表已存在但没有 component_id 列，则添加
    QSqlQuery pragma(m_database);
    bool hasComponentId = false;
    if (pragma.exec("PRAGMA table_info(JudgmentTypeDefinitionTable)")) {
        while (pragma.next()) {
            if (pragma.value(1).toString() == "component_id") {
                hasComponentId = true;
                break;
            }
        }
    }
    if (!hasComponentId) {
        qDebug() << "Adding component_id column to JudgmentTypeDefinitionTable";
        if (!query.exec("ALTER TABLE JudgmentTypeDefinitionTable ADD COLUMN component_id INTEGER")) {
            qDebug() << "Failed to add component_id column:" << query.lastError().text();
            // 不返回 false，因为可能列已存在但 PRAGMA 检测失败
        }
    }

    return true;
}
bool DatabaseManager::createSystemParameterConfigTable()
{
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS SystemParameterConfig (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            config_name VARCHAR(100) NOT NULL DEFAULT '默认配置',
            ABSegmentSamplingFrequency INTEGER NOT NULL DEFAULT 12800,
            ASectionRecordingTime INTEGER NOT NULL DEFAULT 100,
            BSectionRecordingTime INTEGER NOT NULL DEFAULT 1000,
            SteadyStateSamplingFrequency INTEGER NOT NULL DEFAULT 12800,
            SteadyStateRecordingTime INTEGER NOT NULL DEFAULT 168,
            comtradeFilePath TEXT DEFAULT '',
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )";

    QSqlQuery query(m_database);
    if (!query.exec(sql)) {
        qDebug() << "Create SystemParameterConfig table failed:" << query.lastError().text();
        return false;
    }

    // 迁移：如果表中没有 comtradeFilePath 列，则添加
    query.exec("PRAGMA table_info(SystemParameterConfig)");
    bool hasComtradeFilePathColumn = false;
    while (query.next()) {
        if (query.value("name").toString() == "comtradeFilePath") {
            hasComtradeFilePathColumn = true;
            break;
        }
    }
    if (!hasComtradeFilePathColumn) {
        if (!query.exec("ALTER TABLE SystemParameterConfig ADD COLUMN comtradeFilePath TEXT DEFAULT ''")) {
            qDebug() << "Failed to add comtradeFilePath column:" << query.lastError().text();
        } else {
            qDebug() << "Added comtradeFilePath column to SystemParameterConfig table";
        }
    }

    // 检查是否有数据，如果没有则插入默认配置
    query.exec("SELECT COUNT(*) FROM SystemParameterConfig");
    if (query.next() && query.value(0).toInt() == 0) {
        QVariantMap defaultConfig;
        defaultConfig["config_name"] = "默认配置";
        defaultConfig["ABSegmentSamplingFrequency"] = 12800;
        defaultConfig["ASectionRecordingTime"] = 100;
        defaultConfig["BSectionRecordingTime"] = 1000;
        defaultConfig["SteadyStateSamplingFrequency"] = 12800;
        defaultConfig["SteadyStateRecordingTime"] = 168;
        defaultConfig["comtradeFilePath"] = "";

        if (!saveSystemParameterConfig(defaultConfig)) {
            qDebug() << "Failed to insert default system parameter configuration";
            return false;
        }
        qDebug() << "Inserted default system parameter configuration";
    }

    return true;
}

bool DatabaseManager::saveSystemParameterConfig(const QVariantMap& config)
{
    QSqlQuery query(m_database);

    if (config.contains("id") && config["id"].toInt() > 0) {
        // 更新
        query.prepare(R"(
            UPDATE SystemParameterConfig SET
                config_name = :config_name,
                ABSegmentSamplingFrequency = :ABSegmentSamplingFrequency,
                ASectionRecordingTime = :ASectionRecordingTime,
                BSectionRecordingTime = :BSectionRecordingTime,
                SteadyStateSamplingFrequency = :SteadyStateSamplingFrequency,
                SteadyStateRecordingTime = :SteadyStateRecordingTime,
                comtradeFilePath = :comtradeFilePath
            WHERE id = :id
        )");
        query.bindValue(":id", config["id"]);
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO SystemParameterConfig
            (config_name, ABSegmentSamplingFrequency, ASectionRecordingTime,
             BSectionRecordingTime, SteadyStateSamplingFrequency, SteadyStateRecordingTime,
             comtradeFilePath)
            VALUES (:config_name, :ABSegmentSamplingFrequency, :ASectionRecordingTime,
                    :BSectionRecordingTime, :SteadyStateSamplingFrequency, :SteadyStateRecordingTime,
                    :comtradeFilePath)
        )");
    }

    query.bindValue(":config_name", config["config_name"]);
    query.bindValue(":ABSegmentSamplingFrequency", config["ABSegmentSamplingFrequency"]);
    query.bindValue(":ASectionRecordingTime", config["ASectionRecordingTime"]);
    query.bindValue(":BSectionRecordingTime", config["BSectionRecordingTime"]);
    query.bindValue(":SteadyStateSamplingFrequency", config["SteadyStateSamplingFrequency"]);
    query.bindValue(":SteadyStateRecordingTime", config["SteadyStateRecordingTime"]);
    query.bindValue(":comtradeFilePath", config["comtradeFilePath"]);

    bool success = query.exec();
    if (!success) {
        qDebug() << "Save system parameter config failed:" << query.lastError().text();
    }
    return success;
}

QVariantMap DatabaseManager::loadSystemParameterConfig(int id)
{
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM SystemParameterConfig WHERE id = :id");
    query.bindValue(":id", id);

    QVariantMap config;
    if (query.exec() && query.next()) {
        config["id"] = query.value("id");
        config["config_name"] = query.value("config_name");
        config["ABSegmentSamplingFrequency"] = query.value("ABSegmentSamplingFrequency");
        config["ASectionRecordingTime"] = query.value("ASectionRecordingTime");
        config["BSectionRecordingTime"] = query.value("BSectionRecordingTime");
        config["SteadyStateSamplingFrequency"] = query.value("SteadyStateSamplingFrequency");
        config["SteadyStateRecordingTime"] = query.value("SteadyStateRecordingTime");
        config["comtradeFilePath"] = query.value("comtradeFilePath");
        config["created_at"] = query.value("created_at");
    } else {
        qDebug() << "Load system parameter config failed:" << query.lastError().text();
    }

    return config;
}

QList<QVariantMap> DatabaseManager::getAllSystemParameterConfigs()
{
    QList<QVariantMap> configs;
    QSqlQuery query(m_database);
    query.exec("SELECT * FROM SystemParameterConfig ORDER BY id");

    while (query.next()) {
        QVariantMap config;
        config["id"] = query.value("id");
        config["config_name"] = query.value("config_name");
        config["ABSegmentSamplingFrequency"] = query.value("ABSegmentSamplingFrequency");
        config["ASectionRecordingTime"] = query.value("ASectionRecordingTime");
        config["BSectionRecordingTime"] = query.value("BSectionRecordingTime");
        config["SteadyStateSamplingFrequency"] = query.value("SteadyStateSamplingFrequency");
        config["SteadyStateRecordingTime"] = query.value("SteadyStateRecordingTime");
        config["comtradeFilePath"] = query.value("comtradeFilePath");
        config["created_at"] = query.value("created_at");
        configs.append(config);
    }

    return configs;
}

bool DatabaseManager::deleteSystemParameterConfig(int id)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM SystemParameterConfig WHERE id = :id");
    query.bindValue(":id", id);
    return query.exec();
}

bool DatabaseManager::createKafkaConfigTable()
{
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS KafkaConfigTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            config_name VARCHAR(100) NOT NULL DEFAULT '默认Kafka配置',
            URL TEXT NOT NULL DEFAULT '192.168.1.1:9094',
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )";

    QSqlQuery query(m_database);
    if (!query.exec(sql)) {
        qDebug() << "Create KafkaConfigTable failed:" << query.lastError().text();
        return false;
    }

    // 检查是否有数据，如果没有则插入默认配置
    query.exec("SELECT COUNT(*) FROM KafkaConfigTable");
    if (query.next() && query.value(0).toInt() == 0) {
        QVariantMap defaultConfig;
        defaultConfig["config_name"] = "默认Kafka配置";
        defaultConfig["URL"] = "192.168.1.1:9094";

        if (!saveKafkaConfig(defaultConfig)) {
            qDebug() << "Failed to insert default Kafka configuration";
            return false;
        }
        qDebug() << "Inserted default Kafka configuration";
    }

    return true;
}

bool DatabaseManager::saveKafkaConfig(const QVariantMap& config)
{
    QSqlQuery query(m_database);

    if (config.contains("id") && config["id"].toInt() > 0) {
        // 更新
        query.prepare(R"(
            UPDATE KafkaConfigTable SET
                config_name = :config_name,
                URL = :URL
            WHERE id = :id
        )");
        query.bindValue(":id", config["id"]);
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO KafkaConfigTable
            (config_name, URL)
            VALUES (:config_name, :URL)
        )");
    }

    query.bindValue(":config_name", config["config_name"]);
    query.bindValue(":URL", config["URL"]);

    bool success = query.exec();
    if (!success) {
        qDebug() << "Save Kafka config failed:" << query.lastError().text();
    }
    return success;
}

QVariantMap DatabaseManager::loadKafkaConfig(int id)
{
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM KafkaConfigTable WHERE id = :id");
    query.bindValue(":id", id);

    QVariantMap config;
    if (query.exec() && query.next()) {
        config["id"] = query.value("id");
        config["config_name"] = query.value("config_name");
        config["URL"] = query.value("URL");
        config["created_at"] = query.value("created_at");
    } else {
        qDebug() << "Load Kafka config failed:" << query.lastError().text();
    }

    return config;
}

QList<QVariantMap> DatabaseManager::getAllKafkaConfigs()
{
    QList<QVariantMap> configs;
    QSqlQuery query(m_database);
    query.exec("SELECT * FROM KafkaConfigTable ORDER BY id");

    while (query.next()) {
        QVariantMap config;
        config["id"] = query.value("id");
        config["config_name"] = query.value("config_name");
        config["URL"] = query.value("URL");
        config["created_at"] = query.value("created_at");
        configs.append(config);
    }

    return configs;
}

bool DatabaseManager::deleteKafkaConfig(int id)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM KafkaConfigTable WHERE id = :id");
    query.bindValue(":id", id);
    return query.exec();
}

// ==================== 电流模块通道配置表 ====================
bool DatabaseManager::createCurrentModuleChannelConfigTable() {
    QSqlQuery query(m_database);

    QString sql = "CREATE TABLE IF NOT EXISTS CurrentModuleChannelConfigTable ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "device_channel_number INTEGER NOT NULL DEFAULT 0, "
                  "channel_name TEXT NOT NULL UNIQUE, "
                  "channel_type TEXT DEFAULT '电流', "
                  "phase TEXT, "
                  "kafka_topic_name TEXT NOT NULL, "
                  "kafka_channel_number INTEGER NOT NULL, "
                  "conversion_coefficient REAL DEFAULT 1.0, "
                  "primary_conversion_coefficient REAL DEFAULT 1.0, "
                  "scale_factor REAL DEFAULT 1.0, "
                  "UNIQUE(kafka_topic_name, kafka_channel_number)"
                  ")";

    if (!query.exec(sql)) {
        qDebug() << "Failed to create CurrentModuleChannelConfigTable:" << query.lastError().text();
        return false;
    }

    // 检查并处理已存在的表没有 device_channel_number 字段的情况（数据库升级）
    QSqlQuery pragmaQuery(m_database);
    bool hasDeviceChannelNumber = false;
    if (pragmaQuery.exec("PRAGMA table_info(CurrentModuleChannelConfigTable)")) {
        while (pragmaQuery.next()) {
            if (pragmaQuery.value(1).toString() == "device_channel_number") {
                hasDeviceChannelNumber = true;
                break;
            }
        }
    }
    if (!hasDeviceChannelNumber) {
        qDebug() << "Adding device_channel_number column to CurrentModuleChannelConfigTable";
        if (!query.exec("ALTER TABLE CurrentModuleChannelConfigTable ADD COLUMN device_channel_number INTEGER NOT NULL DEFAULT 0")) {
            qDebug() << "Failed to add device_channel_number column:" << query.lastError().text();
            return false;
        }
    }

    // 检查并处理已存在的表没有 primary_conversion_coefficient 字段的情况（数据库升级）
    QSqlQuery pragmaQuery2(m_database);
    bool hasPrimaryConversionCoefficient = false;
    if (pragmaQuery2.exec("PRAGMA table_info(CurrentModuleChannelConfigTable)")) {
        while (pragmaQuery2.next()) {
            if (pragmaQuery2.value(1).toString() == "primary_conversion_coefficient") {
                hasPrimaryConversionCoefficient = true;
                break;
            }
        }
    }
    if (!hasPrimaryConversionCoefficient) {
        qDebug() << "Adding primary_conversion_coefficient column to CurrentModuleChannelConfigTable";
        if (!query.exec("ALTER TABLE CurrentModuleChannelConfigTable ADD COLUMN primary_conversion_coefficient REAL DEFAULT 1.0")) {
            qDebug() << "Failed to add primary_conversion_coefficient column:" << query.lastError().text();
            return false;
        }
    }

    // 检查并处理已存在的表没有 scale_factor 字段的情况（数据库升级）
    QSqlQuery pragmaQuery3(m_database);
    bool hasScaleFactor = false;
    if (pragmaQuery3.exec("PRAGMA table_info(CurrentModuleChannelConfigTable)")) {
        while (pragmaQuery3.next()) {
            if (pragmaQuery3.value(1).toString() == "scale_factor") {
                hasScaleFactor = true;
                break;
            }
        }
    }
    if (!hasScaleFactor) {
        qDebug() << "Adding scale_factor column to CurrentModuleChannelConfigTable";
        if (!query.exec("ALTER TABLE CurrentModuleChannelConfigTable ADD COLUMN scale_factor REAL DEFAULT 1.0")) {
            qDebug() << "Failed to add scale_factor column:" << query.lastError().text();
            return false;
        }
    }

    return true;
}

bool DatabaseManager::saveCurrentModuleChannelConfig(const CurrentModuleChannelConfig& config) {
    QSqlQuery query(m_database);

    if (config.id <= 0) {
        // 新增
        query.prepare("INSERT INTO CurrentModuleChannelConfigTable "
                      "(device_channel_number, channel_name, channel_type, phase, kafka_topic_name, kafka_channel_number, conversion_coefficient, primary_conversion_coefficient, scale_factor) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
        query.addBindValue(config.deviceChannelNumber);
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
        query.addBindValue(config.conversionCoefficient);
        query.addBindValue(config.primaryConversionCoefficient);
        query.addBindValue(config.scaleFactor);
    } else {
        // 更新
        query.prepare("UPDATE CurrentModuleChannelConfigTable SET "
                      "device_channel_number = ?, channel_name = ?, channel_type = ?, phase = ?, "
                      "kafka_topic_name = ?, kafka_channel_number = ?, conversion_coefficient = ?, primary_conversion_coefficient = ?, scale_factor = ? "
                      "WHERE id = ?");
        query.addBindValue(config.deviceChannelNumber);
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
        query.addBindValue(config.conversionCoefficient);
        query.addBindValue(config.primaryConversionCoefficient);
        query.addBindValue(config.scaleFactor);
        query.addBindValue(config.id);
    }

    if (!query.exec()) {
        qDebug() << "Failed to save CurrentModuleChannelConfig:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::updateCurrentModuleChannelConfig(const CurrentModuleChannelConfig& config) {
    return saveCurrentModuleChannelConfig(config);
}

bool DatabaseManager::deleteCurrentModuleChannelConfig(int id) {
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM CurrentModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        qDebug() << "Failed to delete CurrentModuleChannelConfig:" << query.lastError().text();
        return false;
    }

    return true;
}

CurrentModuleChannelConfig DatabaseManager::loadCurrentModuleChannelConfig(int id) {
    CurrentModuleChannelConfig config;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM CurrentModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(id);

    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.deviceChannelNumber = query.value("device_channel_number").toInt();
        config.channelName = query.value("channel_name").toString();
        config.channelType = query.value("channel_type").toString();
        config.phase = query.value("phase").toString();
        config.kafkaTopicName = query.value("kafka_topic_name").toString();
        config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
        config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
        config.primaryConversionCoefficient = query.value("primary_conversion_coefficient").toDouble();
        config.scaleFactor = query.value("scale_factor").toDouble();
    }

    return config;
}

QList<CurrentModuleChannelConfig> DatabaseManager::getAllCurrentModuleChannelConfigs() {
    QList<CurrentModuleChannelConfig> configs;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM CurrentModuleChannelConfigTable ORDER BY id");

    if (query.exec()) {
        while (query.next()) {
            CurrentModuleChannelConfig config;
            config.id = query.value("id").toInt();
            config.deviceChannelNumber = query.value("device_channel_number").toInt();
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
            config.primaryConversionCoefficient = query.value("primary_conversion_coefficient").toDouble();
            config.scaleFactor = query.value("scale_factor").toDouble();
            configs.append(config);
        }
    }

    return configs;
}

QList<CurrentModuleChannelConfig> DatabaseManager::getCurrentModuleChannelConfigsByTopic(const QString& topicName) {
    QList<CurrentModuleChannelConfig> configs;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM CurrentModuleChannelConfigTable WHERE kafka_topic_name = ? ORDER BY kafka_channel_number");
    query.addBindValue(topicName);

    if (query.exec()) {
        while (query.next()) {
            CurrentModuleChannelConfig config;
            config.id = query.value("id").toInt();
            config.deviceChannelNumber = query.value("device_channel_number").toInt();
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
            config.primaryConversionCoefficient = query.value("primary_conversion_coefficient").toDouble();
            config.scaleFactor = query.value("scale_factor").toDouble();
            configs.append(config);
        }
    }

    return configs;
}

// ==================== 电压模块通道配置表 ====================
bool DatabaseManager::createVoltageModuleChannelConfigTable() {
    QSqlQuery query(m_database);

    QString sql = "CREATE TABLE IF NOT EXISTS VoltageModuleChannelConfigTable ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "device_channel_number INTEGER NOT NULL DEFAULT 0, "
                  "channel_name TEXT NOT NULL UNIQUE, "
                  "channel_type TEXT DEFAULT '电压', "
                  "phase TEXT, "
                  "kafka_topic_name TEXT NOT NULL, "
                  "kafka_channel_number INTEGER NOT NULL, "
                  "conversion_coefficient REAL DEFAULT 1.0, "
                  "primary_conversion_coefficient REAL DEFAULT 1.0, "
                  "scale_factor REAL DEFAULT 1.0, "
                  "UNIQUE(kafka_topic_name, kafka_channel_number)"
                  ")";

    if (!query.exec(sql)) {
        qDebug() << "Failed to create VoltageModuleChannelConfigTable:" << query.lastError().text();
        return false;
    }

    // 检查并处理已存在的表没有 device_channel_number 字段的情况（数据库升级）
    QSqlQuery pragmaQuery(m_database);
    bool hasDeviceChannelNumber = false;
    if (pragmaQuery.exec("PRAGMA table_info(VoltageModuleChannelConfigTable)")) {
        while (pragmaQuery.next()) {
            if (pragmaQuery.value(1).toString() == "device_channel_number") {
                hasDeviceChannelNumber = true;
                break;
            }
        }
    }
    if (!hasDeviceChannelNumber) {
        qDebug() << "Adding device_channel_number column to VoltageModuleChannelConfigTable";
        if (!query.exec("ALTER TABLE VoltageModuleChannelConfigTable ADD COLUMN device_channel_number INTEGER NOT NULL DEFAULT 0")) {
            qDebug() << "Failed to add device_channel_number column:" << query.lastError().text();
            return false;
        }
    }

    // 检查并处理已存在的表没有 primary_conversion_coefficient 字段的情况（数据库升级）
    QSqlQuery pragmaQuery2(m_database);
    bool hasPrimaryConversionCoefficient = false;
    if (pragmaQuery2.exec("PRAGMA table_info(VoltageModuleChannelConfigTable)")) {
        while (pragmaQuery2.next()) {
            if (pragmaQuery2.value(1).toString() == "primary_conversion_coefficient") {
                hasPrimaryConversionCoefficient = true;
                break;
            }
        }
    }
    if (!hasPrimaryConversionCoefficient) {
        qDebug() << "Adding primary_conversion_coefficient column to VoltageModuleChannelConfigTable";
        if (!query.exec("ALTER TABLE VoltageModuleChannelConfigTable ADD COLUMN primary_conversion_coefficient REAL DEFAULT 1.0")) {
            qDebug() << "Failed to add primary_conversion_coefficient column:" << query.lastError().text();
            return false;
        }
    }

    // 检查并处理已存在的表没有 scale_factor 字段的情况（数据库升级）
    QSqlQuery pragmaQuery3(m_database);
    bool hasScaleFactor = false;
    if (pragmaQuery3.exec("PRAGMA table_info(VoltageModuleChannelConfigTable)")) {
        while (pragmaQuery3.next()) {
            if (pragmaQuery3.value(1).toString() == "scale_factor") {
                hasScaleFactor = true;
                break;
            }
        }
    }
    if (!hasScaleFactor) {
        qDebug() << "Adding scale_factor column to VoltageModuleChannelConfigTable";
        if (!query.exec("ALTER TABLE VoltageModuleChannelConfigTable ADD COLUMN scale_factor REAL DEFAULT 1.0")) {
            qDebug() << "Failed to add scale_factor column:" << query.lastError().text();
            return false;
        }
    }

    return true;
}

bool DatabaseManager::saveVoltageModuleChannelConfig(const VoltageModuleChannelConfig& config) {
    QSqlQuery query(m_database);

    if (config.id <= 0) {
        // 新增
        query.prepare("INSERT INTO VoltageModuleChannelConfigTable "
                      "(device_channel_number, channel_name, channel_type, phase, kafka_topic_name, kafka_channel_number, conversion_coefficient, primary_conversion_coefficient, scale_factor) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
        query.addBindValue(config.deviceChannelNumber);
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
        query.addBindValue(config.conversionCoefficient);
        query.addBindValue(config.primaryConversionCoefficient);
        query.addBindValue(config.scaleFactor);
    } else {
        // 更新
        query.prepare("UPDATE VoltageModuleChannelConfigTable SET "
                      "device_channel_number = ?, channel_name = ?, channel_type = ?, phase = ?, "
                      "kafka_topic_name = ?, kafka_channel_number = ?, conversion_coefficient = ?, primary_conversion_coefficient = ?, scale_factor = ? "
                      "WHERE id = ?");
        query.addBindValue(config.deviceChannelNumber);
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
        query.addBindValue(config.conversionCoefficient);
        query.addBindValue(config.primaryConversionCoefficient);
        query.addBindValue(config.scaleFactor);
        query.addBindValue(config.id);
    }

    if (!query.exec()) {
        qDebug() << "Failed to save VoltageModuleChannelConfig:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::updateVoltageModuleChannelConfig(const VoltageModuleChannelConfig& config) {
    return saveVoltageModuleChannelConfig(config);
}

bool DatabaseManager::deleteVoltageModuleChannelConfig(int id) {
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM VoltageModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(id);
    return query.exec();
}

VoltageModuleChannelConfig DatabaseManager::loadVoltageModuleChannelConfig(int id) {
    VoltageModuleChannelConfig config;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM VoltageModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(id);

    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.deviceChannelNumber = query.value("device_channel_number").toInt();
        config.channelName = query.value("channel_name").toString();
        config.channelType = query.value("channel_type").toString();
        config.phase = query.value("phase").toString();
        config.kafkaTopicName = query.value("kafka_topic_name").toString();
        config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
        config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
        config.primaryConversionCoefficient = query.value("primary_conversion_coefficient").toDouble();
        config.scaleFactor = query.value("scale_factor").toDouble();
    }

    return config;
}

QList<VoltageModuleChannelConfig> DatabaseManager::getAllVoltageModuleChannelConfigs() {
    QList<VoltageModuleChannelConfig> configs;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM VoltageModuleChannelConfigTable ORDER BY id");

    if (query.exec()) {
        while (query.next()) {
            VoltageModuleChannelConfig config;
            config.id = query.value("id").toInt();
            config.deviceChannelNumber = query.value("device_channel_number").toInt();
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
            config.primaryConversionCoefficient = query.value("primary_conversion_coefficient").toDouble();
            config.scaleFactor = query.value("scale_factor").toDouble();
            configs.append(config);
        }
    }

    return configs;
}

QList<VoltageModuleChannelConfig> DatabaseManager::getVoltageModuleChannelConfigsByTopic(const QString& topicName) {
    QList<VoltageModuleChannelConfig> configs;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM VoltageModuleChannelConfigTable WHERE kafka_topic_name = ? ORDER BY kafka_channel_number");
    query.addBindValue(topicName);

    if (query.exec()) {
        while (query.next()) {
            VoltageModuleChannelConfig config;
            config.id = query.value("id").toInt();
            config.deviceChannelNumber = query.value("device_channel_number").toInt();
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
            config.primaryConversionCoefficient = query.value("primary_conversion_coefficient").toDouble();
            config.scaleFactor = query.value("scale_factor").toDouble();
            configs.append(config);
        }
    }

    return configs;
}

// ==================== 开关量模块通道配置表 ====================
bool DatabaseManager::createDigitalModuleChannelConfigTable() {
    QSqlQuery query(m_database);

    QString sql = "CREATE TABLE IF NOT EXISTS DigitalModuleChannelConfigTable ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "device_channel_number INTEGER NOT NULL DEFAULT 0, "
                  "channel_name TEXT NOT NULL UNIQUE, "
                  "channel_type TEXT DEFAULT '开关量', "
                  "phase TEXT, "
                  "kafka_topic_name TEXT NOT NULL, "
                  "kafka_channel_number INTEGER NOT NULL, "
                  "UNIQUE(kafka_topic_name, kafka_channel_number)"
                  ")";

    if (!query.exec(sql)) {
        qDebug() << "Failed to create DigitalModuleChannelConfigTable:" << query.lastError().text();
        return false;
    }

    // 检查并处理已存在的表没有 device_channel_number 字段的情况（数据库升级）
    QSqlQuery pragmaQuery(m_database);
    bool hasDeviceChannelNumber = false;
    if (pragmaQuery.exec("PRAGMA table_info(DigitalModuleChannelConfigTable)")) {
        while (pragmaQuery.next()) {
            if (pragmaQuery.value(1).toString() == "device_channel_number") {
                hasDeviceChannelNumber = true;
                break;
            }
        }
    }
    if (!hasDeviceChannelNumber) {
        qDebug() << "Adding device_channel_number column to DigitalModuleChannelConfigTable";
        if (!query.exec("ALTER TABLE DigitalModuleChannelConfigTable ADD COLUMN device_channel_number INTEGER NOT NULL DEFAULT 0")) {
            qDebug() << "Failed to add device_channel_number column:" << query.lastError().text();
            return false;
        }
    }

    return true;
}

bool DatabaseManager::saveDigitalModuleChannelConfig(const DigitalModuleChannelConfig& config) {
    QSqlQuery query(m_database);

    if (config.id <= 0) {
        // 新增
        query.prepare("INSERT INTO DigitalModuleChannelConfigTable "
                      "(device_channel_number, channel_name, channel_type, phase, kafka_topic_name, kafka_channel_number) "
                      "VALUES (?, ?, ?, ?, ?, ?)");
        query.addBindValue(config.deviceChannelNumber);
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
    } else {
        // 更新
        query.prepare("UPDATE DigitalModuleChannelConfigTable SET "
                      "device_channel_number = ?, channel_name = ?, channel_type = ?, phase = ?, "
                      "kafka_topic_name = ?, kafka_channel_number = ? "
                      "WHERE id = ?");
        query.addBindValue(config.deviceChannelNumber);
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
        query.addBindValue(config.id);
    }

    if (!query.exec()) {
        qDebug() << "Failed to save DigitalModuleChannelConfig:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::updateDigitalModuleChannelConfig(const DigitalModuleChannelConfig& config) {
    return saveDigitalModuleChannelConfig(config);
}

bool DatabaseManager::deleteDigitalModuleChannelConfig(int id) {
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM DigitalModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(id);
    return query.exec();
}

DigitalModuleChannelConfig DatabaseManager::loadDigitalModuleChannelConfig(int id) {
    DigitalModuleChannelConfig config;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM DigitalModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(id);

    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.deviceChannelNumber = query.value("device_channel_number").toInt();
        config.channelName = query.value("channel_name").toString();
        config.channelType = query.value("channel_type").toString();
        config.phase = query.value("phase").toString();
        config.kafkaTopicName = query.value("kafka_topic_name").toString();
        config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
    }

    return config;
}

QList<DigitalModuleChannelConfig> DatabaseManager::getAllDigitalModuleChannelConfigs() {
    QList<DigitalModuleChannelConfig> configs;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM DigitalModuleChannelConfigTable ORDER BY id");

    if (query.exec()) {
        while (query.next()) {
            DigitalModuleChannelConfig config;
            config.id = query.value("id").toInt();
            config.deviceChannelNumber = query.value("device_channel_number").toInt();
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            configs.append(config);
        }
    }

    return configs;
}

QList<DigitalModuleChannelConfig> DatabaseManager::getDigitalModuleChannelConfigsByTopic(const QString& topicName) {
    QList<DigitalModuleChannelConfig> configs;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM DigitalModuleChannelConfigTable WHERE kafka_topic_name = ? ORDER BY kafka_channel_number");
    query.addBindValue(topicName);

    if (query.exec()) {
        while (query.next()) {
            DigitalModuleChannelConfig config;
            config.id = query.value("id").toInt();
            config.deviceChannelNumber = query.value("device_channel_number").toInt();
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            configs.append(config);
        }
    }

    return configs;
}

// ==================== 电压模拟量通道配置表 ====================
bool DatabaseManager::createVoltageAnalogChannelConfigTable() {
    QSqlQuery query(m_database);

    QString sql = "CREATE TABLE IF NOT EXISTS VoltageAnalogChannelConfigTable ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "channel_id INTEGER UNIQUE NOT NULL, "
                  "channel_name TEXT NOT NULL, "
                  "phase TEXT DEFAULT '', "
                  "high_limit_value REAL DEFAULT 120.0, "
                  "high_limit_enabled INTEGER DEFAULT 0, "
                  "low_limit_value REAL DEFAULT 80.0, "
                  "low_limit_enabled INTEGER DEFAULT 0, "
                  "sudden_change_value REAL DEFAULT 0.1, "
                  "sudden_change_enabled INTEGER DEFAULT 0, "
                  "harmonic_2nd_value REAL DEFAULT 0.1, "
                  "harmonic_2nd_enabled INTEGER DEFAULT 0, "
                  "harmonic_3rd_value REAL DEFAULT 0.1, "
                  "harmonic_3rd_enabled INTEGER DEFAULT 0, "
                  "harmonic_5th_value REAL DEFAULT 0.1, "
                  "harmonic_5th_enabled INTEGER DEFAULT 0, "
                  "harmonic_7th_value REAL DEFAULT 0.1, "
                  "harmonic_7th_enabled INTEGER DEFAULT 0, "
                  "FOREIGN KEY (channel_id) REFERENCES VoltageModuleChannelConfigTable(id) ON DELETE CASCADE"
                  ")";

    if (!query.exec(sql)) {
        qDebug() << "Failed to create VoltageAnalogChannelConfigTable:" << query.lastError().text();
        return false;
    }

    // 检查并添加phase列（数据库升级）
    QSqlQuery pragmaQuery(m_database);
    bool hasPhase = false;
    if (pragmaQuery.exec("PRAGMA table_info(VoltageAnalogChannelConfigTable)")) {
        while (pragmaQuery.next()) {
            if (pragmaQuery.value(1).toString() == "phase") {
                hasPhase = true;
                break;
            }
        }
    }
    if (!hasPhase) {
        qDebug() << "Adding phase column to VoltageAnalogChannelConfigTable";
        if (!query.exec("ALTER TABLE VoltageAnalogChannelConfigTable ADD COLUMN phase TEXT DEFAULT ''")) {
            qDebug() << "Failed to add phase column:" << query.lastError().text();
            return false;
        }
    }

    return true;
}





bool DatabaseManager::saveVoltageAnalogChannelConfig(const VoltageAnalogChannelConfig& config) {
    QSqlQuery query(m_database);

    if (config.id <= 0) {
        // 新增
        query.prepare("INSERT INTO VoltageAnalogChannelConfigTable "
                      "(channel_id, channel_name, phase, high_limit_value, high_limit_enabled, "
                      "low_limit_value, low_limit_enabled, sudden_change_value, sudden_change_enabled, "
                      "harmonic_2nd_value, harmonic_2nd_enabled, harmonic_3rd_value, harmonic_3rd_enabled, "
                      "harmonic_5th_value, harmonic_5th_enabled, harmonic_7th_value, harmonic_7th_enabled) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");

        query.addBindValue(config.channelId);
        query.addBindValue(config.channelName);
        query.addBindValue(config.phase);
        query.addBindValue(config.highLimitValue);
        query.addBindValue(config.highLimitEnabled);
        query.addBindValue(config.lowLimitValue);
        query.addBindValue(config.lowLimitEnabled);
        query.addBindValue(config.suddenChangeValue);
        query.addBindValue(config.suddenChangeEnabled);
        query.addBindValue(config.harmonic2ndValue);
        query.addBindValue(config.harmonic2ndEnabled);
        query.addBindValue(config.harmonic3rdValue);
        query.addBindValue(config.harmonic3rdEnabled);
        query.addBindValue(config.harmonic5thValue);
        query.addBindValue(config.harmonic5thEnabled);
        query.addBindValue(config.harmonic7thValue);
        query.addBindValue(config.harmonic7thEnabled);
    } else {
        // 更新（phase不应被用户修改，所以这里不更新phase）
        query.prepare("UPDATE VoltageAnalogChannelConfigTable SET "
                      "high_limit_value = ?, high_limit_enabled = ?, "
                      "low_limit_value = ?, low_limit_enabled = ?, "
                      "sudden_change_value = ?, sudden_change_enabled = ?, "
                      "harmonic_2nd_value = ?, harmonic_2nd_enabled = ?, "
                      "harmonic_3rd_value = ?, harmonic_3rd_enabled = ?, "
                      "harmonic_5th_value = ?, harmonic_5th_enabled = ?, "
                      "harmonic_7th_value = ?, harmonic_7th_enabled = ? "
                      "WHERE id = ?");

        query.addBindValue(config.highLimitValue);
        query.addBindValue(config.highLimitEnabled);
        query.addBindValue(config.lowLimitValue);
        query.addBindValue(config.lowLimitEnabled);
        query.addBindValue(config.suddenChangeValue);
        query.addBindValue(config.suddenChangeEnabled);
        query.addBindValue(config.harmonic2ndValue);
        query.addBindValue(config.harmonic2ndEnabled);
        query.addBindValue(config.harmonic3rdValue);
        query.addBindValue(config.harmonic3rdEnabled);
        query.addBindValue(config.harmonic5thValue);
        query.addBindValue(config.harmonic5thEnabled);
        query.addBindValue(config.harmonic7thValue);
        query.addBindValue(config.harmonic7thEnabled);
        query.addBindValue(config.id);
    }

    if (!query.exec()) {
        qDebug() << "Failed to save VoltageAnalogChannelConfig:" << query.lastError().text();
        return false;
    }

    return true;
}


bool DatabaseManager::updateVoltageAnalogChannelConfig(const VoltageAnalogChannelConfig& config) {
    return saveVoltageAnalogChannelConfig(config);
}

bool DatabaseManager::deleteVoltageAnalogChannelConfig(int id) {
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM VoltageAnalogChannelConfigTable WHERE id = ?");
    query.addBindValue(id);
    return query.exec();
}

VoltageAnalogChannelConfig DatabaseManager::loadVoltageAnalogChannelConfig(int id) {
    VoltageAnalogChannelConfig config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM VoltageAnalogChannelConfigTable WHERE id = ?");
    query.addBindValue(id);
    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.channelId = query.value("channel_id").toInt();
        config.channelName = query.value("channel_name").toString();
        config.phase = query.value("phase").toString();
        config.highLimitValue = query.value("high_limit_value").toDouble();
        config.highLimitEnabled = query.value("high_limit_enabled").toInt();
        config.lowLimitValue = query.value("low_limit_value").toDouble();
        config.lowLimitEnabled = query.value("low_limit_enabled").toInt();
        config.suddenChangeValue = query.value("sudden_change_value").toDouble();
        config.suddenChangeEnabled = query.value("sudden_change_enabled").toInt();
        config.harmonic2ndValue = query.value("harmonic_2nd_value").toDouble();
        config.harmonic2ndEnabled = query.value("harmonic_2nd_enabled").toInt();
        config.harmonic3rdValue = query.value("harmonic_3rd_value").toDouble();
        config.harmonic3rdEnabled = query.value("harmonic_3rd_enabled").toInt();
        config.harmonic5thValue = query.value("harmonic_5th_value").toDouble();
        config.harmonic5thEnabled = query.value("harmonic_5th_enabled").toInt();
        config.harmonic7thValue = query.value("harmonic_7th_value").toDouble();
        config.harmonic7thEnabled = query.value("harmonic_7th_enabled").toInt();
    }
    return config;
}


VoltageAnalogChannelConfig DatabaseManager::loadVoltageAnalogChannelConfigByChannelId(int channelId) {
    VoltageAnalogChannelConfig config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM VoltageAnalogChannelConfigTable WHERE channel_id = ?");
    query.addBindValue(channelId);
    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.channelId = query.value("channel_id").toInt();
        config.channelName = query.value("channel_name").toString();
        config.phase = query.value("phase").toString();
        config.highLimitValue = query.value("high_limit_value").toDouble();
        config.highLimitEnabled = query.value("high_limit_enabled").toInt();
        config.lowLimitValue = query.value("low_limit_value").toDouble();
        config.lowLimitEnabled = query.value("low_limit_enabled").toInt();
        config.suddenChangeValue = query.value("sudden_change_value").toDouble();
        config.suddenChangeEnabled = query.value("sudden_change_enabled").toInt();
        config.harmonic2ndValue = query.value("harmonic_2nd_value").toDouble();
        config.harmonic2ndEnabled = query.value("harmonic_2nd_enabled").toInt();
        config.harmonic3rdValue = query.value("harmonic_3rd_value").toDouble();
        config.harmonic3rdEnabled = query.value("harmonic_3rd_enabled").toInt();
        config.harmonic5thValue = query.value("harmonic_5th_value").toDouble();
        config.harmonic5thEnabled = query.value("harmonic_5th_enabled").toInt();
        config.harmonic7thValue = query.value("harmonic_7th_value").toDouble();
        config.harmonic7thEnabled = query.value("harmonic_7th_enabled").toInt();
    }
    return config;
}

QList<VoltageAnalogChannelConfig> DatabaseManager::getAllVoltageAnalogChannelConfigs() {
    QList<VoltageAnalogChannelConfig> configs;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM VoltageAnalogChannelConfigTable ORDER BY channel_id");
    if (query.exec()) {
        while (query.next()) {
            VoltageAnalogChannelConfig config;
            config.id = query.value("id").toInt();
            config.channelId = query.value("channel_id").toInt();
            config.channelName = query.value("channel_name").toString();
            config.phase = query.value("phase").toString();
            config.highLimitValue = query.value("high_limit_value").toDouble();
            config.highLimitEnabled = query.value("high_limit_enabled").toInt();
            config.lowLimitValue = query.value("low_limit_value").toDouble();
            config.lowLimitEnabled = query.value("low_limit_enabled").toInt();
            config.suddenChangeValue = query.value("sudden_change_value").toDouble();
            config.suddenChangeEnabled = query.value("sudden_change_enabled").toInt();
            config.harmonic2ndValue = query.value("harmonic_2nd_value").toDouble();
            config.harmonic2ndEnabled = query.value("harmonic_2nd_enabled").toInt();
            config.harmonic3rdValue = query.value("harmonic_3rd_value").toDouble();
            config.harmonic3rdEnabled = query.value("harmonic_3rd_enabled").toInt();
            config.harmonic5thValue = query.value("harmonic_5th_value").toDouble();
            config.harmonic5thEnabled = query.value("harmonic_5th_enabled").toInt();
            config.harmonic7thValue = query.value("harmonic_7th_value").toDouble();
            config.harmonic7thEnabled = query.value("harmonic_7th_enabled").toInt();
            configs.append(config);
        }
    }
    return configs;
}
QList<VoltageAnalogChannelConfig> DatabaseManager::getVoltageAnalogChannelConfigsByTopic(const QString& topicName) {
    Q_UNUSED(topicName);
    return getAllVoltageAnalogChannelConfigs();
}


// ==================== 电流模拟量通道配置表 ====================
bool DatabaseManager::createCurrentAnalogChannelConfigTable() {
    QSqlQuery query(m_database);

    QString sql = "CREATE TABLE IF NOT EXISTS CurrentAnalogChannelConfigTable ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "channel_id INTEGER UNIQUE NOT NULL, "
                  "channel_name TEXT NOT NULL, "
                  "phase TEXT DEFAULT '', "
                  "high_limit_value REAL DEFAULT 6.0, "
                  "high_limit_enabled INTEGER DEFAULT 0, "
                  "low_limit_value REAL DEFAULT 0.1, "
                  "low_limit_enabled INTEGER DEFAULT 0, "
                  "sudden_change_value REAL DEFAULT 0.5, "
                  "sudden_change_enabled INTEGER DEFAULT 0, "
                  "current_difference_value REAL DEFAULT 0.2, "
                  "current_difference_enabled INTEGER DEFAULT 0, "
                  "FOREIGN KEY (channel_id) REFERENCES CurrentModuleChannelConfigTable(id) ON DELETE CASCADE"
                  ")";

    if (!query.exec(sql)) {
        qDebug() << "Failed to create CurrentAnalogChannelConfigTable:" << query.lastError().text();
        return false;
    }

    // 检查并添加phase列（数据库升级）
    QSqlQuery pragmaQuery(m_database);
    bool hasPhase = false;
    if (pragmaQuery.exec("PRAGMA table_info(CurrentAnalogChannelConfigTable)")) {
        while (pragmaQuery.next()) {
            if (pragmaQuery.value(1).toString() == "phase") {
                hasPhase = true;
                break;
            }
        }
    }
    if (!hasPhase) {
        qDebug() << "Adding phase column to CurrentAnalogChannelConfigTable";
        if (!query.exec("ALTER TABLE CurrentAnalogChannelConfigTable ADD COLUMN phase TEXT DEFAULT ''")) {
            qDebug() << "Failed to add phase column:" << query.lastError().text();
            return false;
        }
    }

    return true;
}

bool DatabaseManager::saveCurrentAnalogChannelConfig(const CurrentAnalogChannelConfig& config) {
    QSqlQuery query(m_database);

    if (config.id <= 0) {
        // 新增
        query.prepare("INSERT INTO CurrentAnalogChannelConfigTable "
                      "(channel_id, channel_name, phase, high_limit_value, high_limit_enabled, "
                      "low_limit_value, low_limit_enabled, sudden_change_value, sudden_change_enabled, "
                      "current_difference_value, current_difference_enabled) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");

        query.addBindValue(config.channelId);
        query.addBindValue(config.channelName);
        query.addBindValue(config.phase);
        query.addBindValue(config.highLimitValue);
        query.addBindValue(config.highLimitEnabled);
        query.addBindValue(config.lowLimitValue);
        query.addBindValue(config.lowLimitEnabled);
        query.addBindValue(config.suddenChangeValue);
        query.addBindValue(config.suddenChangeEnabled);
        query.addBindValue(config.currentDifferenceValue);
        query.addBindValue(config.currentDifferenceEnabled);
    } else {
        // 更新
        query.prepare("UPDATE CurrentAnalogChannelConfigTable SET "
                      "high_limit_value = ?, high_limit_enabled = ?, "
                      "low_limit_value = ?, low_limit_enabled = ?, "
                      "sudden_change_value = ?, sudden_change_enabled = ?, "
                      "current_difference_value = ?, current_difference_enabled = ? "
                      "WHERE id = ?");

        query.addBindValue(config.highLimitValue);
        query.addBindValue(config.highLimitEnabled);
        query.addBindValue(config.lowLimitValue);
        query.addBindValue(config.lowLimitEnabled);
        query.addBindValue(config.suddenChangeValue);
        query.addBindValue(config.suddenChangeEnabled);
        query.addBindValue(config.currentDifferenceValue);
        query.addBindValue(config.currentDifferenceEnabled);
        query.addBindValue(config.id);
    }

    if (!query.exec()) {
        qDebug() << "Failed to save CurrentAnalogChannelConfig:" << query.lastError().text();
        return false;
    }

    return true;
}



bool DatabaseManager::updateCurrentAnalogChannelConfig(const CurrentAnalogChannelConfig& config) {
    return saveCurrentAnalogChannelConfig(config);
}

bool DatabaseManager::deleteCurrentAnalogChannelConfig(int id) {
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM CurrentAnalogChannelConfigTable WHERE id = ?");
    query.addBindValue(id);
    return query.exec();
}

CurrentAnalogChannelConfig DatabaseManager::loadCurrentAnalogChannelConfig(int id) {
    CurrentAnalogChannelConfig config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM CurrentAnalogChannelConfigTable WHERE id = ?");
    query.addBindValue(id);
    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.channelId = query.value("channel_id").toInt();
        config.channelName = query.value("channel_name").toString();
        config.phase = query.value("phase").toString();
        config.highLimitValue = query.value("high_limit_value").toDouble();
        config.highLimitEnabled = query.value("high_limit_enabled").toInt();
        config.lowLimitValue = query.value("low_limit_value").toDouble();
        config.lowLimitEnabled = query.value("low_limit_enabled").toInt();
        config.suddenChangeValue = query.value("sudden_change_value").toDouble();
        config.suddenChangeEnabled = query.value("sudden_change_enabled").toInt();
        config.currentDifferenceValue = query.value("current_difference_value").toDouble();
        config.currentDifferenceEnabled = query.value("current_difference_enabled").toInt();
    }
    return config;
}
CurrentAnalogChannelConfig DatabaseManager::loadCurrentAnalogChannelConfigByChannelId(int channelId) {
    CurrentAnalogChannelConfig config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM CurrentAnalogChannelConfigTable WHERE channel_id = ?");
    query.addBindValue(channelId);
    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.channelId = query.value("channel_id").toInt();
        config.channelName = query.value("channel_name").toString();
        config.phase = query.value("phase").toString();
        config.highLimitValue = query.value("high_limit_value").toDouble();
        config.highLimitEnabled = query.value("high_limit_enabled").toInt();
        config.lowLimitValue = query.value("low_limit_value").toDouble();
        config.lowLimitEnabled = query.value("low_limit_enabled").toInt();
        config.suddenChangeValue = query.value("sudden_change_value").toDouble();
        config.suddenChangeEnabled = query.value("sudden_change_enabled").toInt();
        config.currentDifferenceValue = query.value("current_difference_value").toDouble();
        config.currentDifferenceEnabled = query.value("current_difference_enabled").toInt();
    }
    return config;
}

QList<CurrentAnalogChannelConfig> DatabaseManager::getAllCurrentAnalogChannelConfigs() {
    QList<CurrentAnalogChannelConfig> configs;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM CurrentAnalogChannelConfigTable ORDER BY channel_id");
    if (query.exec()) {
        while (query.next()) {
            CurrentAnalogChannelConfig config;
            config.id = query.value("id").toInt();
            config.channelId = query.value("channel_id").toInt();
            config.channelName = query.value("channel_name").toString();
            config.phase = query.value("phase").toString();
            config.highLimitValue = query.value("high_limit_value").toDouble();
            config.highLimitEnabled = query.value("high_limit_enabled").toInt();
            config.lowLimitValue = query.value("low_limit_value").toDouble();
            config.lowLimitEnabled = query.value("low_limit_enabled").toInt();
            config.suddenChangeValue = query.value("sudden_change_value").toDouble();
            config.suddenChangeEnabled = query.value("sudden_change_enabled").toInt();
            config.currentDifferenceValue = query.value("current_difference_value").toDouble();
            config.currentDifferenceEnabled = query.value("current_difference_enabled").toInt();
            configs.append(config);
        }
    }
    return configs;
}


// ==================== 开关量通道配置表 ====================
bool DatabaseManager::createDigitalChannelConfigTable() {
    QSqlQuery query(m_database);

    QString sql = "CREATE TABLE IF NOT EXISTS DigitalChannelConfigTable ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "channel_id INTEGER UNIQUE NOT NULL, "
                  "channel_name TEXT NOT NULL, "
                  "enabled INTEGER DEFAULT 0, "
                  "trigger_mode INTEGER DEFAULT 3, "
                  "FOREIGN KEY (channel_id) REFERENCES DigitalModuleChannelConfigTable(id) ON DELETE CASCADE"
                  ")";

    if (!query.exec(sql)) {
        qDebug() << "Failed to create DigitalChannelConfigTable:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::saveDigitalChannelConfig(const DigitalChannelConfig& config) {
    QSqlQuery query(m_database);

    if (config.id <= 0) {
        // 新增
        query.prepare("INSERT INTO DigitalChannelConfigTable "
                      "(channel_id, channel_name, enabled, trigger_mode) "
                      "VALUES (?, ?, ?, ?)");

        query.addBindValue(config.channelId);
        query.addBindValue(config.channelName);
        query.addBindValue(config.enabled);
        query.addBindValue(config.triggerMode);
    } else {
        // 更新
        query.prepare("UPDATE DigitalChannelConfigTable SET "
                      "enabled = ?, trigger_mode = ? "
                      "WHERE id = ?");

        query.addBindValue(config.enabled);
        query.addBindValue(config.triggerMode);
        query.addBindValue(config.id);
    }

    if (!query.exec()) {
        qDebug() << "Failed to save DigitalChannelConfig:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::updateDigitalChannelConfig(const DigitalChannelConfig& config) {
    return saveDigitalChannelConfig(config);
}

bool DatabaseManager::deleteDigitalChannelConfig(int id) {
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM DigitalChannelConfigTable WHERE id = ?");
    query.addBindValue(id);
    return query.exec();
}

DigitalChannelConfig DatabaseManager::loadDigitalChannelConfig(int id) {
    DigitalChannelConfig config;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM DigitalChannelConfigTable WHERE id = ?");
    query.addBindValue(id);

    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.channelId = query.value("channel_id").toInt();
        config.channelName = query.value("channel_name").toString();
        config.enabled = query.value("enabled").toInt();
        config.triggerMode = query.value("trigger_mode").toInt();
    }

    return config;
}

DigitalChannelConfig DatabaseManager::loadDigitalChannelConfigByChannelId(int channelId) {
    DigitalChannelConfig config;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM DigitalChannelConfigTable WHERE channel_id = ?");
    query.addBindValue(channelId);

    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.channelId = query.value("channel_id").toInt();
        config.channelName = query.value("channel_name").toString();
        config.enabled = query.value("enabled").toInt();
        config.triggerMode = query.value("trigger_mode").toInt();
    }

    return config;
}

QList<DigitalChannelConfig> DatabaseManager::getAllDigitalChannelConfigs() {
    QList<DigitalChannelConfig> configs;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM DigitalChannelConfigTable ORDER BY channel_id");

    if (query.exec()) {
        while (query.next()) {
            DigitalChannelConfig config;
            config.id = query.value("id").toInt();
            config.channelId = query.value("channel_id").toInt();
            config.channelName = query.value("channel_name").toString();
            config.enabled = query.value("enabled").toInt();
            config.triggerMode = query.value("trigger_mode").toInt();
            configs.append(config);
        }
    }

    return configs;
}

// ==================== 同步方法 ====================

bool DatabaseManager::syncVoltageAnalogChannelsFromModuleConfig() {
    QSqlQuery query(m_database);

    // 检查表是否存在
    if (!query.exec("SELECT name FROM sqlite_master WHERE type='table' AND name='VoltageAnalogChannelConfigTable'")) {
        qDebug() << "Error checking table existence:" << query.lastError().text();
        return false;
    }

    bool tableExists = query.next();
    if (!tableExists) {
        if (!createVoltageAnalogChannelConfigTable()) {
            return false;
        }
    }

    // 获取所有电压模块通道配置
    QList<VoltageModuleChannelConfig> moduleConfigs = getAllVoltageModuleChannelConfigs();

    m_database.transaction();

    try {
        // 1. 删除孤儿记录（在模块配置中已不存在的通道）
        QSet<int> existingChannelIds;
        query.prepare("SELECT channel_id FROM VoltageAnalogChannelConfigTable");
        if (!query.exec()) {
            qDebug() << "Error getting existing channel ids:" << query.lastError().text();
            m_database.rollback();
            return false;
        }
        while (query.next()) {
            existingChannelIds.insert(query.value(0).toInt());
        }

        QSet<int> moduleChannelIds;
        for (const auto& moduleConfig : moduleConfigs) {
            moduleChannelIds.insert(moduleConfig.id);
        }

        QSet<int> toDelete = existingChannelIds - moduleChannelIds;
        for (int channelId : toDelete) {
            query.prepare("DELETE FROM VoltageAnalogChannelConfigTable WHERE channel_id = ?");
            query.addBindValue(channelId);
            if (!query.exec()) {
                qDebug() << "Error deleting orphan channel" << channelId << ":" << query.lastError().text();
                m_database.rollback();
                return false;
            }
        }

        // 2. 处理现有通道（插入或更新）
        for (const auto& moduleConfig : moduleConfigs) {
            query.prepare("SELECT id FROM VoltageAnalogChannelConfigTable WHERE channel_id = ?");
            query.addBindValue(moduleConfig.id);
            if (!query.exec()) {
                qDebug() << "Error checking channel existence:" << query.lastError().text();
                m_database.rollback();
                return false;
            }

            if (!query.next()) {
                // 不存在，创建默认配置（包含phase）
                query.prepare("INSERT INTO VoltageAnalogChannelConfigTable "
                              "(channel_id, channel_name, phase, "
                              "high_limit_value, high_limit_enabled, "
                              "low_limit_value, low_limit_enabled, "
                              "sudden_change_value, sudden_change_enabled, "
                              "harmonic_2nd_value, harmonic_2nd_enabled, "
                              "harmonic_3rd_value, harmonic_3rd_enabled, "
                              "harmonic_5th_value, harmonic_5th_enabled, "
                              "harmonic_7th_value, harmonic_7th_enabled) "
                              "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");

                query.addBindValue(moduleConfig.id);
                query.addBindValue(moduleConfig.channelName);
                query.addBindValue(moduleConfig.phase);
                query.addBindValue(120.0);
                query.addBindValue(0);   // high_limit_enabled
                query.addBindValue(80.0);
                query.addBindValue(0);    // low_limit_enabled
                query.addBindValue(0.1);
                query.addBindValue(0);    // sudden_change_enabled
                query.addBindValue(0.1);
                query.addBindValue(0);    // harmonic_2nd_enabled
                query.addBindValue(0.1);
                query.addBindValue(0);    // harmonic_3rd_enabled
                query.addBindValue(0.1);
                query.addBindValue(0);    // harmonic_5th_enabled
                query.addBindValue(0.1);
                query.addBindValue(0);    // harmonic_7th_enabled

                if (!query.exec()) {
                    qDebug() << "Error inserting default config for channel" << moduleConfig.id
                             << ":" << query.lastError().text();
                    m_database.rollback();
                    return false;
                }
            } else {
                // 已存在，更新通道名称和相别
                query.prepare("UPDATE VoltageAnalogChannelConfigTable SET channel_name = ?, phase = ? WHERE channel_id = ?");
                query.addBindValue(moduleConfig.channelName);
                query.addBindValue(moduleConfig.phase);
                query.addBindValue(moduleConfig.id);

                if (!query.exec()) {
                    qDebug() << "Error updating channel name/phase for channel" << moduleConfig.id
                             << ":" << query.lastError().text();
                    m_database.rollback();
                    return false;
                }
            }
        }

        m_database.commit();
        return true;

    } catch (...) {
        m_database.rollback();
        return false;
    }
}

bool DatabaseManager::syncCurrentAnalogChannelsFromModuleConfig() {
    QSqlQuery query(m_database);

    if (!query.exec("SELECT name FROM sqlite_master WHERE type='table' AND name='CurrentAnalogChannelConfigTable'")) {
        qDebug() << "Error checking table existence:" << query.lastError().text();
        return false;
    }

    bool tableExists = query.next();
    if (!tableExists) {
        if (!createCurrentAnalogChannelConfigTable()) {
            return false;
        }
    }

    QList<CurrentModuleChannelConfig> moduleConfigs = getAllCurrentModuleChannelConfigs();

    m_database.transaction();

    try {
        // 1. 删除孤儿记录
        QSet<int> existingChannelIds;
        query.prepare("SELECT channel_id FROM CurrentAnalogChannelConfigTable");
        if (!query.exec()) {
            qDebug() << "Error getting existing channel ids:" << query.lastError().text();
            m_database.rollback();
            return false;
        }
        while (query.next()) {
            existingChannelIds.insert(query.value(0).toInt());
        }

        QSet<int> moduleChannelIds;
        for (const auto& moduleConfig : moduleConfigs) {
            moduleChannelIds.insert(moduleConfig.id);
        }

        QSet<int> toDelete = existingChannelIds - moduleChannelIds;
        for (int channelId : toDelete) {
            query.prepare("DELETE FROM CurrentAnalogChannelConfigTable WHERE channel_id = ?");
            query.addBindValue(channelId);
            if (!query.exec()) {
                qDebug() << "Error deleting orphan channel" << channelId << ":" << query.lastError().text();
                m_database.rollback();
                return false;
            }
        }

        // 2. 处理现有通道
        for (const auto& moduleConfig : moduleConfigs) {
            query.prepare("SELECT id FROM CurrentAnalogChannelConfigTable WHERE channel_id = ?");
            query.addBindValue(moduleConfig.id);
            if (!query.exec()) {
                qDebug() << "Error checking channel existence:" << query.lastError().text();
                m_database.rollback();
                return false;
            }

            if (!query.next()) {
                query.prepare("INSERT INTO CurrentAnalogChannelConfigTable "
                              "(channel_id, channel_name, phase, "
                              "high_limit_value, high_limit_enabled, "
                              "low_limit_value, low_limit_enabled, "
                              "sudden_change_value, sudden_change_enabled, "
                              "current_difference_value, current_difference_enabled) "
                              "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");

                query.addBindValue(moduleConfig.id);
                query.addBindValue(moduleConfig.channelName);
                query.addBindValue(moduleConfig.phase);
                query.addBindValue(6.0);
                query.addBindValue(0);   // high_limit_enabled
                query.addBindValue(0.1);
                query.addBindValue(0);    // low_limit_enabled
                query.addBindValue(0.5);
                query.addBindValue(0);    // sudden_change_enabled
                query.addBindValue(0.2);
                query.addBindValue(0);    // current_difference_enabled

                if (!query.exec()) {
                    qDebug() << "Error inserting default config for channel" << moduleConfig.id
                             << ":" << query.lastError().text();
                    m_database.rollback();
                    return false;
                }
            } else {
                query.prepare("UPDATE CurrentAnalogChannelConfigTable SET channel_name = ?, phase = ? WHERE channel_id = ?");
                query.addBindValue(moduleConfig.channelName);
                query.addBindValue(moduleConfig.phase);
                query.addBindValue(moduleConfig.id);

                if (!query.exec()) {
                    qDebug() << "Error updating channel name/phase for channel" << moduleConfig.id
                             << ":" << query.lastError().text();
                    m_database.rollback();
                    return false;
                }
            }
        }

        m_database.commit();
        return true;

    } catch (...) {
        m_database.rollback();
        return false;
    }
}
bool DatabaseManager::syncDigitalChannelsFromModuleConfig() {
    QSqlQuery query(m_database);

    if (!query.exec("SELECT name FROM sqlite_master WHERE type='table' AND name='DigitalChannelConfigTable'")) {
        qDebug() << "Error checking table existence:" << query.lastError().text();
        return false;
    }

    bool tableExists = query.next();
    if (!tableExists) {
        if (!createDigitalChannelConfigTable()) {
            return false;
        }
    }

    QList<DigitalModuleChannelConfig> moduleConfigs = getAllDigitalModuleChannelConfigs();

    m_database.transaction();

    try {
        for (const auto& moduleConfig : moduleConfigs) {
            query.prepare("SELECT id FROM DigitalChannelConfigTable WHERE channel_id = ?");
            query.addBindValue(moduleConfig.id);

            if (!query.exec()) {
                qDebug() << "Error checking channel existence:" << query.lastError().text();
                m_database.rollback();
                return false;
            }

            if (!query.next()) {
                query.prepare("INSERT INTO DigitalChannelConfigTable "
                              "(channel_id, channel_name, enabled, trigger_mode) "
                              "VALUES (?, ?, ?, ?)");

                query.addBindValue(moduleConfig.id);
                query.addBindValue(moduleConfig.channelName);
                query.addBindValue(0);  // enabled - 默认不启用
                query.addBindValue(3);

                if (!query.exec()) {
                    qDebug() << "Error inserting default config for channel" << moduleConfig.id
                             << ":" << query.lastError().text();
                    m_database.rollback();
                    return false;
                }
            } else {
                query.prepare("UPDATE DigitalChannelConfigTable SET channel_name = ? WHERE channel_id = ?");
                query.addBindValue(moduleConfig.channelName);
                query.addBindValue(moduleConfig.id);

                if (!query.exec()) {
                    qDebug() << "Error updating channel name for channel" << moduleConfig.id
                             << ":" << query.lastError().text();
                    m_database.rollback();
                    return false;
                }
            }
        }

        m_database.commit();
        return true;

    } catch (...) {
        m_database.rollback();
        return false;
    }
}
bool DatabaseManager::syncJudgmentConfigs(const QString& sourceTable,
                                          const QString& stationName,
                                          const QString& recDevId)
{
    if (!m_database.transaction()) {
        qDebug() << "Failed to start transaction for syncJudgmentConfigs";
        return false;
    }

    // 1. 删除该来源表在当前厂站/设备下的所有旧记录
    QSqlQuery delQuery(m_database);
    delQuery.prepare("DELETE FROM JudgmentTypeDefinitionTable WHERE source_table = :source_table "
                     "AND station_name = :station_name AND rec_dev_id = :rec_dev_id");
    delQuery.bindValue(":source_table", sourceTable);
    delQuery.bindValue(":station_name", stationName);
    delQuery.bindValue(":rec_dev_id", recDevId);
    if (!delQuery.exec()) {
        qDebug() << "Failed to delete old judgment configs:" << delQuery.lastError().text();
        m_database.rollback();
        return false;
    }

    // 2. 获取映射
    auto mappings = getJudgmentMappings();

    QSqlQuery insertQuery(m_database);
    insertQuery.prepare("INSERT INTO JudgmentTypeDefinitionTable "
                        "(source_table, judgment_field, station_name, rec_dev_id, component_id, "
                        "strategy_id, strategy_name, parameter_fields, channel_fields) "
                        "VALUES (:source_table, :judgment_field, :station_name, :rec_dev_id, :component_id, "
                        ":strategy_id, :strategy_name, :parameter_fields, :channel_fields)");

    for (const auto& map : mappings) {
        if (map.sourceTable != sourceTable) continue;

        // 构建查询SQL
        QString sql;
        if (sourceTable == "DigitalChannelConfigTable") {
            sql = "SELECT d.channel_id, d.enabled, d.trigger_mode, m.phase "
                  "FROM DigitalChannelConfigTable d "
                  "JOIN DigitalModuleChannelConfigTable m ON d.channel_id = m.id";
        } else if (sourceTable == "VoltageAnalogChannelConfigTable") {
            sql = "SELECT v.channel_id, v.phase, v.high_limit_enabled, v.low_limit_enabled, v.sudden_change_enabled, "
                  "v.harmonic_2nd_enabled, v.harmonic_3rd_enabled, v.harmonic_5th_enabled, v.harmonic_7th_enabled, "
                  "v.high_limit_value, v.low_limit_value, v.sudden_change_value, "
                  "v.harmonic_2nd_value, v.harmonic_3rd_value, v.harmonic_5th_value, v.harmonic_7th_value "
                  "FROM VoltageAnalogChannelConfigTable v";
        } else if (sourceTable == "CurrentAnalogChannelConfigTable") {
            sql = "SELECT c.channel_id, c.phase, c.high_limit_enabled, c.low_limit_enabled, c.sudden_change_enabled, c.current_difference_enabled, "
                  "c.high_limit_value, c.low_limit_value, c.sudden_change_value, c.current_difference_value "
                  "FROM CurrentAnalogChannelConfigTable c";
        } else {
            qDebug() << "Unsupported source table:" << sourceTable;
            continue;
        }

        QSqlQuery query(m_database);
        if (!query.exec(sql)) {
            qDebug() << "Failed to query enabled records:" << query.lastError().text();
            m_database.rollback();
            return false;
        }

        while (query.next()) {
            bool enabled = query.value(map.judgmentField).toInt() == 1;
            if (!enabled) continue;

            double paramValue = query.value(map.parameterField).toDouble();
            QString paramJson = map.parameterTemplate.arg(paramValue, 0, 'f', 6);

            int componentId = query.value("channel_id").toInt();  // 通道自身ID作为component_id

            // 构建 channel_fields JSON
            QJsonObject channelObj;
            if (map.channelType == "digital") {
                QJsonObject digitalObj;
                digitalObj["binary"] = query.value("channel_id").toInt();
                channelObj["digital_channels"] = digitalObj;
            } else {
                QString phase = query.value("phase").toString();
                if (phase.isEmpty()) {
                    qDebug() << "Phase is empty for channel_id" << query.value("channel_id").toInt()
                             << ", skipping";
                    continue;
                }
                QString key = QString(map.channelKey).arg(phase);
                QString topKey = (map.channelType == "voltage") ? "voltage_channels" : "current_channels";

                QJsonObject innerObj;
                innerObj[key] = query.value("channel_id").toInt();
                channelObj[topKey] = innerObj;
            }
            QString channelJson = QJsonDocument(channelObj).toJson(QJsonDocument::Compact);

            insertQuery.bindValue(":source_table", sourceTable);
            insertQuery.bindValue(":judgment_field", map.judgmentField);
            insertQuery.bindValue(":station_name", stationName);
            insertQuery.bindValue(":rec_dev_id", recDevId);
            insertQuery.bindValue(":component_id", componentId);
            insertQuery.bindValue(":strategy_id", map.strategyId);
            insertQuery.bindValue(":strategy_name", map.strategyName);
            insertQuery.bindValue(":parameter_fields", paramJson);
            insertQuery.bindValue(":channel_fields", channelJson);

            if (!insertQuery.exec()) {
                qDebug() << "Failed to insert judgment config:" << insertQuery.lastError().text();
                m_database.rollback();
                return false;
            }
        }
    }

    if (!m_database.commit()) {
        qDebug() << "Failed to commit transaction for syncJudgmentConfigs";
        return false;
    }

    qDebug() << "Judgment configs synchronized for source table:" << sourceTable;
    emit judgmentConfigUpdated(sourceTable);
    return true;
}

void DatabaseManager::notifyJudgmentConfigUpdated(const QString& sourceTable)
{
    emit judgmentConfigUpdated(sourceTable);
}

bool DatabaseManager::createPrimaryComponentTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS PrimaryComponentTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            type TEXT NOT NULL,
            name TEXT NOT NULL,
            remark TEXT,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )";
    return query.exec(sql);
}

bool DatabaseManager::createBusConfigTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS BusConfigTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            bus_name TEXT NOT NULL,
            primary_voltage REAL DEFAULT 220.0,
            secondary_voltage REAL DEFAULT 100.0,
            channel_ua_id INTEGER,
            channel_ub_id INTEGER,
            channel_uc_id INTEGER,
            channel_u0_id INTEGER,
            channel_ul_id INTEGER,
            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE,
            FOREIGN KEY (channel_ua_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (channel_ub_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (channel_uc_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (channel_u0_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (channel_ul_id) REFERENCES VoltageModuleChannelConfigTable(id)
        )
    )";
    return query.exec(sql);
}

bool DatabaseManager::createBusVoltageGroupTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS BusVoltageGroupTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            positive_high_limit REAL DEFAULT 2.0,
            positive_high_enabled INTEGER DEFAULT 0,
            positive_low_limit REAL DEFAULT 5.22,
            positive_low_enabled INTEGER DEFAULT 0,
            negative_limit REAL DEFAULT 0.1,
            negative_enabled INTEGER DEFAULT 0,
            zero_high_limit REAL DEFAULT 10.0,
            zero_high_enabled INTEGER DEFAULT 0,
            zero_low_limit REAL DEFAULT 5.0,
            zero_low_enabled INTEGER DEFAULT 0,
            zero_sudden_change REAL DEFAULT 3.0,
            zero_sudden_enabled INTEGER DEFAULT 0,
            freq_high_limit REAL DEFAULT 50.5,
            freq_high_enabled INTEGER DEFAULT 0,
            freq_low_limit REAL DEFAULT 49.5,
            freq_low_enabled INTEGER DEFAULT 0,
            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE
        )
    )";
    return query.exec(sql);
}

bool DatabaseManager::savePrimaryComponent(const QVariantMap& component)
{
    QSqlQuery query(m_database);
    if (component.contains("id") && component["id"].toInt() > 0) {
        // 更新
        query.prepare("UPDATE PrimaryComponentTable SET type = :type, name = :name, remark = :remark WHERE id = :id");
        query.bindValue(":id", component["id"]);
    } else {
        // 插入
        query.prepare("INSERT INTO PrimaryComponentTable (type, name, remark) VALUES (:type, :name, :remark)");
    }
    query.bindValue(":type", component["type"]);
    query.bindValue(":name", component["name"]);
    query.bindValue(":remark", component["remark"]);
    bool ok = query.exec();
    if (ok && !component.contains("id")) {
        // 获取新插入的id
        QVariantMap& mutableComp = const_cast<QVariantMap&>(component);
        mutableComp["id"] = query.lastInsertId().toInt();
    }
    return ok;
}

QVariantMap DatabaseManager::loadPrimaryComponent(int id)
{
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM PrimaryComponentTable WHERE id = :id");
    query.bindValue(":id", id);
    if (query.exec() && query.next()) {
        QVariantMap comp;
        comp["id"] = query.value("id");
        comp["type"] = query.value("type");
        comp["name"] = query.value("name");
        comp["remark"] = query.value("remark");
        return comp;
    }
    return QVariantMap();
}

QList<QVariantMap> DatabaseManager::getAllPrimaryComponents()
{
    QList<QVariantMap> list;
    QSqlQuery query(m_database);
    query.exec("SELECT * FROM PrimaryComponentTable ORDER BY id");
    while (query.next()) {
        QVariantMap comp;
        comp["id"] = query.value("id");
        comp["type"] = query.value("type");
        comp["name"] = query.value("name");
        comp["remark"] = query.value("remark");
        list.append(comp);
    }
    return list;
}

bool DatabaseManager::deletePrimaryComponent(int id)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM PrimaryComponentTable WHERE id = :id");
    query.bindValue(":id", id);
    if (!query.exec()) {
        qDebug() << "Delete primary component failed:" << query.lastError().text();
        return false;
    }
    int affected = query.numRowsAffected();
    if (affected > 0) {
        qDebug() << "Deleted primary component id=" << id << ", rows affected:" << affected;
        return true;
    } else {
        qDebug() << "No primary component found with id=" << id;
        return false;
    }
}

bool DatabaseManager::saveBusConfig(const QVariantMap& busConfig)
{
    if (!m_database.transaction()) {
        qDebug() << "Failed to start transaction for saveBusConfig";
        return false;
    }

    QSqlQuery query(m_database);
    bool ok = false;

    auto bindChannelId = [&](const QString &placeholder, const QVariant &value) {
        const int id = value.toInt();
        if (id <= 0)
            query.bindValue(placeholder, QVariant(QMetaType::fromType<int>()));
        else
            query.bindValue(placeholder, id);
    };

    if (busConfig.contains("id") && busConfig["id"].toInt() > 0) {
        // 更新
        query.prepare(R"(
            UPDATE BusConfigTable SET
                component_id = :component_id,
                bus_name = :bus_name,
                primary_voltage = :primary_voltage,
                secondary_voltage = :secondary_voltage,
                channel_ua_id = :channel_ua_id,
                channel_ub_id = :channel_ub_id,
                channel_uc_id = :channel_uc_id,
                channel_u0_id = :channel_u0_id,
                channel_ul_id = :channel_ul_id
            WHERE id = :id
        )");
        query.bindValue(":id", busConfig["id"]);
        query.bindValue(":component_id", busConfig["component_id"]);
        query.bindValue(":bus_name", busConfig["busName"]);
        query.bindValue(":primary_voltage", busConfig["primaryVoltage"]);
        query.bindValue(":secondary_voltage", busConfig["secondaryVoltage"]);
        bindChannelId(":channel_ua_id", busConfig["channelUaId"]);
        bindChannelId(":channel_ub_id", busConfig["channelUbId"]);
        bindChannelId(":channel_uc_id", busConfig["channelUcId"]);
        bindChannelId(":channel_u0_id", busConfig["channelU0Id"]);
        bindChannelId(":channel_ul_id", busConfig["channelUlId"]);

        if (!query.exec()) {
            m_database.rollback();
            return false;
        }

        // 同步更新 PrimaryComponentTable 的名称
        QSqlQuery updateName(m_database);
        updateName.prepare("UPDATE PrimaryComponentTable SET name = :name WHERE id = :component_id");
        updateName.bindValue(":name", busConfig["busName"].toString());
        updateName.bindValue(":component_id", busConfig["component_id"]);
        if (!updateName.exec()) {
            m_database.rollback();
            return false;
        }

        ok = m_database.commit();
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO BusConfigTable
            (component_id, bus_name, primary_voltage, secondary_voltage,
             channel_ua_id, channel_ub_id, channel_uc_id, channel_u0_id, channel_ul_id)
            VALUES (:component_id, :bus_name, :primary_voltage, :secondary_voltage,
                    :channel_ua_id, :channel_ub_id, :channel_uc_id, :channel_u0_id, :channel_ul_id)
        )");
        query.bindValue(":component_id", busConfig["component_id"]);
        query.bindValue(":bus_name", busConfig["busName"]);
        query.bindValue(":primary_voltage", busConfig["primaryVoltage"]);
        query.bindValue(":secondary_voltage", busConfig["secondaryVoltage"]);
        bindChannelId(":channel_ua_id", busConfig["channelUaId"]);
        bindChannelId(":channel_ub_id", busConfig["channelUbId"]);
        bindChannelId(":channel_uc_id", busConfig["channelUcId"]);
        bindChannelId(":channel_u0_id", busConfig["channelU0Id"]);
        bindChannelId(":channel_ul_id", busConfig["channelUlId"]);

        if (!query.exec()) {
            m_database.rollback();
            return false;
        }

        ok = m_database.commit();
    }

    if (!ok) {
        qDebug() << "Failed to commit transaction for saveBusConfig";
    }
    return ok;
}

QVariantMap DatabaseManager::loadBusConfig(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM BusConfigTable WHERE component_id = :component_id");
    query.bindValue(":component_id", componentId);
    if (query.exec() && query.next()) {
        QVariantMap map;
        map["id"] = query.value("id");
        map["component_id"] = query.value("component_id");
        map["busName"] = query.value("bus_name");
        map["primaryVoltage"] = query.value("primary_voltage");
        map["secondaryVoltage"] = query.value("secondary_voltage");
        map["channelUaId"] = query.value("channel_ua_id");
        map["channelUbId"] = query.value("channel_ub_id");
        map["channelUcId"] = query.value("channel_uc_id");
        map["channelU0Id"] = query.value("channel_u0_id");
        map["channelUlId"] = query.value("channel_ul_id");
        return map;
    }
    return QVariantMap();
}

bool DatabaseManager::saveBusVoltageGroup(int componentId, const QVariantMap& config)
{
    QSqlQuery query(m_database);
    // 检查是否已存在配置
    query.prepare("SELECT id FROM BusVoltageGroupTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        // 更新
        query.prepare(R"(
            UPDATE BusVoltageGroupTable SET
                positive_high_limit = :positive_high_limit,
                positive_high_enabled = :positive_high_enabled,
                positive_low_limit = :positive_low_limit,
                positive_low_enabled = :positive_low_enabled,
                negative_limit = :negative_limit,
                negative_enabled = :negative_enabled,
                zero_high_limit = :zero_high_limit,
                zero_high_enabled = :zero_high_enabled,
                zero_low_limit = :zero_low_limit,
                zero_low_enabled = :zero_low_enabled,
                zero_sudden_change = :zero_sudden_change,
                zero_sudden_enabled = :zero_sudden_enabled,
                freq_high_limit = :freq_high_limit,
                freq_high_enabled = :freq_high_enabled,
                freq_low_limit = :freq_low_limit,
                freq_low_enabled = :freq_low_enabled
            WHERE component_id = :component_id
        )");
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO BusVoltageGroupTable (
                component_id,
                positive_high_limit, positive_high_enabled,
                positive_low_limit, positive_low_enabled,
                negative_limit, negative_enabled,
                zero_high_limit, zero_high_enabled,
                zero_low_limit, zero_low_enabled,
                zero_sudden_change, zero_sudden_enabled,
                freq_high_limit, freq_high_enabled,
                freq_low_limit, freq_low_enabled
            ) VALUES (
                :component_id,
                :positive_high_limit, :positive_high_enabled,
                :positive_low_limit, :positive_low_enabled,
                :negative_limit, :negative_enabled,
                :zero_high_limit, :zero_high_enabled,
                :zero_low_limit, :zero_low_enabled,
                :zero_sudden_change, :zero_sudden_enabled,
                :freq_high_limit, :freq_high_enabled,
                :freq_low_limit, :freq_low_enabled
            )
        )");
    }

    query.bindValue(":component_id", componentId);
    query.bindValue(":positive_high_limit", config["positive_high_limit"].toDouble());
    query.bindValue(":positive_high_enabled", config["positive_high_enabled"].toInt());
    query.bindValue(":positive_low_limit", config["positive_low_limit"].toDouble());
    query.bindValue(":positive_low_enabled", config["positive_low_enabled"].toInt());
    query.bindValue(":negative_limit", config["negative_limit"].toDouble());
    query.bindValue(":negative_enabled", config["negative_enabled"].toInt());
    query.bindValue(":zero_high_limit", config["zero_high_limit"].toDouble());
    query.bindValue(":zero_high_enabled", config["zero_high_enabled"].toInt());
    query.bindValue(":zero_low_limit", config["zero_low_limit"].toDouble());
    query.bindValue(":zero_low_enabled", config["zero_low_enabled"].toInt());
    query.bindValue(":zero_sudden_change", config["zero_sudden_change"].toDouble());
    query.bindValue(":zero_sudden_enabled", config["zero_sudden_enabled"].toInt());
    query.bindValue(":freq_high_limit", config["freq_high_limit"].toDouble());
    query.bindValue(":freq_high_enabled", config["freq_high_enabled"].toInt());
    query.bindValue(":freq_low_limit", config["freq_low_limit"].toDouble());
    query.bindValue(":freq_low_enabled", config["freq_low_enabled"].toInt());

    return query.exec();
}

QVariantMap DatabaseManager::loadBusVoltageGroup(int componentId)
{
    QVariantMap config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM BusVoltageGroupTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        config["positive_high_limit"] = query.value("positive_high_limit").toDouble();
        config["positive_high_enabled"] = query.value("positive_high_enabled").toInt();
        config["positive_low_limit"] = query.value("positive_low_limit").toDouble();
        config["positive_low_enabled"] = query.value("positive_low_enabled").toInt();
        config["negative_limit"] = query.value("negative_limit").toDouble();
        config["negative_enabled"] = query.value("negative_enabled").toInt();
        config["zero_high_limit"] = query.value("zero_high_limit").toDouble();
        config["zero_high_enabled"] = query.value("zero_high_enabled").toInt();
        config["zero_low_limit"] = query.value("zero_low_limit").toDouble();
        config["zero_low_enabled"] = query.value("zero_low_enabled").toInt();
        config["zero_sudden_change"] = query.value("zero_sudden_change").toDouble();
        config["zero_sudden_enabled"] = query.value("zero_sudden_enabled").toInt();
        config["freq_high_limit"] = query.value("freq_high_limit").toDouble();
        config["freq_high_enabled"] = query.value("freq_high_enabled").toInt();
        config["freq_low_limit"] = query.value("freq_low_limit").toDouble();
        config["freq_low_enabled"] = query.value("freq_low_enabled").toInt();
    } else {
        // 返回默认配置（当表中无记录时）
        config["positive_high_limit"] = 2.0;
        config["positive_high_enabled"] = 0;
        config["positive_low_limit"] = 5.22;
        config["positive_low_enabled"] = 0;
        config["negative_limit"] = 0.1;
        config["negative_enabled"] = 0;
        config["zero_high_limit"] = 10.0;
        config["zero_high_enabled"] = 0;
        config["zero_low_limit"] = 5.0;
        config["zero_low_enabled"] = 0;
        config["zero_sudden_change"] = 3.0;
        config["zero_sudden_enabled"] = 0;
        config["freq_high_limit"] = 50.5;
        config["freq_high_enabled"] = 0;
        config["freq_low_limit"] = 49.5;
        config["freq_low_enabled"] = 0;
    }
    return config;
}

bool DatabaseManager::deleteBusVoltageGroup(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM BusVoltageGroupTable WHERE component_id = ?");
    query.addBindValue(componentId);
    return query.exec();
}

QList<QVariantMap> DatabaseManager::getAllBusVoltageGroups()
{
    QList<QVariantMap> list;
    QSqlQuery query(m_database);
    query.exec("SELECT * FROM BusVoltageGroupTable");
    while (query.next()) {
        QVariantMap config;
        config["component_id"] = query.value("component_id").toInt();
        config["positive_high_limit"] = query.value("positive_high_limit").toDouble();
        config["positive_high_enabled"] = query.value("positive_high_enabled").toInt();
        config["positive_low_limit"] = query.value("positive_low_limit").toDouble();
        config["positive_low_enabled"] = query.value("positive_low_enabled").toInt();
        config["negative_limit"] = query.value("negative_limit").toDouble();
        config["negative_enabled"] = query.value("negative_enabled").toInt();
        config["zero_high_limit"] = query.value("zero_high_limit").toDouble();
        config["zero_high_enabled"] = query.value("zero_high_enabled").toInt();
        config["zero_low_limit"] = query.value("zero_low_limit").toDouble();
        config["zero_low_enabled"] = query.value("zero_low_enabled").toInt();
        config["zero_sudden_change"] = query.value("zero_sudden_change").toDouble();
        config["zero_sudden_enabled"] = query.value("zero_sudden_enabled").toInt();
        config["freq_high_limit"] = query.value("freq_high_limit").toDouble();
        config["freq_high_enabled"] = query.value("freq_high_enabled").toInt();
        config["freq_low_limit"] = query.value("freq_low_limit").toDouble();
        config["freq_low_enabled"] = query.value("freq_low_enabled").toInt();
        list.append(config);
    }
    return list;
}
bool DatabaseManager::syncBusJudgmentConfigs(const QString &stationName, const QString &recDevId)
{
    if (!m_database.transaction()) {
        qDebug() << "Failed to start transaction for syncBusJudgmentConfigs";
        return false;
    }

    // 1. 删除旧的母线判据记录
    QSqlQuery delQuery(m_database);
    delQuery.prepare("DELETE FROM JudgmentTypeDefinitionTable WHERE source_table = :source_table "
                     "AND station_name = :station_name AND rec_dev_id = :rec_dev_id");
    delQuery.bindValue(":source_table", "BusVoltageGroupTable");
    delQuery.bindValue(":station_name", stationName);
    delQuery.bindValue(":rec_dev_id", recDevId);
    if (!delQuery.exec()) {
        qDebug() << "Failed to delete old bus judgment configs:" << delQuery.lastError().text();
        m_database.rollback();
        return false;
    }

    // 2. 获取所有母线数据（配置 + 电压组）
    QSqlQuery query(m_database);
    QString sql = R"(
        SELECT
            b.component_id,
            b.channel_ua_id,
            b.channel_ub_id,
            b.channel_uc_id,
            b.channel_u0_id,
            b.channel_ul_id,
            v.negative_enabled,
            v.negative_limit,
            v.zero_high_enabled,
            v.zero_high_limit,
            v.freq_high_enabled,
            v.freq_high_limit,
            v.freq_low_enabled,
            v.freq_low_limit
        FROM BusConfigTable b
        LEFT JOIN BusVoltageGroupTable v ON b.component_id = v.component_id
    )";
    if (!query.exec(sql)) {
        qDebug() << "Failed to query bus data:" << query.lastError().text();
        m_database.rollback();
        return false;
    }

    // 判据映射
    struct BusJudgmentMapping {
        QString judgmentField;
        int strategyId;
        QString strategyName;
        QString paramTemplate;
        QString paramField;
    };
    QList<BusJudgmentMapping> mappings = {
        {"negative_enabled", 3, "负序电压越上限", "{\"UpperLimit\": %1}", "negative_limit"},
        {"zero_high_enabled", 4, "零序电压越上限", "{\"UpperLimit\": %1}", "zero_high_limit"},
        {"freq_high_enabled", 7, "电压频率越上限", "{\"UpperLimit\": %1}", "freq_high_limit"},
        {"freq_low_enabled", 8, "电压频率越下限", "{\"LowerLimit\": %1}", "freq_low_limit"}
    };

    // 辅助函数：构建 channel_fields JSON
    auto buildChannelFields = [&](const QSqlQuery &row) -> QString {
        QJsonObject voltageChannels;
        auto addIfValid = [&](const QString &key, const QVariant &idVar) {
            int id = idVar.toInt();
            if (id > 0) {
                voltageChannels.insert(key, id);
            }
        };
        addIfValid("phase_A", row.value("channel_ua_id"));
        addIfValid("phase_B", row.value("channel_ub_id"));
        addIfValid("phase_C", row.value("channel_uc_id"));
        addIfValid("phase_N", row.value("channel_u0_id"));
        addIfValid("phase_UL", row.value("channel_ul_id"));

        QJsonObject root;
        root["voltage_channels"] = voltageChannels;
        return QJsonDocument(root).toJson(QJsonDocument::Compact);
    };

    // 4. 遍历每条母线，插入判据记录
    QSqlQuery insertQuery(m_database);
    insertQuery.prepare("INSERT INTO JudgmentTypeDefinitionTable "
                        "(source_table, judgment_field, station_name, rec_dev_id, component_id, "
                        "strategy_id, strategy_name, parameter_fields, channel_fields) "
                        "VALUES (:source_table, :judgment_field, :station_name, :rec_dev_id, :component_id, "
                        ":strategy_id, :strategy_name, :parameter_fields, :channel_fields)");

    while (query.next()) {
        int componentId = query.value("component_id").toInt();
        QString channelFields = buildChannelFields(query);

        for (const auto &map : mappings) {
            bool enabled = query.value(map.judgmentField).toInt() == 1;
            if (!enabled) continue;

            double paramValue = query.value(map.paramField).toDouble();
            QString paramJson = map.paramTemplate.arg(paramValue, 0, 'f', 6);

            insertQuery.bindValue(":source_table", "BusVoltageGroupTable");
            insertQuery.bindValue(":judgment_field", map.judgmentField);
            insertQuery.bindValue(":station_name", stationName);
            insertQuery.bindValue(":rec_dev_id", recDevId);
            insertQuery.bindValue(":component_id", componentId);
            insertQuery.bindValue(":strategy_id", map.strategyId);
            insertQuery.bindValue(":strategy_name", map.strategyName);
            insertQuery.bindValue(":parameter_fields", paramJson);
            insertQuery.bindValue(":channel_fields", channelFields);

            if (!insertQuery.exec()) {
                qDebug() << "Failed to insert bus judgment:" << insertQuery.lastError().text();
                m_database.rollback();
                return false;
            }
        }
    }

    if (!m_database.commit()) {
        qDebug() << "Failed to commit bus judgment sync transaction";
        return false;
    }

    qDebug() << "Bus judgment configs synchronized successfully";
    emit judgmentConfigUpdated("BusVoltageGroupTable");
    return true;
}

bool DatabaseManager::createLineConfigTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS LineConfigTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            line_name TEXT NOT NULL,
            related_bus_id INTEGER,
            primary_voltage REAL DEFAULT 220.0,
            current_branch_count INTEGER DEFAULT 1,
            primary_current REAL DEFAULT 500.0,
            secondary_current REAL DEFAULT 5.0,
            branch1_direction INTEGER DEFAULT 0,
            branch1_channel_ia_id INTEGER,
            branch1_channel_ib_id INTEGER,
            branch1_channel_ic_id INTEGER,
            branch1_channel_i0_id INTEGER,
            branch2_direction INTEGER DEFAULT 0,
            branch2_channel_ia_id INTEGER,
            branch2_channel_ib_id INTEGER,
            branch2_channel_ic_id INTEGER,
            branch2_channel_i0_id INTEGER,
            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE,
            FOREIGN KEY (related_bus_id) REFERENCES PrimaryComponentTable(id),
            FOREIGN KEY (branch1_channel_ia_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch1_channel_ib_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch1_channel_ic_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch1_channel_i0_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch2_channel_ia_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch2_channel_ib_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch2_channel_ic_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch2_channel_i0_id) REFERENCES CurrentModuleChannelConfigTable(id)
        )
    )";
    return query.exec(sql);
}

bool DatabaseManager::createLineCurrentGroupTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS LineCurrentGroupTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            negative_high_limit REAL DEFAULT 0.10,
            negative_high_enabled INTEGER DEFAULT 0,
            zero_current_limit REAL DEFAULT 0.1,
            zero_current_enabled INTEGER DEFAULT 0,
            zero_sudden_change REAL DEFAULT 10.00,
            zero_sudden_enabled INTEGER DEFAULT 0,
            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE
        )
    )";
    return query.exec(sql);
}

// ==================== 线路配置相关 ====================
bool DatabaseManager::saveLineConfig(const QVariantMap& config)
{
    QSqlQuery query(m_database);
    if (config.contains("id") && config["id"].toInt() > 0) {
        // 更新
        query.prepare(R"(
            UPDATE LineConfigTable SET
                line_name = :line_name,
                related_bus_id = :related_bus_id,
                primary_voltage = :primary_voltage,
                current_branch_count = :current_branch_count,
                primary_current = :primary_current,
                secondary_current = :secondary_current,
                branch1_direction = :branch1_direction,
                branch1_channel_ia_id = :branch1_ia_id,
                branch1_channel_ib_id = :branch1_ib_id,
                branch1_channel_ic_id = :branch1_ic_id,
                branch1_channel_i0_id = :branch1_i0_id,
                branch2_direction = :branch2_direction,
                branch2_channel_ia_id = :branch2_ia_id,
                branch2_channel_ib_id = :branch2_ib_id,
                branch2_channel_ic_id = :branch2_ic_id,
                branch2_channel_i0_id = :branch2_i0_id
            WHERE id = :id
        )");
        query.bindValue(":id", config["id"]);
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO LineConfigTable (
                component_id, line_name, related_bus_id, primary_voltage,
                current_branch_count, primary_current, secondary_current,
                branch1_direction, branch1_channel_ia_id, branch1_channel_ib_id,
                branch1_channel_ic_id, branch1_channel_i0_id,
                branch2_direction, branch2_channel_ia_id, branch2_channel_ib_id,
                branch2_channel_ic_id, branch2_channel_i0_id
            ) VALUES (
                :component_id, :line_name, :related_bus_id, :primary_voltage,
                :current_branch_count, :primary_current, :secondary_current,
                :branch1_direction, :branch1_ia_id, :branch1_ib_id,
                :branch1_ic_id, :branch1_i0_id,
                :branch2_direction, :branch2_ia_id, :branch2_ib_id,
                :branch2_ic_id, :branch2_i0_id
            )
        )");
        query.bindValue(":component_id", config["component_id"]);
    }

    query.bindValue(":line_name", config["lineName"]);
    query.bindValue(":related_bus_id", config["relatedBusId"]);
    query.bindValue(":primary_voltage", config["primaryVoltage"]);
    query.bindValue(":current_branch_count", config["branchCount"]);
    query.bindValue(":primary_current", config["primaryCurrent"]);
    query.bindValue(":secondary_current", config["secondaryCurrent"]);
    query.bindValue(":branch1_direction", config["branch1Direction"]);
    query.bindValue(":branch1_ia_id", config["branch1IaId"].toInt() > 0 ? config["branch1IaId"] : QVariant());
    query.bindValue(":branch1_ib_id", config["branch1IbId"].toInt() > 0 ? config["branch1IbId"] : QVariant());
    query.bindValue(":branch1_ic_id", config["branch1IcId"].toInt() > 0 ? config["branch1IcId"] : QVariant());
    query.bindValue(":branch1_i0_id", config["branch1I0Id"].toInt() > 0 ? config["branch1I0Id"] : QVariant());
    query.bindValue(":branch2_direction", config["branch2Direction"]);
    query.bindValue(":branch2_ia_id", config["branch2IaId"].toInt() > 0 ? config["branch2IaId"] : QVariant());
    query.bindValue(":branch2_ib_id", config["branch2IbId"].toInt() > 0 ? config["branch2IbId"] : QVariant());
    query.bindValue(":branch2_ic_id", config["branch2IcId"].toInt() > 0 ? config["branch2IcId"] : QVariant());
    query.bindValue(":branch2_i0_id", config["branch2I0Id"].toInt() > 0 ? config["branch2I0Id"] : QVariant());

    bool ok = query.exec();
    if (!ok) {
        qDebug() << "saveLineConfig failed:" << query.lastError().text();
        return false;
    }

    // 同步更新 PrimaryComponentTable 的名称
    QSqlQuery updateName(m_database);
    updateName.prepare("UPDATE PrimaryComponentTable SET name = :name WHERE id = :component_id");
    updateName.bindValue(":name", config["lineName"].toString());
    updateName.bindValue(":component_id", config["component_id"]);
    if (!updateName.exec()) {
        qDebug() << "Failed to update primary component name for line:" << updateName.lastError().text();
        return false;
    }

    return true;
}

QVariantMap DatabaseManager::loadLineConfig(int componentId)
{
    QVariantMap config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM LineConfigTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        config["id"] = query.value("id");
        config["component_id"] = query.value("component_id");
        config["lineName"] = query.value("line_name");
        config["relatedBusId"] = query.value("related_bus_id");
        config["primaryVoltage"] = query.value("primary_voltage");
        config["branchCount"] = query.value("current_branch_count");
        config["primaryCurrent"] = query.value("primary_current");
        config["secondaryCurrent"] = query.value("secondary_current");
        config["branch1Direction"] = query.value("branch1_direction");
        config["branch1IaId"] = query.value("branch1_channel_ia_id");
        config["branch1IbId"] = query.value("branch1_channel_ib_id");
        config["branch1IcId"] = query.value("branch1_channel_ic_id");
        config["branch1I0Id"] = query.value("branch1_channel_i0_id");
        config["branch2Direction"] = query.value("branch2_direction");
        config["branch2IaId"] = query.value("branch2_channel_ia_id");
        config["branch2IbId"] = query.value("branch2_channel_ib_id");
        config["branch2IcId"] = query.value("branch2_channel_ic_id");
        config["branch2I0Id"] = query.value("branch2_channel_i0_id");
    }
    return config;
}

bool DatabaseManager::deleteLineConfig(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM LineConfigTable WHERE component_id = ?");
    query.addBindValue(componentId);
    return query.exec();
}

// ==================== 线路电流组配置相关 ====================
bool DatabaseManager::saveLineCurrentGroup(int componentId, const QVariantMap& config)
{
    QSqlQuery query(m_database);
    // 检查是否已存在
    query.prepare("SELECT id FROM LineCurrentGroupTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        // 更新
        query.prepare(R"(
            UPDATE LineCurrentGroupTable SET
                negative_high_limit = :negative_high_limit,
                negative_high_enabled = :negative_high_enabled,
                zero_current_limit = :zero_current_limit,
                zero_current_enabled = :zero_current_enabled,
                zero_sudden_change = :zero_sudden_change,
                zero_sudden_enabled = :zero_sudden_enabled
            WHERE component_id = :component_id
        )");
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO LineCurrentGroupTable (
                component_id, negative_high_limit, negative_high_enabled,
                zero_current_limit, zero_current_enabled,
                zero_sudden_change, zero_sudden_enabled
            ) VALUES (
                :component_id, :negative_high_limit, :negative_high_enabled,
                :zero_current_limit, :zero_current_enabled,
                :zero_sudden_change, :zero_sudden_enabled
            )
        )");
    }
    query.bindValue(":component_id", componentId);
    query.bindValue(":negative_high_limit", config["negative_high_limit"]);
    query.bindValue(":negative_high_enabled", config["negative_high_enabled"]);
    query.bindValue(":zero_current_limit", config["zero_current_limit"]);
    query.bindValue(":zero_current_enabled", config["zero_current_enabled"]);
    query.bindValue(":zero_sudden_change", config["zero_sudden_change"]);
    query.bindValue(":zero_sudden_enabled", config["zero_sudden_enabled"]);

    bool ok = query.exec();
    if (!ok) {
        qDebug() << "saveLineCurrentGroup failed:" << query.lastError().text();
        return false;
    }
    return true;
}

QVariantMap DatabaseManager::loadLineCurrentGroup(int componentId)
{
    QVariantMap config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM LineCurrentGroupTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        config["negative_high_limit"] = query.value("negative_high_limit");
        config["negative_high_enabled"] = query.value("negative_high_enabled");
        config["zero_current_limit"] = query.value("zero_current_limit");
        config["zero_current_enabled"] = query.value("zero_current_enabled");
        config["zero_sudden_change"] = query.value("zero_sudden_change");
        config["zero_sudden_enabled"] = query.value("zero_sudden_enabled");
    } else {
        // 默认值
        config["negative_high_limit"] = 0.10;
        config["negative_high_enabled"] = 0;
        config["zero_current_limit"] = 0.1;
        config["zero_current_enabled"] = 0;
        config["zero_sudden_change"] = 10.00;
        config["zero_sudden_enabled"] = 0;
    }
    return config;
}

bool DatabaseManager::deleteLineCurrentGroup(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM LineCurrentGroupTable WHERE component_id = ?");
    query.addBindValue(componentId);
    return query.exec();
}

QList<QVariantMap> DatabaseManager::getAllLineCurrentGroups()
{
    QList<QVariantMap> list;
    QSqlQuery query(m_database);
    query.exec("SELECT * FROM LineCurrentGroupTable");
    while (query.next()) {
        QVariantMap config;
        config["component_id"] = query.value("component_id").toInt();
        config["negative_high_limit"] = query.value("negative_high_limit");
        config["negative_high_enabled"] = query.value("negative_high_enabled");
        config["zero_current_limit"] = query.value("zero_current_limit");
        config["zero_current_enabled"] = query.value("zero_current_enabled");
        config["zero_sudden_change"] = query.value("zero_sudden_change");
        config["zero_sudden_enabled"] = query.value("zero_sudden_enabled");
        list.append(config);
    }
    return list;
}

// ==================== 线路判据同步 ====================
bool DatabaseManager::syncLineJudgmentConfigs(const QString &stationName, const QString &recDevId)
{
    if (!m_database.transaction()) {
        qDebug() << "Failed to start transaction for syncLineJudgmentConfigs";
        return false;
    }

    // 1. 删除旧的线路判据记录
    QSqlQuery delQuery(m_database);
    delQuery.prepare("DELETE FROM JudgmentTypeDefinitionTable WHERE source_table = :source_table "
                     "AND station_name = :station_name AND rec_dev_id = :rec_dev_id");
    delQuery.bindValue(":source_table", "LineCurrentGroupTable");
    delQuery.bindValue(":station_name", stationName);
    delQuery.bindValue(":rec_dev_id", recDevId);
    if (!delQuery.exec()) {
        qDebug() << "Failed to delete old line judgment configs:" << delQuery.lastError().text();
        m_database.rollback();
        return false;
    }

    // 2. 获取所有线路数据（配置 + 电流组）
    QSqlQuery query(m_database);
    QString sql = R"(
        SELECT
            l.component_id,
            l.related_bus_id,
            l.branch1_channel_ia_id,
            l.branch1_channel_ib_id,
            l.branch1_channel_ic_id,
            l.branch1_channel_i0_id,
            l.branch2_channel_ia_id,
            l.branch2_channel_ib_id,
            l.branch2_channel_ic_id,
            l.branch2_channel_i0_id,
            c.negative_high_limit,
            c.negative_high_enabled,
            c.zero_current_limit,
            c.zero_current_enabled,
            c.zero_sudden_change,
            c.zero_sudden_enabled
        FROM LineConfigTable l
        LEFT JOIN LineCurrentGroupTable c ON l.component_id = c.component_id
    )";
    if (!query.exec(sql)) {
        qDebug() << "Failed to query line data:" << query.lastError().text();
        m_database.rollback();
        return false;
    }

    // 判据映射
    struct LineJudgmentMapping {
        QString judgmentField;
        int strategyId;
        QString strategyName;
        QString paramTemplate;
        QString paramField;
    };
    QList<LineJudgmentMapping> mappings = {
        {"negative_high_enabled", 5, "负序电流高越限", "{\"UpperLimit\": %1}", "negative_high_limit"},
        {"zero_current_enabled", 6, "零序电流越限", "{\"UpperLimit\": %1}", "zero_current_limit"},
        {"zero_sudden_enabled", 102, "零序电流突变", "{\"CurrentPositiveIncrement\": %1}", "zero_sudden_change"}
    };

    // 辅助函数：构建 channel_fields JSON
    auto buildChannelFields = [&](const QSqlQuery &row) -> QString {
        QJsonObject currentChannels;

        auto addBranch = [&](const QString &branchKey, int iaId, int ibId, int icId, int i0Id) {
            QJsonObject branch;
            if (iaId > 0) branch["phase_A"] = iaId;
            if (ibId > 0) branch["phase_B"] = ibId;
            if (icId > 0) branch["phase_C"] = icId;
            if (i0Id > 0) branch["phase_N"] = i0Id;
            if (!branch.isEmpty()) {
                currentChannels.insert(branchKey, branch);
            }
        };

        addBranch("branch1",
                  row.value("branch1_channel_ia_id").toInt(),
                  row.value("branch1_channel_ib_id").toInt(),
                  row.value("branch1_channel_ic_id").toInt(),
                  row.value("branch1_channel_i0_id").toInt());
        addBranch("branch2",
                  row.value("branch2_channel_ia_id").toInt(),
                  row.value("branch2_channel_ib_id").toInt(),
                  row.value("branch2_channel_ic_id").toInt(),
                  row.value("branch2_channel_i0_id").toInt());

        QJsonObject root;
        root["current_channels"] = currentChannels;
        return QJsonDocument(root).toJson(QJsonDocument::Compact);
    };

    // 3. 遍历每条线路，插入判据记录
    QSqlQuery insertQuery(m_database);
    insertQuery.prepare("INSERT INTO JudgmentTypeDefinitionTable "
                        "(source_table, judgment_field, station_name, rec_dev_id, component_id, "
                        "strategy_id, strategy_name, parameter_fields, channel_fields) "
                        "VALUES (:source_table, :judgment_field, :station_name, :rec_dev_id, :component_id, "
                        ":strategy_id, :strategy_name, :parameter_fields, :channel_fields)");

    while (query.next()) {
        int componentId = query.value("component_id").toInt();
        QString channelFields = buildChannelFields(query);

        for (const auto &map : mappings) {
            bool enabled = query.value(map.judgmentField).toInt() == 1;
            if (!enabled) continue;

            double paramValue = query.value(map.paramField).toDouble();
            QString paramJson = map.paramTemplate.arg(paramValue, 0, 'f', 6);

            insertQuery.bindValue(":source_table", "LineCurrentGroupTable");
            insertQuery.bindValue(":judgment_field", map.judgmentField);
            insertQuery.bindValue(":station_name", stationName);
            insertQuery.bindValue(":rec_dev_id", recDevId);
            insertQuery.bindValue(":component_id", componentId);
            insertQuery.bindValue(":strategy_id", map.strategyId);
            insertQuery.bindValue(":strategy_name", map.strategyName);
            insertQuery.bindValue(":parameter_fields", paramJson);
            insertQuery.bindValue(":channel_fields", channelFields);

            if (!insertQuery.exec()) {
                qDebug() << "Failed to insert line judgment:" << insertQuery.lastError().text();
                m_database.rollback();
                return false;
            }
        }
    }

    if (!m_database.commit()) {
        qDebug() << "Failed to commit line judgment sync transaction";
        return false;
    }

    qDebug() << "Line judgment configs synchronized successfully";
    emit judgmentConfigUpdated("LineCurrentGroupTable");
    return true;
}
bool DatabaseManager::createGeneratorProtectionTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS GeneratorProtectionTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            longitudinal_diff_limit REAL DEFAULT 0.5,
            longitudinal_diff_enabled INTEGER DEFAULT 0,
            transverse_diff_limit REAL DEFAULT 0.5,
            transverse_diff_enabled INTEGER DEFAULT 0,
            reverse_power_limit REAL DEFAULT 0.05,
            reverse_power_enabled INTEGER DEFAULT 0,
            freq_high_limit REAL DEFAULT 50.5,
            freq_low_limit REAL DEFAULT 49.5,
            freq_enabled INTEGER DEFAULT 0,
            reactive_power_limit REAL DEFAULT 1.1,
            reactive_power_enabled INTEGER DEFAULT 0,
            low_freq_overcurrent_limit REAL DEFAULT 0.5,
            low_freq_overcurrent_enabled INTEGER DEFAULT 0,
            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE
        )
    )";
    // 迁移：尝试添加纵向差流列（如果表已存在且缺少该列则成功；如果表不存在则静默失败，后续 CREATE 会处理）
    QSqlQuery migQuery(m_database);
    migQuery.exec("ALTER TABLE GeneratorProtectionTable ADD COLUMN longitudinal_diff_limit REAL DEFAULT 0.5");
    migQuery.exec("ALTER TABLE GeneratorProtectionTable ADD COLUMN longitudinal_diff_enabled INTEGER DEFAULT 0");
    migQuery.exec("ALTER TABLE GeneratorProtectionTable ADD COLUMN low_freq_overcurrent_limit REAL DEFAULT 0.5");
    migQuery.exec("ALTER TABLE GeneratorProtectionTable ADD COLUMN low_freq_overcurrent_enabled INTEGER DEFAULT 0");
    return query.exec(sql);
}
bool DatabaseManager::createGeneratorConfigTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS GeneratorConfigTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            name TEXT NOT NULL,
            category TEXT,
            primary_voltage REAL,
            rated_capacity REAL,
            power_factor REAL,
            excitation_voltage REAL,
            rotor_current REAL,
            rotor_shunt_secondary REAL,
            frequency REAL,
            no_load_excitation_voltage REAL,
            terminal_current_direction INTEGER,  -- 0:流入, 1:流出
            excitation_type TEXT,
            terminal_zero_voltage_channel_id INTEGER,
            neutral_zero_voltage_channel_id INTEGER,
            longitudinal_zero_voltage_channel_id INTEGER,
            zero_sequence_cross_current_channel_id INTEGER,
            inter_pole_excitation_voltage_channel_id INTEGER,
            positive_ground_excitation_voltage_channel_id INTEGER,
            negative_ground_excitation_voltage_channel_id INTEGER,
            excitation_current_channel_id INTEGER,
            terminal_voltage_a_channel_id INTEGER,
            terminal_voltage_b_channel_id INTEGER,
            terminal_voltage_c_channel_id INTEGER,
            terminal_current_direction_flag INTEGER,
            terminal_current_a_channel_id INTEGER,
            terminal_current_b_channel_id INTEGER,
            terminal_current_c_channel_id INTEGER,
            neutral_branch_count INTEGER DEFAULT 1,
            -- 中性点分支组，最多3组，每组包含方向、A/B/C通道
            branch1_direction INTEGER,
            branch1_a_channel_id INTEGER,
            branch1_b_channel_id INTEGER,
            branch1_c_channel_id INTEGER,
            branch2_direction INTEGER,
            branch2_a_channel_id INTEGER,
            branch2_b_channel_id INTEGER,
            branch2_c_channel_id INTEGER,
            branch3_direction INTEGER,
            branch3_a_channel_id INTEGER,
            branch3_b_channel_id INTEGER,
            branch3_c_channel_id INTEGER,
            -- 中性点分支一次/二次额定电流
            branch1_primary_current REAL,
            branch1_secondary_current REAL,
            branch2_primary_current REAL,
            branch2_secondary_current REAL,
            branch3_primary_current REAL,
            branch3_secondary_current REAL,
            -- 电抗参数
            xd REAL,
            xq REAL,
            xs REAL,
            xd_prime REAL,
            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE,
            FOREIGN KEY (terminal_zero_voltage_channel_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (neutral_zero_voltage_channel_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (longitudinal_zero_voltage_channel_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (zero_sequence_cross_current_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (inter_pole_excitation_voltage_channel_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (positive_ground_excitation_voltage_channel_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (negative_ground_excitation_voltage_channel_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (excitation_current_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (terminal_voltage_a_channel_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (terminal_voltage_b_channel_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (terminal_voltage_c_channel_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (terminal_current_a_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (terminal_current_b_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (terminal_current_c_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch1_a_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch1_b_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch1_c_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch2_a_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch2_b_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch2_c_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch3_a_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch3_b_channel_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (branch3_c_channel_id) REFERENCES CurrentModuleChannelConfigTable(id)
        )
    )";
    return query.exec(sql);
}

bool DatabaseManager::migrateGeneratorConfigBranchCurrents()
{
    QStringList newColumns = {
        "branch1_primary_current", "branch1_secondary_current",
        "branch2_primary_current", "branch2_secondary_current",
        "branch3_primary_current", "branch3_secondary_current"
    };
    QSqlQuery pragma(m_database);
    QStringList existingColumns;
    if (pragma.exec("PRAGMA table_info(GeneratorConfigTable)")) {
        while (pragma.next()) {
            existingColumns.append(pragma.value(1).toString());
        }
    }
    QSqlQuery alter(m_database);
    for (const QString &col : newColumns) {
        if (!existingColumns.contains(col)) {
            QString sql = QString("ALTER TABLE GeneratorConfigTable ADD COLUMN %1 REAL").arg(col);
            if (!alter.exec(sql)) {
                qDebug() << "Failed to add column" << col << ":" << alter.lastError().text();
            }
        }
    }
    return true;
}
bool DatabaseManager::saveGeneratorConfig(const QVariantMap& config)
{
    QSqlQuery query(m_database);
    if (config.contains("id") && config["id"].toInt() > 0) {
        // 更新
        query.prepare(R"(
            UPDATE GeneratorConfigTable SET
                name = :name,
                category = :category,
                primary_voltage = :primary_voltage,
                rated_capacity = :rated_capacity,
                power_factor = :power_factor,
                excitation_voltage = :excitation_voltage,
                rotor_current = :rotor_current,
                rotor_shunt_secondary = :rotor_shunt_secondary,
                frequency = :frequency,
                no_load_excitation_voltage = :no_load_excitation_voltage,
                terminal_current_direction = :terminal_current_direction,
                excitation_type = :excitation_type,
                terminal_zero_voltage_channel_id = :terminal_zero_voltage_channel_id,
                neutral_zero_voltage_channel_id = :neutral_zero_voltage_channel_id,
                longitudinal_zero_voltage_channel_id = :longitudinal_zero_voltage_channel_id,
                zero_sequence_cross_current_channel_id = :zero_sequence_cross_current_channel_id,
                inter_pole_excitation_voltage_channel_id = :inter_pole_excitation_voltage_channel_id,
                positive_ground_excitation_voltage_channel_id = :positive_ground_excitation_voltage_channel_id,
                negative_ground_excitation_voltage_channel_id = :negative_ground_excitation_voltage_channel_id,
                excitation_current_channel_id = :excitation_current_channel_id,
                terminal_voltage_a_channel_id = :terminal_voltage_a_channel_id,
                terminal_voltage_b_channel_id = :terminal_voltage_b_channel_id,
                terminal_voltage_c_channel_id = :terminal_voltage_c_channel_id,
                terminal_current_direction_flag = :terminal_current_direction_flag,
                terminal_current_a_channel_id = :terminal_current_a_channel_id,
                terminal_current_b_channel_id = :terminal_current_b_channel_id,
                terminal_current_c_channel_id = :terminal_current_c_channel_id,
                neutral_branch_count = :neutral_branch_count,
                branch1_direction = :branch1_direction,
                branch1_a_channel_id = :branch1_a_channel_id,
                branch1_b_channel_id = :branch1_b_channel_id,
                branch1_c_channel_id = :branch1_c_channel_id,
                branch2_direction = :branch2_direction,
                branch2_a_channel_id = :branch2_a_channel_id,
                branch2_b_channel_id = :branch2_b_channel_id,
                branch2_c_channel_id = :branch2_c_channel_id,
                branch3_direction = :branch3_direction,
                branch3_a_channel_id = :branch3_a_channel_id,
                branch3_b_channel_id = :branch3_b_channel_id,
                branch3_c_channel_id = :branch3_c_channel_id,
                branch1_primary_current = :branch1_primary_current,
                branch1_secondary_current = :branch1_secondary_current,
                branch2_primary_current = :branch2_primary_current,
                branch2_secondary_current = :branch2_secondary_current,
                branch3_primary_current = :branch3_primary_current,
                branch3_secondary_current = :branch3_secondary_current,
                xd = :xd,
                xq = :xq,
                xs = :xs,
                xd_prime = :xd_prime
            WHERE id = :id
        )");
        query.bindValue(":id", config["id"]);
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO GeneratorConfigTable (
                component_id, name, category, primary_voltage, rated_capacity,
                power_factor, excitation_voltage, rotor_current, rotor_shunt_secondary,
                frequency, no_load_excitation_voltage, terminal_current_direction,
                excitation_type, terminal_zero_voltage_channel_id,
                neutral_zero_voltage_channel_id, longitudinal_zero_voltage_channel_id,
                zero_sequence_cross_current_channel_id, inter_pole_excitation_voltage_channel_id,
                positive_ground_excitation_voltage_channel_id, negative_ground_excitation_voltage_channel_id,
                excitation_current_channel_id, terminal_voltage_a_channel_id,
                terminal_voltage_b_channel_id, terminal_voltage_c_channel_id,
                terminal_current_direction_flag, terminal_current_a_channel_id,
                terminal_current_b_channel_id, terminal_current_c_channel_id,
                neutral_branch_count, branch1_direction, branch1_a_channel_id,
                branch1_b_channel_id, branch1_c_channel_id, branch2_direction,
                branch2_a_channel_id, branch2_b_channel_id, branch2_c_channel_id,
                branch3_direction, branch3_a_channel_id, branch3_b_channel_id,
                branch3_c_channel_id,
                branch1_primary_current, branch1_secondary_current,
                branch2_primary_current, branch2_secondary_current,
                branch3_primary_current, branch3_secondary_current,
                xd, xq, xs, xd_prime
            ) VALUES (
                :component_id, :name, :category, :primary_voltage, :rated_capacity,
                :power_factor, :excitation_voltage, :rotor_current, :rotor_shunt_secondary,
                :frequency, :no_load_excitation_voltage, :terminal_current_direction,
                :excitation_type, :terminal_zero_voltage_channel_id,
                :neutral_zero_voltage_channel_id, :longitudinal_zero_voltage_channel_id,
                :zero_sequence_cross_current_channel_id, :inter_pole_excitation_voltage_channel_id,
                :positive_ground_excitation_voltage_channel_id, :negative_ground_excitation_voltage_channel_id,
                :excitation_current_channel_id, :terminal_voltage_a_channel_id,
                :terminal_voltage_b_channel_id, :terminal_voltage_c_channel_id,
                :terminal_current_direction_flag, :terminal_current_a_channel_id,
                :terminal_current_b_channel_id, :terminal_current_c_channel_id,
                :neutral_branch_count, :branch1_direction, :branch1_a_channel_id,
                :branch1_b_channel_id, :branch1_c_channel_id, :branch2_direction,
                :branch2_a_channel_id, :branch2_b_channel_id, :branch2_c_channel_id,
                :branch3_direction, :branch3_a_channel_id, :branch3_b_channel_id,
                :branch3_c_channel_id,
                :branch1_primary_current, :branch1_secondary_current,
                :branch2_primary_current, :branch2_secondary_current,
                :branch3_primary_current, :branch3_secondary_current,
                :xd, :xq, :xs, :xd_prime
            )
        )");
        query.bindValue(":component_id", config["component_id"]);
    }

    // 绑定所有字段
    query.bindValue(":name", config["name"]);
    query.bindValue(":category", config["category"]);
    query.bindValue(":primary_voltage", config["primary_voltage"]);
    query.bindValue(":rated_capacity", config["rated_capacity"]);
    query.bindValue(":power_factor", config["power_factor"]);
    query.bindValue(":excitation_voltage", config["excitation_voltage"]);
    query.bindValue(":rotor_current", config["rotor_current"]);
    query.bindValue(":rotor_shunt_secondary", config["rotor_shunt_secondary"]);
    query.bindValue(":frequency", config["frequency"]);
    query.bindValue(":no_load_excitation_voltage", config["no_load_excitation_voltage"]);
    query.bindValue(":terminal_current_direction", config["terminal_current_direction"]);
    query.bindValue(":excitation_type", config["excitation_type"]);

    auto bindChannel = [&](const QString& key, const QVariant& val) {
        int id = val.toInt();
        if (id <= 0) query.bindValue(key, QVariant());
        else query.bindValue(key, id);
    };
    bindChannel(":terminal_zero_voltage_channel_id", config["terminal_zero_voltage_channel_id"]);
    bindChannel(":neutral_zero_voltage_channel_id", config["neutral_zero_voltage_channel_id"]);
    bindChannel(":longitudinal_zero_voltage_channel_id", config["longitudinal_zero_voltage_channel_id"]);
    bindChannel(":zero_sequence_cross_current_channel_id", config["zero_sequence_cross_current_channel_id"]);
    bindChannel(":inter_pole_excitation_voltage_channel_id", config["inter_pole_excitation_voltage_channel_id"]);
    bindChannel(":positive_ground_excitation_voltage_channel_id", config["positive_ground_excitation_voltage_channel_id"]);
    bindChannel(":negative_ground_excitation_voltage_channel_id", config["negative_ground_excitation_voltage_channel_id"]);
    bindChannel(":excitation_current_channel_id", config["excitation_current_channel_id"]);
    bindChannel(":terminal_voltage_a_channel_id", config["terminal_voltage_a_channel_id"]);
    bindChannel(":terminal_voltage_b_channel_id", config["terminal_voltage_b_channel_id"]);
    bindChannel(":terminal_voltage_c_channel_id", config["terminal_voltage_c_channel_id"]);
    query.bindValue(":terminal_current_direction_flag", config["terminal_current_direction_flag"]);
    bindChannel(":terminal_current_a_channel_id", config["terminal_current_a_channel_id"]);
    bindChannel(":terminal_current_b_channel_id", config["terminal_current_b_channel_id"]);
    bindChannel(":terminal_current_c_channel_id", config["terminal_current_c_channel_id"]);

    query.bindValue(":neutral_branch_count", config["neutral_branch_count"]);
    for (int i = 1; i <= 3; ++i) {
        bindChannel(QString(":branch%1_direction").arg(i), config[QString("branch%1_direction").arg(i)]);
        bindChannel(QString(":branch%1_a_channel_id").arg(i), config[QString("branch%1_a_channel_id").arg(i)]);
        bindChannel(QString(":branch%1_b_channel_id").arg(i), config[QString("branch%1_b_channel_id").arg(i)]);
        bindChannel(QString(":branch%1_c_channel_id").arg(i), config[QString("branch%1_c_channel_id").arg(i)]);
        query.bindValue(QString(":branch%1_primary_current").arg(i), config[QString("branch%1_primary_current").arg(i)]);
        query.bindValue(QString(":branch%1_secondary_current").arg(i), config[QString("branch%1_secondary_current").arg(i)]);
    }

    query.bindValue(":xd", config["xd"]);
    query.bindValue(":xq", config["xq"]);
    query.bindValue(":xs", config["xs"]);
    query.bindValue(":xd_prime", config["xd_prime"]);

    bool ok = query.exec();
    if (!ok) {
        qDebug() << "saveGeneratorConfig failed:" << query.lastError().text();
        return false;
    }

    // 同步更新 PrimaryComponentTable 的名称
    QSqlQuery updateName(m_database);
    updateName.prepare("UPDATE PrimaryComponentTable SET name = :name WHERE id = :component_id");
    updateName.bindValue(":name", config["name"]);
    updateName.bindValue(":component_id", config["component_id"]);
    if (!updateName.exec()) {
        qDebug() << "Failed to update primary component name for generator:" << updateName.lastError().text();
        return false;
    }

    return true;
}

QVariantMap DatabaseManager::loadGeneratorConfig(int componentId)
{
    QVariantMap config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM GeneratorConfigTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        config["id"] = query.value("id");
        config["component_id"] = query.value("component_id");
        config["name"] = query.value("name");
        config["category"] = query.value("category");
        config["primary_voltage"] = query.value("primary_voltage");
        config["rated_capacity"] = query.value("rated_capacity");
        config["power_factor"] = query.value("power_factor");
        config["excitation_voltage"] = query.value("excitation_voltage");
        config["rotor_current"] = query.value("rotor_current");
        config["rotor_shunt_secondary"] = query.value("rotor_shunt_secondary");
        config["frequency"] = query.value("frequency");
        config["no_load_excitation_voltage"] = query.value("no_load_excitation_voltage");
        config["terminal_current_direction"] = query.value("terminal_current_direction");
        config["excitation_type"] = query.value("excitation_type");
        config["terminal_zero_voltage_channel_id"] = query.value("terminal_zero_voltage_channel_id");
        config["neutral_zero_voltage_channel_id"] = query.value("neutral_zero_voltage_channel_id");
        config["longitudinal_zero_voltage_channel_id"] = query.value("longitudinal_zero_voltage_channel_id");
        config["zero_sequence_cross_current_channel_id"] = query.value("zero_sequence_cross_current_channel_id");
        config["inter_pole_excitation_voltage_channel_id"] = query.value("inter_pole_excitation_voltage_channel_id");
        config["positive_ground_excitation_voltage_channel_id"] = query.value("positive_ground_excitation_voltage_channel_id");
        config["negative_ground_excitation_voltage_channel_id"] = query.value("negative_ground_excitation_voltage_channel_id");
        config["excitation_current_channel_id"] = query.value("excitation_current_channel_id");
        config["terminal_voltage_a_channel_id"] = query.value("terminal_voltage_a_channel_id");
        config["terminal_voltage_b_channel_id"] = query.value("terminal_voltage_b_channel_id");
        config["terminal_voltage_c_channel_id"] = query.value("terminal_voltage_c_channel_id");
        config["terminal_current_direction_flag"] = query.value("terminal_current_direction_flag");
        config["terminal_current_a_channel_id"] = query.value("terminal_current_a_channel_id");
        config["terminal_current_b_channel_id"] = query.value("terminal_current_b_channel_id");
        config["terminal_current_c_channel_id"] = query.value("terminal_current_c_channel_id");
        config["neutral_branch_count"] = query.value("neutral_branch_count");
        for (int i = 1; i <= 3; ++i) {
            config[QString("branch%1_direction").arg(i)] = query.value(QString("branch%1_direction").arg(i));
            config[QString("branch%1_a_channel_id").arg(i)] = query.value(QString("branch%1_a_channel_id").arg(i));
            config[QString("branch%1_b_channel_id").arg(i)] = query.value(QString("branch%1_b_channel_id").arg(i));
            config[QString("branch%1_c_channel_id").arg(i)] = query.value(QString("branch%1_c_channel_id").arg(i));
            config[QString("branch%1_primary_current").arg(i)] = query.value(QString("branch%1_primary_current").arg(i));
            config[QString("branch%1_secondary_current").arg(i)] = query.value(QString("branch%1_secondary_current").arg(i));
        }
        config["xd"] = query.value("xd");
        config["xq"] = query.value("xq");
        config["xs"] = query.value("xs");
        config["xd_prime"] = query.value("xd_prime");
    }
    return config;
}

bool DatabaseManager::deleteGeneratorConfig(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM GeneratorConfigTable WHERE component_id = ?");
    query.addBindValue(componentId);
    return query.exec();
}
bool DatabaseManager::saveGeneratorProtection(int componentId, const QVariantMap& config)
{
    QSqlQuery query(m_database);
    // 检查是否存在
    query.prepare("SELECT id FROM GeneratorProtectionTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        // 更新
        query.prepare(R"(
            UPDATE GeneratorProtectionTable SET
                longitudinal_diff_limit = :longitudinal_diff_limit,
                longitudinal_diff_enabled = :longitudinal_diff_enabled,
                transverse_diff_limit = :transverse_diff_limit,
                transverse_diff_enabled = :transverse_diff_enabled,
                reverse_power_limit = :reverse_power_limit,
                reverse_power_enabled = :reverse_power_enabled,
                freq_high_limit = :freq_high_limit,
                freq_low_limit = :freq_low_limit,
                freq_enabled = :freq_enabled,
                reactive_power_limit = :reactive_power_limit,
                reactive_power_enabled = :reactive_power_enabled,
                low_freq_overcurrent_limit = :low_freq_overcurrent_limit,
                low_freq_overcurrent_enabled = :low_freq_overcurrent_enabled
            WHERE component_id = :component_id
        )");
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO GeneratorProtectionTable (
                component_id, longitudinal_diff_limit, longitudinal_diff_enabled,
                transverse_diff_limit, transverse_diff_enabled,
                reverse_power_limit, reverse_power_enabled,
                freq_high_limit, freq_low_limit, freq_enabled,
                reactive_power_limit, reactive_power_enabled,
                low_freq_overcurrent_limit, low_freq_overcurrent_enabled
            ) VALUES (
                :component_id, :longitudinal_diff_limit, :longitudinal_diff_enabled,
                :transverse_diff_limit, :transverse_diff_enabled,
                :reverse_power_limit, :reverse_power_enabled,
                :freq_high_limit, :freq_low_limit, :freq_enabled,
                :reactive_power_limit, :reactive_power_enabled,
                :low_freq_overcurrent_limit, :low_freq_overcurrent_enabled
            )
        )");
    }
    query.bindValue(":component_id", componentId);
    query.bindValue(":longitudinal_diff_limit", config["longitudinal_diff_limit"]);
    query.bindValue(":longitudinal_diff_enabled", config["longitudinal_diff_enabled"]);
    query.bindValue(":transverse_diff_limit", config["transverse_diff_limit"]);
    query.bindValue(":transverse_diff_enabled", config["transverse_diff_enabled"]);
    query.bindValue(":reverse_power_limit", config["reverse_power_limit"]);
    query.bindValue(":reverse_power_enabled", config["reverse_power_enabled"]);
    query.bindValue(":freq_high_limit", config["freq_high_limit"]);
    query.bindValue(":freq_low_limit", config["freq_low_limit"]);
    query.bindValue(":freq_enabled", config["freq_enabled"]);
    query.bindValue(":reactive_power_limit", config["reactive_power_limit"]);
    query.bindValue(":reactive_power_enabled", config["reactive_power_enabled"]);
    query.bindValue(":low_freq_overcurrent_limit", config["low_freq_overcurrent_limit"]);
    query.bindValue(":low_freq_overcurrent_enabled", config["low_freq_overcurrent_enabled"]);

    return query.exec();
}

QVariantMap DatabaseManager::loadGeneratorProtection(int componentId)
{
    QVariantMap config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM GeneratorProtectionTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        config["longitudinal_diff_limit"] = query.value("longitudinal_diff_limit");
        config["longitudinal_diff_enabled"] = query.value("longitudinal_diff_enabled");
        config["transverse_diff_limit"] = query.value("transverse_diff_limit");
        config["transverse_diff_enabled"] = query.value("transverse_diff_enabled");
        config["reverse_power_limit"] = query.value("reverse_power_limit");
        config["reverse_power_enabled"] = query.value("reverse_power_enabled");
        config["freq_high_limit"] = query.value("freq_high_limit");
        config["freq_low_limit"] = query.value("freq_low_limit");
        config["freq_enabled"] = query.value("freq_enabled");
        config["reactive_power_limit"] = query.value("reactive_power_limit");
        config["reactive_power_enabled"] = query.value("reactive_power_enabled");
        config["low_freq_overcurrent_limit"] = query.value("low_freq_overcurrent_limit");
        config["low_freq_overcurrent_enabled"] = query.value("low_freq_overcurrent_enabled");
    } else {
        // 默认值
        config["longitudinal_diff_limit"] = 0.5;
        config["longitudinal_diff_enabled"] = 0;
        config["transverse_diff_limit"] = 0.5;
        config["transverse_diff_enabled"] = 0;
        config["reverse_power_limit"] = 0.05;
        config["reverse_power_enabled"] = 0;
        config["freq_high_limit"] = 50.5;
        config["freq_low_limit"] = 49.5;
        config["freq_enabled"] = 0;
        config["reactive_power_limit"] = 1.1;
        config["reactive_power_enabled"] = 0;
        config["low_freq_overcurrent_limit"] = 0.5;
        config["low_freq_overcurrent_enabled"] = 0;
    }
    return config;
}

bool DatabaseManager::deleteGeneratorProtection(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM GeneratorProtectionTable WHERE component_id = ?");
    query.addBindValue(componentId);
    return query.exec();
}

QList<QVariantMap> DatabaseManager::getAllGeneratorProtections()
{
    QList<QVariantMap> list;
    QSqlQuery query(m_database);
    query.exec("SELECT * FROM GeneratorProtectionTable");
    while (query.next()) {
        QVariantMap config;
        config["component_id"] = query.value("component_id").toInt();
        config["longitudinal_diff_limit"] = query.value("longitudinal_diff_limit");
        config["longitudinal_diff_enabled"] = query.value("longitudinal_diff_enabled");
        config["transverse_diff_limit"] = query.value("transverse_diff_limit");
        config["transverse_diff_enabled"] = query.value("transverse_diff_enabled");
        config["reverse_power_limit"] = query.value("reverse_power_limit");
        config["reverse_power_enabled"] = query.value("reverse_power_enabled");
        config["freq_high_limit"] = query.value("freq_high_limit");
        config["freq_low_limit"] = query.value("freq_low_limit");
        config["freq_enabled"] = query.value("freq_enabled");
        config["reactive_power_limit"] = query.value("reactive_power_limit");
        config["reactive_power_enabled"] = query.value("reactive_power_enabled");
        list.append(config);
    }
    return list;
}

bool DatabaseManager::syncGeneratorJudgmentConfigs(const QString &stationName, const QString &recDevId)
{
    if (!m_database.transaction()) {
        qDebug() << "Failed to start transaction for syncGeneratorJudgmentConfigs";
        return false;
    }

    // 删除旧记录
    QSqlQuery delQuery(m_database);
    delQuery.prepare("DELETE FROM JudgmentTypeDefinitionTable WHERE source_table = :source_table "
                     "AND station_name = :station_name AND rec_dev_id = :rec_dev_id");
    delQuery.bindValue(":source_table", "GeneratorProtectionTable");
    delQuery.bindValue(":station_name", stationName);
    delQuery.bindValue(":rec_dev_id", recDevId);
    if (!delQuery.exec()) {
        qDebug() << "Failed to delete old generator judgment configs:" << delQuery.lastError().text();
        m_database.rollback();
        return false;
    }

    // 查询所有发电机数据
    QSqlQuery query(m_database);
    QString sql = R"(
        SELECT
            g.component_id,
            -- 基本信息
            g.name,
            g.category,
            -- 额定参数
            g.primary_voltage,
            g.rated_capacity,
            g.power_factor,
            g.excitation_voltage,
            g.rotor_current,
            g.rotor_shunt_secondary,
            g.frequency,
            g.no_load_excitation_voltage,
            -- 运行参数
            g.terminal_current_direction,
            g.excitation_type,
            -- 机端电压通道
            g.terminal_voltage_a_channel_id,
            g.terminal_voltage_b_channel_id,
            g.terminal_voltage_c_channel_id,
            -- 机端电流通道
            g.terminal_current_direction_flag,
            g.terminal_current_a_channel_id,
            g.terminal_current_b_channel_id,
            g.terminal_current_c_channel_id,
            -- 零序电压通道
            g.terminal_zero_voltage_channel_id,
            g.neutral_zero_voltage_channel_id,
            g.longitudinal_zero_voltage_channel_id,
            -- 励磁电压通道
            g.inter_pole_excitation_voltage_channel_id,
            g.positive_ground_excitation_voltage_channel_id,
            g.negative_ground_excitation_voltage_channel_id,
            -- 励磁电流通道
            g.excitation_current_channel_id,
            g.zero_sequence_cross_current_channel_id,
            -- 中性点配置
            g.neutral_branch_count,
            g.branch1_direction,
            g.branch1_a_channel_id,
            g.branch1_b_channel_id,
            g.branch1_c_channel_id,
            g.branch2_direction,
            g.branch2_a_channel_id,
            g.branch2_b_channel_id,
            g.branch2_c_channel_id,
            g.branch3_direction,
            g.branch3_a_channel_id,
            g.branch3_b_channel_id,
            g.branch3_c_channel_id,
            -- 中性点分支一次/二次额定电流
            g.branch1_primary_current,
            g.branch1_secondary_current,
            g.branch2_primary_current,
            g.branch2_secondary_current,
            g.branch3_primary_current,
            g.branch3_secondary_current,
            -- 电抗参数
            g.xd,
            g.xq,
            g.xs,
            g.xd_prime,
            -- 保护参数
            p.longitudinal_diff_limit,
            p.longitudinal_diff_enabled,
            p.transverse_diff_limit,
            p.transverse_diff_enabled,
            p.reverse_power_limit,
            p.reverse_power_enabled,
            p.freq_high_limit,
            p.freq_low_limit,
            p.freq_enabled,
            p.reactive_power_limit,
            p.reactive_power_enabled,
            p.low_freq_overcurrent_limit,
            p.low_freq_overcurrent_enabled
        FROM GeneratorConfigTable g
        LEFT JOIN GeneratorProtectionTable p ON g.component_id = p.component_id
    )";
    if (!query.exec(sql)) {
        qDebug() << "Failed to query generator data:" << query.lastError().text();
        m_database.rollback();
        return false;
    }

    // 定义判据映射
    struct GeneratorJudgmentMapping {
        QString judgmentField;
        int strategyId;
        QString strategyName;
        QString paramTemplate;
        QString paramField;
    };
    QList<GeneratorJudgmentMapping> mappings = {
        {"longitudinal_diff_enabled", 25, "纵向差流", "{\"Limit\": %1}", "longitudinal_diff_limit"},
        {"transverse_diff_enabled", 24, "横向差流", "{\"Limit\": %1}", "transverse_diff_limit"},
        {"reverse_power_enabled", 19, "逆功率", "{\"Limit\": %1}", "reverse_power_limit"},
        {"freq_enabled", 204, "发电机频率越限", "{\"UpperLimit\": %1, \"LowerLimit\": %2}", "freq_high_limit,freq_low_limit"},
        {"reactive_power_enabled", 203, "无功反向", "{\"Limit\": %1}", "reactive_power_limit"},
        {"low_freq_overcurrent_enabled", 205, "低频过流", "{\"Limit\": %1}", "low_freq_overcurrent_limit"}
    };

    // 构建 channel_fields JSON
    auto buildChannelFields = [&](const QSqlQuery &row) -> QString {
        QJsonObject root;

        // ========== component_info ==========
        QJsonObject componentInfo;
        componentInfo["name"] = row.value("name").toString();
        componentInfo["category"] = row.value("category").toString();
        root["component_info"] = componentInfo;

        // ========== rated_params ==========
        QJsonObject ratedParams;
        ratedParams["primary_voltage"] = row.value("primary_voltage").toDouble();
        ratedParams["rated_capacity"] = row.value("rated_capacity").toDouble();
        ratedParams["power_factor"] = row.value("power_factor").toDouble();
        ratedParams["excitation_voltage"] = row.value("excitation_voltage").toDouble();
        ratedParams["rotor_current"] = row.value("rotor_current").toDouble();
        ratedParams["rotor_shunt_secondary"] = row.value("rotor_shunt_secondary").toDouble();
        ratedParams["frequency"] = row.value("frequency").toDouble();
        ratedParams["no_load_excitation_voltage"] = row.value("no_load_excitation_voltage").toDouble();
        root["rated_params"] = ratedParams;

        // ========== operation_params ==========
        QJsonObject operationParams;
        operationParams["terminal_current_direction"] = row.value("terminal_current_direction").toInt();
        operationParams["excitation_type"] = row.value("excitation_type").toString();
        root["operation_params"] = operationParams;

        // ========== helper: 添加有效通道 ==========
        auto addIfValid = [&](QJsonObject &obj, const QString &key, const QString &fieldName) {
            int id = row.value(fieldName).toInt();
            if (id > 0) obj.insert(key, id);
        };

        // ========== terminal_voltage ==========
        QJsonObject terminalVoltage;
        addIfValid(terminalVoltage, "phase_A", "terminal_voltage_a_channel_id");
        addIfValid(terminalVoltage, "phase_B", "terminal_voltage_b_channel_id");
        addIfValid(terminalVoltage, "phase_C", "terminal_voltage_c_channel_id");
        if (!terminalVoltage.isEmpty()) root["terminal_voltage"] = terminalVoltage;

        // ========== terminal_current ==========
        QJsonObject terminalCurrent;
        terminalCurrent["direction_flag"] = row.value("terminal_current_direction_flag").toInt();
        addIfValid(terminalCurrent, "phase_A", "terminal_current_a_channel_id");
        addIfValid(terminalCurrent, "phase_B", "terminal_current_b_channel_id");
        addIfValid(terminalCurrent, "phase_C", "terminal_current_c_channel_id");
        root["terminal_current"] = terminalCurrent;

        // ========== excitation_channels ==========
        QJsonObject excitationChannels;
        // 零序电压
        QJsonObject zeroVoltage;
        addIfValid(zeroVoltage, "terminal", "terminal_zero_voltage_channel_id");
        addIfValid(zeroVoltage, "neutral", "neutral_zero_voltage_channel_id");
        addIfValid(zeroVoltage, "longitudinal", "longitudinal_zero_voltage_channel_id");
        if (!zeroVoltage.isEmpty()) excitationChannels["zero_voltage"] = zeroVoltage;
        // 励磁电压
        QJsonObject excVoltage;
        addIfValid(excVoltage, "inter_pole", "inter_pole_excitation_voltage_channel_id");
        addIfValid(excVoltage, "positive_ground", "positive_ground_excitation_voltage_channel_id");
        addIfValid(excVoltage, "negative_ground", "negative_ground_excitation_voltage_channel_id");
        if (!excVoltage.isEmpty()) excitationChannels["voltage"] = excVoltage;
        // 励磁电流
        QJsonObject excCurrent;
        addIfValid(excCurrent, "excitation", "excitation_current_channel_id");
        addIfValid(excCurrent, "zero_seq_cross", "zero_sequence_cross_current_channel_id");
        if (!excCurrent.isEmpty()) excitationChannels["current"] = excCurrent;
        if (!excitationChannels.isEmpty()) root["excitation_channels"] = excitationChannels;

        // ========== neutral_branch ==========
        int neutralBranchCount = row.value("neutral_branch_count").toInt();
        QJsonObject neutralBranch;
        neutralBranch["branch_count"] = neutralBranchCount;
        for (int i = 1; i <= neutralBranchCount && i <= 3; ++i) {
            QJsonObject branch;
            branch["direction"] = row.value(QString("branch%1_direction").arg(i)).toInt();
            addIfValid(branch, "phase_A", QString("branch%1_a_channel_id").arg(i));
            addIfValid(branch, "phase_B", QString("branch%1_b_channel_id").arg(i));
            addIfValid(branch, "phase_C", QString("branch%1_c_channel_id").arg(i));
            branch["primary_current"] = row.value(QString("branch%1_primary_current").arg(i)).toDouble();
            branch["secondary_current"] = row.value(QString("branch%1_secondary_current").arg(i)).toDouble();
            neutralBranch[QString("branch%1").arg(i)] = branch;
        }
        root["neutral_branch"] = neutralBranch;

        // ========== reactance_params ==========
        QJsonObject reactanceParams;
        reactanceParams["xd"] = row.value("xd").toDouble();
        reactanceParams["xq"] = row.value("xq").toDouble();
        reactanceParams["xs"] = row.value("xs").toDouble();
        reactanceParams["xd_prime"] = row.value("xd_prime").toDouble();
        root["reactance_params"] = reactanceParams;

        return QJsonDocument(root).toJson(QJsonDocument::Compact);
    };

    QSqlQuery insertQuery(m_database);
    insertQuery.prepare("INSERT INTO JudgmentTypeDefinitionTable "
                        "(source_table, judgment_field, station_name, rec_dev_id, component_id, "
                        "strategy_id, strategy_name, parameter_fields, channel_fields) "
                        "VALUES (:source_table, :judgment_field, :station_name, :rec_dev_id, :component_id, "
                        ":strategy_id, :strategy_name, :parameter_fields, :channel_fields)");

    while (query.next()) {
        int componentId = query.value("component_id").toInt();
        QString channelFields = buildChannelFields(query);

        for (const auto &map : mappings) {
            bool enabled = query.value(map.judgmentField).toInt() == 1;
            if (!enabled) continue;

            QString paramJson;
            if (map.paramField.contains(",")) {
                QStringList fields = map.paramField.split(",");
                double high = query.value(fields[0].trimmed()).toDouble();
                double low = query.value(fields[1].trimmed()).toDouble();
                paramJson = QString(map.paramTemplate).arg(high, 0, 'f', 6).arg(low, 0, 'f', 6);
            } else {
                double value = query.value(map.paramField).toDouble();
                paramJson = map.paramTemplate.arg(value, 0, 'f', 6);
            }

            insertQuery.bindValue(":source_table", "GeneratorProtectionTable");
            insertQuery.bindValue(":judgment_field", map.judgmentField);
            insertQuery.bindValue(":station_name", stationName);
            insertQuery.bindValue(":rec_dev_id", recDevId);
            insertQuery.bindValue(":component_id", componentId);
            insertQuery.bindValue(":strategy_id", map.strategyId);
            insertQuery.bindValue(":strategy_name", map.strategyName);
            insertQuery.bindValue(":parameter_fields", paramJson);
            insertQuery.bindValue(":channel_fields", channelFields);

            if (!insertQuery.exec()) {
                qDebug() << "Failed to insert generator judgment:" << insertQuery.lastError().text();
                m_database.rollback();
                return false;
            }
        }
    }

    if (!m_database.commit()) {
        qDebug() << "Failed to commit generator judgment sync transaction";
        return false;
    }

    qDebug() << "Generator judgment configs synchronized successfully";
    emit judgmentConfigUpdated("GeneratorProtectionTable");
    return true;
}

bool DatabaseManager::createExciterConfigTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS ExciterConfigTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            name TEXT NOT NULL,
            category TEXT,
            primary_voltage REAL DEFAULT 10.5,
            primary_current REAL DEFAULT 1000.0,
            secondary_current REAL DEFAULT 5.0,
            rated_frequency REAL DEFAULT 50.0,
            related_generator_id INTEGER,
            channel_zero_seq_voltage INTEGER,
            channel_terminal_voltage_a INTEGER,
            channel_terminal_voltage_b INTEGER,
            channel_terminal_voltage_c INTEGER,
            terminal_current_direction INTEGER DEFAULT 0,
            channel_terminal_current_a INTEGER,
            channel_terminal_current_b INTEGER,
            channel_terminal_current_c INTEGER,
            neutral_current_direction INTEGER DEFAULT 0,
            channel_neutral_current_a INTEGER,
            channel_neutral_current_b INTEGER,
            channel_neutral_current_c INTEGER,
            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE,
            FOREIGN KEY (related_generator_id) REFERENCES PrimaryComponentTable(id),
            FOREIGN KEY (channel_zero_seq_voltage) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (channel_terminal_voltage_a) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (channel_terminal_voltage_b) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (channel_terminal_voltage_c) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (channel_terminal_current_a) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (channel_terminal_current_b) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (channel_terminal_current_c) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (channel_neutral_current_a) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (channel_neutral_current_b) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (channel_neutral_current_c) REFERENCES CurrentModuleChannelConfigTable(id)
        )
    )";
    return query.exec(sql);
}

bool DatabaseManager::createExciterProtectionTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS ExciterProtectionTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            over_current REAL DEFAULT 1.2,
            over_current_enabled INTEGER DEFAULT 0,
            over_voltage REAL DEFAULT 1.1,
            over_voltage_enabled INTEGER DEFAULT 0,
            under_voltage REAL DEFAULT 0.9,
            under_voltage_enabled INTEGER DEFAULT 0,
            over_excitation REAL DEFAULT 1.1,
            over_excitation_enabled INTEGER DEFAULT 0,
            loss_of_excitation REAL DEFAULT 0.8,
            loss_of_excitation_enabled INTEGER DEFAULT 0,
            freq_high_limit REAL DEFAULT 50.5,
            freq_low_limit REAL DEFAULT 49.5,
            freq_enabled INTEGER DEFAULT 0,
            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE
        )
    )";
    return query.exec(sql);
}

    // 数据库升级：为励磁机配置表添加一次额定电流和二次额定电流字段
bool DatabaseManager::upgradeExciterConfigTable()
{
    QSqlQuery pragma(m_database);
    pragma.exec("PRAGMA table_info(ExciterConfigTable)");
    QSet<QString> existingColumns;
    while (pragma.next()) {
        existingColumns.insert(pragma.value(1).toString());
    }

    auto addColumnIfNotExists = [&](const QString &colDef) {
        QString colName = colDef.split(' ').first();
        if (!existingColumns.contains(colName)) {
            QSqlQuery alter(m_database);
            if (!alter.exec("ALTER TABLE ExciterConfigTable ADD COLUMN " + colDef)) {
                qDebug() << "Failed to add column to ExciterConfigTable:" << colDef << alter.lastError().text();
            }
        }
    };

    // 添加一次额定电流（默认值1000A，适用于励磁机）
    addColumnIfNotExists("primary_current REAL DEFAULT 1000.0");
    // 添加二次额定电流（默认值5A，标准电流互感器输出）
    addColumnIfNotExists("secondary_current REAL DEFAULT 5.0");

    return true;
}
// ==================== 励磁机配置相关 ====================
bool DatabaseManager::saveExciterConfig(const QVariantMap& config)
{
    QSqlQuery query(m_database);
    if (config.contains("id") && config["id"].toInt() > 0) {
        // 更新
        query.prepare(R"(
            UPDATE ExciterConfigTable SET
                name = :name,
                category = :category,
                primary_voltage = :primary_voltage,
                primary_current = :primary_current,
                secondary_current = :secondary_current,
                rated_frequency = :rated_frequency,
                related_generator_id = :related_generator_id,
                channel_zero_seq_voltage = :channel_zero_seq_voltage,
                channel_terminal_voltage_a = :channel_terminal_voltage_a,
                channel_terminal_voltage_b = :channel_terminal_voltage_b,
                channel_terminal_voltage_c = :channel_terminal_voltage_c,
                terminal_current_direction = :terminal_current_direction,
                channel_terminal_current_a = :channel_terminal_current_a,
                channel_terminal_current_b = :channel_terminal_current_b,
                channel_terminal_current_c = :channel_terminal_current_c,
                neutral_current_direction = :neutral_current_direction,
                channel_neutral_current_a = :channel_neutral_current_a,
                channel_neutral_current_b = :channel_neutral_current_b,
                channel_neutral_current_c = :channel_neutral_current_c
            WHERE id = :id
        )");
        query.bindValue(":id", config["id"]);
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO ExciterConfigTable (
                component_id, name, category, primary_voltage, primary_current, secondary_current,
                rated_frequency, related_generator_id,
                channel_zero_seq_voltage,
                channel_terminal_voltage_a, channel_terminal_voltage_b, channel_terminal_voltage_c,
                terminal_current_direction,
                channel_terminal_current_a, channel_terminal_current_b, channel_terminal_current_c,
                neutral_current_direction,
                channel_neutral_current_a, channel_neutral_current_b, channel_neutral_current_c
            ) VALUES (
                :component_id, :name, :category, :primary_voltage, :primary_current, :secondary_current,
                :rated_frequency, :related_generator_id,
                :channel_zero_seq_voltage,
                :channel_terminal_voltage_a, :channel_terminal_voltage_b, :channel_terminal_voltage_c,
                :terminal_current_direction,
                :channel_terminal_current_a, :channel_terminal_current_b, :channel_terminal_current_c,
                :neutral_current_direction,
                :channel_neutral_current_a, :channel_neutral_current_b, :channel_neutral_current_c
            )
        )");
        query.bindValue(":component_id", config["component_id"]);
    }

    query.bindValue(":name", config["name"]);
    query.bindValue(":category", config["category"]);
    query.bindValue(":primary_voltage", config["primary_voltage"]);
    query.bindValue(":primary_current", config["primary_current"]);
    query.bindValue(":secondary_current", config["secondary_current"]);
    query.bindValue(":rated_frequency", config["rated_frequency"]);
    query.bindValue(":related_generator_id", config["related_generator_id"]);
    query.bindValue(":channel_zero_seq_voltage", config["channel_zero_seq_voltage"].toInt() > 0 ? config["channel_zero_seq_voltage"] : QVariant());
    query.bindValue(":channel_terminal_voltage_a", config["channel_terminal_voltage_a"].toInt() > 0 ? config["channel_terminal_voltage_a"] : QVariant());
    query.bindValue(":channel_terminal_voltage_b", config["channel_terminal_voltage_b"].toInt() > 0 ? config["channel_terminal_voltage_b"] : QVariant());
    query.bindValue(":channel_terminal_voltage_c", config["channel_terminal_voltage_c"].toInt() > 0 ? config["channel_terminal_voltage_c"] : QVariant());
    query.bindValue(":terminal_current_direction", config["terminal_current_direction"]);
    query.bindValue(":channel_terminal_current_a", config["channel_terminal_current_a"].toInt() > 0 ? config["channel_terminal_current_a"] : QVariant());
    query.bindValue(":channel_terminal_current_b", config["channel_terminal_current_b"].toInt() > 0 ? config["channel_terminal_current_b"] : QVariant());
    query.bindValue(":channel_terminal_current_c", config["channel_terminal_current_c"].toInt() > 0 ? config["channel_terminal_current_c"] : QVariant());
    query.bindValue(":neutral_current_direction", config["neutral_current_direction"]);
    query.bindValue(":channel_neutral_current_a", config["channel_neutral_current_a"].toInt() > 0 ? config["channel_neutral_current_a"] : QVariant());
    query.bindValue(":channel_neutral_current_b", config["channel_neutral_current_b"].toInt() > 0 ? config["channel_neutral_current_b"] : QVariant());
    query.bindValue(":channel_neutral_current_c", config["channel_neutral_current_c"].toInt() > 0 ? config["channel_neutral_current_c"] : QVariant());

    if (!query.exec()) {
        qDebug() << "saveExciterConfig failed:" << query.lastError().text();
        return false;
    }

    // 同步更新 PrimaryComponentTable 的名称
    QSqlQuery updateName(m_database);
    updateName.prepare("UPDATE PrimaryComponentTable SET name = :name WHERE id = :component_id");
    updateName.bindValue(":name", config["name"].toString());
    updateName.bindValue(":component_id", config["component_id"]);
    if (!updateName.exec()) {
        qDebug() << "Failed to update primary component name for exciter:" << updateName.lastError().text();
        return false;
    }

    return true;
}

QVariantMap DatabaseManager::loadExciterConfig(int componentId)
{
    QVariantMap config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM ExciterConfigTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        config["id"] = query.value("id");
        config["component_id"] = query.value("component_id");
        config["name"] = query.value("name");
        config["category"] = query.value("category");
        config["primary_voltage"] = query.value("primary_voltage");
        config["primary_current"] = query.value("primary_current");
        config["secondary_current"] = query.value("secondary_current");
        config["rated_frequency"] = query.value("rated_frequency");
        config["related_generator_id"] = query.value("related_generator_id");
        config["channel_zero_seq_voltage"] = query.value("channel_zero_seq_voltage");
        config["channel_terminal_voltage_a"] = query.value("channel_terminal_voltage_a");
        config["channel_terminal_voltage_b"] = query.value("channel_terminal_voltage_b");
        config["channel_terminal_voltage_c"] = query.value("channel_terminal_voltage_c");
        config["terminal_current_direction"] = query.value("terminal_current_direction");
        config["channel_terminal_current_a"] = query.value("channel_terminal_current_a");
        config["channel_terminal_current_b"] = query.value("channel_terminal_current_b");
        config["channel_terminal_current_c"] = query.value("channel_terminal_current_c");
        config["neutral_current_direction"] = query.value("neutral_current_direction");
        config["channel_neutral_current_a"] = query.value("channel_neutral_current_a");
        config["channel_neutral_current_b"] = query.value("channel_neutral_current_b");
        config["channel_neutral_current_c"] = query.value("channel_neutral_current_c");
    }
    return config;
}

bool DatabaseManager::deleteExciterConfig(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM ExciterConfigTable WHERE component_id = ?");
    query.addBindValue(componentId);
    return query.exec();
}

// ==================== 励磁机保护相关 ====================
bool DatabaseManager::saveExciterProtection(int componentId, const QVariantMap& config)
{
    QSqlQuery query(m_database);
    query.prepare("SELECT id FROM ExciterProtectionTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        // 更新
        query.prepare(R"(
            UPDATE ExciterProtectionTable SET
                over_current = :over_current,
                over_current_enabled = :over_current_enabled,
                over_voltage = :over_voltage,
                over_voltage_enabled = :over_voltage_enabled,
                under_voltage = :under_voltage,
                under_voltage_enabled = :under_voltage_enabled,
                over_excitation = :over_excitation,
                over_excitation_enabled = :over_excitation_enabled,
                loss_of_excitation = :loss_of_excitation,
                loss_of_excitation_enabled = :loss_of_excitation_enabled,
                freq_high_limit = :freq_high_limit,
                freq_low_limit = :freq_low_limit,
                freq_enabled = :freq_enabled
            WHERE component_id = :component_id
        )");
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO ExciterProtectionTable (
                component_id, over_current, over_current_enabled,
                over_voltage, over_voltage_enabled,
                under_voltage, under_voltage_enabled,
                over_excitation, over_excitation_enabled,
                loss_of_excitation, loss_of_excitation_enabled,
                freq_high_limit, freq_low_limit, freq_enabled
            ) VALUES (
                :component_id, :over_current, :over_current_enabled,
                :over_voltage, :over_voltage_enabled,
                :under_voltage, :under_voltage_enabled,
                :over_excitation, :over_excitation_enabled,
                :loss_of_excitation, :loss_of_excitation_enabled,
                :freq_high_limit, :freq_low_limit, :freq_enabled
            )
        )");
    }

    query.bindValue(":component_id", componentId);
    query.bindValue(":over_current", config["over_current"]);
    query.bindValue(":over_current_enabled", config["over_current_enabled"]);
    query.bindValue(":over_voltage", config["over_voltage"]);
    query.bindValue(":over_voltage_enabled", config["over_voltage_enabled"]);
    query.bindValue(":under_voltage", config["under_voltage"]);
    query.bindValue(":under_voltage_enabled", config["under_voltage_enabled"]);
    query.bindValue(":over_excitation", config["over_excitation"]);
    query.bindValue(":over_excitation_enabled", config["over_excitation_enabled"]);
    query.bindValue(":loss_of_excitation", config["loss_of_excitation"]);
    query.bindValue(":loss_of_excitation_enabled", config["loss_of_excitation_enabled"]);
    query.bindValue(":freq_high_limit", config["freq_high_limit"]);
    query.bindValue(":freq_low_limit", config["freq_low_limit"]);
    query.bindValue(":freq_enabled", config["freq_enabled"]);

    bool ok = query.exec();
    if (!ok) qDebug() << "saveExciterProtection failed:" << query.lastError().text();
    return ok;
}

QVariantMap DatabaseManager::loadExciterProtection(int componentId)
{
    QVariantMap config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM ExciterProtectionTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        config["over_current"] = query.value("over_current");
        config["over_current_enabled"] = query.value("over_current_enabled");
        config["over_voltage"] = query.value("over_voltage");
        config["over_voltage_enabled"] = query.value("over_voltage_enabled");
        config["under_voltage"] = query.value("under_voltage");
        config["under_voltage_enabled"] = query.value("under_voltage_enabled");
        config["over_excitation"] = query.value("over_excitation");
        config["over_excitation_enabled"] = query.value("over_excitation_enabled");
        config["loss_of_excitation"] = query.value("loss_of_excitation");
        config["loss_of_excitation_enabled"] = query.value("loss_of_excitation_enabled");
        config["freq_high_limit"] = query.value("freq_high_limit");
        config["freq_low_limit"] = query.value("freq_low_limit");
        config["freq_enabled"] = query.value("freq_enabled");
    } else {
        // 默认值
        config["over_current"] = 1.2;
        config["over_current_enabled"] = 0;
        config["over_voltage"] = 1.1;
        config["over_voltage_enabled"] = 0;
        config["under_voltage"] = 0.9;
        config["under_voltage_enabled"] = 0;
        config["over_excitation"] = 1.1;
        config["over_excitation_enabled"] = 0;
        config["loss_of_excitation"] = 0.8;
        config["loss_of_excitation_enabled"] = 0;
        config["freq_high_limit"] = 50.5;
        config["freq_low_limit"] = 49.5;
        config["freq_enabled"] = 0;
    }
    return config;
}

bool DatabaseManager::deleteExciterProtection(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM ExciterProtectionTable WHERE component_id = ?");
    query.addBindValue(componentId);
    return query.exec();
}

QList<QVariantMap> DatabaseManager::getAllExciterProtections()
{
    QList<QVariantMap> list;
    QSqlQuery query(m_database);
    query.exec("SELECT * FROM ExciterProtectionTable");
    while (query.next()) {
        QVariantMap config;
        config["component_id"] = query.value("component_id").toInt();
        config["over_current"] = query.value("over_current");
        config["over_current_enabled"] = query.value("over_current_enabled");
        config["over_voltage"] = query.value("over_voltage");
        config["over_voltage_enabled"] = query.value("over_voltage_enabled");
        config["under_voltage"] = query.value("under_voltage");
        config["under_voltage_enabled"] = query.value("under_voltage_enabled");
        config["over_excitation"] = query.value("over_excitation");
        config["over_excitation_enabled"] = query.value("over_excitation_enabled");
        config["loss_of_excitation"] = query.value("loss_of_excitation");
        config["loss_of_excitation_enabled"] = query.value("loss_of_excitation_enabled");
        config["freq_high_limit"] = query.value("freq_high_limit");
        config["freq_low_limit"] = query.value("freq_low_limit");
        config["freq_enabled"] = query.value("freq_enabled");
        list.append(config);
    }
    return list;
}

// ==================== 励磁机判据同步 ====================
bool DatabaseManager::syncExciterJudgmentConfigs(const QString &stationName, const QString &recDevId)
{
    if (!m_database.transaction()) {
        qDebug() << "Failed to start transaction for syncExciterJudgmentConfigs";
        return false;
    }

    // 删除旧记录
    QSqlQuery delQuery(m_database);
    delQuery.prepare("DELETE FROM JudgmentTypeDefinitionTable WHERE source_table = :source_table "
                     "AND station_name = :station_name AND rec_dev_id = :rec_dev_id");
    delQuery.bindValue(":source_table", "ExciterProtectionTable");
    delQuery.bindValue(":station_name", stationName);
    delQuery.bindValue(":rec_dev_id", recDevId);
    if (!delQuery.exec()) {
        qDebug() << "Failed to delete old exciter judgment configs:" << delQuery.lastError().text();
        m_database.rollback();
        return false;
    }

    // 查询所有励磁机数据
    QSqlQuery query(m_database);
    QString sql = R"(
        SELECT
            e.component_id,
            e.channel_zero_seq_voltage,
            e.channel_terminal_voltage_a,
            e.channel_terminal_voltage_b,
            e.channel_terminal_voltage_c,
            e.terminal_current_direction,
            e.channel_terminal_current_a,
            e.channel_terminal_current_b,
            e.channel_terminal_current_c,
            e.neutral_current_direction,
            e.channel_neutral_current_a,
            e.channel_neutral_current_b,
            e.channel_neutral_current_c,
            p.over_current,
            p.over_current_enabled,
            p.over_voltage,
            p.over_voltage_enabled,
            p.under_voltage,
            p.under_voltage_enabled,
            p.over_excitation,
            p.over_excitation_enabled,
            p.loss_of_excitation,
            p.loss_of_excitation_enabled,
            p.freq_high_limit,
            p.freq_low_limit,
            p.freq_enabled
        FROM ExciterConfigTable e
        LEFT JOIN ExciterProtectionTable p ON e.component_id = p.component_id
    )";
    if (!query.exec(sql)) {
        qDebug() << "Failed to query exciter data:" << query.lastError().text();
        m_database.rollback();
        return false;
    }

    // 判据映射
    struct ExciterJudgmentMapping {
        QString judgmentField;
        int strategyId;
        QString strategyName;
        QString paramTemplate;
        QString paramField;
        bool useTwoParams;
    };
    QList<ExciterJudgmentMapping> mappings = {
        {"over_current_enabled", 300, "励磁机过流保护", "{\"Limit\": %1}", "over_current", false},
        {"over_voltage_enabled", 301, "励磁机过压保护", "{\"Limit\": %1}", "over_voltage", false},
        {"under_voltage_enabled", 302, "励磁机欠压保护", "{\"Limit\": %1}", "under_voltage", false},
        {"over_excitation_enabled", 303, "励磁机过励磁保护", "{\"Limit\": %1}", "over_excitation", false},
        {"loss_of_excitation_enabled", 304, "励磁机失磁保护", "{\"Limit\": %1}", "loss_of_excitation", false},
        {"freq_enabled", 305, "励磁机频率保护", "{\"UpperLimit\": %1, \"LowerLimit\": %2}", "freq_high_limit,freq_low_limit", true}
    };

    // 构建 channel_fields JSON
    auto buildChannelFields = [&](const QSqlQuery &row) -> QString {
        QJsonObject voltageChannels;
        QJsonObject currentChannels;

        auto addVoltage = [&](const QString &key, int id) {
            if (id > 0) voltageChannels.insert(key, id);
        };
        auto addCurrent = [&](const QString &key, int id) {
            if (id > 0) currentChannels.insert(key, id);
        };

        addVoltage("zero_seq", row.value("channel_zero_seq_voltage").toInt());
        addVoltage("terminal_A", row.value("channel_terminal_voltage_a").toInt());
        addVoltage("terminal_B", row.value("channel_terminal_voltage_b").toInt());
        addVoltage("terminal_C", row.value("channel_terminal_voltage_c").toInt());

        // 机端电流
        QJsonObject terminalCurrent;
        terminalCurrent["direction"] = row.value("terminal_current_direction").toInt();
        if (row.value("channel_terminal_current_a").toInt() > 0) terminalCurrent["phase_A"] = row.value("channel_terminal_current_a").toInt();
        if (row.value("channel_terminal_current_b").toInt() > 0) terminalCurrent["phase_B"] = row.value("channel_terminal_current_b").toInt();
        if (row.value("channel_terminal_current_c").toInt() > 0) terminalCurrent["phase_C"] = row.value("channel_terminal_current_c").toInt();
        if (!terminalCurrent.isEmpty()) currentChannels["terminal"] = terminalCurrent;

        // 中性点电流
        QJsonObject neutralCurrent;
        neutralCurrent["direction"] = row.value("neutral_current_direction").toInt();
        if (row.value("channel_neutral_current_a").toInt() > 0) neutralCurrent["phase_A"] = row.value("channel_neutral_current_a").toInt();
        if (row.value("channel_neutral_current_b").toInt() > 0) neutralCurrent["phase_B"] = row.value("channel_neutral_current_b").toInt();
        if (row.value("channel_neutral_current_c").toInt() > 0) neutralCurrent["phase_C"] = row.value("channel_neutral_current_c").toInt();
        if (!neutralCurrent.isEmpty()) currentChannels["neutral"] = neutralCurrent;

        QJsonObject root;
        if (!voltageChannels.isEmpty()) root["voltage_channels"] = voltageChannels;
        if (!currentChannels.isEmpty()) root["current_channels"] = currentChannels;
        return QJsonDocument(root).toJson(QJsonDocument::Compact);
    };

    QSqlQuery insertQuery(m_database);
    insertQuery.prepare("INSERT INTO JudgmentTypeDefinitionTable "
                        "(source_table, judgment_field, station_name, rec_dev_id, component_id, "
                        "strategy_id, strategy_name, parameter_fields, channel_fields) "
                        "VALUES (:source_table, :judgment_field, :station_name, :rec_dev_id, :component_id, "
                        ":strategy_id, :strategy_name, :parameter_fields, :channel_fields)");

    while (query.next()) {
        int componentId = query.value("component_id").toInt();
        QString channelFields = buildChannelFields(query);

        for (const auto &map : mappings) {
            bool enabled = query.value(map.judgmentField).toInt() == 1;
            if (!enabled) continue;

            QString paramJson;
            if (map.useTwoParams) {
                double high = query.value("freq_high_limit").toDouble();
                double low = query.value("freq_low_limit").toDouble();
                paramJson = map.paramTemplate.arg(high, 0, 'f', 6).arg(low, 0, 'f', 6);
            } else {
                double value = query.value(map.paramField).toDouble();
                paramJson = map.paramTemplate.arg(value, 0, 'f', 6);
            }

            insertQuery.bindValue(":source_table", "ExciterProtectionTable");
            insertQuery.bindValue(":judgment_field", map.judgmentField);
            insertQuery.bindValue(":station_name", stationName);
            insertQuery.bindValue(":rec_dev_id", recDevId);
            insertQuery.bindValue(":component_id", componentId);
            insertQuery.bindValue(":strategy_id", map.strategyId);
            insertQuery.bindValue(":strategy_name", map.strategyName);
            insertQuery.bindValue(":parameter_fields", paramJson);
            insertQuery.bindValue(":channel_fields", channelFields);

            if (!insertQuery.exec()) {
                qDebug() << "Failed to insert exciter judgment:" << insertQuery.lastError().text();
                m_database.rollback();
                return false;
            }
        }
    }

    if (!m_database.commit()) {
        qDebug() << "Failed to commit exciter judgment sync transaction";
        return false;
    }

    qDebug() << "Exciter judgment configs synchronized successfully";
    emit judgmentConfigUpdated("ExciterProtectionTable");
    return true;
}

// ==================== 变压器（三卷变）相关 ====================
bool DatabaseManager::createTransformerConfigTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS TransformerConfigTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            name TEXT NOT NULL,
            transformer_type TEXT,
            winding_type TEXT,
            rated_capacity REAL,

            hv_primary_voltage REAL DEFAULT 220.0,
            hv_primary_current REAL DEFAULT 1000,
            hv_secondary_current REAL DEFAULT 5,
            hv_branch_count INTEGER DEFAULT 1,
            hv_connection TEXT,
            hv_zero_seq_current_id INTEGER,
            hv_gap_zero_seq_current_id INTEGER,
            hv_zero_seq_voltage_id INTEGER,
            hv_voltage_a_id INTEGER,
            hv_voltage_b_id INTEGER,
            hv_voltage_c_id INTEGER,
            hv_branch1_direction INTEGER DEFAULT 0,
            hv_branch1_channel_a_id INTEGER,
            hv_branch1_channel_b_id INTEGER,
            hv_branch1_channel_c_id INTEGER,
            hv_branch2_direction INTEGER DEFAULT 0,
            hv_branch2_channel_a_id INTEGER,
            hv_branch2_channel_b_id INTEGER,
            hv_branch2_channel_c_id INTEGER,

            mv_primary_voltage REAL DEFAULT 110.0,
            mv_primary_current REAL DEFAULT 1000,
            mv_secondary_current REAL DEFAULT 5,
            mv_branch_count INTEGER DEFAULT 1,
            mv_connection TEXT,
            mv_zero_seq_current_id INTEGER,
            mv_gap_zero_seq_current_id INTEGER,
            mv_zero_seq_voltage_id INTEGER,
            mv_voltage_a_id INTEGER,
            mv_voltage_b_id INTEGER,
            mv_voltage_c_id INTEGER,
            mv_branch1_direction INTEGER DEFAULT 0,
            mv_branch1_channel_a_id INTEGER,
            mv_branch1_channel_b_id INTEGER,
            mv_branch1_channel_c_id INTEGER,
            mv_branch2_direction INTEGER DEFAULT 0,
            mv_branch2_channel_a_id INTEGER,
            mv_branch2_channel_b_id INTEGER,
            mv_branch2_channel_c_id INTEGER,

            lv_primary_voltage REAL DEFAULT 35.0,
            lv_primary_current REAL DEFAULT 1000,
            lv_secondary_current REAL DEFAULT 5,
            lv_branch_count INTEGER DEFAULT 1,
            lv_connection TEXT,
            lv_zero_seq_current_id INTEGER,
            lv_gap_zero_seq_current_id INTEGER,
            lv_zero_seq_voltage_id INTEGER,
            lv_voltage_a_id INTEGER,
            lv_voltage_b_id INTEGER,
            lv_voltage_c_id INTEGER,
            lv_branch1_direction INTEGER DEFAULT 0,
            lv_branch1_channel_a_id INTEGER,
            lv_branch1_channel_b_id INTEGER,
            lv_branch1_channel_c_id INTEGER,
            lv_branch2_direction INTEGER DEFAULT 0,
            lv_branch2_channel_a_id INTEGER,
            lv_branch2_channel_b_id INTEGER,
            lv_branch2_channel_c_id INTEGER,
            lv_branch3_direction INTEGER DEFAULT 0,
            lv_branch3_channel_a_id INTEGER,
            lv_branch3_channel_b_id INTEGER,
            lv_branch3_channel_c_id INTEGER,

            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE,
            FOREIGN KEY (hv_zero_seq_current_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (hv_gap_zero_seq_current_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (hv_zero_seq_voltage_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (hv_voltage_a_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (hv_voltage_b_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (hv_voltage_c_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (hv_branch1_channel_a_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (hv_branch1_channel_b_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (hv_branch1_channel_c_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (hv_branch2_channel_a_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (hv_branch2_channel_b_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (hv_branch2_channel_c_id) REFERENCES CurrentModuleChannelConfigTable(id),

            FOREIGN KEY (mv_zero_seq_current_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (mv_gap_zero_seq_current_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (mv_zero_seq_voltage_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (mv_voltage_a_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (mv_voltage_b_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (mv_voltage_c_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (mv_branch1_channel_a_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (mv_branch1_channel_b_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (mv_branch1_channel_c_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (mv_branch2_channel_a_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (mv_branch2_channel_b_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (mv_branch2_channel_c_id) REFERENCES CurrentModuleChannelConfigTable(id),

            FOREIGN KEY (lv_zero_seq_current_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_gap_zero_seq_current_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_zero_seq_voltage_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (lv_voltage_a_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (lv_voltage_b_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (lv_voltage_c_id) REFERENCES VoltageModuleChannelConfigTable(id),
            FOREIGN KEY (lv_branch1_channel_a_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_branch1_channel_b_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_branch1_channel_c_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_branch2_channel_a_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_branch2_channel_b_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_branch2_channel_c_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_branch3_channel_a_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_branch3_channel_b_id) REFERENCES CurrentModuleChannelConfigTable(id),
            FOREIGN KEY (lv_branch3_channel_c_id) REFERENCES CurrentModuleChannelConfigTable(id)
        )
    )";
    if (!query.exec(sql)) {
        qDebug() << "Failed to create TransformerConfigTable:" << query.lastError().text();
        return false;
    }

    // 数据库升级：添加中压侧列（如果表已存在但没有这些列）
    QSqlQuery pragma(m_database);
    pragma.exec("PRAGMA table_info(TransformerConfigTable)");
    QSet<QString> existingColumns;
    while (pragma.next()) {
        existingColumns.insert(pragma.value(1).toString());
    }
    auto addColumnIfNotExists = [&](const QString &colDef) {
        QString colName = colDef.split(' ').first();
        if (!existingColumns.contains(colName)) {
            QSqlQuery alter(m_database);
            if (!alter.exec("ALTER TABLE TransformerConfigTable ADD COLUMN " + colDef)) {
                qDebug() << "Failed to add column:" << colDef << alter.lastError().text();
            }
        }
    };
    addColumnIfNotExists("hv_primary_voltage REAL DEFAULT 220.0");
    addColumnIfNotExists("mv_primary_voltage REAL DEFAULT 110.0");
    addColumnIfNotExists("lv_primary_voltage REAL DEFAULT 35.0");
    addColumnIfNotExists("mv_branch_count INTEGER DEFAULT 1");
    addColumnIfNotExists("mv_connection TEXT");
    addColumnIfNotExists("mv_zero_seq_current_id INTEGER");
    addColumnIfNotExists("mv_gap_zero_seq_current_id INTEGER");
    addColumnIfNotExists("mv_zero_seq_voltage_id INTEGER");
    addColumnIfNotExists("mv_voltage_a_id INTEGER");
    addColumnIfNotExists("mv_voltage_b_id INTEGER");
    addColumnIfNotExists("mv_voltage_c_id INTEGER");
    addColumnIfNotExists("mv_branch1_direction INTEGER DEFAULT 0");
    addColumnIfNotExists("mv_branch1_channel_a_id INTEGER");
    addColumnIfNotExists("mv_branch1_channel_b_id INTEGER");
    addColumnIfNotExists("mv_branch1_channel_c_id INTEGER");
    addColumnIfNotExists("mv_branch2_direction INTEGER DEFAULT 0");
    addColumnIfNotExists("mv_branch2_channel_a_id INTEGER");
    addColumnIfNotExists("mv_branch2_channel_b_id INTEGER");
    addColumnIfNotExists("mv_branch2_channel_c_id INTEGER");

    addColumnIfNotExists("hv_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("hv_secondary_current REAL DEFAULT 5");
    addColumnIfNotExists("hv_branch1_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("hv_branch1_secondary_current REAL DEFAULT 5");
    addColumnIfNotExists("hv_branch2_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("hv_branch2_secondary_current REAL DEFAULT 5");
    addColumnIfNotExists("mv_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("mv_secondary_current REAL DEFAULT 5");
    addColumnIfNotExists("mv_branch1_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("mv_branch1_secondary_current REAL DEFAULT 5");
    addColumnIfNotExists("mv_branch2_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("mv_branch2_secondary_current REAL DEFAULT 5");
    addColumnIfNotExists("lv_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("lv_secondary_current REAL DEFAULT 5");
    addColumnIfNotExists("lv_branch1_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("lv_branch1_secondary_current REAL DEFAULT 5");
    addColumnIfNotExists("lv_branch2_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("lv_branch2_secondary_current REAL DEFAULT 5");
    addColumnIfNotExists("lv_branch3_primary_current REAL DEFAULT 1000");
    addColumnIfNotExists("lv_branch3_secondary_current REAL DEFAULT 5");

    return true;
}

bool DatabaseManager::createTransformerProtectionTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS TransformerProtectionTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            component_id INTEGER NOT NULL UNIQUE,
            diff_longitudinal REAL DEFAULT 0.5,
            diff_longitudinal_enabled INTEGER DEFAULT 0,
            diff_side REAL DEFAULT 1.2,
            diff_side_enabled INTEGER DEFAULT 0,
            zero_seq_diff REAL DEFAULT 0.1,
            zero_seq_diff_enabled INTEGER DEFAULT 0,
            over_excitation REAL DEFAULT 1.1,
            over_excitation_enabled INTEGER DEFAULT 0,
            FOREIGN KEY (component_id) REFERENCES PrimaryComponentTable(id) ON DELETE CASCADE
        )
    )";
    return query.exec(sql);
}

bool DatabaseManager::saveTransformerConfig(const QVariantMap& config)
{
    QSqlQuery query(m_database);
    auto bindInt = [&](const QString &name, int value) {
        if (value <= 0)
            query.bindValue(name, QVariant(QMetaType::fromType<int>()));
        else
            query.bindValue(name, value);
    };

    if (config.contains("id") && config["id"].toInt() > 0) {
        // 更新
        query.prepare(R"(
            UPDATE TransformerConfigTable SET
                name = :name,
                transformer_type = :transformer_type,
                winding_type = :winding_type,
                rated_capacity = :rated_capacity,
                hv_primary_voltage = :hv_primary_voltage,
                hv_primary_current = :hv_primary_current,
                hv_secondary_current = :hv_secondary_current,
                hv_branch_count = :hv_branch_count,
                hv_connection = :hv_connection,
                hv_zero_seq_current_id = :hv_zero_seq_current_id,
                hv_gap_zero_seq_current_id = :hv_gap_zero_seq_current_id,
                hv_zero_seq_voltage_id = :hv_zero_seq_voltage_id,
                hv_voltage_a_id = :hv_voltage_a_id,
                hv_voltage_b_id = :hv_voltage_b_id,
                hv_voltage_c_id = :hv_voltage_c_id,
                hv_branch1_direction = :hv_branch1_direction,
                hv_branch1_channel_a_id = :hv_branch1_channel_a_id,
                hv_branch1_channel_b_id = :hv_branch1_channel_b_id,
                hv_branch1_channel_c_id = :hv_branch1_channel_c_id,
                hv_branch2_direction = :hv_branch2_direction,
                hv_branch2_channel_a_id = :hv_branch2_channel_a_id,
                hv_branch2_channel_b_id = :hv_branch2_channel_b_id,
                hv_branch2_channel_c_id = :hv_branch2_channel_c_id,
                mv_primary_voltage = :mv_primary_voltage,
                mv_primary_current = :mv_primary_current,
                mv_secondary_current = :mv_secondary_current,
                mv_branch_count = :mv_branch_count,
                mv_connection = :mv_connection,
                mv_zero_seq_current_id = :mv_zero_seq_current_id,
                mv_gap_zero_seq_current_id = :mv_gap_zero_seq_current_id,
                mv_zero_seq_voltage_id = :mv_zero_seq_voltage_id,
                mv_voltage_a_id = :mv_voltage_a_id,
                mv_voltage_b_id = :mv_voltage_b_id,
                mv_voltage_c_id = :mv_voltage_c_id,
                mv_branch1_direction = :mv_branch1_direction,
                mv_branch1_channel_a_id = :mv_branch1_channel_a_id,
                mv_branch1_channel_b_id = :mv_branch1_channel_b_id,
                mv_branch1_channel_c_id = :mv_branch1_channel_c_id,
                mv_branch2_direction = :mv_branch2_direction,
                mv_branch2_channel_a_id = :mv_branch2_channel_a_id,
                mv_branch2_channel_b_id = :mv_branch2_channel_b_id,
                mv_branch2_channel_c_id = :mv_branch2_channel_c_id,
                lv_primary_voltage = :lv_primary_voltage,
                lv_primary_current = :lv_primary_current,
                lv_secondary_current = :lv_secondary_current,
                lv_branch_count = :lv_branch_count,
                lv_connection = :lv_connection,
                lv_zero_seq_current_id = :lv_zero_seq_current_id,
                lv_gap_zero_seq_current_id = :lv_gap_zero_seq_current_id,
                lv_zero_seq_voltage_id = :lv_zero_seq_voltage_id,
                lv_voltage_a_id = :lv_voltage_a_id,
                lv_voltage_b_id = :lv_voltage_b_id,
                lv_voltage_c_id = :lv_voltage_c_id,
                lv_branch1_direction = :lv_branch1_direction,
                lv_branch1_channel_a_id = :lv_branch1_channel_a_id,
                lv_branch1_channel_b_id = :lv_branch1_channel_b_id,
                lv_branch1_channel_c_id = :lv_branch1_channel_c_id,
                lv_branch2_direction = :lv_branch2_direction,
                lv_branch2_channel_a_id = :lv_branch2_channel_a_id,
                lv_branch2_channel_b_id = :lv_branch2_channel_b_id,
                lv_branch2_channel_c_id = :lv_branch2_channel_c_id,
                lv_branch3_direction = :lv_branch3_direction,
                lv_branch3_channel_a_id = :lv_branch3_channel_a_id,
                lv_branch3_channel_b_id = :lv_branch3_channel_b_id,
                lv_branch3_channel_c_id = :lv_branch3_channel_c_id,
                hv_branch1_primary_current = :hv_branch1_primary_current,
                hv_branch1_secondary_current = :hv_branch1_secondary_current,
                hv_branch2_primary_current = :hv_branch2_primary_current,
                hv_branch2_secondary_current = :hv_branch2_secondary_current,
                mv_branch1_primary_current = :mv_branch1_primary_current,
                mv_branch1_secondary_current = :mv_branch1_secondary_current,
                mv_branch2_primary_current = :mv_branch2_primary_current,
                mv_branch2_secondary_current = :mv_branch2_secondary_current,
                lv_branch1_primary_current = :lv_branch1_primary_current,
                lv_branch1_secondary_current = :lv_branch1_secondary_current,
                lv_branch2_primary_current = :lv_branch2_primary_current,
                lv_branch2_secondary_current = :lv_branch2_secondary_current,
                lv_branch3_primary_current = :lv_branch3_primary_current,
                lv_branch3_secondary_current = :lv_branch3_secondary_current
            WHERE id = :id
        )");
        query.bindValue(":id", config["id"]);
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO TransformerConfigTable (
                component_id, name, transformer_type, winding_type, rated_capacity,
                hv_primary_voltage, hv_primary_current, hv_secondary_current, hv_branch_count, hv_connection,
                hv_zero_seq_current_id, hv_gap_zero_seq_current_id, hv_zero_seq_voltage_id,
                hv_voltage_a_id, hv_voltage_b_id, hv_voltage_c_id,
                hv_branch1_direction, hv_branch1_channel_a_id, hv_branch1_channel_b_id, hv_branch1_channel_c_id,
                hv_branch2_direction, hv_branch2_channel_a_id, hv_branch2_channel_b_id, hv_branch2_channel_c_id,
                mv_primary_voltage, mv_primary_current, mv_secondary_current, mv_branch_count, mv_connection,
                mv_zero_seq_current_id, mv_gap_zero_seq_current_id, mv_zero_seq_voltage_id,
                mv_voltage_a_id, mv_voltage_b_id, mv_voltage_c_id,
                mv_branch1_direction, mv_branch1_channel_a_id, mv_branch1_channel_b_id, mv_branch1_channel_c_id,
                mv_branch2_direction, mv_branch2_channel_a_id, mv_branch2_channel_b_id, mv_branch2_channel_c_id,
                lv_primary_voltage, lv_primary_current, lv_secondary_current, lv_branch_count, lv_connection,
                lv_zero_seq_current_id, lv_gap_zero_seq_current_id, lv_zero_seq_voltage_id,
                lv_voltage_a_id, lv_voltage_b_id, lv_voltage_c_id,
                lv_branch1_direction, lv_branch1_channel_a_id, lv_branch1_channel_b_id, lv_branch1_channel_c_id,
                lv_branch2_direction, lv_branch2_channel_a_id, lv_branch2_channel_b_id, lv_branch2_channel_c_id,
                lv_branch3_direction, lv_branch3_channel_a_id, lv_branch3_channel_b_id, lv_branch3_channel_c_id,
                hv_branch1_primary_current, hv_branch1_secondary_current,
                hv_branch2_primary_current, hv_branch2_secondary_current,
                mv_branch1_primary_current, mv_branch1_secondary_current,
                mv_branch2_primary_current, mv_branch2_secondary_current,
                lv_branch1_primary_current, lv_branch1_secondary_current,
                lv_branch2_primary_current, lv_branch2_secondary_current,
                lv_branch3_primary_current, lv_branch3_secondary_current
            ) VALUES (
                :component_id, :name, :transformer_type, :winding_type, :rated_capacity,
                :hv_primary_voltage, :hv_primary_current, :hv_secondary_current, :hv_branch_count, :hv_connection,
                :hv_zero_seq_current_id, :hv_gap_zero_seq_current_id, :hv_zero_seq_voltage_id,
                :hv_voltage_a_id, :hv_voltage_b_id, :hv_voltage_c_id,
                :hv_branch1_direction, :hv_branch1_channel_a_id, :hv_branch1_channel_b_id, :hv_branch1_channel_c_id,
                :hv_branch2_direction, :hv_branch2_channel_a_id, :hv_branch2_channel_b_id, :hv_branch2_channel_c_id,
                :mv_primary_voltage, :mv_primary_current, :mv_secondary_current, :mv_branch_count, :mv_connection,
                :mv_zero_seq_current_id, :mv_gap_zero_seq_current_id, :mv_zero_seq_voltage_id,
                :mv_voltage_a_id, :mv_voltage_b_id, :mv_voltage_c_id,
                :mv_branch1_direction, :mv_branch1_channel_a_id, :mv_branch1_channel_b_id, :mv_branch1_channel_c_id,
                :mv_branch2_direction, :mv_branch2_channel_a_id, :mv_branch2_channel_b_id, :mv_branch2_channel_c_id,
                :lv_primary_voltage, :lv_primary_current, :lv_secondary_current, :lv_branch_count, :lv_connection,
                :lv_zero_seq_current_id, :lv_gap_zero_seq_current_id, :lv_zero_seq_voltage_id,
                :lv_voltage_a_id, :lv_voltage_b_id, :lv_voltage_c_id,
                :lv_branch1_direction, :lv_branch1_channel_a_id, :lv_branch1_channel_b_id, :lv_branch1_channel_c_id,
                :lv_branch2_direction, :lv_branch2_channel_a_id, :lv_branch2_channel_b_id, :lv_branch2_channel_c_id,
                :lv_branch3_direction, :lv_branch3_channel_a_id, :lv_branch3_channel_b_id, :lv_branch3_channel_c_id,
                :hv_branch1_primary_current, :hv_branch1_secondary_current,
                :hv_branch2_primary_current, :hv_branch2_secondary_current,
                :mv_branch1_primary_current, :mv_branch1_secondary_current,
                :mv_branch2_primary_current, :mv_branch2_secondary_current,
                :lv_branch1_primary_current, :lv_branch1_secondary_current,
                :lv_branch2_primary_current, :lv_branch2_secondary_current,
                :lv_branch3_primary_current, :lv_branch3_secondary_current
            )
        )");
        query.bindValue(":component_id", config["component_id"]);
    }

    // 绑定公共字段
    query.bindValue(":name", config["name"]);
    query.bindValue(":transformer_type", config["transformer_type"]);
    query.bindValue(":winding_type", config["winding_type"]);
    query.bindValue(":rated_capacity", config["rated_capacity"]);
    query.bindValue(":hv_primary_voltage", config["hv_primary_voltage"]);
    query.bindValue(":hv_primary_current", config["hv_primary_current"]);
    query.bindValue(":hv_secondary_current", config["hv_secondary_current"]);
    query.bindValue(":hv_branch_count", config["hv_branch_count"]);
    query.bindValue(":hv_connection", config["hv_connection"]);
    bindInt(":hv_zero_seq_current_id", config["hv_zero_seq_current_id"].toInt());
    bindInt(":hv_gap_zero_seq_current_id", config["hv_gap_zero_seq_current_id"].toInt());
    bindInt(":hv_zero_seq_voltage_id", config["hv_zero_seq_voltage_id"].toInt());
    bindInt(":hv_voltage_a_id", config["hv_voltage_a_id"].toInt());
    bindInt(":hv_voltage_b_id", config["hv_voltage_b_id"].toInt());
    bindInt(":hv_voltage_c_id", config["hv_voltage_c_id"].toInt());
    query.bindValue(":hv_branch1_direction", config["hv_branch1_direction"]);
    bindInt(":hv_branch1_channel_a_id", config["hv_branch1_channel_a_id"].toInt());
    bindInt(":hv_branch1_channel_b_id", config["hv_branch1_channel_b_id"].toInt());
    bindInt(":hv_branch1_channel_c_id", config["hv_branch1_channel_c_id"].toInt());
    query.bindValue(":hv_branch2_direction", config["hv_branch2_direction"]);
    bindInt(":hv_branch2_channel_a_id", config["hv_branch2_channel_a_id"].toInt());
    bindInt(":hv_branch2_channel_b_id", config["hv_branch2_channel_b_id"].toInt());
    bindInt(":hv_branch2_channel_c_id", config["hv_branch2_channel_c_id"].toInt());
    query.bindValue(":hv_branch1_primary_current", config["hv_branch1_primary_current"]);
    query.bindValue(":hv_branch1_secondary_current", config["hv_branch1_secondary_current"]);
    query.bindValue(":hv_branch2_primary_current", config["hv_branch2_primary_current"]);
    query.bindValue(":hv_branch2_secondary_current", config["hv_branch2_secondary_current"]);

    // 中压侧
    query.bindValue(":mv_primary_voltage", config["mv_primary_voltage"]);
    query.bindValue(":mv_primary_current", config["mv_primary_current"]);
    query.bindValue(":mv_secondary_current", config["mv_secondary_current"]);
    query.bindValue(":mv_branch_count", config["mv_branch_count"]);
    query.bindValue(":mv_connection", config["mv_connection"]);
    bindInt(":mv_zero_seq_current_id", config["mv_zero_seq_current_id"].toInt());
    bindInt(":mv_gap_zero_seq_current_id", config["mv_gap_zero_seq_current_id"].toInt());
    bindInt(":mv_zero_seq_voltage_id", config["mv_zero_seq_voltage_id"].toInt());
    bindInt(":mv_voltage_a_id", config["mv_voltage_a_id"].toInt());
    bindInt(":mv_voltage_b_id", config["mv_voltage_b_id"].toInt());
    bindInt(":mv_voltage_c_id", config["mv_voltage_c_id"].toInt());
    query.bindValue(":mv_branch1_direction", config["mv_branch1_direction"]);
    bindInt(":mv_branch1_channel_a_id", config["mv_branch1_channel_a_id"].toInt());
    bindInt(":mv_branch1_channel_b_id", config["mv_branch1_channel_b_id"].toInt());
    bindInt(":mv_branch1_channel_c_id", config["mv_branch1_channel_c_id"].toInt());
    query.bindValue(":mv_branch2_direction", config["mv_branch2_direction"]);
    bindInt(":mv_branch2_channel_a_id", config["mv_branch2_channel_a_id"].toInt());
    bindInt(":mv_branch2_channel_b_id", config["mv_branch2_channel_b_id"].toInt());
    bindInt(":mv_branch2_channel_c_id", config["mv_branch2_channel_c_id"].toInt());
    query.bindValue(":mv_branch1_primary_current", config["mv_branch1_primary_current"]);
    query.bindValue(":mv_branch1_secondary_current", config["mv_branch1_secondary_current"]);
    query.bindValue(":mv_branch2_primary_current", config["mv_branch2_primary_current"]);
    query.bindValue(":mv_branch2_secondary_current", config["mv_branch2_secondary_current"]);

    // 低压侧
    query.bindValue(":lv_primary_voltage", config["lv_primary_voltage"]);
    query.bindValue(":lv_primary_current", config["lv_primary_current"]);
    query.bindValue(":lv_secondary_current", config["lv_secondary_current"]);
    query.bindValue(":lv_branch_count", config["lv_branch_count"]);
    query.bindValue(":lv_connection", config["lv_connection"]);
    bindInt(":lv_zero_seq_current_id", config["lv_zero_seq_current_id"].toInt());
    bindInt(":lv_gap_zero_seq_current_id", config["lv_gap_zero_seq_current_id"].toInt());
    bindInt(":lv_zero_seq_voltage_id", config["lv_zero_seq_voltage_id"].toInt());
    bindInt(":lv_voltage_a_id", config["lv_voltage_a_id"].toInt());
    bindInt(":lv_voltage_b_id", config["lv_voltage_b_id"].toInt());
    bindInt(":lv_voltage_c_id", config["lv_voltage_c_id"].toInt());
    query.bindValue(":lv_branch1_direction", config["lv_branch1_direction"]);
    bindInt(":lv_branch1_channel_a_id", config["lv_branch1_channel_a_id"].toInt());
    bindInt(":lv_branch1_channel_b_id", config["lv_branch1_channel_b_id"].toInt());
    bindInt(":lv_branch1_channel_c_id", config["lv_branch1_channel_c_id"].toInt());
    query.bindValue(":lv_branch2_direction", config["lv_branch2_direction"]);
    bindInt(":lv_branch2_channel_a_id", config["lv_branch2_channel_a_id"].toInt());
    bindInt(":lv_branch2_channel_b_id", config["lv_branch2_channel_b_id"].toInt());
    bindInt(":lv_branch2_channel_c_id", config["lv_branch2_channel_c_id"].toInt());
    query.bindValue(":lv_branch3_direction", config["lv_branch3_direction"]);
    bindInt(":lv_branch3_channel_a_id", config["lv_branch3_channel_a_id"].toInt());
    bindInt(":lv_branch3_channel_b_id", config["lv_branch3_channel_b_id"].toInt());
    bindInt(":lv_branch3_channel_c_id", config["lv_branch3_channel_c_id"].toInt());
    query.bindValue(":lv_branch1_primary_current", config["lv_branch1_primary_current"]);
    query.bindValue(":lv_branch1_secondary_current", config["lv_branch1_secondary_current"]);
    query.bindValue(":lv_branch2_primary_current", config["lv_branch2_primary_current"]);
    query.bindValue(":lv_branch2_secondary_current", config["lv_branch2_secondary_current"]);
    query.bindValue(":lv_branch3_primary_current", config["lv_branch3_primary_current"]);
    query.bindValue(":lv_branch3_secondary_current", config["lv_branch3_secondary_current"]);

    if (!query.exec()) {
        qDebug() << "saveTransformerConfig failed:" << query.lastError().text();
        return false;
    }

    // 同步更新 PrimaryComponentTable 中的名称
    QSqlQuery updateName(m_database);
    updateName.prepare("UPDATE PrimaryComponentTable SET name = :name WHERE id = :component_id");
    updateName.bindValue(":name", config["name"].toString());
    updateName.bindValue(":component_id", config["component_id"]);
    if (!updateName.exec()) {
        qDebug() << "Failed to update primary component name for transformer:" << updateName.lastError().text();
    }

    return true;
}

QVariantMap DatabaseManager::loadTransformerConfig(int componentId)
{
    QVariantMap config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM TransformerConfigTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        config["id"] = query.value("id");
        config["component_id"] = query.value("component_id");
        config["name"] = query.value("name");
        config["transformer_type"] = query.value("transformer_type");
        config["winding_type"] = query.value("winding_type");
        config["rated_capacity"] = query.value("rated_capacity");

        config["hv_primary_voltage"] = query.value("hv_primary_voltage");
        config["hv_primary_current"] = query.value("hv_primary_current");
        config["hv_secondary_current"] = query.value("hv_secondary_current");
        config["hv_branch_count"] = query.value("hv_branch_count");
        config["hv_connection"] = query.value("hv_connection");
        config["hv_zero_seq_current_id"] = query.value("hv_zero_seq_current_id");
        config["hv_gap_zero_seq_current_id"] = query.value("hv_gap_zero_seq_current_id");
        config["hv_zero_seq_voltage_id"] = query.value("hv_zero_seq_voltage_id");
        config["hv_voltage_a_id"] = query.value("hv_voltage_a_id");
        config["hv_voltage_b_id"] = query.value("hv_voltage_b_id");
        config["hv_voltage_c_id"] = query.value("hv_voltage_c_id");
        config["hv_branch1_direction"] = query.value("hv_branch1_direction");
        config["hv_branch1_channel_a_id"] = query.value("hv_branch1_channel_a_id");
        config["hv_branch1_channel_b_id"] = query.value("hv_branch1_channel_b_id");
        config["hv_branch1_channel_c_id"] = query.value("hv_branch1_channel_c_id");
        config["hv_branch2_direction"] = query.value("hv_branch2_direction");
        config["hv_branch2_channel_a_id"] = query.value("hv_branch2_channel_a_id");
        config["hv_branch2_channel_b_id"] = query.value("hv_branch2_channel_b_id");
        config["hv_branch2_channel_c_id"] = query.value("hv_branch2_channel_c_id");
        config["hv_branch1_primary_current"] = query.value("hv_branch1_primary_current");
        config["hv_branch1_secondary_current"] = query.value("hv_branch1_secondary_current");
        config["hv_branch2_primary_current"] = query.value("hv_branch2_primary_current");
        config["hv_branch2_secondary_current"] = query.value("hv_branch2_secondary_current");

        config["mv_primary_voltage"] = query.value("mv_primary_voltage");
        config["mv_primary_current"] = query.value("mv_primary_current");
        config["mv_secondary_current"] = query.value("mv_secondary_current");
        config["mv_branch_count"] = query.value("mv_branch_count");
        config["mv_connection"] = query.value("mv_connection");
        config["mv_zero_seq_current_id"] = query.value("mv_zero_seq_current_id");
        config["mv_gap_zero_seq_current_id"] = query.value("mv_gap_zero_seq_current_id");
        config["mv_zero_seq_voltage_id"] = query.value("mv_zero_seq_voltage_id");
        config["mv_voltage_a_id"] = query.value("mv_voltage_a_id");
        config["mv_voltage_b_id"] = query.value("mv_voltage_b_id");
        config["mv_voltage_c_id"] = query.value("mv_voltage_c_id");
        config["mv_branch1_direction"] = query.value("mv_branch1_direction");
        config["mv_branch1_channel_a_id"] = query.value("mv_branch1_channel_a_id");
        config["mv_branch1_channel_b_id"] = query.value("mv_branch1_channel_b_id");
        config["mv_branch1_channel_c_id"] = query.value("mv_branch1_channel_c_id");
        config["mv_branch2_direction"] = query.value("mv_branch2_direction");
        config["mv_branch2_channel_a_id"] = query.value("mv_branch2_channel_a_id");
        config["mv_branch2_channel_b_id"] = query.value("mv_branch2_channel_b_id");
        config["mv_branch2_channel_c_id"] = query.value("mv_branch2_channel_c_id");
        config["mv_branch1_primary_current"] = query.value("mv_branch1_primary_current");
        config["mv_branch1_secondary_current"] = query.value("mv_branch1_secondary_current");
        config["mv_branch2_primary_current"] = query.value("mv_branch2_primary_current");
        config["mv_branch2_secondary_current"] = query.value("mv_branch2_secondary_current");

        config["lv_primary_voltage"] = query.value("lv_primary_voltage");
        config["lv_primary_current"] = query.value("lv_primary_current");
        config["lv_secondary_current"] = query.value("lv_secondary_current");
        config["lv_branch_count"] = query.value("lv_branch_count");
        config["lv_connection"] = query.value("lv_connection");
        config["lv_zero_seq_current_id"] = query.value("lv_zero_seq_current_id");
        config["lv_gap_zero_seq_current_id"] = query.value("lv_gap_zero_seq_current_id");
        config["lv_zero_seq_voltage_id"] = query.value("lv_zero_seq_voltage_id");
        config["lv_voltage_a_id"] = query.value("lv_voltage_a_id");
        config["lv_voltage_b_id"] = query.value("lv_voltage_b_id");
        config["lv_voltage_c_id"] = query.value("lv_voltage_c_id");
        config["lv_branch1_direction"] = query.value("lv_branch1_direction");
        config["lv_branch1_channel_a_id"] = query.value("lv_branch1_channel_a_id");
        config["lv_branch1_channel_b_id"] = query.value("lv_branch1_channel_b_id");
        config["lv_branch1_channel_c_id"] = query.value("lv_branch1_channel_c_id");
        config["lv_branch2_direction"] = query.value("lv_branch2_direction");
        config["lv_branch2_channel_a_id"] = query.value("lv_branch2_channel_a_id");
        config["lv_branch2_channel_b_id"] = query.value("lv_branch2_channel_b_id");
        config["lv_branch2_channel_c_id"] = query.value("lv_branch2_channel_c_id");
        config["lv_branch3_direction"] = query.value("lv_branch3_direction");
        config["lv_branch3_channel_a_id"] = query.value("lv_branch3_channel_a_id");
        config["lv_branch3_channel_b_id"] = query.value("lv_branch3_channel_b_id");
        config["lv_branch3_channel_c_id"] = query.value("lv_branch3_channel_c_id");
        config["lv_branch1_primary_current"] = query.value("lv_branch1_primary_current");
        config["lv_branch1_secondary_current"] = query.value("lv_branch1_secondary_current");
        config["lv_branch2_primary_current"] = query.value("lv_branch2_primary_current");
        config["lv_branch2_secondary_current"] = query.value("lv_branch2_secondary_current");
        config["lv_branch3_primary_current"] = query.value("lv_branch3_primary_current");
        config["lv_branch3_secondary_current"] = query.value("lv_branch3_secondary_current");
    }
    return config;
}

bool DatabaseManager::deleteTransformerConfig(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM TransformerConfigTable WHERE component_id = ?");
    query.addBindValue(componentId);
    return query.exec();
}

// 变压器保护相关函数（保持不变）
bool DatabaseManager::saveTransformerProtection(int componentId, const QVariantMap& config)
{
    QSqlQuery query(m_database);
    query.prepare("SELECT id FROM TransformerProtectionTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        query.prepare(R"(
            UPDATE TransformerProtectionTable SET
                diff_longitudinal = :diff_longitudinal,
                diff_longitudinal_enabled = :diff_longitudinal_enabled,
                diff_side = :diff_side,
                diff_side_enabled = :diff_side_enabled,
                zero_seq_diff = :zero_seq_diff,
                zero_seq_diff_enabled = :zero_seq_diff_enabled,
                over_excitation = :over_excitation,
                over_excitation_enabled = :over_excitation_enabled
            WHERE component_id = :component_id
        )");
    } else {
        query.prepare(R"(
            INSERT INTO TransformerProtectionTable (
                component_id, diff_longitudinal, diff_longitudinal_enabled,
                diff_side, diff_side_enabled,
                zero_seq_diff, zero_seq_diff_enabled,
                over_excitation, over_excitation_enabled
            ) VALUES (
                :component_id, :diff_longitudinal, :diff_longitudinal_enabled,
                :diff_side, :diff_side_enabled,
                :zero_seq_diff, :zero_seq_diff_enabled,
                :over_excitation, :over_excitation_enabled
            )
        )");
    }
    query.bindValue(":component_id", componentId);
    query.bindValue(":diff_longitudinal", config["diff_longitudinal"]);
    query.bindValue(":diff_longitudinal_enabled", config["diff_longitudinal_enabled"]);
    query.bindValue(":diff_side", config["diff_side"]);
    query.bindValue(":diff_side_enabled", config["diff_side_enabled"]);
    query.bindValue(":zero_seq_diff", config["zero_seq_diff"]);
    query.bindValue(":zero_seq_diff_enabled", config["zero_seq_diff_enabled"]);
    query.bindValue(":over_excitation", config["over_excitation"]);
    query.bindValue(":over_excitation_enabled", config["over_excitation_enabled"]);
    if (!query.exec()) {
        qDebug() << "saveTransformerProtection failed:" << query.lastError().text();
        return false;
    }
    return true;
}

QVariantMap DatabaseManager::loadTransformerProtection(int componentId)
{
    QVariantMap config;
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM TransformerProtectionTable WHERE component_id = ?");
    query.addBindValue(componentId);
    if (query.exec() && query.next()) {
        config["diff_longitudinal"] = query.value("diff_longitudinal");
        config["diff_longitudinal_enabled"] = query.value("diff_longitudinal_enabled");
        config["diff_side"] = query.value("diff_side");
        config["diff_side_enabled"] = query.value("diff_side_enabled");
        config["zero_seq_diff"] = query.value("zero_seq_diff");
        config["zero_seq_diff_enabled"] = query.value("zero_seq_diff_enabled");
        config["over_excitation"] = query.value("over_excitation");
        config["over_excitation_enabled"] = query.value("over_excitation_enabled");
    } else {
        config["diff_longitudinal"] = 0.5;
        config["diff_longitudinal_enabled"] = 0;
        config["diff_side"] = 1.2;
        config["diff_side_enabled"] = 0;
        config["zero_seq_diff"] = 0.1;
        config["zero_seq_diff_enabled"] = 0;
        config["over_excitation"] = 1.1;
        config["over_excitation_enabled"] = 0;
    }
    return config;
}

bool DatabaseManager::deleteTransformerProtection(int componentId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM TransformerProtectionTable WHERE component_id = ?");
    query.addBindValue(componentId);
    return query.exec();
}

QList<QVariantMap> DatabaseManager::getAllTransformerProtections()
{
    QList<QVariantMap> list;
    QSqlQuery query(m_database);
    query.exec("SELECT * FROM TransformerProtectionTable");
    while (query.next()) {
        QVariantMap config;
        config["component_id"] = query.value("component_id").toInt();
        config["diff_longitudinal"] = query.value("diff_longitudinal");
        config["diff_longitudinal_enabled"] = query.value("diff_longitudinal_enabled");
        config["diff_side"] = query.value("diff_side");
        config["diff_side_enabled"] = query.value("diff_side_enabled");
        config["zero_seq_diff"] = query.value("zero_seq_diff");
        config["zero_seq_diff_enabled"] = query.value("zero_seq_diff_enabled");
        config["over_excitation"] = query.value("over_excitation");
        config["over_excitation_enabled"] = query.value("over_excitation_enabled");
        list.append(config);
    }
    return list;
}

bool DatabaseManager::syncTransformerJudgmentConfigs(const QString &stationName, const QString &recDevId)
{
    if (!m_database.transaction()) {
        qDebug() << "Failed to start transaction for syncTransformerJudgmentConfigs";
        return false;
    }

    QSqlQuery delQuery(m_database);
    delQuery.prepare("DELETE FROM JudgmentTypeDefinitionTable WHERE source_table = :source_table "
                     "AND station_name = :station_name AND rec_dev_id = :rec_dev_id");
    delQuery.bindValue(":source_table", "TransformerProtectionTable");
    delQuery.bindValue(":station_name", stationName);
    delQuery.bindValue(":rec_dev_id", recDevId);
    if (!delQuery.exec()) {
        qDebug() << "Failed to delete old transformer judgment configs:" << delQuery.lastError().text();
        m_database.rollback();
        return false;
    }

    QSqlQuery query(m_database);
    QString sql = R"(
        SELECT
            t.component_id,
            t.name,
            t.transformer_type,
            t.winding_type,
            t.rated_capacity,
            t.hv_primary_voltage, t.hv_primary_current, t.hv_secondary_current, t.hv_branch_count, t.hv_connection,
            t.hv_zero_seq_current_id, t.hv_gap_zero_seq_current_id, t.hv_zero_seq_voltage_id,
            t.hv_voltage_a_id, t.hv_voltage_b_id, t.hv_voltage_c_id,
            t.hv_branch1_direction, t.hv_branch1_channel_a_id, t.hv_branch1_channel_b_id, t.hv_branch1_channel_c_id,
            t.hv_branch2_direction, t.hv_branch2_channel_a_id, t.hv_branch2_channel_b_id, t.hv_branch2_channel_c_id,
            t.mv_primary_voltage, t.mv_primary_current, t.mv_secondary_current, t.mv_branch_count, t.mv_connection,
            t.mv_zero_seq_current_id, t.mv_gap_zero_seq_current_id, t.mv_zero_seq_voltage_id,
            t.mv_voltage_a_id, t.mv_voltage_b_id, t.mv_voltage_c_id,
            t.mv_branch1_direction, t.mv_branch1_channel_a_id, t.mv_branch1_channel_b_id, t.mv_branch1_channel_c_id,
            t.mv_branch2_direction, t.mv_branch2_channel_a_id, t.mv_branch2_channel_b_id, t.mv_branch2_channel_c_id,
            t.lv_primary_voltage, t.lv_primary_current, t.lv_secondary_current, t.lv_branch_count, t.lv_connection,
            t.lv_zero_seq_current_id, t.lv_gap_zero_seq_current_id, t.lv_zero_seq_voltage_id,
            t.lv_voltage_a_id, t.lv_voltage_b_id, t.lv_voltage_c_id,
            t.lv_branch1_direction, t.lv_branch1_channel_a_id, t.lv_branch1_channel_b_id, t.lv_branch1_channel_c_id,
            t.lv_branch2_direction, t.lv_branch2_channel_a_id, t.lv_branch2_channel_b_id, t.lv_branch2_channel_c_id,
            t.lv_branch3_direction, t.lv_branch3_channel_a_id, t.lv_branch3_channel_b_id, t.lv_branch3_channel_c_id,
            t.hv_branch1_primary_current, t.hv_branch1_secondary_current,
            t.hv_branch2_primary_current, t.hv_branch2_secondary_current,
            t.mv_branch1_primary_current, t.mv_branch1_secondary_current,
            t.mv_branch2_primary_current, t.mv_branch2_secondary_current,
            t.lv_branch1_primary_current, t.lv_branch1_secondary_current,
            t.lv_branch2_primary_current, t.lv_branch2_secondary_current,
            t.lv_branch3_primary_current, t.lv_branch3_secondary_current,
            p.diff_longitudinal, p.diff_longitudinal_enabled,
            p.diff_side, p.diff_side_enabled,
            p.zero_seq_diff, p.zero_seq_diff_enabled,
            p.over_excitation, p.over_excitation_enabled
        FROM TransformerConfigTable t
        LEFT JOIN TransformerProtectionTable p ON t.component_id = p.component_id
    )";
    if (!query.exec(sql)) {
        qDebug() << "Failed to query transformer data:" << query.lastError().text();
        m_database.rollback();
        return false;
    }

    struct TransformerJudgmentMapping {
        QString judgmentField;
        int strategyId;
        QString strategyName;
        QString paramTemplate;
        QString paramField;
    };
    QList<TransformerJudgmentMapping> mappings = {
        {"diff_longitudinal_enabled", 500, "变压器纵向差流保护", "{\"Limit\": %1}", "diff_longitudinal"},
        {"diff_side_enabled", 501, "变压器分侧保护", "{\"Limit\": %1}", "diff_side"},
        {"zero_seq_diff_enabled", 502, "变压器零序差流保护", "{\"Limit\": %1}", "zero_seq_diff"},
        {"over_excitation_enabled", 503, "变压器过励磁保护", "{\"Limit\": %1}", "over_excitation"}
    };

    auto buildChannelFields = [&](const QSqlQuery &row) -> QString {
        // ========== component_info ==========
        QString windingType = row.value("winding_type").toString();
        bool isThreeWinding = (windingType == "三卷变");

        QJsonObject componentInfo;
        componentInfo["name"] = row.value("name").toString();
        componentInfo["transformer_type"] = row.value("transformer_type").toString();
        componentInfo["winding_type"] = windingType;
        componentInfo["rated_capacity"] = row.value("rated_capacity").toDouble();

        // ========== helper: 构建某一侧的 side 对象 ==========
        auto buildSideObject = [&](const QString &prefix) -> QJsonObject {
            QJsonObject side;

            // 基本额定参数
            side["primary_voltage"] = row.value(prefix + "_primary_voltage").toDouble();
            side["primary_current"] = row.value(prefix + "_primary_current").toDouble();
            side["secondary_current"] = row.value(prefix + "_secondary_current").toDouble();
            side["branch_count"] = row.value(prefix + "_branch_count").toInt();
            side["connection"] = row.value(prefix + "_connection").toString();

            // 相电压通道
            QJsonObject voltage;
            int va = row.value(prefix + "_voltage_a_id").toInt();
            int vb = row.value(prefix + "_voltage_b_id").toInt();
            int vc = row.value(prefix + "_voltage_c_id").toInt();
            if (va > 0) voltage["phase_A"] = va;
            if (vb > 0) voltage["phase_B"] = vb;
            if (vc > 0) voltage["phase_C"] = vc;
            if (!voltage.isEmpty()) side["voltage"] = voltage;

            // 电流分支
            int branchCount = row.value(prefix + "_branch_count").toInt();
            int maxBranches = (prefix == "lv") ? 3 : 2;
            QJsonObject current;
            for (int i = 1; i <= qMin(branchCount, maxBranches); ++i) {
                QJsonObject branch;
                branch["direction"] = row.value(QString("%1_branch%2_direction").arg(prefix).arg(i)).toInt();
                branch["primary_current"] = row.value(QString("%1_branch%2_primary_current").arg(prefix).arg(i)).toDouble();
                branch["secondary_current"] = row.value(QString("%1_branch%2_secondary_current").arg(prefix).arg(i)).toDouble();
                int a = row.value(QString("%1_branch%2_channel_a_id").arg(prefix).arg(i)).toInt();
                int b = row.value(QString("%1_branch%2_channel_b_id").arg(prefix).arg(i)).toInt();
                int c = row.value(QString("%1_branch%2_channel_c_id").arg(prefix).arg(i)).toInt();
                if (a > 0) branch["phase_A"] = a;
                if (b > 0) branch["phase_B"] = b;
                if (c > 0) branch["phase_C"] = c;
                current[QString("branch%1").arg(i)] = branch;
            }
            if (!current.isEmpty()) side["current"] = current;

            // 零序通道
            QJsonObject zeroSeq;
            int zc = row.value(prefix + "_zero_seq_current_id").toInt();
            int gzc = row.value(prefix + "_gap_zero_seq_current_id").toInt();
            int zv = row.value(prefix + "_zero_seq_voltage_id").toInt();
            if (zc > 0) zeroSeq["zero_seq_current"] = zc;
            if (gzc > 0) zeroSeq["gap_zero_seq_current"] = gzc;
            if (zv > 0) zeroSeq["zero_seq_voltage"] = zv;
            if (!zeroSeq.isEmpty()) side["zero_seq"] = zeroSeq;

            return side;
        };

        // ========== 按绕组类型构建侧对象 ==========
        QJsonObject hvSide = buildSideObject("hv");
        QJsonObject lvSide = buildSideObject("lv");

        // ========== 组装根对象 ==========
        QJsonObject root;
        root["component_info"] = componentInfo;
        root["hv_side"] = hvSide;
        root["lv_side"] = lvSide;
        if (isThreeWinding) {
            root["mv_side"] = buildSideObject("mv");
        }

        return QJsonDocument(root).toJson(QJsonDocument::Compact);
    };

    QSqlQuery insertQuery(m_database);
    insertQuery.prepare("INSERT INTO JudgmentTypeDefinitionTable "
                        "(source_table, judgment_field, station_name, rec_dev_id, component_id, "
                        "strategy_id, strategy_name, parameter_fields, channel_fields) "
                        "VALUES (:source_table, :judgment_field, :station_name, :rec_dev_id, :component_id, "
                        ":strategy_id, :strategy_name, :parameter_fields, :channel_fields)");

    while (query.next()) {
        int componentId = query.value("component_id").toInt();
        QString channelFields = buildChannelFields(query);
        for (const auto &map : mappings) {
            bool enabled = query.value(map.judgmentField).toInt() == 1;
            if (!enabled) continue;
            double value = query.value(map.paramField).toDouble();
            QString paramJson = map.paramTemplate.arg(value, 0, 'f', 6);
            insertQuery.bindValue(":source_table", "TransformerProtectionTable");
            insertQuery.bindValue(":judgment_field", map.judgmentField);
            insertQuery.bindValue(":station_name", stationName);
            insertQuery.bindValue(":rec_dev_id", recDevId);
            insertQuery.bindValue(":component_id", componentId);
            insertQuery.bindValue(":strategy_id", map.strategyId);
            insertQuery.bindValue(":strategy_name", map.strategyName);
            insertQuery.bindValue(":parameter_fields", paramJson);
            insertQuery.bindValue(":channel_fields", channelFields);
            if (!insertQuery.exec()) {
                qDebug() << "Failed to insert transformer judgment:" << insertQuery.lastError().text();
                m_database.rollback();
                return false;
            }
        }
    }

    if (!m_database.commit()) {
        qDebug() << "Failed to commit transformer judgment sync transaction";
        return false;
    }

    qDebug() << "Transformer judgment configs synchronized successfully";
    emit judgmentConfigUpdated("TransformerProtectionTable");
    return true;
}

bool DatabaseManager::resetAutoIncrement(const QString& tableName) {
    QSqlQuery query(m_database);
    QString sql = QString("DELETE FROM %1").arg(tableName);
    if (!query.exec(sql)) {
        qDebug() << "Failed to clear table:" << tableName << query.lastError().text();
        return false;
    }

    // SQLite: 重置auto_increment
    QString resetSql = QString("DELETE FROM sqlite_sequence WHERE name = '%1'").arg(tableName);
    if (!query.exec(resetSql)) {
        qDebug() << "Failed to reset auto_increment for:" << tableName << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::beginTransaction()
{
    return m_database.transaction();
}

bool DatabaseManager::commitTransaction()
{
    return m_database.commit();
}

void DatabaseManager::rollbackTransaction()
{
    m_database.rollback();
}

bool DatabaseManager::hasReferencesTo(const QString& referencedTable, int referencedId) const
{
    auto hasEnabledConfig = [&](const QString& tableName, const QStringList& enabledColumns) -> bool {
        QSqlQuery query(m_database);
        query.prepare(QString("SELECT * FROM %1 WHERE channel_id = ?").arg(tableName));
        query.addBindValue(referencedId);
        if (!query.exec() || !query.next()) {
            return false;
        }

        for (const QString& column : enabledColumns) {
            if (query.value(column).toInt() != 0) {
                return true;
            }
        }
        return false;
    };

    if (referencedTable == "VoltageModuleChannelConfigTable" &&
        hasEnabledConfig("VoltageAnalogChannelConfigTable",
                         {"high_limit_enabled", "low_limit_enabled", "sudden_change_enabled",
                          "harmonic_2nd_enabled", "harmonic_3rd_enabled",
                          "harmonic_5th_enabled", "harmonic_7th_enabled"})) {
        return true;
    }

    if (referencedTable == "CurrentModuleChannelConfigTable" &&
        hasEnabledConfig("CurrentAnalogChannelConfigTable",
                         {"high_limit_enabled", "low_limit_enabled", "sudden_change_enabled",
                          "current_difference_enabled"})) {
        return true;
    }

    if (referencedTable == "DigitalModuleChannelConfigTable" &&
        hasEnabledConfig("DigitalChannelConfigTable", {"enabled"})) {
        return true;
    }

    QSqlQuery judgmentQuery(m_database);
    if (judgmentQuery.exec("SELECT channel_fields FROM JudgmentTypeDefinitionTable")) {
        std::function<bool(const QJsonValue&)> containsChannelId = [&](const QJsonValue& value) -> bool {
            if (value.isDouble()) {
                return value.toInt() == referencedId;
            }
            if (value.isObject()) {
                const QJsonObject obj = value.toObject();
                for (auto it = obj.begin(); it != obj.end(); ++it) {
                    if (containsChannelId(it.value())) {
                        return true;
                    }
                }
            }
            if (value.isArray()) {
                const QJsonArray array = value.toArray();
                for (const QJsonValue& item : array) {
                    if (containsChannelId(item)) {
                        return true;
                    }
                }
            }
            return false;
        };

        while (judgmentQuery.next()) {
            const QString fields = judgmentQuery.value(0).toString();
            QJsonParseError parseError;
            QJsonDocument doc = QJsonDocument::fromJson(fields.toUtf8(), &parseError);
            if (parseError.error == QJsonParseError::NoError && containsChannelId(doc.object())) {
                return true;
            }
        }
    }

    const QSet<QString> ignoredTables = {
        "VoltageAnalogChannelConfigTable",
        "CurrentAnalogChannelConfigTable",
        "DigitalChannelConfigTable"
    };

    QSqlQuery tableQuery(m_database);
    if (!tableQuery.exec("SELECT name FROM sqlite_master WHERE type='table'")) {
        qDebug() << "Failed to list tables for reference check:" << tableQuery.lastError().text();
        return false;
    }

    while (tableQuery.next()) {
        const QString tableName = tableQuery.value(0).toString();
        if (tableName == referencedTable || tableName == "sqlite_sequence" || ignoredTables.contains(tableName)) {
            continue;
        }

        QSqlQuery fkQuery(m_database);
        if (!fkQuery.exec(QString("PRAGMA foreign_key_list(%1)").arg(tableName))) {
            continue;
        }

        while (fkQuery.next()) {
            if (fkQuery.value("table").toString() != referencedTable) {
                continue;
            }

            const QString fromColumn = fkQuery.value("from").toString();
            QSqlQuery refQuery(m_database);
            refQuery.prepare(QString("SELECT 1 FROM %1 WHERE %2 = ? LIMIT 1").arg(tableName, fromColumn));
            refQuery.addBindValue(referencedId);
            if (refQuery.exec() && refQuery.next()) {
                return true;
            }
        }
    }

    return false;
}

// 获取电流模块通道的所有引用
QList<ChannelReference> DatabaseManager::getCurrentModuleChannelReferences(int channelId) {
    QList<ChannelReference> references;

    QSqlQuery query(m_database);
    query.prepare("SELECT t.table_name, t.judgment_field, t.station_name, t.rec_dev_id, t.id "
                  "FROM JudgmentTypeDefinitionTable t "
                  "WHERE t.channel_fields LIKE ? OR t.channel_fields LIKE ? OR t.channel_fields LIKE ?");
    QString pattern1 = QString("%1%").arg(channelId);
    QString pattern2 = QString("%1,%").arg(channelId);
    QString pattern3 = QString("%,%1,%").arg(channelId);
    query.addBindValue(pattern1);
    query.addBindValue(pattern2);
    query.addBindValue(pattern3);

    if (query.exec()) {
        while (query.next()) {
            ChannelReference ref;
            ref.tableName = query.value(0).toString();
            ref.channelName = query.value(1).toString();
            ref.stationName = query.value(2).toString();
            ref.recDevId = query.value(3).toString();
            ref.recordId = query.value(4).toInt();
            references.append(ref);
        }
    }

    return references;
}

// 删除电流模块通道及其关联的模拟量配置
bool DatabaseManager::deleteCurrentModuleChannelWithReferences(int channelId, const QList<int>& analogConfigIds) {
    QSqlQuery query(m_database);

    // 删除关联的电流模拟量配置
    for (int analogId : analogConfigIds) {
        query.prepare("DELETE FROM CurrentAnalogChannelConfigTable WHERE id = ?");
        query.addBindValue(analogId);
        query.exec();
    }

    // 删除模块通道本身
    query.prepare("DELETE FROM CurrentModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(channelId);
    return query.exec();
}

// 获取电压模块通道的所有引用
QList<ChannelReference> DatabaseManager::getVoltageModuleChannelReferences(int channelId) {
    QList<ChannelReference> references;

    QSqlQuery query(m_database);
    query.prepare("SELECT t.table_name, t.judgment_field, t.station_name, t.rec_dev_id, t.id "
                  "FROM JudgmentTypeDefinitionTable t "
                  "WHERE t.channel_fields LIKE ? OR t.channel_fields LIKE ? OR t.channel_fields LIKE ?");
    QString pattern1 = QString("%1%").arg(channelId);
    QString pattern2 = QString("%1,%").arg(channelId);
    QString pattern3 = QString("%,%1,%").arg(channelId);
    query.addBindValue(pattern1);
    query.addBindValue(pattern2);
    query.addBindValue(pattern3);

    if (query.exec()) {
        while (query.next()) {
            ChannelReference ref;
            ref.tableName = query.value(0).toString();
            ref.channelName = query.value(1).toString();
            ref.stationName = query.value(2).toString();
            ref.recDevId = query.value(3).toString();
            ref.recordId = query.value(4).toInt();
            references.append(ref);
        }
    }

    return references;
}

// 删除电压模块通道及其关联的模拟量配置
bool DatabaseManager::deleteVoltageModuleChannelWithReferences(int channelId, const QList<int>& analogConfigIds) {
    QSqlQuery query(m_database);

    // 删除关联的电压模拟量配置
    for (int analogId : analogConfigIds) {
        query.prepare("DELETE FROM VoltageAnalogChannelConfigTable WHERE id = ?");
        query.addBindValue(analogId);
        query.exec();
    }

    // 删除模块通道本身
    query.prepare("DELETE FROM VoltageModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(channelId);
    return query.exec();
}

// 获取开关量模块通道的所有引用
QList<ChannelReference> DatabaseManager::getDigitalModuleChannelReferences(int channelId) {
    QList<ChannelReference> references;

    QSqlQuery query(m_database);
    query.prepare("SELECT t.table_name, t.judgment_field, t.station_name, t.rec_dev_id, t.id "
                  "FROM JudgmentTypeDefinitionTable t "
                  "WHERE t.channel_fields LIKE ? OR t.channel_fields LIKE ? OR t.channel_fields LIKE ?");
    QString pattern1 = QString("%1%").arg(channelId);
    QString pattern2 = QString("%1,%").arg(channelId);
    QString pattern3 = QString("%,%1,%").arg(channelId);
    query.addBindValue(pattern1);
    query.addBindValue(pattern2);
    query.addBindValue(pattern3);

    if (query.exec()) {
        while (query.next()) {
            ChannelReference ref;
            ref.tableName = query.value(0).toString();
            ref.channelName = query.value(1).toString();
            ref.stationName = query.value(2).toString();
            ref.recDevId = query.value(3).toString();
            ref.recordId = query.value(4).toInt();
            references.append(ref);
        }
    }

    return references;
}

// 删除开关量模块通道及其关联的配置
bool DatabaseManager::deleteDigitalModuleChannelWithReferences(int channelId, const QList<int>& channelConfigIds) {
    QSqlQuery query(m_database);

    // 删除关联的开关量配置
    for (int configId : channelConfigIds) {
        query.prepare("DELETE FROM DigitalChannelConfigTable WHERE id = ?");
        query.addBindValue(configId);
        query.exec();
    }

    // 删除模块通道本身
    query.prepare("DELETE FROM DigitalModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(channelId);
    return query.exec();
}

// ========== 配置备份与版本管理实现 ==========

QString DatabaseManager::getBackupDirectory() const
{
    return m_backupDir;
}

QString DatabaseManager::getCurrentDbFilePath() const
{
    return m_currentDbPath;
}

QString DatabaseManager::resolveBackupFilePath(const QString& storedFilePath, int versionId, bool updateRecord)
{
    QString trimmedStoredPath = storedFilePath.trimmed();
    if (trimmedStoredPath.isEmpty()) {
        qDebug() << "Backup file path is empty and cannot be resolved";
        return QString();
    }

    QString cleanedStoredPath = QDir::cleanPath(trimmedStoredPath);
    if (!cleanedStoredPath.isEmpty() && QFile::exists(cleanedStoredPath)) {
        return cleanedStoredPath;
    }

    QString backupFileName = QFileInfo(trimmedStoredPath).fileName();
    if (backupFileName.isEmpty()) {
        qDebug() << "Backup file path is empty and cannot be resolved:" << storedFilePath;
        return QString();
    }

    QStringList candidateDirs;
    candidateDirs << m_backupDir;
    candidateDirs << QDir(QFileInfo(m_currentDbPath).absolutePath()).filePath("backups");
    candidateDirs << QDir(QApplication::applicationDirPath()).filePath("backups");
    candidateDirs.removeDuplicates();

    for (const QString& dirPath : candidateDirs) {
        if (dirPath.isEmpty()) {
            continue;
        }

        QString candidatePath = QDir::cleanPath(QDir(dirPath).filePath(backupFileName));
        if (QFile::exists(candidatePath)) {
            qDebug() << "Resolved backup file path from" << storedFilePath << "to" << candidatePath;

            if (updateRecord && versionId > 0 && candidatePath != cleanedStoredPath) {
                QSqlQuery updateQuery(m_database);
                updateQuery.prepare("UPDATE BackupVersionTable SET file_path = :file_path WHERE id = :id");
                updateQuery.bindValue(":file_path", candidatePath);
                updateQuery.bindValue(":id", versionId);
                if (!updateQuery.exec()) {
                    qDebug() << "Failed to update resolved backup path for version"
                             << versionId << ":" << updateQuery.lastError().text();
                }
            }

            return candidatePath;
        }
    }

    qDebug() << "Backup file does not exist and no same-name file was found in current backup directories:"
             << storedFilePath << "searched dirs:" << candidateDirs;
    return QString();
}

// 创建备份设置表（max_backup_versions 为兼容旧版本的保留字段，当前不用于自动清理）
bool DatabaseManager::createBackupSettingsTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS BackupSettingsTable (
            id INTEGER PRIMARY KEY CHECK (id = 1),
            max_backup_versions INTEGER NOT NULL DEFAULT 20,
            auto_backup_enabled INTEGER NOT NULL DEFAULT 1
        )
    )";
    if (!query.exec(sql)) {
        qDebug() << "Failed to create BackupSettingsTable:" << query.lastError().text();
        return false;
    }

    // 如果没有数据，插入默认配置
    query.exec("SELECT COUNT(*) FROM BackupSettingsTable");
    if (query.next() && query.value(0).toInt() == 0) {
        query.exec("INSERT INTO BackupSettingsTable (id, max_backup_versions, auto_backup_enabled) VALUES (1, 20, 1)");
    }

    return true;
}

// 创建备份版本记录表
bool DatabaseManager::createBackupVersionTable()
{
    QSqlQuery query(m_database);
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS BackupVersionTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            backup_time TEXT NOT NULL,
            description TEXT DEFAULT '',
            file_path TEXT NOT NULL,
            created_by TEXT DEFAULT 'system',
            is_protected INTEGER NOT NULL DEFAULT 0,
            file_size INTEGER DEFAULT 0,
            created_at TEXT DEFAULT CURRENT_TIMESTAMP
        )
    )";
    if (!query.exec(sql)) {
        qDebug() << "Failed to create BackupVersionTable:" << query.lastError().text();
        return false;
    }
    return true;
}

int DatabaseManager::createFullBackup(const QString& description, bool isProtected)
{
    // 确保备份目录存在
    QDir backupDir(m_backupDir);
    if (!backupDir.exists()) {
        if (!backupDir.mkpath(m_backupDir)) {
            qDebug() << "Failed to create backup directory:" << m_backupDir;
            return -1;
        }
    }

    // 生成备份文件名：backup_YYYYMMDD_HHmmss_[uuid].db
    QString timeStr = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString uuidStr = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    QString backupFileName = QString("backup_%1_%2.db").arg(timeStr).arg(uuidStr);
    QString backupFilePath = backupDir.filePath(backupFileName);

    // 复制当前数据库文件
    QFile currentDb(m_currentDbPath);
    if (!currentDb.exists()) {
        qDebug() << "Current database file does not exist:" << m_currentDbPath;
        return -1;
    }

    if (!currentDb.copy(backupFilePath)) {
        qDebug() << "Failed to copy database file to:" << backupFilePath;
        return -1;
    }

    // 获取文件大小
    QFileInfo fileInfo(backupFilePath);
    qint64 fileSize = fileInfo.size();

    // 插入版本记录
    QSqlQuery query(m_database);
    query.prepare(R"(
        INSERT INTO BackupVersionTable
        (backup_time, description, file_path, created_by, is_protected, file_size)
        VALUES (:backup_time, :description, :file_path, :created_by, :is_protected, :file_size)
    )");
    query.bindValue(":backup_time", QDateTime::currentDateTime().toString(Qt::ISODate));
    query.bindValue(":description", description);
    query.bindValue(":file_path", backupFilePath);
    query.bindValue(":created_by", "system");
    query.bindValue(":is_protected", isProtected ? 1 : 0);
    query.bindValue(":file_size", (int)fileSize);

    if (!query.exec()) {
        qDebug() << "Failed to insert backup version record:" << query.lastError().text();
        // 清理已复制的文件
        QFile::remove(backupFilePath);
        return -1;
    }

    int versionId = query.lastInsertId().toInt();

    // 当前规则不自动删除任何备份文件，仅记录备份数量
    cleanupOldBackups();

    qDebug() << "Backup created successfully. Version ID:" << versionId << "File:" << backupFilePath;
    return versionId;
}

// 需要保留（不导入/不清空）的系统表
static const QStringList PRESERVED_TABLES = {
    "BackupVersionTable",
    "sqlite_sequence"  // SQLite 自增序列表，不应操作
};

// 配置数据表列表（回滚时需要从备份恢复）
// 注意：按依赖关系排序，子表在前，父表在后
static const QStringList CONFIG_TABLES = {
    // 通道配置表（叶子节点，无外键依赖）
    "CurrentModuleChannelConfigTable",
    "VoltageModuleChannelConfigTable",
    "DigitalModuleChannelConfigTable",
    "VoltageAnalogChannelConfigTable",
    "CurrentAnalogChannelConfigTable",
    "DigitalChannelConfigTable",
    // 判据配置表
    "JudgmentTypeDefinitionTable",
    // 元件配置表（可能依赖通道表）
    "BusVoltageGroupTable",
    "LineCurrentGroupTable",
    "ExciterProtectionTable",
    "TransformerProtectionTable",
    "GeneratorProtectionTable",
    "BusConfigTable",
    "LineConfigTable",
    "ExciterConfigTable",
    "TransformerConfigTable",
    "GeneratorConfigTable",
    "PrimaryComponentTable",
    // 系统配置表
    "SystemParameterConfig",
    "KafkaConfigTable",
    "BackupSettingsTable"
};

bool DatabaseManager::rollbackToVersion(int versionId)
{
    QSqlQuery query(m_database);

    // 获取目标版本信息
    query.prepare("SELECT file_path FROM BackupVersionTable WHERE id = :id");
    query.bindValue(":id", versionId);
    if (!query.exec() || !query.next()) {
        qDebug() << "Backup version not found:" << versionId;
        return false;
    }
    QString backupFilePath = resolveBackupFilePath(query.value("file_path").toString(), versionId, true);

    // 检查备份文件是否存在
    if (backupFilePath.isEmpty() || !QFile::exists(backupFilePath)) {
        qDebug() << "Backup file does not exist for version:" << versionId;
        return false;
    }

    // === 智能回滚策略：只恢复配置数据，保留版本历史表 ===

    // 1. 打开备份数据库
    QString backupConnName = QString("backup_rollback_%1").arg(QUuid::createUuid().toString());
    QSqlDatabase backupDb = QSqlDatabase::addDatabase("QSQLITE", backupConnName);
    backupDb.setDatabaseName(backupFilePath);

    if (!backupDb.open()) {
        qDebug() << "Failed to open backup database:" << backupDb.lastError().text();
        return false;
    }

    // 2. 获取备份数据库中的所有表
    QStringList backupTables;
    QSqlQuery listQuery(backupDb);
    listQuery.exec("SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%' ORDER BY name");
    while (listQuery.next()) {
        backupTables.append(listQuery.value(0).toString());
    }

    // 3. 禁用外键约束（必须在事务开始前执行，否则 SQLite 不会在当前事务中生效）
    {
        QSqlQuery pragmaQuery(m_database);
        if (!pragmaQuery.exec("PRAGMA foreign_keys = OFF")) {
            qDebug() << "Failed to disable foreign keys for rollback:" << pragmaQuery.lastError().text();
            backupDb.close();
            QSqlDatabase::removeDatabase(backupConnName);
            return false;
        }
    }

    // 4. 开始事务
    if (!m_database.transaction()) {
        qDebug() << "Failed to start transaction for rollback";
        QSqlQuery pragmaQuery(m_database);
        pragmaQuery.exec("PRAGMA foreign_keys = ON");
        backupDb.close();
        QSqlDatabase::removeDatabase(backupConnName);
        return false;
    }

    // 5. 清空所有配置表（保留版本历史表）
    for (const QString& table : CONFIG_TABLES) {
        if (!m_database.tables().contains(table)) {
            continue;  // 表不存在则跳过
        }
        QSqlQuery clearQuery(m_database);
        if (!clearQuery.exec(QString("DELETE FROM %1").arg(table))) {
            qDebug() << "Failed to clear table" << table << ":" << clearQuery.lastError().text();
            m_database.rollback();
            QSqlQuery pragmaQuery(m_database);
            pragmaQuery.exec("PRAGMA foreign_keys = ON");
            backupDb.close();
            QSqlDatabase::removeDatabase(backupConnName);
            return false;
        }
    }

    // 6. 从备份数据库复制配置数据
    for (const QString& table : CONFIG_TABLES) {
        if (!backupTables.contains(table)) {
            continue;  // 备份文件中没有此表则跳过
        }

        QSqlQuery selectQuery(backupDb);
        if (!selectQuery.exec(QString("SELECT * FROM %1").arg(table))) {
            qDebug() << "Failed to select from backup table" << table << ":" << selectQuery.lastError().text();
            m_database.rollback();
            QSqlQuery pragmaQuery(m_database);
            pragmaQuery.exec("PRAGMA foreign_keys = ON");
            backupDb.close();
            QSqlDatabase::removeDatabase(backupConnName);
            return false;
        }

        QSqlRecord record = selectQuery.record();
        while (selectQuery.next()) {
            QStringList columns;
            QStringList placeholders;
            QVariantList values;

            for (int i = 0; i < record.count(); ++i) {
                columns.append(record.fieldName(i));
                placeholders.append(QString(":%1").arg(record.fieldName(i)));
                values.append(selectQuery.value(i));
            }

            QString sql = QString("INSERT INTO %1 (%2) VALUES (%3)")
                             .arg(table)
                             .arg(columns.join(", "))
                             .arg(placeholders.join(", "));

            QSqlQuery insertQuery(m_database);
            insertQuery.prepare(sql);
            for (int i = 0; i < values.size(); ++i) {
                insertQuery.bindValue(QString(":%1").arg(record.fieldName(i)), values[i]);
            }

            if (!insertQuery.exec()) {
                qDebug() << "Failed to insert into" << table << ":" << insertQuery.lastError().text();
                m_database.rollback();
                QSqlQuery pragmaQuery(m_database);
                pragmaQuery.exec("PRAGMA foreign_keys = ON");
                backupDb.close();
                QSqlDatabase::removeDatabase(backupConnName);
                return false;
            }
        }
    }

    // 7. 提交事务
    if (!m_database.commit()) {
        qDebug() << "Failed to commit rollback transaction:" << m_database.lastError().text();
        m_database.rollback();
        QSqlQuery pragmaQuery(m_database);
        pragmaQuery.exec("PRAGMA foreign_keys = ON");
        backupDb.close();
        QSqlDatabase::removeDatabase(backupConnName);
        return false;
    }

    // 8. 重新启用外键约束
    {
        QSqlQuery pragmaQuery(m_database);
        if (!pragmaQuery.exec("PRAGMA foreign_keys = ON")) {
            qDebug() << "Failed to re-enable foreign keys after rollback:" << pragmaQuery.lastError().text();
        }
    }

    // 9. 关闭备份数据库连接
    backupDb.close();
    QSqlDatabase::removeDatabase(backupConnName);

    qDebug() << "Rollback to version" << versionId << "completed successfully (config data restored, version history preserved)";
    return true;
}

QList<DatabaseManager::BackupVersionInfo> DatabaseManager::getAllBackupVersions()
{
    QList<BackupVersionInfo> versions;
    QSqlQuery query(m_database);
    query.exec("SELECT id, backup_time, description, file_path, created_by, is_protected, file_size "
               "FROM BackupVersionTable ORDER BY id DESC");

    while (query.next()) {
        BackupVersionInfo info;
        info.id = query.value("id").toInt();
        info.backupTime = query.value("backup_time").toString();
        info.description = query.value("description").toString();
        info.filePath = query.value("file_path").toString();
        info.createdBy = query.value("created_by").toString();
        info.isProtected = query.value("is_protected").toInt() == 1;
        info.fileSize = query.value("file_size").toInt();
        versions.append(info);
    }

    return versions;
}

// 清理失效的备份记录（文件不存在但数据库记录还在）
void DatabaseManager::cleanupStaleBackupRecords()
{
    QSqlQuery query(m_database);
    query.exec("SELECT id, file_path FROM BackupVersionTable");

    QList<int> staleIds;
    QList<QPair<int, QString>> resolvedPaths;
    while (query.next()) {
        int id = query.value("id").toInt();
        QString filePath = query.value("file_path").toString();
        QString resolvedPath = resolveBackupFilePath(filePath, id, false);
        if (resolvedPath.isEmpty() || !QFile::exists(resolvedPath)) {
            staleIds.append(id);
            qDebug() << "Found stale backup record:" << id << "file not found:" << filePath;
        } else if (QDir::cleanPath(filePath) != resolvedPath) {
            resolvedPaths.append(qMakePair(id, resolvedPath));
        }
    }

    for (const auto& item : resolvedPaths) {
        QSqlQuery updateQuery(m_database);
        updateQuery.prepare("UPDATE BackupVersionTable SET file_path = :file_path WHERE id = :id");
        updateQuery.bindValue(":file_path", item.second);
        updateQuery.bindValue(":id", item.first);
        if (updateQuery.exec()) {
            qDebug() << "Updated moved backup record path:" << item.first << item.second;
        } else {
            qDebug() << "Failed to update moved backup record path:" << item.first
                     << updateQuery.lastError().text();
        }
    }

    // 删除失效的记录
    for (int id : staleIds) {
        QSqlQuery deleteQuery(m_database);
        deleteQuery.prepare("DELETE FROM BackupVersionTable WHERE id = :id");
        deleteQuery.bindValue(":id", id);
        if (deleteQuery.exec()) {
            qDebug() << "Deleted stale backup record:" << id;
        }
    }

    if (!staleIds.isEmpty()) {
        qDebug() << "Cleanup completed. Removed" << staleIds.size() << "stale backup records.";
    }
}

DatabaseManager::BackupVersionInfo DatabaseManager::getBackupVersionInfo(int versionId)
{
    BackupVersionInfo info;
    info.id = -1;

    QSqlQuery query(m_database);
    query.prepare("SELECT id, backup_time, description, file_path, created_by, is_protected, file_size "
                  "FROM BackupVersionTable WHERE id = :id");
    query.bindValue(":id", versionId);

    if (query.exec() && query.next()) {
        info.id = query.value("id").toInt();
        info.backupTime = query.value("backup_time").toString();
        info.description = query.value("description").toString();
        info.filePath = query.value("file_path").toString();
        info.createdBy = query.value("created_by").toString();
        info.isProtected = query.value("is_protected").toInt() == 1;
        info.fileSize = query.value("file_size").toInt();
    }

    return info;
}

bool DatabaseManager::deleteBackupVersion(int versionId)
{
    // 获取文件路径
    QSqlQuery query(m_database);
    query.prepare("SELECT file_path FROM BackupVersionTable WHERE id = :id");
    query.bindValue(":id", versionId);

    if (!query.exec() || !query.next()) {
        return false;
    }

    QString filePath = resolveBackupFilePath(query.value("file_path").toString(), versionId, true);

    // 删除数据库记录
    query.prepare("DELETE FROM BackupVersionTable WHERE id = :id");
    query.bindValue(":id", versionId);
    if (!query.exec()) {
        return false;
    }

    // 删除备份文件
    if (!filePath.isEmpty() && QFile::exists(filePath)) {
        if (!QFile::remove(filePath)) {
            qDebug() << "Warning: Failed to remove backup file:" << filePath;
        }
    }

    return true;
}

bool DatabaseManager::setVersionProtected(int versionId, bool isProtected)
{
    QSqlQuery query(m_database);
    query.prepare("UPDATE BackupVersionTable SET is_protected = :is_protected WHERE id = :id");
    query.bindValue(":is_protected", isProtected ? 1 : 0);
    query.bindValue(":id", versionId);
    return query.exec();
}

int DatabaseManager::cleanupOldBackups()
{
    // 新规则：无限制备份，只进行日志统计，不自动删除任何版本
    QSqlQuery query(m_database);

    // 查询总版本数量
    query.exec("SELECT COUNT(*) FROM BackupVersionTable");
    int totalCount = 0;
    if (query.next()) {
        totalCount = query.value(0).toInt();
    }

    // 查询保护版本数量
    QSqlQuery protectQuery(m_database);
    protectQuery.exec("SELECT COUNT(*) FROM BackupVersionTable WHERE is_protected = 1");
    int protectedCount = 0;
    if (protectQuery.next()) {
        protectedCount = protectQuery.value(0).toInt();
    }

    // 查询非保护版本数量
    int unprotectedCount = totalCount - protectedCount;

    qDebug() << QString("备份统计：共 %1 个版本（其中 %2 个保护，%3 个非保护），无自动清理限制")
                    .arg(totalCount)
                    .arg(protectedCount)
                    .arg(unprotectedCount);

    return 0;  // 不删除任何版本
}

int DatabaseManager::getBackupVersionCount()
{
    QSqlQuery query(m_database);
    query.exec("SELECT COUNT(*) FROM BackupVersionTable");
    if (query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

int DatabaseManager::getMaxBackupVersions() const
{
    QSqlQuery query(m_database);
    query.exec("SELECT max_backup_versions FROM BackupSettingsTable WHERE id = 1");
    if (query.next()) {
        return query.value(0).toInt();
    }
    return 20; // 默认值
}

void DatabaseManager::setMaxBackupVersions(int maxVersions)
{
    QSqlQuery query(m_database);
    query.prepare("UPDATE BackupSettingsTable SET max_backup_versions = ? WHERE id = 1");
    query.bindValue(0, maxVersions);
    query.exec();
}

bool DatabaseManager::isAutoBackupEnabled() const
{
    QSqlQuery query(m_database);
    query.exec("SELECT auto_backup_enabled FROM BackupSettingsTable WHERE id = 1");
    if (query.next()) {
        return query.value("auto_backup_enabled").toInt() == 1;
    }
    return true; // 默认启用
}

void DatabaseManager::setAutoBackupEnabled(bool enabled)
{
    QSqlQuery query(m_database);
    query.prepare("UPDATE BackupSettingsTable SET auto_backup_enabled = ? WHERE id = 1");
    query.bindValue(0, enabled ? 1 : 0);
    query.exec();
}

QMap<QString, int> DatabaseManager::getCurrentConfigStats()
{
    QMap<QString, int> stats;
    static const QStringList tables = {
        "SystemParameterConfig",
        "KafkaConfigTable",
        "CurrentModuleChannelConfigTable",
        "VoltageModuleChannelConfigTable",
        "DigitalModuleChannelConfigTable",
        "VoltageAnalogChannelConfigTable",
        "CurrentAnalogChannelConfigTable",
        "DigitalChannelConfigTable",
        "PrimaryComponentTable",
        "BusConfigTable",
        "BusVoltageGroupTable",
        "LineConfigTable",
        "LineCurrentGroupTable",
        "GeneratorConfigTable",
        "GeneratorProtectionTable",
        "ExciterConfigTable",
        "ExciterProtectionTable",
        "TransformerConfigTable",
        "TransformerProtectionTable",
        "JudgmentTypeDefinitionTable"
    };

    for (const QString &table : tables) {
        QSqlQuery query(m_database);
        if (query.exec(QString("SELECT COUNT(*) FROM %1").arg(table))) {
            if (query.next()) {
                stats[table] = query.value(0).toInt();
            }
        }
    }
    return stats;
}
