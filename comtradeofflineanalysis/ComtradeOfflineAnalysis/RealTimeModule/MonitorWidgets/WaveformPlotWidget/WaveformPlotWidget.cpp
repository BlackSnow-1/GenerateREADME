#include "WaveformPlotWidget.h"
#include <QWheelEvent>
#include <QDateTime>
#include <QDebug>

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

    // 初始化定时器
    m_scrollDebounceTimer = new QTimer(this);
    m_scrollDebounceTimer->setSingleShot(true);
    m_scrollDebounceTimer->setInterval(50);
    connect(m_scrollDebounceTimer, &QTimer::timeout, this, &WaveformPlotWidget::performDelayedViewportCheck);

    // 绑定到新的槽函数
    connect(m_scrollArea->verticalScrollBar(), &QScrollBar::valueChanged, this,
            &WaveformPlotWidget::onScrollValueChanged);


    // 【新增】：初始化批量渲染定时器
    m_renderBatchTimer = new QTimer(this);
    connect(m_renderBatchTimer, &QTimer::timeout, this, &WaveformPlotWidget::batchReplotVisiblePlots);
    m_renderBatchTimer->start(40); // 每 40ms 触发一次批量重绘（可根据流畅度调整为 33~50ms）

}

WaveformPlotWidget::~WaveformPlotWidget() = default;

void WaveformPlotWidget::clearAllSubplots() {

    // 销毁所有图表和占位符
    for (auto key: m_channelPlots.keys()) destroyPlotForKey(key);

    // 【修改】：先隐藏，再销毁
    for (auto dummy: m_dummyWidgets) {
        dummy->hide();
        dummy->deleteLater();
    }

    m_dummyWidgets.clear();
    m_sortedKeys.clear();
    m_channelInfoMap.clear();
    m_pausedChannels.clear();
}

void WaveformPlotWidget::clearData() {
    for (auto graph: m_channelGraphs) {
        if (graph) graph->data()->clear();
    }
}

bool WaveformPlotWidget::hasPlot(const ChannelKey &key) const {
    return m_channelPlots.contains(key);
}

void WaveformPlotWidget::updateLayout(const QList<ChannelInfo> &allChannels, const QSet<ChannelKey> &subscribed,
                                      int sampleRate, double timeWindow, bool isPaused) {
    m_currentSampleRate = sampleRate;
    m_currentTimeWindow = timeWindow;
    m_isPaused = isPaused;

    // 提取所有通道的Key，用于比对
    QSet<ChannelKey> allKeys;
    for (const auto &ch: allChannels) {
        m_channelInfoMap[ch.key] = ch;
        allKeys.insert(ch.key);
    }


    // 1. 处理废弃的通道和取消订阅的图表
    QList<ChannelKey> currentKeys = m_dummyWidgets.keys();
    for (const ChannelKey &key: currentKeys) {
        if (!allKeys.contains(key)) {
            // 场景 A: 通道已经完全不存在于 allChannels 中
            // -> 彻底销毁真实图表和占位符
            destroyPlotForKey(key);
            QWidget *dummy = m_dummyWidgets.take(key);
            m_scrollLayout->removeWidget(dummy);
            dummy->deleteLater();
        }
        else if (!subscribed.contains(key)) {
            // 场景 B: 通道在 allChannels 里，但被取消了订阅
            // -> 销毁内存占用大的真实图表，但【保留占位符 dummy】，维持布局撑开
            destroyPlotForKey(key);
        }
    }

    // 将 sortedKeys 的数据源从 subscribed 改为所有的通道
    m_sortedKeys = allKeys.values();
    std::sort(m_sortedKeys.begin(), m_sortedKeys.end());

    // 如果没有任何通道，直接返回
    if (m_sortedKeys.isEmpty()) {
        return;
    }

    // 2. 为所有的通道（全量）创建或调整【轻量级占位符】
    for (int i = 0; i < m_sortedKeys.size(); ++i) {
        ChannelKey key = m_sortedKeys[i];
        if (!m_dummyWidgets.contains(key)) {
            QWidget *dummy = new QWidget(m_scrollWidget);

            // 【核心】：写死高度 100。
            // 配合构造函数里的 m_scrollLayout->setSpacing(5);
            // 100(高度) + 5(间距) = 刚好符合你算法里的 105！
            dummy->setFixedHeight(100);

            QVBoxLayout *l = new QVBoxLayout(dummy);
            l->setContentsMargins(0, 0, 0, 0);

            m_dummyWidgets[key] = dummy;
            // 插入到对应的坑位
            m_scrollLayout->insertWidget(i, dummy);

            // 【关键防御】：强制显示。防止 Qt Layout 系统将其折叠为 0 像素
            dummy->show();
        }

        // 使用 insertWidget 强制保证布局中的 UI 顺序与 m_sortedKeys 数组顺序完全一致
        m_scrollLayout->insertWidget(i, m_dummyWidgets[key]);
    }

    // 3. 重新计算当前视口，把应该显示的图表真实创建出来
    updateVisiblePlots();
}

// 当滚动条变动时，不立即计算，而是重启防抖定时器
void WaveformPlotWidget::onScrollValueChanged(int value) {
    Q_UNUSED(value);
    if (m_scrollDebounceTimer) {
        m_scrollDebounceTimer->start(); // 重新计时，过滤高频滚动噪声
    }
}

// 延迟触发的真正视口检查
void WaveformPlotWidget::performDelayedViewportCheck() {
    updateVisiblePlots();
}

// 【核心算法】：懒加载与资源回收
void WaveformPlotWidget::updateVisiblePlots() {
    if (m_sortedKeys.isEmpty()) return;

    int scrollY = m_scrollArea->verticalScrollBar()->value();
    int viewportHeight = m_scrollArea->viewport()->height();

    int renderTop = scrollY - 100;
    int renderBottom = scrollY + viewportHeight + 100;
    int subscribeTop = scrollY - 800;
    int subscribeBottom = scrollY + viewportHeight + 800;

    // 👇 【这里！这就是它来的地方】声明一个空的集合，用来临时收集这次算出来的通道
    QSet<ChannelKey> currentSubscribeKeys;

    for (int i = 0; i < m_sortedKeys.size(); ++i) {
        ChannelKey key = m_sortedKeys[i];
        QWidget *dummy = m_dummyWidgets.value(key);
        if (!dummy) continue;

        int yTop = i * 105;
        int yBottom = yTop + 100;

        bool isToSubscribe = (yBottom >= subscribeTop) && (yTop <= subscribeBottom);

        // 👇 【使用】：如果这个通道在预加载区间内，就把它塞进我们刚声明的收集器里
        if (isToSubscribe) {
            currentSubscribeKeys.insert(key);
        }

        bool isToRender = (yBottom >= renderTop) && (yTop <= renderBottom);
        if (isToRender) {
            if (!m_channelPlots.contains(key)) {
                createPlotForKey(key, dummy);
                emit plotBecameVisible(key);
            }
        } else {
            if (m_channelPlots.contains(key)) {
                destroyPlotForKey(key);
            }
        }
    }

    // 👇 【对比】：把这次刚收集到的 currentSubscribeKeys，和我们类里记录的旧名单 (m_lastVisibleKeys) 做对比。
    // 如果不一样，说明用户滚动导致该订阅的通道变了，才向外发射信号。
    if (currentSubscribeKeys != m_lastVisibleKeys) {
        m_lastVisibleKeys = currentSubscribeKeys; // 更新旧名单
        emit visibleChannelsChanged(currentSubscribeKeys); // 把新名单发给主界面
    }
}

void WaveformPlotWidget::createPlotForKey(const ChannelKey &key, QWidget *parentDummy) {
    ChannelInfo info = m_channelInfoMap.value(key);
    bool isDigital = info.isDigital;

    QCustomPlot *plot = new QCustomPlot(parentDummy);

    // 【性能优化】：在这里你可以放心开启 OpenGL 了！因为全场永远只有这 10 个实例！
#ifdef QCUSTOMPLOT_USE_OPENGL
    plot->setOpenGl(true);
#endif

    plot->setInteractions(m_isPaused ? QCP::iNone : QCP::iSelectPlottables);
    plot->setBackground(QBrush(Qt::white));
    plot->setMouseTracking(true);
    plot->installEventFilter(this);
    connect(plot, &QCustomPlot::plottableClick, this, &WaveformPlotWidget::onPlottableClick);

    plot->xAxis->setLabel("");
    QSharedPointer<RealTimeAxisTicker> ticker(new RealTimeAxisTicker);
    ticker->setTimeWindowSeconds(m_currentTimeWindow);
    ticker->setTickCount(5);
    ticker->setTickStepStrategy(QCPAxisTicker::tssReadability);
    ticker->setTickStepSeconds(getTickStepForWindow(m_currentTimeWindow));
    plot->xAxis->setTicker(ticker);

    // 继承当前的全局时间轴状态
    double xMin = m_currentMaxTime - m_currentTimeWindow;
    if (xMin < 0) xMin = 0;
    plot->xAxis->setRange(xMin, m_currentMaxTime);
    plot->xAxis->setTickLabels(m_latestTimestampUs > 0);

    QFont tickFont = plot->xAxis->tickLabelFont();
    tickFont.setPointSize(8);
    plot->xAxis->setTickLabelFont(tickFont);
    QFont labelFont = plot->yAxis->labelFont();
    labelFont.setPointSize(9);
    plot->yAxis->setLabelFont(labelFont);
    plot->yAxis->setLabel(QString("%1 - %2 [%3]").arg(info.displayId).arg(info.name).arg(info.key.type));

    QCPGraph *graph = plot->addGraph();
    graph->setAntialiased(false);
    graph->setAdaptiveSampling(true);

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
        graph->setPen(QPen(getChannelColor(key), getProfessionalLineWidth(m_currentSampleRate)));
    }
    graph->setName(info.name);

    m_channelPlots[key] = plot;
    m_channelGraphs[key] = graph;
    m_channelAxisRects[key] = plot->axisRect();

    parentDummy->layout()->addWidget(plot);
}

void WaveformPlotWidget::destroyPlotForKey(const ChannelKey &key) {
    if (!m_channelPlots.contains(key)) return;

    QCustomPlot *plot = m_channelPlots.take(key);
    m_channelGraphs.remove(key);
    m_channelAxisRects.remove(key);

    // 从占位符布局中移除并销毁
    plot->hide();
    plot->deleteLater();
}

void WaveformPlotWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    updateVisiblePlots(); // 窗口尺寸改变可能会暴露更多区域，触发检查
}

void WaveformPlotWidget::batchReplotVisiblePlots() {
    // 只有当前有可见图表时才执行批量刷新
    if (m_channelPlots.isEmpty()) return;

    // 遍历当前在屏幕内可见（懒加载生效中）的图表
    for (auto it = m_channelPlots.begin(); it != m_channelPlots.end(); ++it) {
        QCustomPlot *plot = it.value();
        if (plot) {
            // 批量异步重绘，让 GPU 集中处理合成
            plot->replot(QCustomPlot::rpQueuedReplot);
        }
    }
}

// ============== 后面几个函数保持之前的逻辑 ==============

void WaveformPlotWidget::setInitialData(const ChannelKey &key, const QVector<double> &times,
                                        const QVector<double> &vals) {
    if (!m_channelGraphs.contains(key) || !m_channelPlots.contains(key)) return;
    QCPGraph *graph = m_channelGraphs[key];
    QCustomPlot *plot = m_channelPlots[key];

    graph->setData(times, vals, true);
    if (!times.isEmpty()) {
        graph->rescaleValueAxis(false, true);
        double yMin = plot->yAxis->range().lower;
        double yMax = plot->yAxis->range().upper;
        double margin = (yMax - yMin) * 0.05;
        if (margin < 1e-5) margin = 1.0;
        plot->yAxis->setRange(yMin - margin, yMax + margin);
    }
}

void WaveformPlotWidget::appendData(const ChannelKey &key, const QVector<double> &times, const QVector<double> &vals) {
    // 【关键】：如果这个图表滚出屏幕被销毁了，这里直接略过，坚决不进行图表计算，大幅节省 CPU！
    if (m_channelGraphs.contains(key)) { m_channelGraphs[key]->addData(times, vals); }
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
            // 【性能核爆点修复 1】：批量淘汰，避免疯狂的内存移位
            // 仅当老数据超出视口 20% 时（例如 10秒窗口，允许存留 12秒），才批量清理一次
            // 这将 O(N) 的内存搬运频率从每秒 20 次，断崖式降低到几秒才 1 次！
            double cleanupThreshold = xMin - (timeWindow * 0.2);
            if (!graph->data()->isEmpty() && graph->data()->constBegin()->key < cleanupThreshold) {
                graph->data()->removeBefore(xMin);
            }
            plottedPointCount += graph->data()->size();
            dataUpdated = true;
        }
    }

    if (dataUpdated) {
        double plotElapsedMs = plotTimer.nsecsElapsed() / 1000000.0;
        QElapsedTimer refreshTimer;
        refreshTimer.start();
        ++m_autoScaleFrameCounter;

        for (const ChannelKey &key: dirtyChannels) {
            QCPAxisRect *rect = m_channelAxisRects.value(key);
            QCustomPlot *plot = m_channelPlots.value(key);
            if (!rect || !plot) continue;

            bool isInitialDefaultRange = (qAbs(plot->yAxis->range().lower - (-100.0)) < 1e-5 &&
                                          qAbs(plot->yAxis->range().upper - 100.0) < 1e-5);

            // 【性能核爆点修复 2】：降低自适应频率，从 10 帧降为 60 帧（约 2.4 秒刷新一次极值）
            bool shouldAutoScale = autoScaleY && ((m_autoScaleFrameCounter % 60 == 0) || isInitialDefaultRange);

            if (shouldAutoScale && plot->yAxis->range().size() != 1.0) {
                QCPAxis *yAxis = rect->axis(QCPAxis::atLeft);
                auto dataContainer = m_channelGraphs[key]->data();
                if (dataContainer->isEmpty()) continue;

                // 【性能核爆点修复 3】：对于海量数据，使用抽样法估算极值，替代底层的全量死循环遍历
                if (dataContainer->size() > 5000) {
                    double yMin = 1e15, yMax = -1e15;
                    // 取 500 个样本点来估算包络，性能极大提升，且对波形极值足够精确
                    int step = qMax(1, dataContainer->size() / 500);
                    auto it = dataContainer->constBegin();
                    while (it < dataContainer->constEnd()) {
                        if (it->value < yMin) yMin = it->value;
                        if (it->value > yMax) yMax = it->value;
                        it += step;
                    }
                    double margin = (yMax - yMin) * 0.05;
                    if (margin < 1e-5) margin = 1.0;
                    yAxis->setRange(yMin - margin, yMax + margin);
                } else {
                    // 数据量小，直接用自带的精确缩放
                    yAxis->rescale(true);
                    double yMin = yAxis->range().lower;
                    double yMax = yAxis->range().upper;
                    double margin = (yMax - yMin) * 0.05;
                    if (margin < 1e-5) margin = 1.0;
                    yAxis->setRange(yMin - margin, yMax + margin);
                }
            }
        }

        double refreshElapsedMs = refreshTimer.nsecsElapsed() / 1000000.0;
        emit renderMetricsCalculated(plottedPointCount, plotElapsedMs, refreshElapsedMs);
    }
}

void WaveformPlotWidget::updateAllXAxes(double maxTime, double timeWindowSec, qint64 latestTimestampUs) {
    m_currentMaxTime = maxTime;
    m_currentTimeWindow = timeWindowSec;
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
    m_isPaused = paused;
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
