#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QList>
#include <QMap>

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

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    static DatabaseManager* m_instance;
    QSqlDatabase m_database;
    bool m_initialized = false;
};

#endif // DATABASEMANAGER_H
