#include "WaveformPlotWidget.h"
#include <QWheelEvent>
#include <QScrollBar>
#include <QDateTime>

namespace {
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
    for (auto it = m_channelPlots.begin(); it != m_channelPlots.end(); ++it) {
        ChannelKey key = it.key();
        QCustomPlot *plot = it.value();
        if (m_channelGraphs.contains(key)) {
            m_channelGraphs[key]->data()->clear();
        }
        if (plot) plot->replot(QCustomPlot::rpQueuedReplot); // 确保视觉上也被清空
    }
}

bool WaveformPlotWidget::hasPlot(const ChannelKey &key) const {
    return m_channelPlots.contains(key);
}

void WaveformPlotWidget::updateLayout(const QList<ChannelInfo> &allChannels, const QSet<ChannelKey> &subscribed,
                                      int sampleRate, double timeWindow, bool isPaused) {
    // 1. 找出被取消勾选的通道，将其图表控件安全销毁（不影响保留的通道）
    QList<ChannelKey> currentKeys = m_channelPlots.keys();
    for (const ChannelKey &key: currentKeys) {
        if (!subscribed.contains(key)) {
            QCustomPlot *plot = m_channelPlots.take(key);
            m_channelGraphs.remove(key);
            m_channelAxisRects.remove(key);
            m_scrollLayout->removeWidget(plot);
            plot->deleteLater();
        }
    }

    if (subscribed.isEmpty()) {
        m_scrollWidget->setMinimumHeight(200);
        return;
    }

    QMap<ChannelKey, ChannelInfo> infoMap;
    for (const auto &ch: allChannels) infoMap[ch.key] = ch;

    QList<ChannelKey> sortedKeys = subscribed.values();
    std::sort(sortedKeys.begin(), sortedKeys.end());

    // 2. 找出新勾选的通道，为其增量创建图表控件。同时利用重新排版保持通道顺序一致。
    for (const ChannelKey &key: sortedKeys) {
        if (m_channelPlots.contains(key)) {
            // 已存在的通道不销毁，只把它拔出来插到布局末尾以维持正确的排序
            QCustomPlot *existingPlot = m_channelPlots[key];
            m_scrollLayout->removeWidget(existingPlot);
            m_scrollLayout->addWidget(existingPlot);
            continue;
        }

        // 新增的通道：创建图表
        ChannelInfo info = infoMap.value(key);
        bool isDigital = info.isDigital;

        QCustomPlot *plot = new QCustomPlot(m_scrollWidget);
        // 【新增优化】：开启 OpenGL 硬件加速（需确保编译期已定义宏）
        plot->setOpenGl(true);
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
        graph->setAntialiased(false);   // 【新增优化】：关闭数据线条的抗锯齿，极大降低 CPU 渲染开销
        graph->setAdaptiveSampling(true);// 【新增优化】：开启自适应采样（通常 QCustomPlot 默认开启，但显式指定更稳妥）

        if (isDigital) {
            plot->yAxis->setRange(0, 1);
            graph->setLineStyle(QCPGraph::lsStepLeft);
            graph->setScatterStyle(QCPScatterStyle::ssNone);
            QColor color = getChannelColor(key).toHsv();
            color.setHsv(color.hue(), 255, 220);
            graph->setPen(QPen(color, 2));
        } else {
            plot->yAxis->setRange(-100, 100);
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
    if (!m_channelGraphs.contains(key) || !m_channelPlots.contains(key)) return;

    QCPGraph *graph = m_channelGraphs[key];
    QCustomPlot *plot = m_channelPlots[key];

    // 1. 注入真实数据
    graph->setData(times, vals, true);

    // 2. 【核心修复】如果数据不为空，立刻强制自适应 Y 轴，杜绝初始默认量程造成的“直线”伪影
    if (!times.isEmpty()) {
        // 让 QCustomPlot 立即根据这批数据计算出真实的 Y 轴极值
        graph->rescaleValueAxis(false, true);

        // 提取刚刚计算出的真实极值，并加上 5% 的留白边界，保持美观
        double yMin = plot->yAxis->range().lower;
        double yMax = plot->yAxis->range().upper;
        double margin = (yMax - yMin) * 0.05;

        // 防止纯直流信号（如全0）导致 margin 为 0，Y 轴上下限一致而崩溃卡死
        if (margin < 1e-5) margin = 1.0;

        plot->yAxis->setRange(yMin - margin, yMax + margin);
    }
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

        // 【核心修复】：将判断粒度细化到“每个通道”
        for (const ChannelKey &key: dirtyChannels) {
            QCPAxisRect *rect = m_channelAxisRects.value(key);
            QCustomPlot *plot = m_channelPlots.value(key);
            if (!rect || !plot) continue;

            // 检查这个通道的 Y 轴是否还是创建时的死板量程 [-100, 100]
            bool isInitialDefaultRange = (qAbs(plot->yAxis->range().lower - (-100.0)) < 1e-5 &&
                                          qAbs(plot->yAxis->range().upper - 100.0) < 1e-5);

            // 如果全局触发了 10 帧一次，或者该通道是“新生儿”（首次有数据），都立刻进行自适应
            bool shouldAutoScale = autoScaleY && ((m_autoScaleFrameCounter % 10 == 0) || isInitialDefaultRange);

            if (shouldAutoScale && plot->yAxis->range().size() != 1.0) {
                // 开关量(量程为1)排外
                QCPAxis *yAxis = rect->axis(QCPAxis::atLeft);

                // 防御：如果没有数据，不要算极值
                if (m_channelGraphs[key]->data()->isEmpty()) continue;

                yAxis->rescale(true);
                double yMin = yAxis->range().lower;
                double yMax = yAxis->range().upper;
                double margin = (yMax - yMin) * 0.05;
                if (margin < 1e-5) margin = 1.0;
                yAxis->setRange(yMin - margin, yMax + margin);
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
