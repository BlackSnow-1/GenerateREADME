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
#include <QLineEdit>
#include <QSpinBox>
#include "mainwindow.h"
#include <QAction>

#include "WebsocketManager/websocketmanager.h"
#include "WebsocketManager/qcustomplot.h"
#include "WebsocketManager/debugmanagerdialog.h"
#include "Database/JudgmentNotificationManager.h"
#include "Database/databasemanager.h"

// 通道唯一标识：由 type + id 组合确定（V2.0 协议）
struct ChannelKey {
    QString type;  // "电流" / "电压" / "开关量"
    int id;        // 通道编号（在同一 type 下唯一）

    bool operator<(const ChannelKey &other) const {
        if (type != other.type) return type < other.type;
        return id < other.id;
    }
    bool operator==(const ChannelKey &other) const {
        return type == other.type && id == other.id;
    }
};

// ChannelKey 的 qHash 特化（用于 QSet）
inline uint qHash(const ChannelKey &key, uint seed = 0) {
    return qHash(key.type, seed) ^ static_cast<uint>(key.id);
}

// ChannelKey 序列化（用于 QDataStream，QListWidgetItem UserRole）
inline QDataStream& operator<<(QDataStream &out, const ChannelKey &key) {
    out << key.type << key.id;
    return out;
}
inline QDataStream& operator>>(QDataStream &in, ChannelKey &key) {
    in >> key.type >> key.id;
    return in;
}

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
// 数据类型：采样值或有效值
enum class DataDisplayMode {
    SampleValue,  // 采样值（默认）
    RmsValue      // 有效值
};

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
        ChannelKey key;     // 通道唯一标识
        int displayId;      // 显示用 ID（同 type 下的序号，从 0 开始）
        QString name;
        QString unit;
        bool isDigital;
    };
    QList<ChannelInfoSimple> getChannelList() const;
    bool isWebSocketConnected() const;
    void sendDebugCommand(const QString &json);
    bool isLongRecordEnabled() const { return m_longRecordEnabled; }
    void setLongRecordEnabled(bool enabled);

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
    void onDataTypeChanged(int index);
    void onConnectButtonClicked();
    void onDisconnectButtonClicked();
    void onConnectionConfigChanged();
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
    QComboBox *m_dataTypeCombo;  // 数据类型下拉框：采样值 / 有效值
    QLineEdit *m_wsIpEdit;
    QSpinBox *m_wsPortSpin;
    QPushButton *m_connectButton;
    QPushButton *m_disconnectButton;
    QTimer *m_connectionRestartTimer;

    // 数据类型切换
    DataDisplayMode m_dataDisplayMode = DataDisplayMode::SampleValue;

    // WebSocket
    WebSocketManager *m_ws;
    JudgmentNotificationManager *m_judgmentNotifier;

    // 通道信息（V2.0: ChannelKey 唯一标识）
    struct ChannelInfo {
        ChannelKey key;         // 唯一标识（type + id）
        int displayId;          // 显示用 ID（同 type 下的序号）
        QString name;           // 通道名称
        QString unit;           // 单位
        bool isDigital;         // 是否为开关量
    };
    QList<ChannelInfo> m_channels;
    QMap<ChannelKey, int> m_channelKeyToIndex;        // ChannelKey -> 列表索引
    QMap<ChannelKey, QCPGraph*> m_channelGraphs;      // ChannelKey -> 曲线对象
    QMap<ChannelKey, QQueue<QPointF>> m_dataBuffer;   // ChannelKey -> 数据点队列（采样值）

    // RMS 有效值数据缓冲（与采样值完全对称）
    QMap<ChannelKey, QQueue<QPointF>> m_rmsDataBuffer; // ChannelKey -> RMS 数据点队列
    QMap<ChannelKey, double> m_rmsMaxTime;             // 各通道 RMS 数据的最大时间（纳秒）
    QSet<ChannelKey> m_subscribedChannels;             // 当前订阅的通道集合
    QSet<ChannelKey> m_pausedChannels;                // 单个通道暂停刷新的通道集合

    // 子图管理（独立 QCustomPlot）
    QMap<ChannelKey, QCustomPlot*> m_channelPlots;     // ChannelKey -> 独立的 QCustomPlot 控件
    QMap<ChannelKey, QCPAxisRect*> m_channelAxisRects; // ChannelKey -> axisRect（用于同步 X 轴）

    double m_maxTime;
    bool m_isConnected;
    bool m_paused;
    bool m_isConnecting;
    bool m_manualDisconnect;
    bool m_connectionConfigReady;
    int m_timeWindowSeconds;
    bool m_autoScaleY;
    bool m_legendVisible;
    bool m_longRecordEnabled;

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
    void loadConnectionSettings();
    void saveConnectionSettings() const;
    QString buildWebSocketUrl() const;
    void connectToConfiguredServer();
    void disconnectFromServer();
    void cleanupWebSocket();
    void scheduleReconnectToConfiguredServer();
    void updateConnectionControls(bool connected);
    void requestChannelList();
    void subscribeChannels(const QSet<ChannelKey> &channelKeys);
    void clearAllData();
    void rebuildSubplots();
    void clearAllSubplots();
    void updateAllXAxes();
    void processHandshakeAck(const QJsonObject &obj);
    void processChannelList(const QJsonObject &obj);
    void processSample(const QJsonObject &obj);
    void processRms(const QJsonObject &obj);
    void sendLongRecordConfig();
    void sendCommand(const QJsonObject &cmd);
    qint64 getCurrentTimeNs();
    QColor getChannelColor(const ChannelKey &key) const;
    void updateConnectionStatus(bool connected);
    void updateDataRate();
    void updateChannelCount();
    int guessDigitalFromName(const QString &name) const;
    // 根据时间窗口获取刻度间隔（秒）
    static double getTickStepForWindow(double timeWindowSec);
    // 从 Item 的 UserRole 反序列化 ChannelKey
    static ChannelKey itemDataToChannelKey(const QVariant &data);
    static QVariant channelKeyToItemData(const ChannelKey &key);
};

#endif // REALTIMEMONITOR_H
