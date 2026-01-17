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

    // 创建所有表
    if (createFaultRecorderConfigTable() && createSystemParameterConfigTable()) {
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

bool DatabaseManager::createFaultRecorderConfigTable()
{
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS FaultRecorderConfigTable (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            config_name VARCHAR(100) NOT NULL,
            ab_segment_sampling_freq INTEGER NOT NULL DEFAULT 4000,
            a_section_recording_time INTEGER NOT NULL DEFAULT 1000,
            b_section_recording_time INTEGER NOT NULL DEFAULT 9000,
            steady_state_sampling_freq INTEGER NOT NULL DEFAULT 200,
            steady_state_recording_time INTEGER NOT NULL DEFAULT 1000,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )";

    QSqlQuery query(m_database);  // 使用 m_database
    if (!query.exec(sql)) {
        qDebug() << "Create table failed:" << query.lastError().text();
        return false;
    }

    // 检查是否有数据，如果没有则插入默认配置
    query.exec("SELECT COUNT(*) FROM FaultRecorderConfigTable");
    if (query.next() && query.value(0).toInt() == 0) {
        QVariantMap defaultConfig;
        defaultConfig["config_name"] = "默认配置";
        defaultConfig["ab_segment_sampling_freq"] = 4000;
        defaultConfig["a_section_recording_time"] = 1000;
        defaultConfig["b_section_recording_time"] = 9000;
        defaultConfig["steady_state_sampling_freq"] = 200;
        defaultConfig["steady_state_recording_time"] = 1000;
        saveFaultRecorderConfig(defaultConfig);
        qDebug() << "Inserted default configuration";
    }

    return true;
}

bool DatabaseManager::saveFaultRecorderConfig(const QVariantMap& config)
{
    QSqlQuery query(m_database);  // 使用 m_database

    if (config.contains("id") && config["id"].toInt() > 0) {
        // 更新
        query.prepare(R"(
            UPDATE FaultRecorderConfigTable SET
                config_name = :config_name,
                ab_segment_sampling_freq = :ab_segment_sampling_freq,
                a_section_recording_time = :a_section_recording_time,
                b_section_recording_time = :b_section_recording_time,
                steady_state_sampling_freq = :steady_state_sampling_freq,
                steady_state_recording_time = :steady_state_recording_time
            WHERE id = :id
        )");
        query.bindValue(":id", config["id"]);
    } else {
        // 插入
        query.prepare(R"(
            INSERT INTO FaultRecorderConfigTable
            (config_name, ab_segment_sampling_freq, a_section_recording_time,
             b_section_recording_time, steady_state_sampling_freq, steady_state_recording_time)
            VALUES (:config_name, :ab_segment_sampling_freq, :a_section_recording_time,
                    :b_section_recording_time, :steady_state_sampling_freq, :steady_state_recording_time)
        )");
    }

    query.bindValue(":config_name", config["config_name"]);
    query.bindValue(":ab_segment_sampling_freq", config["ab_segment_sampling_freq"]);
    query.bindValue(":a_section_recording_time", config["a_section_recording_time"]);
    query.bindValue(":b_section_recording_time", config["b_section_recording_time"]);
    query.bindValue(":steady_state_sampling_freq", config["steady_state_sampling_freq"]);
    query.bindValue(":steady_state_recording_time", config["steady_state_recording_time"]);

    return query.exec();
}

QVariantMap DatabaseManager::loadFaultRecorderConfig(int id)
{
    QSqlQuery query(m_database);  // 使用 m_database
    query.prepare("SELECT * FROM FaultRecorderConfigTable WHERE id = :id");
    query.bindValue(":id", id);

    QVariantMap config;
    if (query.exec() && query.next()) {
        config["id"] = query.value("id");
        config["config_name"] = query.value("config_name");
        config["ab_segment_sampling_freq"] = query.value("ab_segment_sampling_freq");
        config["a_section_recording_time"] = query.value("a_section_recording_time");
        config["b_section_recording_time"] = query.value("b_section_recording_time");
        config["steady_state_sampling_freq"] = query.value("steady_state_sampling_freq");
        config["steady_state_recording_time"] = query.value("steady_state_recording_time");
        config["created_at"] = query.value("created_at");
    }

    return config;
}

QList<QVariantMap> DatabaseManager::getAllFaultRecorderConfigs()
{
    QList<QVariantMap> configs;
    QSqlQuery query(m_database);  // 使用 m_database
    query.exec("SELECT * FROM FaultRecorderConfigTable ORDER BY id");

    while (query.next()) {
        QVariantMap config;
        config["id"] = query.value("id");
        config["config_name"] = query.value("config_name");
        config["ab_segment_sampling_freq"] = query.value("ab_segment_sampling_freq");
        config["a_section_recording_time"] = query.value("a_section_recording_time");
        config["b_section_recording_time"] = query.value("b_section_recording_time");
        config["steady_state_sampling_freq"] = query.value("steady_state_sampling_freq");
        config["steady_state_recording_time"] = query.value("steady_state_recording_time");
        config["created_at"] = query.value("created_at");
        configs.append(config);
    }

    return configs;
}

bool DatabaseManager::deleteFaultRecorderConfig(int id)
{
    QSqlQuery query(m_database);  // 使用 m_database
    query.prepare("DELETE FROM FaultRecorderConfigTable WHERE id = :id");
    query.bindValue(":id", id);
    return query.exec();
}
