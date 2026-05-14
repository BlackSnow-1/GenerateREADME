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
#include "Database/JudgmentNotificationManager.h"
#include "Database/databasemanager.h"

// 专业时间刻度生成器：根据时间窗口动态调整显示格式
// - 0-5秒：显示 ss.mmm（秒.毫秒）
// - 5秒-1分钟：显示 mm:ss（分:秒）
// - 1-10分钟：显示 HH:mm:ss（时:分:秒）
// - 10分钟以上：显示 HH:mm
class ProfessionalTimeTicker : public QCPAxisTicker
{
public:
    void setTimeWindowSeconds(double seconds) { m_timeWindowSec = seconds; }

    QString getTickLabel(double tick, const QLocale &locale, QChar formatChar, int precision) override
    {
        Q_UNUSED(locale);
        Q_UNUSED(formatChar);
        Q_UNUSED(precision);

        // tick 是纳秒，转换为秒
        double seconds = tick / 1e9;

        // 根据时间窗口选择格式
        if (m_timeWindowSec <= 5.0) {
            // 5秒内：ss.mmm 格式（显示到毫秒）
            int s = static_cast<int>(seconds);
            int ms = static_cast<int>((seconds - s) * 1000);
            return QString("%1.%2")
                .arg(s, 2, 10, QChar('0'))
                .arg(ms, 3, 10, QChar('0'));
        } else if (m_timeWindowSec <= 60.0) {
            // 1分钟内：mm:ss 格式
            int totalSec = static_cast<int>(seconds);
            int min = totalSec / 60;
            int sec = totalSec % 60;
            return QString("%1:%2")
                .arg(min, 2, 10, QChar('0'))
                .arg(sec, 2, 10, QChar('0'));
        } else if (m_timeWindowSec <= 600.0) {
            // 10分钟内：HH:mm:ss 格式
            int totalSec = static_cast<int>(seconds);
            int hour = totalSec / 3600;
            int min = (totalSec % 3600) / 60;
            int sec = totalSec % 60;
            return QString("%1:%2:%3")
                .arg(hour, 2, 10, QChar('0'))
                .arg(min, 2, 10, QChar('0'))
                .arg(sec, 2, 10, QChar('0'));
        } else {
            // 10分钟以上：HH:mm 格式
            int totalSec = static_cast<int>(seconds);
            int hour = totalSec / 3600;
            int min = (totalSec % 3600) / 60;
            return QString("%1:%2")
                .arg(hour, 2, 10, QChar('0'))
                .arg(min, 2, 10, QChar('0'));
        }
    }

    // 设置刻度间隔（秒），用于控制刻度密度
    void setTickStepSeconds(double stepSec) { m_tickStepSec = stepSec; }

protected:
    // 重写此方法来控制刻度生成
    double getTickStep(const QCPRange &range) override
    {
        // 如果设置了固定步长，使用固定步长
        if (m_tickStepSec > 0) {
            return m_tickStepSec * 1e9;  // 转换为纳秒
        }
        // 否则使用默认计算
        return QCPAxisTicker::getTickStep(range);
    }

private:
    double m_timeWindowSec = 10.0;  // 默认10秒
    double m_tickStepSec = 0;       // 刻度间隔（秒），0表示使用自动计算
};

// 根据采样率返回专业的线宽
// 64Hz: 2px, 128Hz: 2px, 256Hz: 1.5px, 512Hz: 1.5px, 1024Hz: 1px
inline double getProfessionalLineWidth(int sampleRate)
{
    if (sampleRate <= 128) return 2.0;
    else if (sampleRate <= 256) return 1.5;
    else return 1.0;
}
class RealTimeMonitor : public QWidget
{
    Q_OBJECT
public:
    explicit RealTimeMonitor(QWidget *parent = nullptr);
    ~RealTimeMonitor();

    void start();
    // 获取 WebSocketManager，供其他模块发送通知
    WebSocketManager* getWebSocketManager() const { return m_ws; }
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
    JudgmentNotificationManager *m_judgmentNotifier;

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
    // 根据时间窗口获取刻度间隔（秒）
    static double getTickStepForWindow(double timeWindowSec);
};

#endif // REALTIMEMONITOR_H
