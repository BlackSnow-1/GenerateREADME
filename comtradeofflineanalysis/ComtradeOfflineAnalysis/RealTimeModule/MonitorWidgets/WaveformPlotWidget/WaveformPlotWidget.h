#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QMap>
#include <QSet>
#include <QLabel>

#include "RealTimeModule/ChannelKey.h"
#include "RealTimeModule/RealTimeDataClient.h" // 需要用到 ChannelInfo
#include "../WebsocketManager/qcustomplot.h"

class WaveformPlotWidget : public QWidget {
    Q_OBJECT
public:
    explicit WaveformPlotWidget(QWidget *parent = nullptr);
    ~WaveformPlotWidget() override;

    // 重新构建所有子图（传入通道信息字典以生成 Y 轴标题）
    void updateLayout(const QList<ChannelInfo>& allChannels,
                          const QSet<ChannelKey>& subscribed,
                          int sampleRate, double timeWindow, bool isPaused);
                       
    // 清空绘图区域
    void clearAllSubplots();
    void clearData();

    // 初始状态下直接设定全量数据（用于切换通道、暂停恢复时的回填）
    void setInitialData(const ChannelKey& key, const QVector<double>& times, const QVector<double>& vals);
    
    // 增量追加数据（用于定时接收波形）
    void appendData(const ChannelKey& key, const QVector<double>& times, const QVector<double>& vals);

    // 触发图表重新绘制并自适应量程，清理超出窗口的数据
    void updatePlots(const QSet<ChannelKey>& dirtyChannels, double xMin, double timeWindow, bool autoScaleY);
    
    // 统一更新 X 轴范围
    void updateAllXAxes(double maxTime, double timeWindowSec, qint64 latestTimestampUs);

    // 设置交互状态（暂停/播放）
    void setInteractions(bool paused);
    [[nodiscard]] bool hasPlot(const ChannelKey& key) const;

signals:
    // 将鼠标悬停状态抛给外部修改状态栏
    void mouseHovered(qint64 timestampUs, double value);
    // 抛出绘制耗时，供统计面板使用
    void renderMetricsCalculated(int plottedPoints, double plotMs, double refreshMs);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onPlottableClick(QCPAbstractPlottable *plottable, int dataIndex, QMouseEvent *event);

private:
    QScrollArea *m_scrollArea;
    QWidget *m_scrollWidget;
    QVBoxLayout *m_scrollLayout;
    
    QMap<ChannelKey, QCustomPlot *> m_channelPlots;
    QMap<ChannelKey, QCPAxisRect *> m_channelAxisRects;
    QMap<ChannelKey, QCPGraph *> m_channelGraphs;
    QSet<ChannelKey> m_pausedChannels;

    int m_autoScaleFrameCounter = 0;
    qint64 m_latestTimestampUs = 0;

    static QColor getChannelColor(const ChannelKey &key);
    static double getTickStepForWindow(double timeWindowSec);
};