#include "systemconfigwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QDebug>

SystemConfigWidget::SystemConfigWidget(QWidget *parent)
    : QWidget(parent)
{
    qDebug() << "SystemConfigWidget constructor started";
    setupUI();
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
    basicLayout->addRow("配置名称:", m_configNameEdit);

    // 采样频率组
    QGroupBox *samplingGroup = new QGroupBox("采样频率设置", this);
    QFormLayout *samplingLayout = new QFormLayout(samplingGroup);
    samplingLayout->setSpacing(8);

    m_abSegmentSamplingFreqSpin = new QSpinBox(this);
    m_abSegmentSamplingFreqSpin->setRange(100, 100000);
    m_abSegmentSamplingFreqSpin->setSuffix(" Hz");
    m_abSegmentSamplingFreqSpin->setSingleStep(100);
    m_abSegmentSamplingFreqSpin->setValue(4000);
    samplingLayout->addRow("AB段采样频率:", m_abSegmentSamplingFreqSpin);

    m_steadyStateSamplingFreqSpin = new QSpinBox(this);
    m_steadyStateSamplingFreqSpin->setRange(10, 1000);
    m_steadyStateSamplingFreqSpin->setSuffix(" Hz");
    m_steadyStateSamplingFreqSpin->setSingleStep(10);
    m_steadyStateSamplingFreqSpin->setValue(200);
    samplingLayout->addRow("稳态采样频率:", m_steadyStateSamplingFreqSpin);

    // 录波时间组
    QGroupBox *recordingGroup = new QGroupBox("录波时间设置", this);
    QFormLayout *recordingLayout = new QFormLayout(recordingGroup);
    recordingLayout->setSpacing(8);

    m_aSectionRecordingTimeSpin = new QSpinBox(this);
    m_aSectionRecordingTimeSpin->setRange(100, 10000);
    m_aSectionRecordingTimeSpin->setSuffix(" ms");
    m_aSectionRecordingTimeSpin->setSingleStep(100);
    m_aSectionRecordingTimeSpin->setValue(1000);
    recordingLayout->addRow("A段录波时间:", m_aSectionRecordingTimeSpin);

    m_bSectionRecordingTimeSpin = new QSpinBox(this);
    m_bSectionRecordingTimeSpin->setRange(1000, 60000);
    m_bSectionRecordingTimeSpin->setSuffix(" ms");
    m_bSectionRecordingTimeSpin->setSingleStep(1000);
    m_bSectionRecordingTimeSpin->setValue(9000);
    recordingLayout->addRow("B段录波时间:", m_bSectionRecordingTimeSpin);

    m_steadyStateRecordingTimeSpin = new QSpinBox(this);
    m_steadyStateRecordingTimeSpin->setRange(100, 10000);
    m_steadyStateRecordingTimeSpin->setSuffix(" ms");
    m_steadyStateRecordingTimeSpin->setSingleStep(100);
    m_steadyStateRecordingTimeSpin->setValue(1000);
    recordingLayout->addRow("稳态录波时间:", m_steadyStateRecordingTimeSpin);

    // 按钮组
    QWidget *buttonWidget = new QWidget(this);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 10, 0, 0);

    m_saveButton = new QPushButton("保存", this);
    m_resetButton = new QPushButton("重置", this);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_resetButton);
    buttonLayout->addWidget(m_saveButton);

    // 连接到简单的槽函数
    connect(m_saveButton, &QPushButton::clicked, this, []() {
        qDebug() << "Save button clicked";
        QMessageBox::information(nullptr, "提示", "保存功能（开发中）");
    });

    connect(m_resetButton, &QPushButton::clicked, this, []() {
        qDebug() << "Reset button clicked";
        QMessageBox::information(nullptr, "提示", "重置功能（开发中）");
    });

    // 添加到主布局
    mainLayout->addWidget(basicGroup);
    mainLayout->addWidget(samplingGroup);
    mainLayout->addWidget(recordingGroup);
    mainLayout->addWidget(buttonWidget);
    mainLayout->addStretch();

    qDebug() << "SystemConfigWidget UI setup completed";
}
