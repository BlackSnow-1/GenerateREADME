#include "transformerconfigdialog.h"
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QDebug>
#include <QDialogButtonBox>
#include <QSignalBlocker>
#include <QTimer>
#include <QKeyEvent>
#include <QEvent>
#include <QListView>
#include <QLineEdit>

TransformerConfigDialog::TransformerConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadCurrentChannelComboBoxes();
    loadVoltageChannelComboBoxes();
}

void TransformerConfigDialog::setupUI()
{
    setWindowTitle("变压器配置");
    setMinimumWidth(1230);
    setMinimumHeight(700);

    // 通用样式（与线路配置风格一致）
    const QString groupBoxStyle = R"(
        QGroupBox {
            font-weight: bold;
            font-size: 13px;
            border: 1px solid #999;
            border-radius: 4px;
            margin-top: 6px;
            padding: 6px 10px 8px 10px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 10px;
            padding: 0 4px;
        }
    )";

    const int ctrlHeight = 22;
    const int comboMinWidth = 160;

    const QString nestedFrameStyle = R"(
        QFrame#nestedFrame {
            border: 1px solid #bbb;
            border-radius: 4px;
            background-color: transparent;
            margin-top: 6px;
        }
    )";

    const QString subTitleStyle = "font-weight: bold; color: #333;";

    // ========== 滚动区域容器 ==========
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(6, 6, 6, 6);

    // ========== 基本信息（与线路配置风格一致）==========
    QGroupBox *basicGroup = new QGroupBox("基本信息");
    basicGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *basicGroupLayout = new QVBoxLayout(basicGroup);
    basicGroupLayout->setSpacing(0);
    basicGroupLayout->setContentsMargins(4, 4, 4, 4);

    QHBoxLayout *basicRow = new QHBoxLayout;
    basicRow->setSpacing(8);
    basicRow->setContentsMargins(0, 0, 0, 0);

    basicRow->addWidget(new QLabel("名称:"));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setMinimumHeight(ctrlHeight);
    m_nameEdit->setMinimumWidth(150);
    m_nameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicRow->addWidget(m_nameEdit);
    basicRow->addWidget(new QLabel("类别:"));
    m_typeCombo = new QComboBox(this);
    m_typeCombo->setMinimumHeight(ctrlHeight);
    m_typeCombo->setMinimumWidth(100);
    m_typeCombo->addItems({"主变", "厂用变", "励磁变"});
    connect(m_typeCombo, &QComboBox::currentTextChanged, this, &TransformerConfigDialog::onTypeChanged);
    basicRow->addWidget(m_typeCombo);
    basicRow->addWidget(new QLabel("绕组类型:"));
    m_windingCombo = new QComboBox(this);
    m_windingCombo->setMinimumHeight(ctrlHeight);
    m_windingCombo->setMinimumWidth(80);
    m_windingCombo->addItems({"两卷变", "三卷变"});
    connect(m_windingCombo, &QComboBox::currentTextChanged, this, &TransformerConfigDialog::onWindingTypeChanged);
    basicRow->addWidget(m_windingCombo);
    basicRow->addWidget(new QLabel("额定容量:"));
    m_ratedCapacitySpin = new QDoubleSpinBox(this);
    m_ratedCapacitySpin->setRange(0, 10000);
    m_ratedCapacitySpin->setSuffix(" MVA");
    m_ratedCapacitySpin->setMinimumHeight(ctrlHeight);
    m_ratedCapacitySpin->setMinimumWidth(90);
    basicRow->addWidget(m_ratedCapacitySpin);
    basicRow->addStretch();

    basicGroupLayout->addLayout(basicRow);
    basicGroup->setFixedHeight(basicRow->sizeHint().height() + 30);
    mainLayout->addWidget(basicGroup);

    // ========== 高压侧 ==========
    QGroupBox *hvGroup = new QGroupBox("高压侧");
    hvGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *hvLayout = new QVBoxLayout(hvGroup);
    hvLayout->setSpacing(6);
    hvLayout->setContentsMargins(6, 4, 6, 4);

    // 第1行：额定参数
    QHBoxLayout *hvParamRow = new QHBoxLayout;
    hvParamRow->setSpacing(12);
    hvParamRow->setContentsMargins(4, 2, 4, 2);
    hvParamRow->addWidget(new QLabel("一次额定电压:"));
    m_hvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_hvPrimaryVoltageSpin->setRange(0, 1000);
    m_hvPrimaryVoltageSpin->setSuffix(" kV");
    m_hvPrimaryVoltageSpin->setMinimumHeight(ctrlHeight);
    m_hvPrimaryVoltageSpin->setMinimumWidth(80);
    hvParamRow->addWidget(m_hvPrimaryVoltageSpin);


    // hvParamRow->addWidget(new QLabel("一次额定电流:"));
    // m_hvPrimaryCurrentSpin = new QDoubleSpinBox;
    // m_hvPrimaryCurrentSpin->setRange(0, 10000);
    // m_hvPrimaryCurrentSpin->setSuffix(" A");
    // m_hvPrimaryCurrentSpin->setValue(1000);
    // m_hvPrimaryCurrentSpin->setMinimumHeight(ctrlHeight);
    // m_hvPrimaryCurrentSpin->setMinimumWidth(80);
    // hvParamRow->addWidget(m_hvPrimaryCurrentSpin);
    // hvParamRow->addWidget(new QLabel("二次额定电流:"));
    // m_hvSecondaryCurrentSpin = new QDoubleSpinBox;
    // m_hvSecondaryCurrentSpin->setRange(0, 10000);
    // m_hvSecondaryCurrentSpin->setSuffix(" A");
    // m_hvSecondaryCurrentSpin->setValue(5);
    // m_hvSecondaryCurrentSpin->setMinimumHeight(ctrlHeight);
    // m_hvSecondaryCurrentSpin->setMinimumWidth(80);
    // hvParamRow->addWidget(m_hvSecondaryCurrentSpin);



    hvParamRow->addWidget(new QLabel("电流分支数:"));
    m_hvBranchCountSpin = new QSpinBox;
    m_hvBranchCountSpin->setRange(1, 2);
    m_hvBranchCountSpin->setValue(1);
    m_hvBranchCountSpin->setMinimumHeight(ctrlHeight);
    m_hvBranchCountSpin->setFixedWidth(60);
    connect(m_hvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onHvBranchCountChanged);
    hvParamRow->addWidget(m_hvBranchCountSpin);
    hvParamRow->addWidget(new QLabel("接线方式:"));
    m_hvConnectionCombo = new QComboBox;
    m_hvConnectionCombo->setMinimumHeight(ctrlHeight);
    m_hvConnectionCombo->setMinimumWidth(60);
    m_hvConnectionCombo->addItems({"Y", "D"});
    hvParamRow->addWidget(m_hvConnectionCombo);
    hvParamRow->addStretch();
    hvLayout->addLayout(hvParamRow);

    // 第2行：零序通道（嵌套Frame）
    QFrame *hvZeroSeqFrame = new QFrame;
    hvZeroSeqFrame->setObjectName("nestedFrame");
    hvZeroSeqFrame->setStyleSheet(nestedFrameStyle);
    QHBoxLayout *hvZeroLayout = new QHBoxLayout(hvZeroSeqFrame);
    hvZeroLayout->setSpacing(12);
    hvZeroLayout->setContentsMargins(8, 4, 8, 4);
    QLabel *hvZeroTitle = new QLabel("零序通道");
    hvZeroTitle->setStyleSheet(subTitleStyle);
    hvZeroLayout->addWidget(hvZeroTitle);
    m_hvZeroSeqCurrentLabel = new QLabel("零序电流:");
    hvZeroLayout->addWidget(m_hvZeroSeqCurrentLabel);
    m_hvZeroSeqCurrentCombo = new ChannelComboBox;
    m_hvZeroSeqCurrentCombo->setMinimumHeight(ctrlHeight);
    m_hvZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    hvZeroLayout->addWidget(m_hvZeroSeqCurrentCombo);
    m_hvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流:");
    hvZeroLayout->addWidget(m_hvGapZeroSeqCurrentLabel);
    m_hvGapZeroSeqCurrentCombo = new ChannelComboBox;
    m_hvGapZeroSeqCurrentCombo->setMinimumHeight(ctrlHeight);
    m_hvGapZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    hvZeroLayout->addWidget(m_hvGapZeroSeqCurrentCombo);
    m_hvZeroSeqVoltageLabel = new QLabel("零序电压:");
    hvZeroLayout->addWidget(m_hvZeroSeqVoltageLabel);
    m_hvZeroSeqVoltageCombo = new ChannelComboBox;
    m_hvZeroSeqVoltageCombo->setMinimumHeight(ctrlHeight);
    m_hvZeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    hvZeroLayout->addWidget(m_hvZeroSeqVoltageCombo);
    hvZeroLayout->addStretch();
    hvLayout->addWidget(hvZeroSeqFrame);

    // 第3行：相电压通道（嵌套Frame）
    QFrame *hvVoltageFrame = new QFrame;
    hvVoltageFrame->setObjectName("nestedFrame");
    hvVoltageFrame->setStyleSheet(nestedFrameStyle);
    QHBoxLayout *hvVoltageRow = new QHBoxLayout(hvVoltageFrame);
    hvVoltageRow->setSpacing(12);
    hvVoltageRow->setContentsMargins(8, 4, 8, 4);
    QLabel *hvVoltageTitle = new QLabel("相电压通道");
    hvVoltageTitle->setStyleSheet(subTitleStyle);
    hvVoltageRow->addWidget(hvVoltageTitle);
    hvVoltageRow->addWidget(new QLabel("A相[Ua]:"));
    m_hvVoltageACombo = new ChannelComboBox;
    m_hvVoltageACombo->setMinimumHeight(ctrlHeight);
    m_hvVoltageACombo->setMinimumWidth(comboMinWidth);
    hvVoltageRow->addWidget(m_hvVoltageACombo);
    hvVoltageRow->addWidget(new QLabel("B相[Ub]:"));
    m_hvVoltageBCombo = new ChannelComboBox;
    m_hvVoltageBCombo->setMinimumHeight(ctrlHeight);
    m_hvVoltageBCombo->setMinimumWidth(comboMinWidth);
    hvVoltageRow->addWidget(m_hvVoltageBCombo);
    hvVoltageRow->addWidget(new QLabel("C相[Uc]:"));
    m_hvVoltageCCombo = new ChannelComboBox;
    m_hvVoltageCCombo->setMinimumHeight(ctrlHeight);
    m_hvVoltageCCombo->setMinimumWidth(comboMinWidth);
    hvVoltageRow->addWidget(m_hvVoltageCCombo);
    hvVoltageRow->addStretch();
    hvLayout->addWidget(hvVoltageFrame);

    // 第4行：分支电流
    m_hvBranchGroupWidget = new QWidget;
    m_hvBranchLayout = new QVBoxLayout(m_hvBranchGroupWidget);
    m_hvBranchLayout->setSpacing(4);
    m_hvBranchLayout->setContentsMargins(0, 0, 0, 0);
    hvLayout->addWidget(m_hvBranchGroupWidget);

    mainLayout->addWidget(hvGroup);

    // ========== 中压侧 ==========
    m_mvGroup = new QGroupBox("中压侧");
    m_mvGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *mvLayout = new QVBoxLayout(m_mvGroup);
    mvLayout->setSpacing(6);
    mvLayout->setContentsMargins(6, 4, 6, 4);

    // 第1行：额定参数
    QHBoxLayout *mvParamRow = new QHBoxLayout;
    mvParamRow->setSpacing(12);
    mvParamRow->setContentsMargins(4, 2, 4, 2);
    mvParamRow->addWidget(new QLabel("一次额定电压:"));
    m_mvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_mvPrimaryVoltageSpin->setRange(0, 1000);
    m_mvPrimaryVoltageSpin->setSuffix(" kV");
    m_mvPrimaryVoltageSpin->setMinimumHeight(ctrlHeight);
    m_mvPrimaryVoltageSpin->setMinimumWidth(80);
    mvParamRow->addWidget(m_mvPrimaryVoltageSpin);

    // mvParamRow->addWidget(new QLabel("一次额定电流:"));
    // m_mvPrimaryCurrentSpin = new QDoubleSpinBox;
    // m_mvPrimaryCurrentSpin->setRange(0, 10000);
    // m_mvPrimaryCurrentSpin->setSuffix(" A");
    // m_mvPrimaryCurrentSpin->setValue(1000);
    // m_mvPrimaryCurrentSpin->setMinimumHeight(ctrlHeight);
    // m_mvPrimaryCurrentSpin->setMinimumWidth(80);
    // mvParamRow->addWidget(m_mvPrimaryCurrentSpin);
    // mvParamRow->addWidget(new QLabel("二次额定电流:"));
    // m_mvSecondaryCurrentSpin = new QDoubleSpinBox;
    // m_mvSecondaryCurrentSpin->setRange(0, 10000);
    // m_mvSecondaryCurrentSpin->setSuffix(" A");
    // m_mvSecondaryCurrentSpin->setValue(5);
    // m_mvSecondaryCurrentSpin->setMinimumHeight(ctrlHeight);
    // m_mvSecondaryCurrentSpin->setMinimumWidth(80);
    // mvParamRow->addWidget(m_mvSecondaryCurrentSpin);


    mvParamRow->addWidget(new QLabel("电流分支数:"));
    m_mvBranchCountSpin = new QSpinBox;
    m_mvBranchCountSpin->setRange(1, 2);
    m_mvBranchCountSpin->setValue(1);
    m_mvBranchCountSpin->setMinimumHeight(ctrlHeight);
    m_mvBranchCountSpin->setFixedWidth(60);
    connect(m_mvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onMvBranchCountChanged);
    mvParamRow->addWidget(m_mvBranchCountSpin);
    mvParamRow->addWidget(new QLabel("接线方式:"));
    m_mvConnectionCombo = new QComboBox;
    m_mvConnectionCombo->setMinimumHeight(ctrlHeight);
    m_mvConnectionCombo->setMinimumWidth(60);
    m_mvConnectionCombo->addItems({"Y12", "Y6", "D1", "D5", "D7", "D11"});
    mvParamRow->addWidget(m_mvConnectionCombo);
    mvParamRow->addStretch();
    mvLayout->addLayout(mvParamRow);

    // 第2行：零序通道（嵌套Frame）
    QFrame *mvZeroSeqFrame = new QFrame;
    mvZeroSeqFrame->setObjectName("nestedFrame");
    mvZeroSeqFrame->setStyleSheet(nestedFrameStyle);
    QHBoxLayout *mvZeroLayout = new QHBoxLayout(mvZeroSeqFrame);
    mvZeroLayout->setSpacing(12);
    mvZeroLayout->setContentsMargins(8, 4, 8, 4);
    QLabel *mvZeroTitle = new QLabel("零序通道");
    mvZeroTitle->setStyleSheet(subTitleStyle);
    mvZeroLayout->addWidget(mvZeroTitle);
    m_mvZeroSeqCurrentLabel = new QLabel("零序电流:");
    mvZeroLayout->addWidget(m_mvZeroSeqCurrentLabel);
    m_mvZeroSeqCurrentCombo = new ChannelComboBox;
    m_mvZeroSeqCurrentCombo->setMinimumHeight(ctrlHeight);
    m_mvZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    mvZeroLayout->addWidget(m_mvZeroSeqCurrentCombo);
    m_mvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流:");
    mvZeroLayout->addWidget(m_mvGapZeroSeqCurrentLabel);
    m_mvGapZeroSeqCurrentCombo = new ChannelComboBox;
    m_mvGapZeroSeqCurrentCombo->setMinimumHeight(ctrlHeight);
    m_mvGapZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    mvZeroLayout->addWidget(m_mvGapZeroSeqCurrentCombo);
    m_mvZeroSeqVoltageLabel = new QLabel("零序电压:");
    mvZeroLayout->addWidget(m_mvZeroSeqVoltageLabel);
    m_mvZeroSeqVoltageCombo = new ChannelComboBox;
    m_mvZeroSeqVoltageCombo->setMinimumHeight(ctrlHeight);
    m_mvZeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    mvZeroLayout->addWidget(m_mvZeroSeqVoltageCombo);
    mvZeroLayout->addStretch();
    mvLayout->addWidget(mvZeroSeqFrame);

    // 第3行：相电压通道（嵌套Frame）
    QFrame *mvVoltageFrame = new QFrame;
    mvVoltageFrame->setObjectName("nestedFrame");
    mvVoltageFrame->setStyleSheet(nestedFrameStyle);
    QHBoxLayout *mvVoltageRow = new QHBoxLayout(mvVoltageFrame);
    mvVoltageRow->setSpacing(12);
    mvVoltageRow->setContentsMargins(8, 4, 8, 4);
    QLabel *mvVoltageTitle = new QLabel("相电压通道");
    mvVoltageTitle->setStyleSheet(subTitleStyle);
    mvVoltageRow->addWidget(mvVoltageTitle);
    mvVoltageRow->addWidget(new QLabel("A相[Ua]:"));
    m_mvVoltageACombo = new ChannelComboBox;
    m_mvVoltageACombo->setMinimumHeight(ctrlHeight);
    m_mvVoltageACombo->setMinimumWidth(comboMinWidth);
    mvVoltageRow->addWidget(m_mvVoltageACombo);
    mvVoltageRow->addWidget(new QLabel("B相[Ub]:"));
    m_mvVoltageBCombo = new ChannelComboBox;
    m_mvVoltageBCombo->setMinimumHeight(ctrlHeight);
    m_mvVoltageBCombo->setMinimumWidth(comboMinWidth);
    mvVoltageRow->addWidget(m_mvVoltageBCombo);
    mvVoltageRow->addWidget(new QLabel("C相[Uc]:"));
    m_mvVoltageCCombo = new ChannelComboBox;
    m_mvVoltageCCombo->setMinimumHeight(ctrlHeight);
    m_mvVoltageCCombo->setMinimumWidth(comboMinWidth);
    mvVoltageRow->addWidget(m_mvVoltageCCombo);
    mvVoltageRow->addStretch();
    mvLayout->addWidget(mvVoltageFrame);

    // 第4行：分支电流
    m_mvBranchGroupWidget = new QWidget;
    m_mvBranchLayout = new QVBoxLayout(m_mvBranchGroupWidget);
    m_mvBranchLayout->setSpacing(4);
    m_mvBranchLayout->setContentsMargins(0, 0, 0, 0);
    mvLayout->addWidget(m_mvBranchGroupWidget);

    m_mvGroup->setVisible(false);
    mainLayout->addWidget(m_mvGroup);

    // ========== 低压侧 ==========
    QGroupBox *lvGroup = new QGroupBox("低压侧");
    lvGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *lvLayout = new QVBoxLayout(lvGroup);
    lvLayout->setSpacing(6);
    lvLayout->setContentsMargins(6, 4, 6, 4);

    // 第1行：额定参数
    QHBoxLayout *lvParamRow = new QHBoxLayout;
    lvParamRow->setSpacing(12);
    lvParamRow->setContentsMargins(4, 2, 4, 2);
    lvParamRow->addWidget(new QLabel("一次额定电压:"));
    m_lvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_lvPrimaryVoltageSpin->setRange(0, 1000);
    m_lvPrimaryVoltageSpin->setSuffix(" kV");
    m_lvPrimaryVoltageSpin->setMinimumHeight(ctrlHeight);
    m_lvPrimaryVoltageSpin->setMinimumWidth(80);
    lvParamRow->addWidget(m_lvPrimaryVoltageSpin);

    // lvParamRow->addWidget(new QLabel("一次额定电流:"));
    // m_lvPrimaryCurrentSpin = new QDoubleSpinBox;
    // m_lvPrimaryCurrentSpin->setRange(0, 10000);
    // m_lvPrimaryCurrentSpin->setSuffix(" A");
    // m_lvPrimaryCurrentSpin->setValue(1000);
    // m_lvPrimaryCurrentSpin->setMinimumHeight(ctrlHeight);
    // m_lvPrimaryCurrentSpin->setMinimumWidth(80);
    // lvParamRow->addWidget(m_lvPrimaryCurrentSpin);
    // lvParamRow->addWidget(new QLabel("二次额定电流:"));
    // m_lvSecondaryCurrentSpin = new QDoubleSpinBox;
    // m_lvSecondaryCurrentSpin->setRange(0, 10000);
    // m_lvSecondaryCurrentSpin->setSuffix(" A");
    // m_lvSecondaryCurrentSpin->setValue(5);
    // m_lvSecondaryCurrentSpin->setMinimumHeight(ctrlHeight);
    // m_lvSecondaryCurrentSpin->setMinimumWidth(80);
    // lvParamRow->addWidget(m_lvSecondaryCurrentSpin);


    lvParamRow->addWidget(new QLabel("电流分支数:"));
    m_lvBranchCountSpin = new QSpinBox;
    m_lvBranchCountSpin->setRange(1, 3);
    m_lvBranchCountSpin->setValue(1);
    m_lvBranchCountSpin->setMinimumHeight(ctrlHeight);
    m_lvBranchCountSpin->setFixedWidth(60);
    connect(m_lvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onLvBranchCountChanged);
    lvParamRow->addWidget(m_lvBranchCountSpin);
    lvParamRow->addWidget(new QLabel("接线方式:"));
    m_lvConnectionCombo = new QComboBox;
    m_lvConnectionCombo->setMinimumHeight(ctrlHeight);
    m_lvConnectionCombo->setMinimumWidth(60);
    m_lvConnectionCombo->addItems({"Y12", "Y6", "D1", "D5", "D7", "D11"});
    lvParamRow->addWidget(m_lvConnectionCombo);
    lvParamRow->addStretch();
    lvLayout->addLayout(lvParamRow);

    // 第2行：零序通道（嵌套Frame）
    QFrame *lvZeroSeqFrame = new QFrame;
    lvZeroSeqFrame->setObjectName("nestedFrame");
    lvZeroSeqFrame->setStyleSheet(nestedFrameStyle);
    QHBoxLayout *lvZeroLayout = new QHBoxLayout(lvZeroSeqFrame);
    lvZeroLayout->setSpacing(12);
    lvZeroLayout->setContentsMargins(8, 4, 8, 4);
    QLabel *lvZeroTitle = new QLabel("零序通道");
    lvZeroTitle->setStyleSheet(subTitleStyle);
    lvZeroLayout->addWidget(lvZeroTitle);
    m_lvZeroSeqCurrentLabel = new QLabel("零序电流:");
    lvZeroLayout->addWidget(m_lvZeroSeqCurrentLabel);
    m_lvZeroSeqCurrentCombo = new ChannelComboBox;
    m_lvZeroSeqCurrentCombo->setMinimumHeight(ctrlHeight);
    m_lvZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    lvZeroLayout->addWidget(m_lvZeroSeqCurrentCombo);
    m_lvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流:");
    lvZeroLayout->addWidget(m_lvGapZeroSeqCurrentLabel);
    m_lvGapZeroSeqCurrentCombo = new ChannelComboBox;
    m_lvGapZeroSeqCurrentCombo->setMinimumHeight(ctrlHeight);
    m_lvGapZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    lvZeroLayout->addWidget(m_lvGapZeroSeqCurrentCombo);
    m_lvZeroSeqVoltageLabel = new QLabel("零序电压:");
    lvZeroLayout->addWidget(m_lvZeroSeqVoltageLabel);
    m_lvZeroSeqVoltageCombo = new ChannelComboBox;
    m_lvZeroSeqVoltageCombo->setMinimumHeight(ctrlHeight);
    m_lvZeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    lvZeroLayout->addWidget(m_lvZeroSeqVoltageCombo);
    lvZeroLayout->addStretch();
    lvLayout->addWidget(lvZeroSeqFrame);

    // 第3行：相电压通道（嵌套Frame）
    QFrame *lvVoltageFrame = new QFrame;
    lvVoltageFrame->setObjectName("nestedFrame");
    lvVoltageFrame->setStyleSheet(nestedFrameStyle);
    QHBoxLayout *lvVoltageRow = new QHBoxLayout(lvVoltageFrame);
    lvVoltageRow->setSpacing(12);
    lvVoltageRow->setContentsMargins(8, 4, 8, 4);
    QLabel *lvVoltageTitle = new QLabel("相电压通道");
    lvVoltageTitle->setStyleSheet(subTitleStyle);
    lvVoltageRow->addWidget(lvVoltageTitle);
    lvVoltageRow->addWidget(new QLabel("A相[Ua]:"));
    m_lvVoltageACombo = new ChannelComboBox;
    m_lvVoltageACombo->setMinimumHeight(ctrlHeight);
    m_lvVoltageACombo->setMinimumWidth(comboMinWidth);
    lvVoltageRow->addWidget(m_lvVoltageACombo);
    lvVoltageRow->addWidget(new QLabel("B相[Ub]:"));
    m_lvVoltageBCombo = new ChannelComboBox;
    m_lvVoltageBCombo->setMinimumHeight(ctrlHeight);
    m_lvVoltageBCombo->setMinimumWidth(comboMinWidth);
    lvVoltageRow->addWidget(m_lvVoltageBCombo);
    lvVoltageRow->addWidget(new QLabel("C相[Uc]:"));
    m_lvVoltageCCombo = new ChannelComboBox;
    m_lvVoltageCCombo->setMinimumHeight(ctrlHeight);
    m_lvVoltageCCombo->setMinimumWidth(comboMinWidth);
    lvVoltageRow->addWidget(m_lvVoltageCCombo);
    lvVoltageRow->addStretch();
    lvLayout->addWidget(lvVoltageFrame);

    // 第4行：分支电流
    m_lvBranchGroupWidget = new QWidget;
    m_lvBranchLayout = new QVBoxLayout(m_lvBranchGroupWidget);
    m_lvBranchLayout->setSpacing(4);
    m_lvBranchLayout->setContentsMargins(0, 0, 0, 0);
    lvLayout->addWidget(m_lvBranchGroupWidget);

    mainLayout->addWidget(lvGroup);

    // 按钮
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox);
    buttonLayout->setContentsMargins(15, 5, 15, 5);
    mainLayout->addLayout(buttonLayout);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);

    // 初始创建分支组
    onHvBranchCountChanged(1);
    onMvBranchCountChanged(1);
    onLvBranchCountChanged(1);
    updateVisibilityBasedOnType();
}

void TransformerConfigDialog::loadCurrentChannelComboBoxes()
{
    QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
    auto fillCombo = [&](ChannelComboBox *combo) {
        combo->clear();
        combo->addItem("无", -1);
        for (const auto &ch : channels) {
            QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
            combo->addItem(display, ch.id);
        }
    };
    fillCombo(m_hvZeroSeqCurrentCombo);
    fillCombo(m_hvGapZeroSeqCurrentCombo);
    fillCombo(m_mvZeroSeqCurrentCombo);
    fillCombo(m_mvGapZeroSeqCurrentCombo);
    fillCombo(m_lvZeroSeqCurrentCombo);
    fillCombo(m_lvGapZeroSeqCurrentCombo);
}

void TransformerConfigDialog::loadVoltageChannelComboBoxes()
{
    QList<VoltageModuleChannelConfig> channels = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();
    auto fillCombo = [&](ChannelComboBox *combo) {
        combo->clear();
        combo->addItem("无", -1);
        for (const auto &ch : channels) {
            QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
            combo->addItem(display, ch.id);
        }
    };
    fillCombo(m_hvZeroSeqVoltageCombo);
    fillCombo(m_hvVoltageACombo);
    fillCombo(m_hvVoltageBCombo);
    fillCombo(m_hvVoltageCCombo);
    fillCombo(m_mvZeroSeqVoltageCombo);
    fillCombo(m_mvVoltageACombo);
    fillCombo(m_mvVoltageBCombo);
    fillCombo(m_mvVoltageCCombo);
    fillCombo(m_lvZeroSeqVoltageCombo);
    fillCombo(m_lvVoltageACombo);
    fillCombo(m_lvVoltageBCombo);
    fillCombo(m_lvVoltageCCombo);
}

void TransformerConfigDialog::createHvBranchGroups(int count)
{
    const int ctrlHeight = 22;
    qDeleteAll(m_hvBranchGroups);
    m_hvBranchGroups.clear();
    m_hvBranches.clear();
    QLayoutItem *child;
    while ((child = m_hvBranchLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
    for (int i = 0; i < count; ++i) {
        QFrame *branchFrame = new QFrame;
        branchFrame->setObjectName("nestedFrame");
        branchFrame->setStyleSheet(R"(
            QFrame#nestedFrame {
                border: 1px solid #bbb;
                border-radius: 4px;
                background-color: transparent;
                margin-top: 6px;
            }
        )");
        QGridLayout *branchLayout = new QGridLayout(branchFrame);
        branchLayout->setSpacing(10);
        branchLayout->setContentsMargins(12, 8, 12, 8);
        QLabel *branchTitle = new QLabel(QString("电流分支 %1").arg(i + 1));
        branchTitle->setStyleSheet("font-weight: bold; color: #333;");
        branchLayout->addWidget(branchTitle, 0, 0, 1, 2);

        // 第1行：一次额定电流 + 二次额定电流 + 方向
        branchLayout->addWidget(new QLabel("一次额定电流:"), 1, 0);
        QDoubleSpinBox *priCurrentSpin = new QDoubleSpinBox;
        priCurrentSpin->setRange(0, 10000);
        priCurrentSpin->setSuffix(" A");
        priCurrentSpin->setValue(1000);
        priCurrentSpin->setMinimumHeight(ctrlHeight);
        priCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(priCurrentSpin, 1, 1);

        branchLayout->addWidget(new QLabel("二次额定电流:"), 1, 2);
        QDoubleSpinBox *secCurrentSpin = new QDoubleSpinBox;
        secCurrentSpin->setRange(0, 10000);
        secCurrentSpin->setSuffix(" A");
        secCurrentSpin->setValue(5);
        secCurrentSpin->setMinimumHeight(ctrlHeight);
        secCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(secCurrentSpin, 1, 3);

        branchLayout->addWidget(new QLabel("方向:"), 1, 4);
        QComboBox *dirCombo = new QComboBox;
        dirCombo->setMinimumHeight(ctrlHeight);
        dirCombo->setMinimumWidth(90);
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        branchLayout->addWidget(dirCombo, 1, 5);

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](ChannelComboBox *cb) {
            cb->setMinimumHeight(ctrlHeight);
            cb->setMinimumWidth(150);
            cb->clear();
            cb->addItem("无", -1);
            for (const auto &ch : channels) {
                QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
                cb->addItem(display, ch.id);
            }
        };

        ChannelComboBox *chA = new ChannelComboBox;
        ChannelComboBox *chB = new ChannelComboBox;
        ChannelComboBox *chC = new ChannelComboBox;
        fill(chA);
        fill(chB);
        fill(chC);
        branchLayout->addWidget(new QLabel("A相:"), 1, 6);
        branchLayout->addWidget(chA, 1, 7);
        branchLayout->addWidget(new QLabel("B相:"), 1, 8);
        branchLayout->addWidget(chB, 1, 9);
        branchLayout->addWidget(new QLabel("C相:"), 1, 10);
        branchLayout->addWidget(chC, 1, 11);
        branchLayout->setColumnStretch(12, 1);

        m_hvBranchLayout->addWidget(branchFrame);
        m_hvBranchGroups.append(branchFrame);
        m_hvBranches.append({dirCombo, chA, chB, chC, priCurrentSpin, secCurrentSpin});
    }
}

void TransformerConfigDialog::createMvBranchGroups(int count)
{
    const int ctrlHeight = 22;
    qDeleteAll(m_mvBranchGroups);
    m_mvBranchGroups.clear();
    m_mvBranches.clear();
    QLayoutItem *child;
    while ((child = m_mvBranchLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
    for (int i = 0; i < count; ++i) {
        QFrame *branchFrame = new QFrame;
        branchFrame->setObjectName("nestedFrame");
        branchFrame->setStyleSheet(R"(
            QFrame#nestedFrame {
                border: 1px solid #bbb;
                border-radius: 4px;
                background-color: transparent;
                margin-top: 6px;
            }
        )");
        QGridLayout *branchLayout = new QGridLayout(branchFrame);
        branchLayout->setSpacing(10);
        branchLayout->setContentsMargins(12, 8, 12, 8);
        QLabel *branchTitle = new QLabel(QString("电流分支 %1").arg(i + 1));
        branchTitle->setStyleSheet("font-weight: bold; color: #333;");
        branchLayout->addWidget(branchTitle, 0, 0, 1, 2);

        branchLayout->addWidget(new QLabel("一次额定电流:"), 1, 0);
        QDoubleSpinBox *priCurrentSpin = new QDoubleSpinBox;
        priCurrentSpin->setRange(0, 10000);
        priCurrentSpin->setSuffix(" A");
        priCurrentSpin->setValue(1000);
        priCurrentSpin->setMinimumHeight(ctrlHeight);
        priCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(priCurrentSpin, 1, 1);

        branchLayout->addWidget(new QLabel("二次额定电流:"), 1, 2);
        QDoubleSpinBox *secCurrentSpin = new QDoubleSpinBox;
        secCurrentSpin->setRange(0, 10000);
        secCurrentSpin->setSuffix(" A");
        secCurrentSpin->setValue(5);
        secCurrentSpin->setMinimumHeight(ctrlHeight);
        secCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(secCurrentSpin, 1, 3);

        branchLayout->addWidget(new QLabel("方向:"), 1, 4);
        QComboBox *dirCombo = new QComboBox;
        dirCombo->setMinimumHeight(ctrlHeight);
        dirCombo->setMinimumWidth(90);
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        branchLayout->addWidget(dirCombo, 1, 5);

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](ChannelComboBox *cb) {
            cb->setMinimumHeight(ctrlHeight);
            cb->setMinimumWidth(150);
            cb->clear();
            cb->addItem("无", -1);
            for (const auto &ch : channels) {
                QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
                cb->addItem(display, ch.id);
            }
        };

        ChannelComboBox *chA = new ChannelComboBox;
        ChannelComboBox *chB = new ChannelComboBox;
        ChannelComboBox *chC = new ChannelComboBox;
        fill(chA);
        fill(chB);
        fill(chC);
        branchLayout->addWidget(new QLabel("A相:"), 1, 6);
        branchLayout->addWidget(chA, 1, 7);
        branchLayout->addWidget(new QLabel("B相:"), 1, 8);
        branchLayout->addWidget(chB, 1, 9);
        branchLayout->addWidget(new QLabel("C相:"), 1, 10);
        branchLayout->addWidget(chC, 1, 11);
        branchLayout->setColumnStretch(12, 1);

        m_mvBranchLayout->addWidget(branchFrame);
        m_mvBranchGroups.append(branchFrame);
        m_mvBranches.append({dirCombo, chA, chB, chC, priCurrentSpin, secCurrentSpin});
    }
}

void TransformerConfigDialog::createLvBranchGroups(int count)
{
    const int ctrlHeight = 22;
    qDeleteAll(m_lvBranchGroups);
    m_lvBranchGroups.clear();
    m_lvBranches.clear();
    QLayoutItem *child;
    while ((child = m_lvBranchLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
    for (int i = 0; i < count; ++i) {
        QFrame *branchFrame = new QFrame;
        branchFrame->setObjectName("nestedFrame");
        branchFrame->setStyleSheet(R"(
            QFrame#nestedFrame {
                border: 1px solid #bbb;
                border-radius: 4px;
                background-color: transparent;
                margin-top: 6px;
            }
        )");
        QGridLayout *branchLayout = new QGridLayout(branchFrame);
        branchLayout->setSpacing(10);
        branchLayout->setContentsMargins(12, 8, 12, 8);
        QLabel *branchTitle = new QLabel(QString("电流分支 %1").arg(i + 1));
        branchTitle->setStyleSheet("font-weight: bold; color: #333;");
        branchLayout->addWidget(branchTitle, 0, 0, 1, 2);

        branchLayout->addWidget(new QLabel("一次额定电流:"), 1, 0);
        QDoubleSpinBox *priCurrentSpin = new QDoubleSpinBox;
        priCurrentSpin->setRange(0, 10000);
        priCurrentSpin->setSuffix(" A");
        priCurrentSpin->setValue(1000);
        priCurrentSpin->setMinimumHeight(ctrlHeight);
        priCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(priCurrentSpin, 1, 1);

        branchLayout->addWidget(new QLabel("二次额定电流:"), 1, 2);
        QDoubleSpinBox *secCurrentSpin = new QDoubleSpinBox;
        secCurrentSpin->setRange(0, 10000);
        secCurrentSpin->setSuffix(" A");
        secCurrentSpin->setValue(5);
        secCurrentSpin->setMinimumHeight(ctrlHeight);
        secCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(secCurrentSpin, 1, 3);

        branchLayout->addWidget(new QLabel("方向:"), 1, 4);
        QComboBox *dirCombo = new QComboBox;
        dirCombo->setMinimumHeight(ctrlHeight);
        dirCombo->setMinimumWidth(90);
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        branchLayout->addWidget(dirCombo, 1, 5);

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](ChannelComboBox *cb) {
            cb->setMinimumHeight(ctrlHeight);
            cb->setMinimumWidth(150);
            cb->clear();
            cb->addItem("无", -1);
            for (const auto &ch : channels) {
                QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
                cb->addItem(display, ch.id);
            }
        };

        ChannelComboBox *chA = new ChannelComboBox;
        ChannelComboBox *chB = new ChannelComboBox;
        ChannelComboBox *chC = new ChannelComboBox;
        fill(chA);
        fill(chB);
        fill(chC);
        branchLayout->addWidget(new QLabel("A相:"), 1, 6);
        branchLayout->addWidget(chA, 1, 7);
        branchLayout->addWidget(new QLabel("B相:"), 1, 8);
        branchLayout->addWidget(chB, 1, 9);
        branchLayout->addWidget(new QLabel("C相:"), 1, 10);
        branchLayout->addWidget(chC, 1, 11);
        branchLayout->setColumnStretch(12, 1);

        m_lvBranchLayout->addWidget(branchFrame);
        m_lvBranchGroups.append(branchFrame);
        m_lvBranches.append({dirCombo, chA, chB, chC, priCurrentSpin, secCurrentSpin});
    }
}

void TransformerConfigDialog::onHvBranchCountChanged(int count)
{
    createHvBranchGroups(count);
}

void TransformerConfigDialog::onMvBranchCountChanged(int count)
{
    createMvBranchGroups(count);
}

void TransformerConfigDialog::onLvBranchCountChanged(int count)
{
    createLvBranchGroups(count);
}

void TransformerConfigDialog::onWindingTypeChanged(const QString &type)
{
    bool isThreeWinding = (type == "三卷变");
    if (m_mvGroup) {
        m_mvGroup->setVisible(isThreeWinding);
    }
    updateVisibilityBasedOnType();
}

void TransformerConfigDialog::onTypeChanged(const QString &type)
{
    updateVisibilityBasedOnType();
}

void TransformerConfigDialog::updateVisibilityBasedOnType()
{
    QString type = m_typeCombo->currentText();
    bool isMain = (type == "主变");
    bool isStation = (type == "厂用变");
    bool isExciter = (type == "励磁变");
    bool isThreeWinding = (m_windingCombo->currentText() == "三卷变");

    // 高压侧
    m_hvZeroSeqCurrentLabel->setVisible(isMain || isStation);
    m_hvZeroSeqCurrentCombo->setVisible(isMain || isStation);
    m_hvGapZeroSeqCurrentLabel->setVisible(isMain);
    m_hvGapZeroSeqCurrentCombo->setVisible(isMain);
    m_hvZeroSeqVoltageLabel->setVisible(true);
    m_hvZeroSeqVoltageCombo->setVisible(true);

    // 低压侧
    m_lvZeroSeqCurrentLabel->setVisible(isMain || isStation);
    m_lvZeroSeqCurrentCombo->setVisible(isMain || isStation);
    m_lvGapZeroSeqCurrentLabel->setVisible(isMain);
    m_lvGapZeroSeqCurrentCombo->setVisible(isMain);
    m_lvZeroSeqVoltageLabel->setVisible(true);
    m_lvZeroSeqVoltageCombo->setVisible(true);

    // 中压侧
    if (m_mvGroup && m_mvGroup->isVisible() && isThreeWinding) {
        if (isMain) {
            m_mvZeroSeqCurrentLabel->setVisible(true);
            m_mvZeroSeqCurrentCombo->setVisible(true);
            m_mvGapZeroSeqCurrentLabel->setVisible(true);
            m_mvGapZeroSeqCurrentCombo->setVisible(true);
            m_mvZeroSeqVoltageLabel->setVisible(true);
            m_mvZeroSeqVoltageCombo->setVisible(true);
        } else if (isStation) {
            m_mvZeroSeqCurrentLabel->setVisible(true);
            m_mvZeroSeqCurrentCombo->setVisible(true);
            m_mvGapZeroSeqCurrentLabel->setVisible(false);
            m_mvGapZeroSeqCurrentCombo->setVisible(false);
            m_mvZeroSeqVoltageLabel->setVisible(true);
            m_mvZeroSeqVoltageCombo->setVisible(true);
        } else if (isExciter) {
            m_mvZeroSeqCurrentLabel->setVisible(false);
            m_mvZeroSeqCurrentCombo->setVisible(false);
            m_mvGapZeroSeqCurrentLabel->setVisible(false);
            m_mvGapZeroSeqCurrentCombo->setVisible(false);
            m_mvZeroSeqVoltageLabel->setVisible(true);
            m_mvZeroSeqVoltageCombo->setVisible(true);
        }
    } else {
        if (m_mvGroup) {
            m_mvZeroSeqCurrentLabel->setVisible(false);
            m_mvZeroSeqCurrentCombo->setVisible(false);
            m_mvGapZeroSeqCurrentLabel->setVisible(false);
            m_mvGapZeroSeqCurrentCombo->setVisible(false);
            m_mvZeroSeqVoltageLabel->setVisible(false);
            m_mvZeroSeqVoltageCombo->setVisible(false);
        }
    }
}

void TransformerConfigDialog::accept()
{
    if (m_nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "警告", "变压器名称不能为空！");
        return;
    }
    if (m_ratedCapacitySpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "额定容量必须大于0！");
        return;
    }
    QDialog::accept();
}

QVariantMap TransformerConfigDialog::getData() const
{
    QVariantMap data;
    data["id"] = m_configId;
    data["component_id"] = m_componentId;
    data["name"] = m_nameEdit->text().trimmed();
    data["transformer_type"] = m_typeCombo->currentText();
    data["winding_type"] = m_windingCombo->currentText();
    data["rated_capacity"] = m_ratedCapacitySpin->value();

    // 高压侧
    data["hv_primary_voltage"] = m_hvPrimaryVoltageSpin->value();
    // data["hv_primary_current"] = m_hvPrimaryCurrentSpin->value();
    // data["hv_secondary_current"] = m_hvSecondaryCurrentSpin->value();
    data["hv_branch_count"] = m_hvBranchCountSpin->value();
    data["hv_connection"] = m_hvConnectionCombo->currentText();
    data["hv_zero_seq_current_id"] = m_hvZeroSeqCurrentCombo->currentData().toInt();
    data["hv_gap_zero_seq_current_id"] = m_hvGapZeroSeqCurrentCombo->currentData().toInt();
    data["hv_zero_seq_voltage_id"] = m_hvZeroSeqVoltageCombo->currentData().toInt();
    data["hv_voltage_a_id"] = m_hvVoltageACombo->currentData().toInt();
    data["hv_voltage_b_id"] = m_hvVoltageBCombo->currentData().toInt();
    data["hv_voltage_c_id"] = m_hvVoltageCCombo->currentData().toInt();
    for (int i = 0; i < m_hvBranches.size(); ++i) {
        const auto &b = m_hvBranches[i];
        data[QString("hv_branch%1_direction").arg(i+1)] = b.directionCombo->currentData().toInt();
        data[QString("hv_branch%1_channel_a_id").arg(i+1)] = b.channelACombo->currentData().toInt();
        data[QString("hv_branch%1_channel_b_id").arg(i+1)] = b.channelBCombo->currentData().toInt();
        data[QString("hv_branch%1_channel_c_id").arg(i+1)] = b.channelCCombo->currentData().toInt();
        data[QString("hv_branch%1_primary_current").arg(i+1)] = b.primaryCurrentSpin->value();
        data[QString("hv_branch%1_secondary_current").arg(i+1)] = b.secondaryCurrentSpin->value();
    }
    for (int i = m_hvBranches.size(); i < 2; ++i) {
        data[QString("hv_branch%1_direction").arg(i+1)] = 0;
        data[QString("hv_branch%1_channel_a_id").arg(i+1)] = -1;
        data[QString("hv_branch%1_channel_b_id").arg(i+1)] = -1;
        data[QString("hv_branch%1_channel_c_id").arg(i+1)] = -1;
        data[QString("hv_branch%1_primary_current").arg(i+1)] = 1000;
        data[QString("hv_branch%1_secondary_current").arg(i+1)] = 5;
    }

    // 中压侧
    data["mv_primary_voltage"] = m_mvPrimaryVoltageSpin->value();
    // data["mv_primary_current"] = m_mvPrimaryCurrentSpin->value();
    // data["mv_secondary_current"] = m_mvSecondaryCurrentSpin->value();
    data["mv_branch_count"] = m_mvBranchCountSpin->value();
    data["mv_connection"] = m_mvConnectionCombo->currentText();
    data["mv_zero_seq_current_id"] = m_mvZeroSeqCurrentCombo->currentData().toInt();
    data["mv_gap_zero_seq_current_id"] = m_mvGapZeroSeqCurrentCombo->currentData().toInt();
    data["mv_zero_seq_voltage_id"] = m_mvZeroSeqVoltageCombo->currentData().toInt();
    data["mv_voltage_a_id"] = m_mvVoltageACombo->currentData().toInt();
    data["mv_voltage_b_id"] = m_mvVoltageBCombo->currentData().toInt();
    data["mv_voltage_c_id"] = m_mvVoltageCCombo->currentData().toInt();
    for (int i = 0; i < m_mvBranches.size(); ++i) {
        const auto &b = m_mvBranches[i];
        data[QString("mv_branch%1_direction").arg(i+1)] = b.directionCombo->currentData().toInt();
        data[QString("mv_branch%1_channel_a_id").arg(i+1)] = b.channelACombo->currentData().toInt();
        data[QString("mv_branch%1_channel_b_id").arg(i+1)] = b.channelBCombo->currentData().toInt();
        data[QString("mv_branch%1_channel_c_id").arg(i+1)] = b.channelCCombo->currentData().toInt();
        data[QString("mv_branch%1_primary_current").arg(i+1)] = b.primaryCurrentSpin->value();
        data[QString("mv_branch%1_secondary_current").arg(i+1)] = b.secondaryCurrentSpin->value();
    }
    for (int i = m_mvBranches.size(); i < 2; ++i) {
        data[QString("mv_branch%1_direction").arg(i+1)] = 0;
        data[QString("mv_branch%1_channel_a_id").arg(i+1)] = -1;
        data[QString("mv_branch%1_channel_b_id").arg(i+1)] = -1;
        data[QString("mv_branch%1_channel_c_id").arg(i+1)] = -1;
        data[QString("mv_branch%1_primary_current").arg(i+1)] = 1000;
        data[QString("mv_branch%1_secondary_current").arg(i+1)] = 5;
    }

    // 低压侧
    data["lv_primary_voltage"] = m_lvPrimaryVoltageSpin->value();
    // data["lv_primary_current"] = m_lvPrimaryCurrentSpin->value();
    // data["lv_secondary_current"] = m_lvSecondaryCurrentSpin->value();
    data["lv_branch_count"] = m_lvBranchCountSpin->value();
    data["lv_connection"] = m_lvConnectionCombo->currentText();
    data["lv_zero_seq_current_id"] = m_lvZeroSeqCurrentCombo->currentData().toInt();
    data["lv_gap_zero_seq_current_id"] = m_lvGapZeroSeqCurrentCombo->currentData().toInt();
    data["lv_zero_seq_voltage_id"] = m_lvZeroSeqVoltageCombo->currentData().toInt();
    data["lv_voltage_a_id"] = m_lvVoltageACombo->currentData().toInt();
    data["lv_voltage_b_id"] = m_lvVoltageBCombo->currentData().toInt();
    data["lv_voltage_c_id"] = m_lvVoltageCCombo->currentData().toInt();
    for (int i = 0; i < m_lvBranches.size(); ++i) {
        const auto &b = m_lvBranches[i];
        data[QString("lv_branch%1_direction").arg(i+1)] = b.directionCombo->currentData().toInt();
        data[QString("lv_branch%1_channel_a_id").arg(i+1)] = b.channelACombo->currentData().toInt();
        data[QString("lv_branch%1_channel_b_id").arg(i+1)] = b.channelBCombo->currentData().toInt();
        data[QString("lv_branch%1_channel_c_id").arg(i+1)] = b.channelCCombo->currentData().toInt();
        data[QString("lv_branch%1_primary_current").arg(i+1)] = b.primaryCurrentSpin->value();
        data[QString("lv_branch%1_secondary_current").arg(i+1)] = b.secondaryCurrentSpin->value();
    }
    for (int i = m_lvBranches.size(); i < 3; ++i) {
        data[QString("lv_branch%1_direction").arg(i+1)] = 0;
        data[QString("lv_branch%1_channel_a_id").arg(i+1)] = -1;
        data[QString("lv_branch%1_channel_b_id").arg(i+1)] = -1;
        data[QString("lv_branch%1_channel_c_id").arg(i+1)] = -1;
        data[QString("lv_branch%1_primary_current").arg(i+1)] = 1000;
        data[QString("lv_branch%1_secondary_current").arg(i+1)] = 5;
    }

    return data;
}

void TransformerConfigDialog::setData(const QVariantMap &data)
{
    m_configId = data["id"].toInt();
    m_componentId = data["component_id"].toInt();
    m_nameEdit->setText(data["name"].toString());
    m_typeCombo->setCurrentText(data["transformer_type"].toString());
    m_windingCombo->setCurrentText(data["winding_type"].toString());
    m_ratedCapacitySpin->setValue(data["rated_capacity"].toDouble());

    // 高压侧
    m_hvPrimaryVoltageSpin->setValue(data["hv_primary_voltage"].toDouble());
    // m_hvPrimaryCurrentSpin->setValue(data["hv_primary_current"].toDouble());
    // m_hvSecondaryCurrentSpin->setValue(data["hv_secondary_current"].toDouble());
    int hvBranchCount = data["hv_branch_count"].toInt();
    m_hvBranchCountSpin->setValue(hvBranchCount);
    m_hvConnectionCombo->setCurrentText(data["hv_connection"].toString());

    auto setComboById = [](ChannelComboBox* combo, int id) {
        if (id <= 0) combo->setCurrentIndex(0);
        else {
            int idx = combo->findData(id);
            combo->setCurrentIndex(idx >= 0 ? idx : 0);
        }
    };
    setComboById(m_hvZeroSeqCurrentCombo, data["hv_zero_seq_current_id"].toInt());
    setComboById(m_hvGapZeroSeqCurrentCombo, data["hv_gap_zero_seq_current_id"].toInt());
    setComboById(m_hvZeroSeqVoltageCombo, data["hv_zero_seq_voltage_id"].toInt());
    setComboById(m_hvVoltageACombo, data["hv_voltage_a_id"].toInt());
    setComboById(m_hvVoltageBCombo, data["hv_voltage_b_id"].toInt());
    setComboById(m_hvVoltageCCombo, data["hv_voltage_c_id"].toInt());

    QTimer::singleShot(0, [this, data, setComboById]() {
        for (int i = 0; i < m_hvBranches.size(); ++i) {
            const auto &b = m_hvBranches[i];
            int dir = data[QString("hv_branch%1_direction").arg(i+1)].toInt();
            b.directionCombo->setCurrentIndex(b.directionCombo->findData(dir));
            setComboById(b.channelACombo, data[QString("hv_branch%1_channel_a_id").arg(i+1)].toInt());
            setComboById(b.channelBCombo, data[QString("hv_branch%1_channel_b_id").arg(i+1)].toInt());
            setComboById(b.channelCCombo, data[QString("hv_branch%1_channel_c_id").arg(i+1)].toInt());
            b.primaryCurrentSpin->setValue(data[QString("hv_branch%1_primary_current").arg(i+1)].toDouble());
            b.secondaryCurrentSpin->setValue(data[QString("hv_branch%1_secondary_current").arg(i+1)].toDouble());
        }
    });

    // 中压侧
    m_mvPrimaryVoltageSpin->setValue(data["mv_primary_voltage"].toDouble());
    // m_mvPrimaryCurrentSpin->setValue(data["mv_primary_current"].toDouble());
    // m_mvSecondaryCurrentSpin->setValue(data["mv_secondary_current"].toDouble());
    int mvBranchCount = data["mv_branch_count"].toInt();
    m_mvBranchCountSpin->setValue(mvBranchCount);
    m_mvConnectionCombo->setCurrentText(data["mv_connection"].toString());
    setComboById(m_mvZeroSeqCurrentCombo, data["mv_zero_seq_current_id"].toInt());
    setComboById(m_mvGapZeroSeqCurrentCombo, data["mv_gap_zero_seq_current_id"].toInt());
    setComboById(m_mvZeroSeqVoltageCombo, data["mv_zero_seq_voltage_id"].toInt());
    setComboById(m_mvVoltageACombo, data["mv_voltage_a_id"].toInt());
    setComboById(m_mvVoltageBCombo, data["mv_voltage_b_id"].toInt());
    setComboById(m_mvVoltageCCombo, data["mv_voltage_c_id"].toInt());

    QTimer::singleShot(0, [this, data, setComboById]() {
        for (int i = 0; i < m_mvBranches.size(); ++i) {
            const auto &b = m_mvBranches[i];
            int dir = data[QString("mv_branch%1_direction").arg(i+1)].toInt();
            b.directionCombo->setCurrentIndex(b.directionCombo->findData(dir));
            setComboById(b.channelACombo, data[QString("mv_branch%1_channel_a_id").arg(i+1)].toInt());
            setComboById(b.channelBCombo, data[QString("mv_branch%1_channel_b_id").arg(i+1)].toInt());
            setComboById(b.channelCCombo, data[QString("mv_branch%1_channel_c_id").arg(i+1)].toInt());
            b.primaryCurrentSpin->setValue(data[QString("mv_branch%1_primary_current").arg(i+1)].toDouble());
            b.secondaryCurrentSpin->setValue(data[QString("mv_branch%1_secondary_current").arg(i+1)].toDouble());
        }
    });

    // 低压侧
    m_lvPrimaryVoltageSpin->setValue(data["lv_primary_voltage"].toDouble());
    // m_lvPrimaryCurrentSpin->setValue(data["lv_primary_current"].toDouble());
    // m_lvSecondaryCurrentSpin->setValue(data["lv_secondary_current"].toDouble());
    int lvBranchCount = data["lv_branch_count"].toInt();
    m_lvBranchCountSpin->setValue(lvBranchCount);
    m_lvConnectionCombo->setCurrentText(data["lv_connection"].toString());
    setComboById(m_lvZeroSeqCurrentCombo, data["lv_zero_seq_current_id"].toInt());
    setComboById(m_lvGapZeroSeqCurrentCombo, data["lv_gap_zero_seq_current_id"].toInt());
    setComboById(m_lvZeroSeqVoltageCombo, data["lv_zero_seq_voltage_id"].toInt());
    setComboById(m_lvVoltageACombo, data["lv_voltage_a_id"].toInt());
    setComboById(m_lvVoltageBCombo, data["lv_voltage_b_id"].toInt());
    setComboById(m_lvVoltageCCombo, data["lv_voltage_c_id"].toInt());

    QTimer::singleShot(0, [this, data, setComboById]() {
        for (int i = 0; i < m_lvBranches.size(); ++i) {
            const auto &b = m_lvBranches[i];
            int dir = data[QString("lv_branch%1_direction").arg(i+1)].toInt();
            b.directionCombo->setCurrentIndex(b.directionCombo->findData(dir));
            setComboById(b.channelACombo, data[QString("lv_branch%1_channel_a_id").arg(i+1)].toInt());
            setComboById(b.channelBCombo, data[QString("lv_branch%1_channel_b_id").arg(i+1)].toInt());
            setComboById(b.channelCCombo, data[QString("lv_branch%1_channel_c_id").arg(i+1)].toInt());
            b.primaryCurrentSpin->setValue(data[QString("lv_branch%1_primary_current").arg(i+1)].toDouble());
            b.secondaryCurrentSpin->setValue(data[QString("lv_branch%1_secondary_current").arg(i+1)].toDouble());
        }
        for (auto &b : m_hvBranches) { b.channelACombo->resetFilter(); b.channelBCombo->resetFilter(); b.channelCCombo->resetFilter(); }
        for (auto &b : m_mvBranches) { b.channelACombo->resetFilter(); b.channelBCombo->resetFilter(); b.channelCCombo->resetFilter(); }
        for (auto &b : m_lvBranches) { b.channelACombo->resetFilter(); b.channelBCombo->resetFilter(); b.channelCCombo->resetFilter(); }
    });

    // 恢复所有下拉列表的完整显示
    for (auto combo : {m_hvZeroSeqCurrentCombo, m_hvGapZeroSeqCurrentCombo, m_hvZeroSeqVoltageCombo,
                       m_hvVoltageACombo, m_hvVoltageBCombo, m_hvVoltageCCombo,
                       m_mvZeroSeqCurrentCombo, m_mvGapZeroSeqCurrentCombo, m_mvZeroSeqVoltageCombo,
                       m_mvVoltageACombo, m_mvVoltageBCombo, m_mvVoltageCCombo,
                       m_lvZeroSeqCurrentCombo, m_lvGapZeroSeqCurrentCombo, m_lvZeroSeqVoltageCombo,
                       m_lvVoltageACombo, m_lvVoltageBCombo, m_lvVoltageCCombo}) {
        combo->resetFilter();
    }
}
