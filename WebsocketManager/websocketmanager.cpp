#include "websocketmanager.h"
#include <QDebug>
#include <QUrl>

WebSocketManager::WebSocketManager(const QString &url, QObject *parent)
    : QObject(parent), m_url(url)
{
    connect(&m_webSocket, &QWebSocket::connected,
            this, &WebSocketManager::onConnected);
    connect(&m_webSocket, &QWebSocket::disconnected,
            this, &WebSocketManager::onDisconnected);

    // 处理文本ascii格式消息使用
    connect(&m_webSocket, &QWebSocket::textMessageReceived,
            this, &WebSocketManager::onTextMessageReceived);
    connect(&m_webSocket,
            QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::error),
            this, &WebSocketManager::onError);

    // 处理二进制消息使用
    connect(&m_webSocket, &QWebSocket::binaryMessageReceived, this, &WebSocketManager::onBinaryMessageReceived);


    m_reconnectTimer.setInterval(3000);
    connect(&m_reconnectTimer, &QTimer::timeout,
            this, &WebSocketManager::tryReconnect);
}

void WebSocketManager::connectToServer()
{
    m_reconnectEnabled = true;
    QAbstractSocket::SocketState state = m_webSocket.state();
//    qDebug() << "WebSocketManager: Opening connection to:" << m_url;
//    qDebug() << "WebSocketManager: Current state before open:" << state;
    
    if (state == QAbstractSocket::ConnectedState || state == QAbstractSocket::ConnectingState) {
        qDebug() << "WebSocketManager: Already connected or connecting, skip open";
        return;
    }
    
    m_webSocket.open(QUrl(m_url));
//    qDebug() << "WebSocketManager: State after open:" << m_webSocket.state();
}

void WebSocketManager::onConnected()
{
    m_hasConnected = true;
    qDebug() << "WebSocketManager: [已连接] state:" << m_webSocket.state();
    m_reconnectTimer.stop();
    m_reconnectAttempts = 0;           // 重置重连计数
    m_reconnectIntervalMs = 3000;       // 重置间隔时间
    m_reconnectTimer.setInterval(3000); // 重置定时器间隔
    emit connected();
}

void WebSocketManager::onDisconnected()
{
    // 🚨 打印最关键的断开状态码和原因！
    qDebug() << "[WebSocket 异常排查] 断开状态码 (Close Code):" << m_webSocket.closeCode();
    qDebug() << "[WebSocket 异常排查] 断开原因 (Close Reason):" << m_webSocket.closeReason();
    qDebug() << "[WebSocket 异常排查] 底层网络错误 (Socket Error):" << m_webSocket.errorString();

    emit disconnected();

    if (!m_reconnectEnabled) {
        m_reconnectTimer.stop();
        return;
    }
    
    QAbstractSocket::SocketState state = m_webSocket.state();
//    qDebug() << "WebSocketManager: State after disconnect:" << state;
    
    if (state != QAbstractSocket::ConnectedState && state != QAbstractSocket::ConnectingState) {
        if (!m_reconnectTimer.isActive()) {
//            qDebug() << "WebSocketManager: Starting reconnect timer (3s)...";
            m_reconnectTimer.start();
        }
    }
}

void WebSocketManager::disconnectFromServer()
{
    m_reconnectEnabled = false;
    m_reconnectTimer.stop();
    if (m_webSocket.state() != QAbstractSocket::UnconnectedState) {
        m_webSocket.close();
    }
}

void WebSocketManager::stopReconnect()
{
    m_reconnectEnabled = false;
    m_reconnectTimer.stop();
    m_reconnectAttempts = MAX_RECONNECT_ATTEMPTS;  // Prevent further reconnects
//    qDebug() << "WebSocketManager: Reconnect stopped";
}

void WebSocketManager::sendMessage(const QString &message)
{
    if (m_webSocket.state() == QAbstractSocket::ConnectedState) {
        m_webSocket.sendTextMessage(message);
    } else {
//        qDebug() << "WebSocketManager: Cannot send, not connected. State:" << m_webSocket.state();
    }
}

void WebSocketManager::onTextMessageReceived(const QString &message)
{
//    qDebug() << "WebSocketManager: Received message, length:" << message.length() << "first 100 chars:" << message.left(100);
    emit textMessageReceived(message);
}

void WebSocketManager::onError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error);
    emit errorOccurred(m_webSocket.errorString());
//    qDebug() << "WebSocketManager: [错误]" << error << m_webSocket.errorString();
    if (!m_reconnectEnabled) {
        return;
    }
    
    QAbstractSocket::SocketState state = m_webSocket.state();
    if (state != QAbstractSocket::ConnectedState && state != QAbstractSocket::ConnectingState) {
        if (!m_reconnectTimer.isActive()) {
//            qDebug() << "WebSocketManager: Error occurred, starting reconnect timer (3s)...";
            m_reconnectTimer.start();
        }
    }
}

void WebSocketManager::tryReconnect()
{
    if (!m_reconnectEnabled) {
        m_reconnectTimer.stop();
        return;
    }

    QAbstractSocket::SocketState state = m_webSocket.state();
    if (state == QAbstractSocket::ConnectedState || state == QAbstractSocket::ConnectingState) {
        qDebug() << "WebSocketManager: Already connected or connecting, skip reconnect";
        m_reconnectTimer.stop();
        return;
    }

    m_reconnectAttempts++;
    if (MAX_RECONNECT_ATTEMPTS > 0 && m_reconnectAttempts > MAX_RECONNECT_ATTEMPTS) {
//        qDebug() << "WebSocketManager: Max reconnect attempts reached, stopping";
        m_reconnectTimer.stop();
        return;
    }

    // 指数退避：间隔时间逐渐增加，最大 30 秒
    int interval = m_reconnectIntervalMs * (1 + (m_reconnectAttempts / 5));
    if (interval > 30000) interval = 30000;
    if (m_reconnectAttempts > 1) {
        m_reconnectTimer.setInterval(interval);
    }

//    qDebug() << "WebSocketManager: [重连中...] attempt" << m_reconnectAttempts
//             << "next retry in" << interval << "ms";
    connectToServer();
}

void WebSocketManager::onBinaryMessageReceived(const QByteArray &message)
{
    emit binaryMessageReceived(message);
}