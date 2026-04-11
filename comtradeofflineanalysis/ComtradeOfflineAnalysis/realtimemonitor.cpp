#include "realtimemonitor.h"
#include <QVBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <algorithm>

RealTimeMonitor::RealTimeMonitor(QWidget *parent)
    : QWidget(parent)
    , m_ws(nullptr)
    , m_plot(nullptr)
    , m_key(0)
    , m_timer(nullptr)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_plot = new QCustomPlot(this);
    m_plot->addGraph();
    m_plot->graph(0)->setPen(QPen(Qt::blue, 1));
    m_plot->xAxis->setLabel("Time (points)");
    m_plot->yAxis->setLabel("Value");
    m_plot->xAxis->setRange(0, 200);
    m_plot->yAxis->setRange(-10, 10);
    m_plot->setOpenGl(true);
    layout->addWidget(m_plot);

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &RealTimeMonitor::updatePlot);
}

RealTimeMonitor::~RealTimeMonitor()
{
    if (m_ws) {
        delete m_ws;   // 直接删除，内部 QWebSocket 会自动断开
    }
}

void RealTimeMonitor::start()
{
    m_ws = new WebSocketManager("ws://172.17.76.155:9002", this);
    connect(m_ws, &WebSocketManager::textMessageReceived, this, &RealTimeMonitor::onDataReceived);
    m_ws->connectToServer();

    m_timer->start(50); // 20 FPS
}

void RealTimeMonitor::onDataReceived(const QString &message)
{
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) return;

    QJsonObject obj = doc.object();
    if (obj.value("type").toString() != "wave") return;

    QJsonArray arr = obj.value("data").toArray();
    if (arr.isEmpty()) return;

    QMutexLocker locker(&m_mutex);
    for (auto v : arr) {
        m_buffer.enqueue(v.toDouble());
    }
}

void RealTimeMonitor::updatePlot()
{
    QVector<double> x, y;
    {
        QMutexLocker locker(&m_mutex);
        int cnt = qMin(200, m_buffer.size());
        for (int i = 0; i < cnt; ++i) {
            y.append(m_buffer.dequeue());
            x.append(m_key++);
        }
    }

    if (y.isEmpty()) return;

    m_plot->graph(0)->addData(x, y);

    double xMin = qMax(0.0, m_key - 1000);
    double xMax = m_key + 10;
    m_plot->xAxis->setRange(xMin, xMax);

    double yMin = *std::min_element(y.constBegin(), y.constEnd());
    double yMax = *std::max_element(y.constBegin(), y.constEnd());
    double curYMin = m_plot->yAxis->range().lower;
    double curYMax = m_plot->yAxis->range().upper;
    if (yMin < curYMin || yMax > curYMax) {
        m_plot->yAxis->setRange(yMin - 1, yMax + 1);
    }

    m_plot->replot(QCustomPlot::rpQueuedReplot);
}
