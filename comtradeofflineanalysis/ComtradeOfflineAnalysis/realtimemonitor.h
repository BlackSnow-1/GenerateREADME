#ifndef REALTIMEMONITOR_H
#define REALTIMEMONITOR_H

#include <QWidget>
#include <QQueue>
#include <QMutex>
#include <QTimer>
#include <QMap>
#include <QSet>
#include <QListWidget>
#include <QSplitter>
#include <QPushButton>
#include <QLabel>
#include <QStatusBar>
#include <QToolBar>
#include <QComboBox>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>

#include "WebsocketManager/websocketmanager.h"
#include "WebsocketManager/qcustomplot.h"

class RealTimeMonitor : public QWidget
{
    Q_OBJECT
public:
    explicit RealTimeMonitor(QWidget *parent = nullptr);
    ~RealTimeMonitor();

    void start();   // 启动连接与初始化

protected:
    void mouseMoveEvent(QMouseEvent *event) override;

private slots:
    void onConnected();
    void onDisconnected();
    void onDataReceived(const QString &message);
    void updatePlot();
    void onChannelSelectionChanged();
    void onSelectAll();
    void onDeselectAll();
    void toggleSidebar();
    void onPauseResume();
    void onTimeWindowChanged(int index);
    void onAutoScaleY();
    void onToggleLegend();
    void onAxisChanged(int channelId, int axisIndex);
    void onChannelDoubleClicked(QListWidgetItem *item);
    void onCustomContextMenu(const QPoint &pos);
    void onZoomInX();
    void onZoomOutX();
    void onZoomInY();
    void onZoomOutY();
    void onZoomReset();


private:
    // UI 组件
    QSplitter *m_splitter;
    QWidget *m_sidebar;
    QWidget *m_sidebarContent;
    QPushButton *m_toggleSidebarBtn;
    QListWidget *m_channelList;
    QCustomPlot *m_plot;
    QStatusBar *m_statusBar;
    QToolBar *m_toolBar;
    QLabel *m_connStatusLabel;
    QLabel *m_dataRateLabel;
    QLabel *m_channelCountLabel;
    QLabel *m_mousePosLabel;
    QAction *m_pauseAction;
    QAction *m_autoScaleAction;
    QAction *m_legendAction;
    QComboBox *m_timeWindowCombo;

    // WebSocket
    WebSocketManager *m_ws;

    // 通道信息
    struct ChannelInfo {
        int id;
        QString name;
        QString unit;
        double scale;
        double offset;
        double minValue;    // 当前缓存数据最小值
        double maxValue;    // 当前缓存数据最大值
    };
    QList<ChannelInfo> m_channels;
    QMap<int, int> m_channelIdToIndex;          // id -> 列表索引
    QMap<int, QCPGraph*> m_channelGraph;        // id -> 曲线对象
    QMap<int, QQueue<QPointF>> m_dataBuffer;    // id -> 数据点队列 (时间, 值)
    QSet<int> m_subscribedChannels;             // 当前订阅的通道ID
    QMap<int, int> m_channelAxis;               // id -> 0左轴, 1右轴, -1隐藏

    // 状态
    bool m_isConnected;
    double m_maxTime;                           // 所有通道最新时间最大值
    bool m_paused;                              // 是否暂停刷新绘图
    int m_timeWindowSeconds;                    // 当前时间窗口（秒），默认10
    bool m_autoScaleY;                          // 是否自动调整Y轴
    bool m_legendVisible;                       // 图例是否可见

    // 数据速率统计
    int m_pointsReceived;                       // 每秒收到的点数
    QTimer *m_rateTimer;

    // 定时器
    QTimer *m_plotTimer;

    // 互斥锁
    QMutex m_bufferMutex;

    // 辅助函数
    void setupUI();
    void setupToolBar();
    void requestChannelList();
    void subscribeChannels(const QSet<int> &channelIds);
    void clearAllData();
    void clearChannelData(int channelId);
    void removeChannelCurve(int channelId);
    void addChannelCurve(int channelId, const QString &name, int axis);
    void updateChannelListUI();
    void processWaveData(const QJsonObject &obj);
    void processChannelList(const QJsonObject &obj);
    void sendCommand(const QJsonObject &cmd);
    QColor getChannelColor(int channelId) const;
    void updateConnectionStatus(bool connected);
    void updateDataRate();
    void updateChannelCount();
    void updateMousePosition(const QPointF &pos);
    int guessAxisByChannelName(const QString &name) const;
    void adjustAxisRange(int axis);
    void updateMinMaxFromBuffer(int channelId);
};

#endif // REALTIMEMONITOR_H
