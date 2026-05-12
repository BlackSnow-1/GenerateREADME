#include "systemconfigwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QDebug>
#include <QFileDialog>
#include "../Config/configmodel.h"
#include <QStandardPaths>
#include <QUuid>
#include <QApplication>
#include <QDir>

SystemConfigWidget::SystemConfigWidget(QWidget *parent)
    : QWidget(parent)
{
    qDebug() << "SystemConfigWidget constructor started";
    m_configModel = new ConfigModel(this);
    setupUI();
    loadCurrentConfig();
    qDebug() << "SystemConfigWidget constructor finished";
}

void SystemConfigWidget::setupUI()
{
    qDebug() << "Setting up SystemConfigWidget UI...";

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // 配置基本信息组
    QGroupBox *basicGroup = new QGroupBox("配置基本信息", this);
    QFormLayout *basicLayout = new QFormLayout(basicGroup);
    basicLayout->setSpacing(8);

    m_configNameEdit = new QLineEdit(this);
    m_configNameEdit->setPlaceholderText("请输入配置名称");
    m_configNameEdit->setText("默认配置");
    m_configNameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicLayout->addRow("配置名称:", m_configNameEdit);

    // 采样频率组
    QGroupBox *samplingGroup = new QGroupBox("采样频率设置", this);
    QFormLayout *samplingLayout = new QFormLayout(samplingGroup);
    samplingLayout->setSpacing(8);

    m_abSegmentSamplingFreqSpin = new QSpinBox(this);
    m_abSegmentSamplingFreqSpin->setRange(100, 20000);
    m_abSegmentSamplingFreqSpin->setSuffix(" Hz");
    m_abSegmentSamplingFreqSpin->setSingleStep(100);
    m_abSegmentSamplingFreqSpin->setValue(12800);
    samplingLayout->addRow("AB段采样频率:", m_abSegmentSamplingFreqSpin);

    m_steadyStateSamplingFreqSpin = new QSpinBox(this);
    m_steadyStateSamplingFreqSpin->setRange(100, 20000);
    m_steadyStateSamplingFreqSpin->setSuffix(" Hz");
    m_steadyStateSamplingFreqSpin->setSingleStep(100);
    m_steadyStateSamplingFreqSpin->setValue(12800);
    samplingLayout->addRow("稳态采样频率:", m_steadyStateSamplingFreqSpin);

    // 录波时间组
    QGroupBox *recordingGroup = new QGroupBox("录波时间设置", this);
    QFormLayout *recordingLayout = new QFormLayout(recordingGroup);
    recordingLayout->setSpacing(8);

    m_aSectionRecordingTimeSpin = new QSpinBox(this);
    m_aSectionRecordingTimeSpin->setRange(10, 10000);
    m_aSectionRecordingTimeSpin->setSuffix(" ms");
    m_aSectionRecordingTimeSpin->setSingleStep(10);
    m_aSectionRecordingTimeSpin->setValue(100);
    recordingLayout->addRow("A段录波时间:", m_aSectionRecordingTimeSpin);

    m_bSectionRecordingTimeSpin = new QSpinBox(this);
    m_bSectionRecordingTimeSpin->setRange(100, 60000);
    m_bSectionRecordingTimeSpin->setSuffix(" ms");
    m_bSectionRecordingTimeSpin->setSingleStep(100);
    m_bSectionRecordingTimeSpin->setValue(1000);
    recordingLayout->addRow("B段录波时间:", m_bSectionRecordingTimeSpin);

    m_steadyStateRecordingTimeSpin = new QSpinBox(this);
    m_steadyStateRecordingTimeSpin->setRange(1, 720); // 1-720小时
    m_steadyStateRecordingTimeSpin->setSuffix(" h");
    m_steadyStateRecordingTimeSpin->setSingleStep(1);
    m_steadyStateRecordingTimeSpin->setValue(168);
    recordingLayout->addRow("稳态录波时间:", m_steadyStateRecordingTimeSpin);

    // 录波文件存储路径配置组
    QGroupBox *filePathGroup = new QGroupBox("录波文件存储路径配置", this);
    QHBoxLayout *filePathLayout = new QHBoxLayout(filePathGroup);
    filePathLayout->setSpacing(6);

    m_comtradeFilePathEdit = new QLineEdit(this);
    m_comtradeFilePathEdit->setPlaceholderText("留空表示使用可执行文件所在目录");
    QString defaultPathHint = QCoreApplication::applicationDirPath();
    m_comtradeFilePathEdit->setText(defaultPathHint);
    m_comtradeFilePathEdit->setToolTip("留空表示使用可执行文件所在目录 Recordings/ 子目录");
    filePathLayout->addWidget(m_comtradeFilePathEdit, 1);

    QPushButton *browseBtn = new QPushButton("浏览...", this);
    browseBtn->setMaximumWidth(80);
    filePathLayout->addWidget(browseBtn);
    connect(browseBtn, &QPushButton::clicked, this, &SystemConfigWidget::onBrowsePathClicked);

    // 按钮组
    QWidget *buttonWidget = new QWidget(this);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 10, 0, 0);

    m_saveButton = new QPushButton("保存", this);
    m_resetButton = new QPushButton("重置", this);
    m_loadButton = new QPushButton("加载", this);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_loadButton);
    buttonLayout->addWidget(m_resetButton);
    buttonLayout->addWidget(m_saveButton);

    // 连接槽函数
    connect(m_saveButton, &QPushButton::clicked, this, &SystemConfigWidget::onSaveClicked);
    connect(m_resetButton, &QPushButton::clicked, this, &SystemConfigWidget::onResetClicked);
    connect(m_loadButton, &QPushButton::clicked, this, &SystemConfigWidget::onLoadClicked);

    // 添加到主布局
    mainLayout->addWidget(basicGroup);
    mainLayout->addWidget(samplingGroup);
    mainLayout->addWidget(recordingGroup);
    mainLayout->addWidget(filePathGroup);
    mainLayout->addWidget(buttonWidget);
    mainLayout->addStretch();

    qDebug() << "SystemConfigWidget UI setup completed";
}

void SystemConfigWidget::onSaveClicked()
{
    // 显示数据库路径
    QString appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (appDataDir.isEmpty()) {
        appDataDir = QApplication::applicationDirPath();
    }
    QString dbPath = QDir(appDataDir).filePath("system_recorder.db");
    qDebug() << "当前数据库文件路径:" << dbPath;
    SystemConfigData config;
    config.configName = m_configNameEdit->text().trimmed();
    if (config.configName.isEmpty()) {
        config.configName = "默认配置";
        m_configNameEdit->setText(config.configName);
    }

    config.ABSegmentSamplingFrequency = m_abSegmentSamplingFreqSpin->value();
    config.ASectionRecordingTime = m_aSectionRecordingTimeSpin->value();
    config.BSectionRecordingTime = m_bSectionRecordingTimeSpin->value();
    config.SteadyStateSamplingFrequency = m_steadyStateSamplingFreqSpin->value();
    config.SteadyStateRecordingTime = m_steadyStateRecordingTimeSpin->value();
    config.comtradeFilePath = m_comtradeFilePathEdit->text().trimmed();

    // 使用当前配置的ID
    config.id = m_configModel->systemConfig().id;

    m_configModel->setSystemConfig(config);

    if (m_configModel->saveSystemConfig()) {
        QMessageBox::information(this, "提示", "系统参数配置保存成功！");        
    } else {
        QMessageBox::warning(this, "警告", "系统参数配置保存失败！");      
    }
}

void SystemConfigWidget::onResetClicked()
{
    int result = QMessageBox::question(this, "确认", "确定要重置为默认值吗？",
                                      QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        m_configNameEdit->setText("默认配置");
        m_abSegmentSamplingFreqSpin->setValue(12800);
        m_aSectionRecordingTimeSpin->setValue(100);
        m_bSectionRecordingTimeSpin->setValue(1000);
        m_steadyStateSamplingFreqSpin->setValue(12800);
        m_steadyStateRecordingTimeSpin->setValue(168);
        m_comtradeFilePathEdit->setText(QCoreApplication::applicationDirPath());
    }
}

void SystemConfigWidget::onLoadClicked()
{
    if (m_configModel->loadSystemConfig(1)) { // 加载ID为1的配置
        SystemConfigData config = m_configModel->systemConfig();

        m_configNameEdit->setText(config.configName);
        m_abSegmentSamplingFreqSpin->setValue(config.ABSegmentSamplingFrequency);
        m_aSectionRecordingTimeSpin->setValue(config.ASectionRecordingTime);
        m_bSectionRecordingTimeSpin->setValue(config.BSectionRecordingTime);
        m_steadyStateSamplingFreqSpin->setValue(config.SteadyStateSamplingFrequency);
        m_steadyStateRecordingTimeSpin->setValue(config.SteadyStateRecordingTime);
        m_comtradeFilePathEdit->setText(config.comtradeFilePath);

        QMessageBox::information(this, "提示", "系统参数配置加载成功！");
        qDebug() << "System configuration loaded successfully";
    } else {
        QMessageBox::warning(this, "警告", "系统参数配置加载失败！");
        qDebug() << "Failed to load system configuration";
    }
}

void SystemConfigWidget::onBrowsePathClicked()
{
    QString dir = QFileDialog::getExistingDirectory(
        this,
        "选择录波文件存储目录",
        m_comtradeFilePathEdit->text().isEmpty()
            ? QCoreApplication::applicationDirPath()
            : m_comtradeFilePathEdit->text(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (!dir.isEmpty()) {
        m_comtradeFilePathEdit->setText(dir);
    }
}

void SystemConfigWidget::loadCurrentConfig()
{
    // 尝试加载配置
    if (m_configModel->loadSystemConfig(1)) {
        SystemConfigData config = m_configModel->systemConfig();

        m_configNameEdit->setText(config.configName);
        m_abSegmentSamplingFreqSpin->setValue(config.ABSegmentSamplingFrequency);
        m_aSectionRecordingTimeSpin->setValue(config.ASectionRecordingTime);
        m_bSectionRecordingTimeSpin->setValue(config.BSectionRecordingTime);
        m_steadyStateSamplingFreqSpin->setValue(config.SteadyStateSamplingFrequency);
        m_steadyStateRecordingTimeSpin->setValue(config.SteadyStateRecordingTime);
        m_comtradeFilePathEdit->setText(config.comtradeFilePath);

        qDebug() << "Current system configuration loaded";
    } else {
        qDebug() << "Using default system configuration values";
        m_comtradeFilePathEdit->setText(QCoreApplication::applicationDirPath());
    }
}
