#ifndef REALTIMEMONITOR_H
#define REALTIMEMONITOR_H

#include <QWidget>
#include <QQueue>
#include <QMutex>
#include <QTimer>
#include "WebsocketManager/websocketmanager.h"
#include "WebsocketManager/qcustomplot.h"

class RealTimeMonitor : public QWidget
{
    Q_OBJECT
public:
    explicit RealTimeMonitor(QWidget *parent = nullptr);
    ~RealTimeMonitor();

    void start();

private slots:
    void onDataReceived(const QString &message);
    void updatePlot();

private:
    WebSocketManager *m_ws;
    QCustomPlot *m_plot;
    QQueue<double> m_buffer;
    QMutex m_mutex;
    double m_key;
    QTimer *m_timer;
};

#endif // REALTIMEMONITOR_H
