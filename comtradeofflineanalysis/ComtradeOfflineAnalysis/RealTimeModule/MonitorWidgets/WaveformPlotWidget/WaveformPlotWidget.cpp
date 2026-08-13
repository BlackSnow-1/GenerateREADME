//
// Created by HP on 2026/8/13.
//

#include "WaveformPlotWidget.h"

#include "WaveformPlotWidget.h"
#include <QWheelEvent>
#include <QScrollBar>
#include <QDateTime>

namespace {
    // 将 X 轴时间格式化器移到内部
    class RealTimeAxisTicker : public QCPAxisTickerDateTime {
    public:
        RealTimeAxisTicker() { setDateTimeFormat("HH:mm:ss"); }
        void setTimeWindowSeconds(const double seconds) { m_timeWindowSec = seconds; }
        void setTickStepSeconds(const double stepSec) { m_tickStepSec = stepSec; }

        QString getTickLabel(double tick, const QLocale &locale, QChar formatChar, int precision) override {
            Q_UNUSED(locale);
            Q_UNUSED(formatChar);
            Q_UNUSED(precision);
            const QDateTime dt = QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(tick * 1000.0));
            return m_timeWindowSec <= 60.0 ? dt.toString("HH:mm:ss") : dt.toString("HH:mm");
        }

    protected:
        double getTickStep(const QCPRange &range) override {
            if (m_tickStepSec > 0) return m_tickStepSec;
            return QCPAxisTickerDateTime::getTickStep(range);
        }

    private:
        double m_timeWindowSec = 10.0;
        double m_tickStepSec = 0.0;
    };

    double getProfessionalLineWidth(int sampleRate) {
        if (sampleRate <= 128) return 2.0;
        if (sampleRate <= 256) return 1.5;
        return 1.0;
    }
}

WaveformPlotWidget::WaveformPlotWidget(QWidget *parent) : QWidget(parent) {
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_scrollWidget = new QWidget(m_scrollArea);
    m_scrollLayout = new QVBoxLayout(m_scrollWidget);
    m_scrollLayout->setContentsMargins(0, 0, 0, 0);
    m_scrollLayout->setSpacing(5);
    m_scrollArea->setWidget(m_scrollWidget);

    layout->addWidget(m_scrollArea);
}

WaveformPlotWidget::~WaveformPlotWidget() = default;

void WaveformPlotWidget::clearAllSubplots() {
    for (auto plot: m_channelPlots) {
        if (plot) delete plot;
    }
    m_channelPlots.clear();
    m_channelGraphs.clear();
    m_channelAxisRects.clear();
    m_pausedChannels.clear();

    QLayoutItem *child;
    while ((child = m_scrollLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
}

void WaveformPlotWidget::clearData() {
    for (auto graph: m_channelGraphs) {
        if (graph) graph->data()->clear();
    }
}

bool WaveformPlotWidget::hasPlot(const ChannelKey &key) const {
    return m_channelPlots.contains(key);
}

void WaveformPlotWidget::clearAndBuild(const QList<ChannelInfo> &allChannels, const QSet<ChannelKey> &subscribed,
                                       int sampleRate, double timeWindow, bool isPaused) {
    clearAllSubplots();

    if (subscribed.isEmpty()) {
        QLabel *label = new QLabel("等待通道信息...");
        label->setAlignment(Qt::AlignCenter);
        m_scrollLayout->addWidget(label);
        m_scrollWidget->setMinimumHeight(200);
        return;
    }

    QMap<ChannelKey, ChannelInfo> infoMap;
    for (const auto &ch: allChannels) infoMap[ch.key] = ch;

    QList<ChannelKey> sortedKeys = subscribed.values();
    std::sort(sortedKeys.begin(), sortedKeys.end());

    for (const ChannelKey &key: sortedKeys) {
        ChannelInfo info = infoMap.value(key);
        bool isDigital = info.isDigital;

        QCustomPlot *plot = new QCustomPlot(m_scrollWidget);
        // plot->setOpenGl(false);
        plot->setInteractions(isPaused ? QCP::iNone : QCP::iSelectPlottables);
        plot->setBackground(QBrush(Qt::white));
        plot->setMinimumHeight(100);
        plot->setMaximumHeight(100);
        plot->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        plot->setMouseTracking(true);
        plot->installEventFilter(this);
        connect(plot, &QCustomPlot::plottableClick, this, &WaveformPlotWidget::onPlottableClick);

        plot->xAxis->setLabel("");
        QSharedPointer<RealTimeAxisTicker> ticker(new RealTimeAxisTicker);
        ticker->setTimeWindowSeconds(timeWindow);
        ticker->setTickCount(5);
        ticker->setTickStepStrategy(QCPAxisTicker::tssReadability);
        ticker->setTickStepSeconds(getTickStepForWindow(timeWindow));
        plot->xAxis->setTicker(ticker);
        plot->xAxis->setRange(0, timeWindow);

        QFont tickFont = plot->xAxis->tickLabelFont();
        tickFont.setPointSize(8);
        plot->xAxis->setTickLabelFont(tickFont);
        QFont labelFont = plot->yAxis->labelFont();
        labelFont.setPointSize(9);
        plot->yAxis->setLabelFont(labelFont);
        plot->yAxis->setLabel(QString("%1 - %2 [%3]").arg(info.displayId).arg(info.name).arg(info.key.type));

        QCPGraph *graph = plot->addGraph();
        if (isDigital) {
            plot->yAxis->setRange(0, 1);
            graph->setLineStyle(QCPGraph::lsStepLeft);
            graph->setScatterStyle(QCPScatterStyle::ssNone);
            QColor color = getChannelColor(key).toHsv();
            color.setHsv(color.hue(), 255, 220);
            graph->setPen(QPen(color, 2));
        } else {
            plot->yAxis->setRange(-100, 100); // 初始量程，后面会被自适应接管
            graph->setLineStyle(QCPGraph::lsLine);
            graph->setScatterStyle(QCPScatterStyle::ssNone);
            graph->setPen(QPen(getChannelColor(key), getProfessionalLineWidth(sampleRate)));
        }
        graph->setName(info.name);

        m_channelPlots[key] = plot;
        m_channelGraphs[key] = graph;
        m_channelAxisRects[key] = plot->axisRect();
        m_scrollLayout->addWidget(plot);
    }
    m_scrollWidget->setMinimumHeight(sortedKeys.size() * 100 + (sortedKeys.size() - 1) * 5);
}

void WaveformPlotWidget::setInitialData(const ChannelKey &key, const QVector<double> &times,
                                        const QVector<double> &vals) {
    if (m_channelGraphs.contains(key)) m_channelGraphs[key]->setData(times, vals, true);
}

void WaveformPlotWidget::appendData(const ChannelKey &key, const QVector<double> &times, const QVector<double> &vals) {
    if (m_channelGraphs.contains(key)) m_channelGraphs[key]->addData(times, vals);
}

void WaveformPlotWidget::updatePlots(const QSet<ChannelKey> &dirtyChannels, double xMin, double timeWindow,
                                     bool autoScaleY) {
    QElapsedTimer plotTimer;
    plotTimer.start();
    bool dataUpdated = false;
    int plottedPointCount = 0;

    // 清理窗口左侧的老数据
    for (const ChannelKey &key: dirtyChannels) {
        if (m_pausedChannels.contains(key)) continue;
        QCPGraph *graph = m_channelGraphs.value(key);
        if (graph) {
            graph->data()->removeBefore(xMin);
            plottedPointCount += graph->data()->size();
            dataUpdated = true;
        }
    }

    if (dataUpdated) {
        double plotElapsedMs = plotTimer.nsecsElapsed() / 1000000.0;
        QElapsedTimer refreshTimer;
        refreshTimer.start();

        ++m_autoScaleFrameCounter;
        // 【优化】初始前5帧强制适应量程，解决切波形时开局 0.5s 显示直线的 bug
        bool shouldAutoScale = autoScaleY && ((m_autoScaleFrameCounter % 10 == 0) || m_autoScaleFrameCounter <= 5);

        if (shouldAutoScale) {
            for (const ChannelKey &key: dirtyChannels) {
                QCPAxisRect *rect = m_channelAxisRects.value(key);
                if (rect && m_channelPlots[key]->yAxis->range().size() != 1.0) {
                    // 开关量排外
                    QCPAxis *yAxis = rect->axis(QCPAxis::atLeft);
                    yAxis->rescale(true);
                    double yMin = yAxis->range().lower;
                    double yMax = yAxis->range().upper;
                    double margin = (yMax - yMin) * 0.05;
                    if (margin < 1e-5) margin = 1.0; // 防止纯直流导致 Y 轴上下限一致而崩溃卡死
                    yAxis->setRange(yMin - margin, yMax + margin);
                }
            }
        }

        for (const ChannelKey &key: dirtyChannels) {
            QCustomPlot *plot = m_channelPlots.value(key);
            if (plot) plot->replot(QCustomPlot::rpQueuedReplot);
        }

        double refreshElapsedMs = refreshTimer.nsecsElapsed() / 1000000.0;
        emit renderMetricsCalculated(plottedPointCount, plotElapsedMs, refreshElapsedMs);
    }
}

void WaveformPlotWidget::updateAllXAxes(double maxTime, double timeWindowSec, qint64 latestTimestampUs) {
    m_latestTimestampUs = latestTimestampUs;
    double xMin = maxTime - timeWindowSec;
    double xMax = maxTime;
    if (xMin < 0) {
        xMin = 0;
        xMax = timeWindowSec;
    }
    if (xMax - xMin < 1.0) xMax = xMin + 1.0;

    for (QCPAxisRect *rect: std::as_const(m_channelAxisRects)) {
        if (rect) {
            QCPAxis *xAxis = rect->axis(QCPAxis::atBottom);
            xAxis->setRange(xMin, xMax);
            xAxis->setTickLabels(latestTimestampUs > 0);
            if (auto ticker = qSharedPointerCast<RealTimeAxisTicker>(xAxis->ticker())) {
                ticker->setTimeWindowSeconds(timeWindowSec);
                ticker->setTickStepSeconds(getTickStepForWindow(timeWindowSec));
            }
        }
    }
}

void WaveformPlotWidget::setInteractions(bool paused) {
    if (!paused) m_pausedChannels.clear();
    QCP::Interactions interactions = paused ? QCP::iNone : QCP::iSelectPlottables;
    for (auto plot: std::as_const(m_channelPlots)) {
        if (plot) plot->setInteractions(interactions);
    }
}

bool WaveformPlotWidget::eventFilter(QObject *obj, QEvent *event) {
    if (event->type() == QEvent::Wheel) {
        const auto *wheelEvent = static_cast<QWheelEvent *>(event);
        if (QScrollBar *vBar = m_scrollArea->verticalScrollBar()) {
            vBar->setValue(vBar->value() - wheelEvent->angleDelta().y() / 8);
            return true;
        }
    }
    if (event->type() == QEvent::MouseMove) {
        auto *plot = qobject_cast<QCustomPlot *>(obj);
        const auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (plot && mouseEvent) {
            if (m_latestTimestampUs <= 0) {
                emit mouseHovered(0, 0.0);
            } else {
                double x = plot->xAxis->pixelToCoord(mouseEvent->pos().x());
                double y = plot->yAxis->pixelToCoord(mouseEvent->pos().y());
                emit mouseHovered(static_cast<qint64>(x * 1000000.0), y);
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}

void WaveformPlotWidget::onPlottableClick(QCPAbstractPlottable *plottable, int, QMouseEvent *) {
    auto *graph = qobject_cast<QCPGraph *>(plottable);
    if (!graph) return;
    for (auto it = m_channelGraphs.begin(); it != m_channelGraphs.end(); ++it) {
        if (it.value() == graph) {
            ChannelKey key = it.key();
            if (m_pausedChannels.contains(key)) m_pausedChannels.remove(key);
            else m_pausedChannels.insert(key);
            break;
        }
    }
}

QColor WaveformPlotWidget::getChannelColor(const ChannelKey &key) {
    uint hueBase = qHash(key.type);
    // 确保全程使用无符号整数进行计算，保证取模后的结果必定是 0~359 的正数
    uint hue = (hueBase + static_cast<uint>(key.id * 37)) % 360;

    return QColor::fromHsv(static_cast<int>(hue), 255, 200);
}

double WaveformPlotWidget::getTickStepForWindow(double timeWindowSec) {
    if (timeWindowSec <= 0.5) return 0.1;
    if (timeWindowSec <= 1.0) return 0.2;
    if (timeWindowSec <= 2.0) return 0.5;
    if (timeWindowSec <= 5.0) return 1.0;
    if (timeWindowSec <= 10.0) return 2.0;
    if (timeWindowSec <= 30.0) return 6.0;
    if (timeWindowSec <= 60.0) return 12.0;
    if (timeWindowSec <= 300.0) return 60.0;
    return 120.0;
}
