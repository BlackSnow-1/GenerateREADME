#include "debugmanagerdialog.h"
#include "../RealTimeModule/realtimemonitor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QCoreApplication>
#include <QDebug>
#include <QDataStream>
#include <QIcon>
#include <QTabBar>

DebugManagerDialog::DebugManagerDialog(RealTimeMonitor *monitor, QWidget *parent)
    : QDialog(parent)
    , m_monitor(monitor)
    , m_recordingActive(false)
{
    setupUI();
    loadChannelList();
    connect(m_monitor, &RealTimeMonitor::recordingComplete, this, &DebugManagerDialog::onRecordingComplete);
}

DebugManagerDialog::~DebugManagerDialog()
{
}

void DebugManagerDialog::setCurrentPage(Page page)
{
    if (!m_tabWidget)
        return;

    m_tabWidget->setCurrentIndex(static_cast<int>(page));
}

void DebugManagerDialog::setSinglePage(Page page)
{
    if (!m_tabWidget)
        return;

    setCurrentPage(page);

    switch (page) {
    case ManualRecordingPage:
        setWindowTitle("手动录波");
        setWindowIcon(QIcon(":/res/Icon/ASet.ico"));
        break;
    case TimeCalibrationPage:
        setWindowTitle("校时管理");
        setWindowIcon(QIcon(":/res/Icon/T0.ico"));
        break;
    case RecordingServicePage:
        setWindowTitle("录波服务参数");
        setWindowIcon(QIcon(":/res/Icon/Setting.ico"));
        break;
    }

    m_tabWidget->tabBar()->hide();
}

void DebugManagerDialog::setupUI()
{
    setWindowTitle("运行维护");
    setWindowIcon(QIcon(":/res/Icon/ASet.ico"));
    resize(600, 500);

    m_tabWidget = new QTabWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_tabWidget);
    setLayout(mainLayout);

    // ========== 手动录波页 ==========
    QWidget *recordTab = new QWidget();
    QVBoxLayout *recordLayout = new QVBoxLayout(recordTab);

    // 通道选择
    QGroupBox *channelGroup = new QGroupBox("录波通道");
    QVBoxLayout *channelLayout = new QVBoxLayout(channelGroup);
    m_channelList = new QListWidget();
    m_channelList->setSelectionMode(QAbstractItemView::MultiSelection);
    channelLayout->addWidget(m_channelList);
    recordLayout->addWidget(channelGroup);

    // 录波参数
    QGroupBox *paramGroup = new QGroupBox("录波参数");
    QFormLayout *paramLayout = new QFormLayout(paramGroup);
    m_durationSpin = new QSpinBox();
    m_durationSpin->setRange(1, 3600);
    m_durationSpin->setSuffix(" 秒");
    m_durationSpin->setValue(60);
    paramLayout->addRow("录波时长:", m_durationSpin);

    m_preTriggerSpin = new QSpinBox();
    m_preTriggerSpin->setRange(0, 10000);
    m_preTriggerSpin->setSuffix(" 毫秒");
    m_preTriggerSpin->setValue(0);
    paramLayout->addRow("预触发时间:", m_preTriggerSpin);

    recordLayout->addWidget(paramGroup);

    // 状态和按钮
    QHBoxLayout *btnLayout = new QHBoxLayout();
    m_startBtn = new QPushButton("开始录波");
    m_stopBtn = new QPushButton("停止录波");
    m_stopBtn->setEnabled(false);
    connect(m_startBtn, &QPushButton::clicked, this, &DebugManagerDialog::onStartRecording);
    connect(m_stopBtn, &QPushButton::clicked, this, &DebugManagerDialog::onStopRecording);
    btnLayout->addWidget(m_startBtn);
    btnLayout->addWidget(m_stopBtn);
    btnLayout->addStretch();
    recordLayout->addLayout(btnLayout);

    m_statusLabel = new QLabel("就绪");
    recordLayout->addWidget(m_statusLabel);
    recordLayout->addStretch();

    m_tabWidget->addTab(recordTab, "手动录波");

    // ========== 校时管理页 ==========
    QWidget *timeTab = new QWidget();
    QVBoxLayout *timeLayout = new QVBoxLayout(timeTab);

    // 校时源选择
    QGroupBox *sourceGroup = new QGroupBox("校时源");
    QVBoxLayout *sourceLayout = new QVBoxLayout(sourceGroup);
    m_timeSourceGroup = new QButtonGroup(this);
    m_gpsRadio = new QRadioButton("GPS/IRIG-B");
    m_ntpRadio = new QRadioButton("NTP/SNTP");
    m_gpsRadio->setChecked(true);
    m_timeSourceGroup->addButton(m_gpsRadio, 0);
    m_timeSourceGroup->addButton(m_ntpRadio, 1);
    sourceLayout->addWidget(m_gpsRadio);
    sourceLayout->addWidget(m_ntpRadio);
    timeLayout->addWidget(sourceGroup);

    // GPS 配置
    QGroupBox *gpsGroup = new QGroupBox("GPS 配置");
    QFormLayout *gpsLayout = new QFormLayout(gpsGroup);
    m_gpsModeCombo = new QComboBox();
    m_gpsModeCombo->addItems({"IRIG-B", "PPS", "GPS串口"});
    gpsLayout->addRow("GPS 模式:", m_gpsModeCombo);
    timeLayout->addWidget(gpsGroup);

    // NTP 配置
    QGroupBox *ntpGroup = new QGroupBox("NTP 配置");
    QFormLayout *ntpLayout = new QFormLayout(ntpGroup);
    m_ntpServerEdit = new QLineEdit();
    m_ntpServerEdit->setPlaceholderText("例如: pool.ntp.org 或 192.168.1.100");
    ntpLayout->addRow("NTP 服务器:", m_ntpServerEdit);
    m_ntpPortEdit = new QLineEdit();
    m_ntpPortEdit->setText("123");
    ntpLayout->addRow("端口:", m_ntpPortEdit);
    timeLayout->addWidget(ntpGroup);

    // 按钮
    QHBoxLayout *timeBtnLayout = new QHBoxLayout();
    m_applyConfigBtn = new QPushButton("应用配置");
    m_syncNowBtn = new QPushButton("立即校时");
    connect(m_applyConfigBtn, &QPushButton::clicked, this, &DebugManagerDialog::onApplyTimeSync);
    connect(m_syncNowBtn, &QPushButton::clicked, this, &DebugManagerDialog::onSyncNow);
    timeBtnLayout->addWidget(m_applyConfigBtn);
    timeBtnLayout->addWidget(m_syncNowBtn);
    timeBtnLayout->addStretch();
    timeLayout->addLayout(timeBtnLayout);
    timeLayout->addStretch();

    m_tabWidget->addTab(timeTab, "校时管理");

    // 根据校时源启用/禁用相应控件
    connect(m_gpsRadio, &QRadioButton::toggled, [this](bool checked) {
        m_gpsModeCombo->setEnabled(checked);
        m_ntpServerEdit->setEnabled(!checked);
        m_ntpPortEdit->setEnabled(!checked);
    });
    m_gpsRadio->toggle(); // 初始状态

    // ========== 录波服务参数页 ==========
    QWidget *serverTab = new QWidget();
    QVBoxLayout *serverLayout = new QVBoxLayout(serverTab);

    QGroupBox *recordConfigGroup = new QGroupBox("录波功能");
    QVBoxLayout *recordConfigLayout = new QVBoxLayout(recordConfigGroup);
    m_longRecordCheckBox = new QCheckBox("启用长态录波功能");

    // TODO : 修改为发送信号来修改状态
    m_longRecordCheckBox->setChecked(m_monitor ? m_monitor->getLongRecordEnabled() : true);


    m_longRecordCheckBox->setToolTip("连接握手成功后会把该开关状态发送给服务端");
    connect(m_longRecordCheckBox, &QCheckBox::toggled,
            this, &DebugManagerDialog::onLongRecordToggled);
    recordConfigLayout->addWidget(m_longRecordCheckBox);
    serverLayout->addWidget(recordConfigGroup);
    serverLayout->addStretch();

    m_tabWidget->addTab(serverTab, "录波服务参数");
}

void DebugManagerDialog::loadChannelList()
{
    if (!m_monitor) return;
    auto channels = m_monitor->getChannelList();
    m_channelList->clear();
    for (const auto &ch : channels) {
        // 显示格式：displayId - 通道名称 [type]
        QString text = QString("%1 - %2 [%3]").arg(ch.displayId).arg(ch.name).arg(ch.key.type);
        if (!ch.unit.isEmpty()) text += QString(" (%1)").arg(ch.unit);
        QListWidgetItem *item = new QListWidgetItem(text);
        // 将 ChannelKey 序列化到 UserRole
        QByteArray ba;
        QDataStream out(&ba, QIODevice::WriteOnly);
        out << ch.key;
        item->setData(Qt::UserRole, ba);
        item->setSelected(true); // 默认全选
        m_channelList->addItem(item);
    }
}

void DebugManagerDialog::logAction(const QString &action, const QString &detail)
{
    QString logPath = QCoreApplication::applicationDirPath() + "/DebugLog.txt";
    QFile file(logPath);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz")
            << " | " << action;
        if (!detail.isEmpty())
            out << " | " << detail;
        out << "\n";
        file.close();
    }
}

void DebugManagerDialog::sendCommand(const QJsonObject &cmd)
{
    if (!m_monitor || !m_monitor->isWebSocketConnected()) {
        QMessageBox::warning(this, "错误", "WebSocket 未连接，无法发送命令");
        return;
    }
    QJsonDocument doc(cmd);
    m_monitor->sendDebugCommand(doc.toJson(QJsonDocument::Compact));
    logAction("发送命令", doc.toJson(QJsonDocument::Compact));
}

void DebugManagerDialog::onStartRecording()
{
    // 获取选中的通道（V2.0: 使用 ChannelKey type+id）
    QList<QPair<QString, int>> selectedChannels;
    for (int i = 0; i < m_channelList->count(); ++i) {
        QListWidgetItem *item = m_channelList->item(i);
        if (item->isSelected()) {
            // 从 UserRole 反序列化 ChannelKey
            QByteArray ba = item->data(Qt::UserRole).toByteArray();
            QDataStream in(&ba, QIODevice::ReadOnly);
            ChannelKey key;
            in >> key;
            selectedChannels.append(qMakePair(key.type, key.id));
        }
    }
    if (selectedChannels.isEmpty()) {
        QMessageBox::warning(this, "提示", "请至少选择一个录波通道");
        return;
    }

    // 构建命令（V2.0: channels 数组包含 {type, id} 对象）
    QJsonObject cmd;
    cmd["cmd"] = "start_recording";
    QJsonArray channelsArray;
    for (const auto &ch : selectedChannels) {
        QJsonObject chObj;
        chObj["type"] = ch.first;
        chObj["id"] = ch.second;
        channelsArray.append(chObj);
    }
    cmd["channels"] = channelsArray;
    cmd["duration"] = m_durationSpin->value();
    cmd["pre_trigger"] = m_preTriggerSpin->value(); // 毫秒

    sendCommand(cmd);

    m_recordingActive = true;
    m_startBtn->setEnabled(false);
    m_stopBtn->setEnabled(true);
    m_statusLabel->setText("录波中...");
    logAction("手动录波开始", QString("时长=%1秒, 预触发=%2ms, 通道数=%3")
              .arg(m_durationSpin->value()).arg(m_preTriggerSpin->value()).arg(selectedChannels.size()));
}

void DebugManagerDialog::onStopRecording()
{
    QJsonObject cmd;
    cmd["cmd"] = "stop_recording";
    sendCommand(cmd);

    m_recordingActive = false;
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_statusLabel->setText("已停止");
    logAction("手动停止录波");
}

void DebugManagerDialog::onApplyTimeSync()
{
    QJsonObject cmd;
    cmd["cmd"] = "time_sync_config";
    if (m_gpsRadio->isChecked()) {
        cmd["gps_mode"] = m_gpsModeCombo->currentText();
    } else {
        cmd["ntp_server"] = m_ntpServerEdit->text();
        bool ok;
        int port = m_ntpPortEdit->text().toInt(&ok);
        if (ok && port > 0) cmd["ntp_port"] = port;
    }
    sendCommand(cmd);
    logAction("应用校时配置", m_gpsRadio->isChecked() ? "GPS" : "NTP");
}

void DebugManagerDialog::onSyncNow()
{
    QJsonObject cmd;
    cmd["cmd"] = "time_sync_now";
    sendCommand(cmd);
    logAction("立即校时");
}

void DebugManagerDialog::onLongRecordToggled(bool checked)
{
    if (m_monitor) {
        m_monitor->setLongRecordEnabled(checked);
    }
    logAction("长态录波配置", checked ? "启用" : "不启用");
}

void DebugManagerDialog::onRecordingComplete(const QString &recordingId, const QString &filePath)
{
    m_recordingActive = false;
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_statusLabel->setText("录波完成");

    QMessageBox::StandardButton reply = QMessageBox::information(
        this, "录波完成",
        QString("录波已完成\n文件: %1\n是否打开分析？").arg(filePath),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        // 通知 RealTimeMonitor 打开文件（通过信号）
        emit m_monitor->openRecordingFileRequested(filePath);
    }
    logAction("录波完成", filePath);
}

void DebugManagerDialog::onWebSocketError(const QString &error)
{
    logAction("WebSocket 错误", error);
}
