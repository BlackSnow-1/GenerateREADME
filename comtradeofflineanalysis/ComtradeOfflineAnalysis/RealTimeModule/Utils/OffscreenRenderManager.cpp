//
// Created by HP on 2026/8/16.
//

#include "OffscreenRenderManager.h"

// ------------------- RenderWorker 实现 -------------------

void RenderWorker::render(int width, int height,
                          QVector<double> times, QVector<double> vals,
                          double xMin, double xMax, double yMin, double yMax,
                          QColor color, bool isDigital)
{
    // 将收到的新请求存入暂存槽
    {
        QMutexLocker locker(&m_mutex);
        m_pendingPacket = {width, height, std::move(times), std::move(vals), xMin, xMax, yMin, yMax, color, isDigital, true};
    }

    // 如果当前没有在画图，立即启动处理
    if (!m_isRendering.exchange(true)) {
        processNextFrame();
    }
}

void RenderWorker::processNextFrame() {
    RenderPacket packet;
    {
        QMutexLocker locker(&m_mutex);
        if (!m_pendingPacket.hasData) {
            m_isRendering.store(false);
            return;
        }
        packet = std::move(m_pendingPacket);
        m_pendingPacket.hasData = false; // 取出后清空槽位
    }

    // 执行离屏绘图
    QImage image(packet.width, packet.height, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    if (packet.width > 0 && packet.height > 0 && !packet.times.isEmpty() && packet.xMax > packet.xMin && packet.yMax > packet.yMin) {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, !packet.isDigital);
        painter.setPen(QPen(packet.color, packet.isDigital ? 2 : 1.5));

        double scaleX = packet.width / (packet.xMax - packet.xMin);
        double scaleY = packet.height / (packet.yMax - packet.yMin);

        QVector<QLineF> lines;
        lines.reserve(packet.width * 2);

        for (int i = 1; i < packet.times.size(); ++i) {
            double x1 = (packet.times[i-1] - packet.xMin) * scaleX;
            double y1 = packet.height - (packet.vals[i-1] - packet.yMin) * scaleY;
            double x2 = (packet.times[i] - packet.xMin) * scaleX;
            double y2 = packet.height - (packet.vals[i] - packet.yMin) * scaleY;

            if (packet.isDigital) {
                lines.append(QLineF(x1, y1, x2, y1));
                if (y1 != y2) lines.append(QLineF(x2, y1, x2, y2));
            } else {
                lines.append(QLineF(x1, y1, x2, y2));
            }
        }
        painter.drawLines(lines);
    }

    emit imageReady(m_key, image);

    // 循环检查是否还有积压的新帧（实现“等待/接着画”而不丢弃）
    {
        QMutexLocker locker(&m_mutex);
        if (m_pendingPacket.hasData) {
            // 如果还有新帧，递归或异步触发下一帧处理
            QMetaObject::invokeMethod(this, "processNextFrame", Qt::QueuedConnection);
            return;
        }
    }

    m_isRendering.store(false);
}


// ------------------- OffscreenRenderManager 实现 -------------------

OffscreenRenderManager::OffscreenRenderManager(QObject* parent) : QObject(parent) {}

OffscreenRenderManager::~OffscreenRenderManager() {
    clearAll();
}

void OffscreenRenderManager::registerChannel(const ChannelKey& key) {
    if (m_threads.contains(key)) return;

    QThread* thread = new QThread(this);
    RenderWorker* worker = new RenderWorker(key);
    worker->moveToThread(thread);

    connect(worker, &RenderWorker::imageReady, this, &OffscreenRenderManager::imageReady);
    connect(thread, &QThread::finished, worker, &QObject::deleteLater);

    thread->start();
    m_threads.insert(key, thread);
    m_workers.insert(key, worker);
}

void OffscreenRenderManager::unregisterChannel(const ChannelKey& key) {
    if (!m_threads.contains(key)) return;

    QThread* thread = m_threads.take(key);
    m_workers.remove(key);

    thread->quit();
    thread->wait();
    thread->deleteLater();
}

void OffscreenRenderManager::clearAll() {
    QList<ChannelKey> keys = m_threads.keys();
    for (const ChannelKey& key : keys) {
        unregisterChannel(key);
    }
}

void OffscreenRenderManager::requestRender(const ChannelKey& key,
                                           int width, int height,
                                           const QVector<double>& times, const QVector<double>& vals,
                                           double xMin, double xMax, double yMin, double yMax,
                                           QColor color, bool isDigital)
{
    if (!m_workers.contains(key)) return;
    RenderWorker* worker = m_workers[key];

    // 不再拦截 busy，而是直接投递（内部会进入等待/覆盖最新帧槽）
    QMetaObject::invokeMethod(worker, "render", Qt::QueuedConnection,
        Q_ARG(int, width),
        Q_ARG(int, height),
        Q_ARG(QVector<double>, times),
        Q_ARG(QVector<double>, vals),
        Q_ARG(double, xMin),
        Q_ARG(double, xMax),
        Q_ARG(double, yMin),
        Q_ARG(double, yMax),
        Q_ARG(QColor, color),
        Q_ARG(bool, isDigital)
    );
}