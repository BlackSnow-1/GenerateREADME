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
    void disconnectFromServer();
    void stopReconnect();

signals:
    void connected();
    void disconnected();
    void textMessageReceived(const QString &message);
    void binaryMessageReceived(const QByteArray &message);
    void errorOccurred(const QString &message);

private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(const QString &message);
    void onBinaryMessageReceived(const QByteArray &message);
    void onError(QAbstractSocket::SocketError error);
    void tryReconnect();

private:
    QWebSocket m_webSocket;
    QString m_url;
    QTimer m_reconnectTimer;
    bool m_reconnectEnabled = true;
    bool m_hasConnected = false;
    int m_reconnectAttempts = 0;
    static constexpr int MAX_RECONNECT_ATTEMPTS = 0;  // 0表示无限重连
    int m_reconnectIntervalMs = 3000;       // 初始重连间隔
};

#endif // WEBSOCKETMANAGER_H
