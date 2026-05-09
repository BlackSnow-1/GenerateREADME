#ifndef REALTIMEMONITOR_H
#define REALTIMEMONITOR_H

#include <QWidget>
#include <QQueue>
#include <QMutex>
#include <QTimer>
#include <QMap>
#include <QSet>
#include <QListWidget>
#include <QScrollArea>
#include <QPushButton>
#include <QLabel>
#include <QStatusBar>
#include <QToolBar>
#include <QComboBox>
#include "mainwindow.h"
#include <QAction>

#include "WebsocketManager/websocketmanager.h"
#include "WebsocketManager/qcustomplot.h"
#include "WebsocketManager/debugmanagerdialog.h"

// 自定义刻度生成器：显示9位纳秒整数，前导0
class NanoSecondTicker : public QCPAxisTicker
{
public:
    QString getTickLabel(double tick, const QLocale &locale, QChar formatChar, int precision) override
    {
        Q_UNUSED(locale);
        Q_UNUSED(formatChar);
        Q_UNUSED(precision);
        // 格式化为9位整数，前导0
        return QString("%1").arg(static_cast<qint64>(tick), 9, 10, QChar('0'));
    }
};
class RealTimeMonitor : public QWidget
{
    Q_OBJECT
public:
    explicit RealTimeMonitor(QWidget *parent = nullptr);
    ~RealTimeMonitor();

    void start();
    // 调试管理接口
    struct ChannelInfoSimple {
        int id;
        QString name;
        QString unit;
        bool isDigital;
    };
    QList<ChannelInfoSimple> getChannelList() const;
    bool isWebSocketConnected() const;
    void sendDebugCommand(const QString &json);

signals:
    void recordingComplete(const QString &recordingId, const QString &filePath);
    void webSocketError(const QString &error);
    void openRecordingFileRequested(const QString &cfgPath);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private slots:
    void onConnected();
    void onDisconnected();
    void onDataReceived(const QString &message);
    void updatePlots();
    void onChannelCheckStateChanged(QListWidgetItem *item);
    void onSelectAll();
    void onDeselectAll();
    void onPauseResume();
    void onTimeWindowChanged(int index);
    void onSampleRateChanged(int index);
    void onAutoScaleY();
    void onToggleLegend();
    void onOpenRecordingFileRequested(const QString &cfgPath);
    void onPlottableClick(QCPAbstractPlottable *plottable, int dataIndex, QMouseEvent *event);

private:
    // UI 组件
    QScrollArea *m_scrollArea;
    QWidget *m_scrollWidget;
    QVBoxLayout *m_scrollLayout;
    QToolBar *m_toolBar;
    QStatusBar *m_statusBar;
    QListWidget *m_channelList;
    QPushButton *m_selectAllBtn;
    QPushButton *m_deselectAllBtn;
    QLabel *m_connStatusLabel;
    QLabel *m_dataRateLabel;
    QLabel *m_channelCountLabel;
    QLabel *m_mousePosLabel;
    QAction *m_pauseAction;
    QAction *m_autoScaleAction;
//    QAction *m_legendAction;
    QComboBox *m_timeWindowCombo;
    QComboBox *m_sampleRateCombo;

    // WebSocket
    WebSocketManager *m_ws;

    // 通道信息
    struct ChannelInfo {
        int id;
        QString name;
        QString unit;
        bool isDigital;
    };
    QList<ChannelInfo> m_channels;
    QMap<int, int> m_channelIdToIndex;
    QMap<int, QCPGraph*> m_channelGraphs;        // id -> 曲线对象
    QMap<int, QQueue<QPointF>> m_dataBuffer;     // id -> 数据点队列
    QSet<int> m_subscribedChannels;              // 当前订阅的通道ID
    QSet<int> m_pausedChannels;                   // 单个通道暂停刷新的通道ID集合

    // 子图管理（独立 QCustomPlot）
    QMap<int, QCustomPlot*> m_channelPlots;      // id -> 独立的 QCustomPlot 控件
    QMap<int, QCPAxisRect*> m_channelAxisRects;  // id -> axisRect（用于同步 X 轴）

    double m_maxTime;
    bool m_isConnected;
    bool m_paused;
    int m_timeWindowSeconds;
    bool m_autoScaleY;
    bool m_legendVisible;

    // 协议相关
    int m_seq;                    // 消息序号
    int m_sampleRate;             // 采样率（点/秒）
    QString m_serverId;           // 服务端ID
    qint64 m_baseTimeNs;          // 基准时间（用于X轴显示）

    // 数据速率统计
    int m_pointsReceived;
    QTimer *m_rateTimer;
    QTimer *m_plotTimer;

    QMutex m_bufferMutex;

    // 辅助函数
    void setupUI();
    void setupToolBar();
    void setupChannelListPlaceholder();
    void requestChannelList();
    void subscribeChannels(const QSet<int> &channelIds);
    void clearAllData();
    void rebuildSubplots();
    void clearAllSubplots();
    void updateAllXAxes();
    void processHandshakeAck(const QJsonObject &obj);
    void processChannelList(const QJsonObject &obj);
    void processSample(const QJsonObject &obj);
    void sendCommand(const QJsonObject &cmd);
    qint64 getCurrentTimeNs();
    QColor getChannelColor(int channelId) const;
    void updateConnectionStatus(bool connected);
    void updateDataRate();
    void updateChannelCount();
    int guessDigitalFromName(const QString &name) const;
};

#endif // REALTIMEMONITOR_H
