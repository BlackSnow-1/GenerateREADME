#ifndef WEBSOCKETMANAGER_H
#define WEBSOCKETMANAGER_H

#include <QObject>
#include <QWebSocket>
#include <QTimer>

class WebSocketManager : public QObject
{
    Q_OBJECT
public:
    explicit WebSocketManager(const QString &url, QObject *parent = nullptr);

    void connectToServer();
    void sendMessage(const QString &message);
    void disconnectFromServer();   // 主动断开

signals:
    void connected();
    void disconnected();
    void textMessageReceived(const QString &message);

private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(const QString &message);
    void onError(QAbstractSocket::SocketError error);
    void tryReconnect();

private:
    QWebSocket m_webSocket;
    QString m_url;
    QTimer m_reconnectTimer;      // 重连定时器
};

#endif // WEBSOCKETMANAGER_H
