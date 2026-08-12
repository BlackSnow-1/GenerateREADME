#ifndef DEBUGMANAGERDIALOG_H
#define DEBUGMANAGERDIALOG_H

#include <QDialog>
#include <QListWidget>
#include <QSpinBox>
#include <QComboBox>
#include <QLineEdit>
#include <QRadioButton>
#include <QPushButton>
#include <QLabel>
#include <QButtonGroup>
#include <QCheckBox>

class RealTimeMonitor;

class DebugManagerDialog : public QDialog
{
    Q_OBJECT
public:
    enum Page {
        ManualRecordingPage = 0,
        TimeCalibrationPage = 1,
        RecordingServicePage = 2
    };

    explicit DebugManagerDialog(RealTimeMonitor *monitor, QWidget *parent = nullptr);
    ~DebugManagerDialog();
    void setCurrentPage(Page page);
    void setSinglePage(Page page);

private slots:
    void onStartRecording();
    void onStopRecording();
    void onApplyTimeSync();
    void onSyncNow();
    void onLongRecordToggled(bool checked);
    void onRecordingComplete(const QString &recordingId, const QString &filePath);
    void onWebSocketError(const QString &error);

private:
    void setupUI();
    void loadChannelList();
    void logAction(const QString &action, const QString &detail = QString());
    void sendCommand(const QJsonObject &cmd);

    RealTimeMonitor *m_monitor;
    QTabWidget *m_tabWidget{};

    // 手动录波页
    QListWidget *m_channelList{};
    QSpinBox *m_durationSpin{};
    QSpinBox *m_preTriggerSpin{};
    QPushButton *m_startBtn{};
    QPushButton *m_stopBtn{};
    QLabel *m_statusLabel{};
    bool m_recordingActive;

    // 校时管理页
    QButtonGroup *m_timeSourceGroup{};
    QRadioButton *m_gpsRadio{};
    QRadioButton *m_ntpRadio{};
    QComboBox *m_gpsModeCombo{};
    QLineEdit *m_ntpServerEdit{};
    QLineEdit *m_ntpPortEdit{};
    QPushButton *m_applyConfigBtn{};
    QPushButton *m_syncNowBtn{};
    QCheckBox *m_longRecordCheckBox{};
};

#endif // DEBUGMANAGERDIALOG_H
