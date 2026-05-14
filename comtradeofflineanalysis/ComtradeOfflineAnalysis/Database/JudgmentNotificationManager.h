#pragma once
#ifndef JUDGMENTNOTIFICATIONMANAGER_H
#define JUDGMENTNOTIFICATIONMANAGER_H

#include <QObject>
#include <QTimer>
#include <QSet>
#include <QString>

class DatabaseManager;
class WebSocketManager;

class JudgmentNotificationManager : public QObject
{
    Q_OBJECT
public:
    explicit JudgmentNotificationManager(DatabaseManager* db, WebSocketManager* ws, QObject* parent = nullptr);
    ~JudgmentNotificationManager();

private slots:
    void onJudgmentConfigUpdated(const QString& sourceTable);

private:
    void sendNotification(const QString& sourceTables);
    void flushPendingNotifications();

    DatabaseManager* m_db;
    WebSocketManager* m_ws;
    QSet<QString> m_pendingTables;
    QTimer* m_flushTimer;
};

#endif // JUDGMENTNOTIFICATIONMANAGER_H
