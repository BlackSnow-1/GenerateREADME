#include "JudgmentNotificationManager.h"
#include "databasemanager.h"
#include "../WebsocketManager/websocketmanager.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QDateTime>
#include <QDebug>

JudgmentNotificationManager::JudgmentNotificationManager(DatabaseManager* db, WebSocketManager* ws, QObject* parent)
    : QObject(parent), m_db(db), m_ws(ws)
{
    if (!m_db) {
        qWarning() << "[JudgmentNotification] DatabaseManager is null, cannot connect";
        return;
    }

    connect(m_db, &DatabaseManager::judgmentConfigUpdated,
            this, &JudgmentNotificationManager::onJudgmentConfigUpdated);

    m_flushTimer = new QTimer(this);
    m_flushTimer->setSingleShot(true);
    m_flushTimer->setInterval(100);
    connect(m_flushTimer, &QTimer::timeout,
            this, &JudgmentNotificationManager::flushPendingNotifications);

    qDebug() << "[JudgmentNotification] Initialized, listening for judgment config updates";
}

JudgmentNotificationManager::~JudgmentNotificationManager()
{
}

void JudgmentNotificationManager::onJudgmentConfigUpdated(const QString& sourceTable)
{
    m_pendingTables.insert(sourceTable);
    m_flushTimer->start();
}

void JudgmentNotificationManager::flushPendingNotifications()
{
    if (m_pendingTables.isEmpty()) return;

    QString tables = m_pendingTables.values().join(",");
    m_pendingTables.clear();
    sendNotification(tables);
}

void JudgmentNotificationManager::sendNotification(const QString& sourceTables)
{
    if (!m_ws) {
        qWarning() << "[JudgmentNotification] WebSocketManager is null, cannot send notification";
        return;
    }

    QJsonObject msg;
    msg["type"] = "judgment_config_updated";
    msg["source_table"] = sourceTables;
    msg["timestamp"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    msg["db_path"] = "system_recorder.db";

    QString json = QJsonDocument(msg).toJson(QJsonDocument::Compact);
    m_ws->sendMessage(json);

    qDebug() << "[JudgmentNotification] Sent notification for tables:" << sourceTables;
}
