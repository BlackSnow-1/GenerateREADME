#include "websocketmanager.h"
#include <QDebug>

WebSocketManager::WebSocketManager(const QString &url, QObject *parent)
    : QObject(parent), m_url(url)
{
    connect(&m_webSocket, &QWebSocket::connected,
            this, &WebSocketManager::onConnected);
    connect(&m_webSocket, &QWebSocket::disconnected,
            this, &WebSocketManager::onDisconnected);
    connect(&m_webSocket, &QWebSocket::textMessageReceived,
            this, &WebSocketManager::onTextMessageReceived);
    connect(&m_webSocket,
            QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::error),
            this, &WebSocketManager::onError);

    m_reconnectTimer.setInterval(3000);
    connect(&m_reconnectTimer, &QTimer::timeout,
            this, &WebSocketManager::tryReconnect);
}

void WebSocketManager::connectToServer()
{
    qDebug() << "Connecting to:" << m_url;
    m_webSocket.open(QUrl(m_url));
}

void WebSocketManager::disconnectFromServer()
{
    if (m_webSocket.state() == QAbstractSocket::ConnectedState) {
        m_webSocket.close();
    }
    m_reconnectTimer.stop();
}

void WebSocketManager::sendMessage(const QString &message)
{
    if (m_webSocket.state() == QAbstractSocket::ConnectedState) {
        m_webSocket.sendTextMessage(message);
    }
}

void WebSocketManager::onConnected()
{
    qDebug() << "[已连接]";
    m_reconnectTimer.stop();
    emit connected();
    // 可以在这里发送订阅消息（根据你的服务器协议）
    // sendMessage("{\"cmd\":\"subscribe\",\"type\":\"wave\"}");
}

void WebSocketManager::onDisconnected()
{
    qDebug() << "[断开连接]";
    emit disconnected();
    // 启动重连定时器
    m_reconnectTimer.start();
}

void WebSocketManager::onTextMessageReceived(const QString &message)
{
    // 直接转发原始消息，不做任何过滤
    emit textMessageReceived(message);
}

void WebSocketManager::onError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    qDebug() << "[错误]" << m_webSocket.errorString();
}

void WebSocketManager::tryReconnect()
{
    qDebug() << "[重连中...]";
    connectToServer();
}
