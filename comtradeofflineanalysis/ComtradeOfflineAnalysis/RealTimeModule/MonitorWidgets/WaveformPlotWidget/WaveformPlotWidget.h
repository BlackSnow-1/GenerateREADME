#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QMap>
#include <QSet>
#include <QLabel>
#include <QScrollBar>

#include "RealTimeModule/ChannelKey.h"
#include "RealTimeModule/RealTimeDataClient.h"
#include "RealTimeModule/Utils/OffscreenRenderManager.h"
#include "../WebsocketManager/qcustomplot.h"

class WaveformPlotWidget : public QWidget {
    Q_OBJECT
public:
    explicit WaveformPlotWidget(QWidget *parent = nullptr);
    ~WaveformPlotWidget() override;

    // 核心改进：生成轻量级占位符布局
    void updateLayout(const QList<ChannelInfo>& allChannels,
                      const QSet<ChannelKey>& subscribed,
                      int sampleRate, double timeWindow, bool isPaused);

    void clearAllSubplots();
    void clearData();

    void setInitialData(const ChannelKey& key, const QVector<double>& times, const QVector<double>& vals);
    void appendData(const ChannelKey& key, const QVector<double>& times, const QVector<double>& vals);

    void updatePlots(const QSet<ChannelKey>& dirtyChannels, double xMin, double timeWindow, bool autoScaleY);
    void updateAllXAxes(double maxTime, double timeWindowSec, qint64 latestTimestampUs);
    void setInteractions(bool paused);
    [[nodiscard]] bool hasPlot(const ChannelKey& key) const;

signals:
    void mouseHovered(qint64 timestampUs, double value);
    void renderMetricsCalculated(int plottedPoints, double plotMs, double refreshMs);
    void plotBecameVisible(const ChannelKey &key); // 当图表滚入屏幕时，向父组件索要历史数据
    void visibleChannelsChanged(const QSet<ChannelKey>& visibleKeys);// 👇 【新增】：通知外部当前视口及缓冲区内需要预加载的通道

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onPlottableClick(QCPAbstractPlottable *plottable, int dataIndex, QMouseEvent *event);

    // 【核心懒加载】：检查哪些图表滚入了屏幕，哪些滚出了屏幕
    void updateVisiblePlots();

    void onScrollValueChanged(int value);
    void performDelayedViewportCheck(); // 实际执行懒加载计算的函数

private:
    void createPlotForKey(const ChannelKey &key, QWidget *parentDummy);
    void destroyPlotForKey(const ChannelKey &key);
    void batchReplotVisiblePlots();

private:

    QTimer *m_scrollDebounceTimer; // 图像渲染定时器
    QTimer *m_renderBatchTimer; // 专属的批量渲染定时器

    QScrollArea *m_scrollArea;
    QWidget *m_scrollWidget;
    QVBoxLayout *m_scrollLayout;

    // 数据模型与状态记录
    QList<ChannelKey> m_sortedKeys;
    QMap<ChannelKey, ChannelInfo> m_channelInfoMap;
    int m_currentSampleRate = 256;
    double m_currentTimeWindow = 10.0;
    double m_currentMaxTime = 0.0;
    bool m_isPaused = false;

    // 【新增】：占位符映射表 (轻量级空盒子)
    QMap<ChannelKey, QWidget*> m_dummyWidgets;

    // --- QCustomPlot 核心组件 ---
    QMap<ChannelKey, QCustomPlot *> m_channelPlots;
    QMap<ChannelKey, QCPAxisRect *> m_channelAxisRects;
    QMap<ChannelKey, QCPGraph *> m_channelGraphs;

    OffscreenRenderManager *m_renderManager{};         // 离屏渲染包工头
    QMap<ChannelKey, QCPItemPixmap *> m_channelPixmaps; // 承载后台画好的图像

    QSet<ChannelKey> m_pausedChannels;
    QSet<ChannelKey> m_lastVisibleKeys;    // 👇 【新增】：记录上一次发出的可见列表，防止重复发送相同数据

    int m_autoScaleFrameCounter = 0;
    qint64 m_latestTimestampUs = 0;

    static QColor getChannelColor(const ChannelKey &key);
    static double getTickStepForWindow(double timeWindowSec);
};