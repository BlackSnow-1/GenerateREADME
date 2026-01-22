#include "databasemanager.h"
#include <QDir>
#include <QDebug>
#include <QApplication>
#include <QStandardPaths>
#include <QUuid>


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

    // 确保数据库文件在可写位置
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataDir.isEmpty()) {
        dataDir = QApplication::applicationDirPath();
    }

    QDir dir(dataDir);
    if (!dir.exists()) {
        dir.mkpath(dataDir);
    }

    QString fullPath = dir.filePath(dbPath);

    qDebug() << "Database path:" << fullPath;

    // 使用唯一的连接名避免冲突
    QString connectionName = QString("system_config_connection_%1").arg(QUuid::createUuid().toString());
    m_database = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    m_database.setDatabaseName(fullPath);

    if (!m_database.open()) {
        qDebug() << "Failed to open database:" << m_database.lastError().text();
        return false;
    }

    // 创建表
    if (createSystemParameterConfigTable()&&
            createKafkaConfigTable()) {
        m_initialized = true;
        return true;
    }

    return false;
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
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )";

    QSqlQuery query(m_database);
    if (!query.exec(sql)) {
        qDebug() << "Create SystemParameterConfig table failed:" << query.lastError().text();
        return false;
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
                SteadyStateRecordingTime = :SteadyStateRecordingTime
            WHERE id = :id
        )");
        query.bindValue(":id", config["id"]);
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO SystemParameterConfig
            (config_name, ABSegmentSamplingFrequency, ASectionRecordingTime,
             BSectionRecordingTime, SteadyStateSamplingFrequency, SteadyStateRecordingTime)
            VALUES (:config_name, :ABSegmentSamplingFrequency, :ASectionRecordingTime,
                    :BSectionRecordingTime, :SteadyStateSamplingFrequency, :SteadyStateRecordingTime)
        )");
    }

    query.bindValue(":config_name", config["config_name"]);
    query.bindValue(":ABSegmentSamplingFrequency", config["ABSegmentSamplingFrequency"]);
    query.bindValue(":ASectionRecordingTime", config["ASectionRecordingTime"]);
    query.bindValue(":BSectionRecordingTime", config["BSectionRecordingTime"]);
    query.bindValue(":SteadyStateSamplingFrequency", config["SteadyStateSamplingFrequency"]);
    query.bindValue(":SteadyStateRecordingTime", config["SteadyStateRecordingTime"]);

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



bool DatabaseManager::createCurrentModuleChannelConfigTable() {
    QSqlQuery query(m_database);

    QString sql = "CREATE TABLE IF NOT EXISTS CurrentModuleChannelConfigTable ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "channel_name TEXT NOT NULL UNIQUE, "
                  "channel_type TEXT DEFAULT '电流', "
                  "phase TEXT, "
                  "kafka_topic_name TEXT NOT NULL, "
                  "kafka_channel_number INTEGER NOT NULL, "
                  "conversion_coefficient REAL DEFAULT 1.0, "
                  "UNIQUE(kafka_topic_name, kafka_channel_number)"
                  ")";

    if (!query.exec(sql)) {
        qDebug() << "Failed to create CurrentModuleChannelConfigTable:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::saveCurrentModuleChannelConfig(const CurrentModuleChannelConfig& config) {
    QSqlQuery query(m_database);

    // 检查是否已存在相同的topic和channel_number组合
    query.prepare("SELECT id FROM CurrentModuleChannelConfigTable "
                  "WHERE kafka_topic_name = ? AND kafka_channel_number = ? AND id != ?");
    query.addBindValue(config.kafkaTopicName);
    query.addBindValue(config.kafkaChannelNumber);
    query.addBindValue(config.id);

    if (query.exec() && query.next()) {
        qDebug() << "Duplicate kafka_topic_name and kafka_channel_number combination found";
        return false;
    }

    if (config.id <= 0) {
        // 新增
        query.prepare("INSERT INTO CurrentModuleChannelConfigTable "
                      "(channel_name, channel_type, phase, kafka_topic_name, kafka_channel_number, conversion_coefficient) "
                      "VALUES (?, ?, ?, ?, ?, ?)");
    } else {
        // 更新
        query.prepare("UPDATE CurrentModuleChannelConfigTable SET "
                      "channel_name = ?, channel_type = ?, phase = ?, "
                      "kafka_topic_name = ?, kafka_channel_number = ?, conversion_coefficient = ? "
                      "WHERE id = ?");
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
        query.addBindValue(config.conversionCoefficient);
        query.addBindValue(config.id);
    }

    if (config.id <= 0) {
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
        query.addBindValue(config.conversionCoefficient);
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
        config.channelName = query.value("channel_name").toString();
        config.channelType = query.value("channel_type").toString();
        config.phase = query.value("phase").toString();
        config.kafkaTopicName = query.value("kafka_topic_name").toString();
        config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
        config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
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
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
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
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
            configs.append(config);
        }
    }

    return configs;
}
// databasemanager.cpp 中添加

// ==================== 电压模块通道配置表方法 ====================
bool DatabaseManager::createVoltageModuleChannelConfigTable() {
    QSqlQuery query(m_database);

    QString sql = "CREATE TABLE IF NOT EXISTS VoltageModuleChannelConfigTable ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                  "channel_name TEXT NOT NULL UNIQUE, "
                  "channel_type TEXT DEFAULT '电压', "
                  "phase TEXT, "
                  "kafka_topic_name TEXT NOT NULL, "
                  "kafka_channel_number INTEGER NOT NULL, "
                  "conversion_coefficient REAL DEFAULT 1.0, "
                  "UNIQUE(kafka_topic_name, kafka_channel_number)"
                  ")";

    if (!query.exec(sql)) {
        qDebug() << "Failed to create VoltageModuleChannelConfigTable:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::saveVoltageModuleChannelConfig(const VoltageModuleChannelConfig& config) {
    QSqlQuery query(m_database);

    // 检查是否已存在相同的topic和channel_number组合
    query.prepare("SELECT id FROM VoltageModuleChannelConfigTable "
                  "WHERE kafka_topic_name = ? AND kafka_channel_number = ? AND id != ?");
    query.addBindValue(config.kafkaTopicName);
    query.addBindValue(config.kafkaChannelNumber);
    query.addBindValue(config.id);

    if (query.exec() && query.next()) {
        qDebug() << "Duplicate kafka_topic_name and kafka_channel_number combination found for voltage module";
        return false;
    }

    if (config.id <= 0) {
        // 新增
        query.prepare("INSERT INTO VoltageModuleChannelConfigTable "
                      "(channel_name, channel_type, phase, kafka_topic_name, kafka_channel_number, conversion_coefficient) "
                      "VALUES (?, ?, ?, ?, ?, ?)");
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
        query.addBindValue(config.conversionCoefficient);
    } else {
        // 更新
        query.prepare("UPDATE VoltageModuleChannelConfigTable SET "
                      "channel_name = ?, channel_type = ?, phase = ?, "
                      "kafka_topic_name = ?, kafka_channel_number = ?, conversion_coefficient = ? "
                      "WHERE id = ?");
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
        query.addBindValue(config.conversionCoefficient);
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

    if (!query.exec()) {
        qDebug() << "Failed to delete VoltageModuleChannelConfig:" << query.lastError().text();
        return false;
    }

    return true;
}

VoltageModuleChannelConfig DatabaseManager::loadVoltageModuleChannelConfig(int id) {
    VoltageModuleChannelConfig config;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM VoltageModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(id);

    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
        config.channelName = query.value("channel_name").toString();
        config.channelType = query.value("channel_type").toString();
        config.phase = query.value("phase").toString();
        config.kafkaTopicName = query.value("kafka_topic_name").toString();
        config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
        config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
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
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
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
            config.channelName = query.value("channel_name").toString();
            config.channelType = query.value("channel_type").toString();
            config.phase = query.value("phase").toString();
            config.kafkaTopicName = query.value("kafka_topic_name").toString();
            config.kafkaChannelNumber = query.value("kafka_channel_number").toInt();
            config.conversionCoefficient = query.value("conversion_coefficient").toDouble();
            configs.append(config);
        }
    }

    return configs;
}

// ==================== 开关量模块通道配置表方法 ====================
bool DatabaseManager::createDigitalModuleChannelConfigTable() {
    QSqlQuery query(m_database);

    QString sql = "CREATE TABLE IF NOT EXISTS DigitalModuleChannelConfigTable ("
                  "id INTEGER PRIMARY KEY AUTOINCREMENT, "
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

    return true;
}

bool DatabaseManager::saveDigitalModuleChannelConfig(const DigitalModuleChannelConfig& config) {
    QSqlQuery query(m_database);

    // 检查是否已存在相同的topic和channel_number组合
    query.prepare("SELECT id FROM DigitalModuleChannelConfigTable "
                  "WHERE kafka_topic_name = ? AND kafka_channel_number = ? AND id != ?");
    query.addBindValue(config.kafkaTopicName);
    query.addBindValue(config.kafkaChannelNumber);
    query.addBindValue(config.id);

    if (query.exec() && query.next()) {
        qDebug() << "Duplicate kafka_topic_name and kafka_channel_number combination found for digital module";
        return false;
    }

    if (config.id <= 0) {
        // 新增
        query.prepare("INSERT INTO DigitalModuleChannelConfigTable "
                      "(channel_name, channel_type, phase, kafka_topic_name, kafka_channel_number) "
                      "VALUES (?, ?, ?, ?, ?)");
        query.addBindValue(config.channelName);
        query.addBindValue(config.channelType);
        query.addBindValue(config.phase);
        query.addBindValue(config.kafkaTopicName);
        query.addBindValue(config.kafkaChannelNumber);
    } else {
        // 更新
        query.prepare("UPDATE DigitalModuleChannelConfigTable SET "
                      "channel_name = ?, channel_type = ?, phase = ?, "
                      "kafka_topic_name = ?, kafka_channel_number = ? "
                      "WHERE id = ?");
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

    if (!query.exec()) {
        qDebug() << "Failed to delete DigitalModuleChannelConfig:" << query.lastError().text();
        return false;
    }

    return true;
}

DigitalModuleChannelConfig DatabaseManager::loadDigitalModuleChannelConfig(int id) {
    DigitalModuleChannelConfig config;

    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM DigitalModuleChannelConfigTable WHERE id = ?");
    query.addBindValue(id);

    if (query.exec() && query.next()) {
        config.id = query.value("id").toInt();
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
