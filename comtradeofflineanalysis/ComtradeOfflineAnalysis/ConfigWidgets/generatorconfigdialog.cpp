#include "generatorconfigdialog.h"
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFrame>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QDebug>

GeneratorConfigDialog::GeneratorConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadChannelComboBoxes();
    // 初始化分支数（默认为1），确保分支配置信息显示
    onNeutralBranchCountChanged(m_neutralBranchCountSpin->value());
}

void GeneratorConfigDialog::setupUI()
{
    setWindowTitle("发电机配置");
    setMinimumWidth(950);
    setMinimumHeight(800);

    // ========== 通用样式（与变压器界面完全一致）==========
    const QString groupBoxStyle = R"(
        QGroupBox {
            font-weight: bold;
            font-size: 14px;
            border: 1px solid #999;
            border-radius: 4px;
            margin-top: 10px;
            padding: 12px 12px 10px 12px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 12px;
            padding: 0 6px;
        }
    )";

    const QString nestedFrameStyle = R"(
        QFrame#nestedFrame {
            border: 1px solid #bbb;
            border-radius: 4px;
            background-color: transparent;
            margin-top: 8px;
        }
    )";

    const QString subTitleStyle = "font-weight: bold; color: #333;";
    const int comboMinWidth = 150;

    // ========== 滚动区域容器 ==========
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ========== 基本信息 ==========
    QGroupBox *basicGroup = new QGroupBox("基本信息");
    basicGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *basicLayout = new QGridLayout(basicGroup);
    basicLayout->setSpacing(10);
    basicLayout->setColumnStretch(1, 1);
    basicLayout->setColumnStretch(3, 1);
    basicLayout->setContentsMargins(15, 10, 15, 10);

    basicLayout->addWidget(new QLabel("名称:"), 0, 0);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setMinimumHeight(28);
    m_nameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicLayout->addWidget(m_nameEdit, 0, 1);

    basicLayout->addWidget(new QLabel("类别:"), 0, 2);
    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setMinimumHeight(28);
    m_categoryCombo->addItems({"汽轮机", "水轮机"});
    basicLayout->addWidget(m_categoryCombo, 0, 3);
    mainLayout->addWidget(basicGroup);

    // ========== 机端电压ABC通道初始化 ==========
    m_terminalVoltageACombo = new QComboBox(this);
    m_terminalVoltageACombo->setMinimumHeight(28);
    m_terminalVoltageACombo->setMinimumWidth(comboMinWidth);

    m_terminalVoltageBCombo = new QComboBox(this);
    m_terminalVoltageBCombo->setMinimumHeight(28);
    m_terminalVoltageBCombo->setMinimumWidth(comboMinWidth);

    m_terminalVoltageCCombo = new QComboBox(this);
    m_terminalVoltageCCombo->setMinimumHeight(28);
    m_terminalVoltageCCombo->setMinimumWidth(comboMinWidth);

    // ========== 额定参数 ==========
    QGroupBox *ratedGroup = new QGroupBox("额定参数");
    ratedGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *ratedLayout = new QGridLayout(ratedGroup);
    ratedLayout->setSpacing(10);
    ratedLayout->setColumnStretch(1, 1);
    ratedLayout->setColumnStretch(3, 1);
    ratedLayout->setContentsMargins(15, 10, 15, 10);

    ratedLayout->addWidget(new QLabel("额定电压(kV):"), 0, 0);
    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(20.0);
    m_primaryVoltageSpin->setMinimumHeight(28);
    ratedLayout->addWidget(m_primaryVoltageSpin, 0, 1);

    ratedLayout->addWidget(new QLabel("额定容量(MVA):"), 0, 2);
    m_ratedCapacitySpin = new QDoubleSpinBox(this);
    m_ratedCapacitySpin->setRange(0, 10000);
    m_ratedCapacitySpin->setSuffix(" MVA");
    m_ratedCapacitySpin->setValue(600.0);
    m_ratedCapacitySpin->setMinimumHeight(28);
    ratedLayout->addWidget(m_ratedCapacitySpin, 0, 3);

    ratedLayout->addWidget(new QLabel("功率因数:"), 1, 0);
    m_powerFactorSpin = new QDoubleSpinBox(this);
    m_powerFactorSpin->setRange(0, 1);
    m_powerFactorSpin->setSingleStep(0.01);
    m_powerFactorSpin->setDecimals(3);
    m_powerFactorSpin->setMinimumHeight(28);
    ratedLayout->addWidget(m_powerFactorSpin, 1, 1);

    ratedLayout->addWidget(new QLabel("空载励磁电压(V):"), 1, 2);
    m_noLoadExcitationVoltageSpin = new QDoubleSpinBox(this);
    m_noLoadExcitationVoltageSpin->setRange(0, 10000);
    m_noLoadExcitationVoltageSpin->setSuffix(" V");
    m_noLoadExcitationVoltageSpin->setMinimumHeight(28);
    ratedLayout->addWidget(m_noLoadExcitationVoltageSpin, 1, 3);

    ratedLayout->addWidget(new QLabel("励磁电压(V):"), 2, 0);
    m_excitationVoltageSpin = new QDoubleSpinBox(this);
    m_excitationVoltageSpin->setRange(0, 10000);
    m_excitationVoltageSpin->setSuffix(" V");
    m_excitationVoltageSpin->setMinimumHeight(28);
    ratedLayout->addWidget(m_excitationVoltageSpin, 2, 1);

    ratedLayout->addWidget(new QLabel("转子电流(A):"), 2, 2);
    m_rotorCurrentSpin = new QDoubleSpinBox(this);
    m_rotorCurrentSpin->setRange(0, 10000);
    m_rotorCurrentSpin->setSuffix(" A");
    m_rotorCurrentSpin->setMinimumHeight(28);
    ratedLayout->addWidget(m_rotorCurrentSpin, 2, 3);

    ratedLayout->addWidget(new QLabel("转子分流二次值:"), 3, 0);
    m_rotorShuntSecondarySpin = new QDoubleSpinBox(this);
    m_rotorShuntSecondarySpin->setRange(0, 100);
    m_rotorShuntSecondarySpin->setDecimals(3);
    m_rotorShuntSecondarySpin->setMinimumHeight(28);
    ratedLayout->addWidget(m_rotorShuntSecondarySpin, 3, 1);

    ratedLayout->addWidget(new QLabel("频率(Hz):"), 3, 2);
    m_frequencySpin = new QDoubleSpinBox(this);
    m_frequencySpin->setRange(0, 100);
    m_frequencySpin->setSuffix(" Hz");
    m_frequencySpin->setValue(50.0);
    m_frequencySpin->setMinimumHeight(28);
    ratedLayout->addWidget(m_frequencySpin, 3, 3);
    mainLayout->addWidget(ratedGroup);

    // ========== 运行参数 ==========
    QGroupBox *operationGroup = new QGroupBox("运行参数");
    operationGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *opLayout = new QGridLayout(operationGroup);
    opLayout->setSpacing(10);
    opLayout->setColumnStretch(1, 1);
    opLayout->setColumnStretch(3, 1);
    opLayout->setContentsMargins(15, 10, 15, 10);

    opLayout->addWidget(new QLabel("机端电流方向:"), 0, 0);
    m_terminalCurrentDirectionCombo = new QComboBox(this);
    m_terminalCurrentDirectionCombo->setMinimumHeight(28);
    m_terminalCurrentDirectionCombo->addItem("流入", 0);
    m_terminalCurrentDirectionCombo->addItem("流出", 1);
    opLayout->addWidget(m_terminalCurrentDirectionCombo, 0, 1);

    opLayout->addWidget(new QLabel("励磁方式:"), 0, 2);
    m_excitationTypeCombo = new QComboBox(this);
    m_excitationTypeCombo->setMinimumHeight(28);
    m_excitationTypeCombo->addItems({"励磁变静止励磁方式", "主副励磁机励磁方式", "励磁变+励磁机励磁方式"});
    opLayout->addWidget(m_excitationTypeCombo, 0, 3);
    mainLayout->addWidget(operationGroup);

    // ========== 机端电压与电流配置 ==========
    QGroupBox *terminalGroup = new QGroupBox("机端电压与电流配置");
    terminalGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *terminalVBox = new QVBoxLayout(terminalGroup);
    terminalVBox->setSpacing(12);
    terminalVBox->setContentsMargins(12, 10, 12, 10);

    // 机端电压Frame
    QFrame *terminalVoltageMainFrame = new QFrame;
    terminalVoltageMainFrame->setObjectName("nestedFrame");
    terminalVoltageMainFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *tvmLayout = new QGridLayout(terminalVoltageMainFrame);
    tvmLayout->setSpacing(10);
    tvmLayout->setContentsMargins(12, 10, 12, 10);

    QLabel *tvmTitle = new QLabel("机端电压");
    tvmTitle->setStyleSheet(subTitleStyle);
    tvmLayout->addWidget(tvmTitle, 0, 0, 1, 6);

    tvmLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    tvmLayout->addWidget(m_terminalVoltageACombo, 1, 1);

    tvmLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    tvmLayout->addWidget(m_terminalVoltageBCombo, 1, 3);

    tvmLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    tvmLayout->addWidget(m_terminalVoltageCCombo, 1, 5);

    tvmLayout->setColumnStretch(2, 0);
    tvmLayout->setColumnStretch(3, 0);
    tvmLayout->setColumnStretch(4, 0);
    tvmLayout->setColumnStretch(5, 0);
    tvmLayout->setColumnStretch(6, 1);

    terminalVBox->addWidget(terminalVoltageMainFrame);

    // 机端电流Frame
    QFrame *terminalCurrentFrame = new QFrame;
    terminalCurrentFrame->setObjectName("nestedFrame");
    terminalCurrentFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *tcLayout = new QGridLayout(terminalCurrentFrame);
    tcLayout->setSpacing(10);
    tcLayout->setContentsMargins(12, 10, 12, 10);

    QLabel *tcTitle = new QLabel("机端电流");
    tcTitle->setStyleSheet(subTitleStyle);
    tcLayout->addWidget(tcTitle, 0, 0, 1, 8);

    tcLayout->addWidget(new QLabel("方向:"), 1, 0);
    m_terminalCurrentDirectionFlagCombo = new QComboBox(this);
    m_terminalCurrentDirectionFlagCombo->setMinimumHeight(28);
    m_terminalCurrentDirectionFlagCombo->setMinimumWidth(90);
    m_terminalCurrentDirectionFlagCombo->addItem("TA正向", 0);
    m_terminalCurrentDirectionFlagCombo->addItem("TA反向", 1);
    tcLayout->addWidget(m_terminalCurrentDirectionFlagCombo, 1, 1);

    tcLayout->addWidget(new QLabel("A相[Ia]:"), 1, 2);
    m_terminalCurrentACombo = new QComboBox(this);
    m_terminalCurrentACombo->setMinimumHeight(28);
    m_terminalCurrentACombo->setMinimumWidth(comboMinWidth);
    tcLayout->addWidget(m_terminalCurrentACombo, 1, 3);

    tcLayout->addWidget(new QLabel("B相[Ib]:"), 1, 4);
    m_terminalCurrentBCombo = new QComboBox(this);
    m_terminalCurrentBCombo->setMinimumHeight(28);
    m_terminalCurrentBCombo->setMinimumWidth(comboMinWidth);
    tcLayout->addWidget(m_terminalCurrentBCombo, 1, 5);

    tcLayout->addWidget(new QLabel("C相[Ic]:"), 1, 6);
    m_terminalCurrentCCombo = new QComboBox(this);
    m_terminalCurrentCCombo->setMinimumHeight(28);
    m_terminalCurrentCCombo->setMinimumWidth(comboMinWidth);
    tcLayout->addWidget(m_terminalCurrentCCombo, 1, 7);

    tcLayout->setColumnStretch(2, 0);
    tcLayout->setColumnStretch(3, 0);
    tcLayout->setColumnStretch(4, 0);
    tcLayout->setColumnStretch(5, 0);
    tcLayout->setColumnStretch(6, 0);
    tcLayout->setColumnStretch(7, 0);
    tcLayout->setColumnStretch(8, 1);

    terminalVBox->addWidget(terminalCurrentFrame);
    mainLayout->addWidget(terminalGroup);

    // ========== 励磁通道配置 ==========
    QGroupBox *excitationGroup = new QGroupBox("励磁通道配置");
    excitationGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *excLayout = new QGridLayout(excitationGroup);
    excLayout->setSpacing(10);
    excLayout->setContentsMargins(15, 10, 15, 10);

    // 零序电压行
    QLabel *zeroSeqTitle = new QLabel("零序电压");
    zeroSeqTitle->setStyleSheet(subTitleStyle);
    excLayout->addWidget(zeroSeqTitle, 0, 0, 1, 6);

    excLayout->addWidget(new QLabel("机端零序电压[3U0]:"), 1, 0);
    m_terminalZeroVoltageCombo = new QComboBox(this);
    m_terminalZeroVoltageCombo->setMinimumHeight(28);
    m_terminalZeroVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_terminalZeroVoltageCombo, 1, 1);

    excLayout->addWidget(new QLabel("纵向零序电压:"), 1, 2);
    m_longitudinalZeroVoltageCombo = new QComboBox(this);
    m_longitudinalZeroVoltageCombo->setMinimumHeight(28);
    m_longitudinalZeroVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_longitudinalZeroVoltageCombo, 1, 3);

    excLayout->addWidget(new QLabel("中性点零序电压:"), 1, 4);
    m_neutralZeroVoltageCombo = new QComboBox(this);
    m_neutralZeroVoltageCombo->setMinimumHeight(28);
    m_neutralZeroVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_neutralZeroVoltageCombo, 1, 5);

    excLayout->setColumnStretch(2, 0);
    excLayout->setColumnStretch(3, 0);
    excLayout->setColumnStretch(4, 0);
    excLayout->setColumnStretch(5, 0);
    excLayout->setColumnStretch(6, 1);

    // 励磁电压行
    QLabel *excVoltageTitle = new QLabel("励磁电压");
    excVoltageTitle->setStyleSheet(subTitleStyle);
    excLayout->addWidget(excVoltageTitle, 2, 0, 1, 6);

    excLayout->addWidget(new QLabel("极间励磁电压:"), 3, 0);
    m_interPoleExcitationVoltageCombo = new QComboBox(this);
    m_interPoleExcitationVoltageCombo->setMinimumHeight(28);
    m_interPoleExcitationVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_interPoleExcitationVoltageCombo, 3, 1);

    excLayout->addWidget(new QLabel("正对地励磁电压:"), 3, 2);
    m_positiveGroundExcitationVoltageCombo = new QComboBox(this);
    m_positiveGroundExcitationVoltageCombo->setMinimumHeight(28);
    m_positiveGroundExcitationVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_positiveGroundExcitationVoltageCombo, 3, 3);

    excLayout->addWidget(new QLabel("负对地励磁电压:"), 3, 4);
    m_negativeGroundExcitationVoltageCombo = new QComboBox(this);
    m_negativeGroundExcitationVoltageCombo->setMinimumHeight(28);
    m_negativeGroundExcitationVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_negativeGroundExcitationVoltageCombo, 3, 5);

    excLayout->setColumnStretch(2, 0);
    excLayout->setColumnStretch(3, 0);
    excLayout->setColumnStretch(4, 0);
    excLayout->setColumnStretch(5, 0);
    excLayout->setColumnStretch(6, 1);

    // 电流行
    QLabel *excCurrentTitle = new QLabel("励磁电流");
    excCurrentTitle->setStyleSheet(subTitleStyle);
    excLayout->addWidget(excCurrentTitle, 4, 0, 1, 4);

    excLayout->addWidget(new QLabel("励磁电流:"), 5, 0);
    m_excitationCurrentCombo = new QComboBox(this);
    m_excitationCurrentCombo->setMinimumHeight(28);
    m_excitationCurrentCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_excitationCurrentCombo, 5, 1);

    excLayout->addWidget(new QLabel("零序横差电流:"), 5, 2);
    m_zeroSequenceCrossCurrentCombo = new QComboBox(this);
    m_zeroSequenceCrossCurrentCombo->setMinimumHeight(28);
    m_zeroSequenceCrossCurrentCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_zeroSequenceCrossCurrentCombo, 5, 3);

    excLayout->setColumnStretch(2, 0);
    excLayout->setColumnStretch(3, 0);
    excLayout->setColumnStretch(4, 0);
    excLayout->setColumnStretch(5, 1);

    mainLayout->addWidget(excitationGroup);

    // ========== 中性点配置 ==========
    QGroupBox *neutralGroup = new QGroupBox("中性点配置");
    neutralGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *neutralVBox = new QVBoxLayout(neutralGroup);
    neutralVBox->setSpacing(12);
    neutralVBox->setContentsMargins(12, 10, 12, 10);

    // 分支数选择
    QFrame *neutralCountFrame = new QFrame;
    neutralCountFrame->setObjectName("nestedFrame");
    neutralCountFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *ncLayout = new QGridLayout(neutralCountFrame);
    ncLayout->setSpacing(10);
    ncLayout->setContentsMargins(12, 10, 12, 10);

    ncLayout->addWidget(new QLabel("中性点分支数:"), 0, 0);
    m_neutralBranchCountSpin = new QSpinBox(this);
    m_neutralBranchCountSpin->setRange(0, 3);
    m_neutralBranchCountSpin->setValue(1);  // 默认为1
    m_neutralBranchCountSpin->setMinimumHeight(28);
    m_neutralBranchCountSpin->setMinimumWidth(80);
    connect(m_neutralBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &GeneratorConfigDialog::onNeutralBranchCountChanged);
    ncLayout->addWidget(m_neutralBranchCountSpin, 0, 1);
    ncLayout->setColumnStretch(2, 1);

    neutralVBox->addWidget(neutralCountFrame);

    // 动态分支组容器
    QWidget *branchesContainer = new QWidget();
    QVBoxLayout *branchesLayout = new QVBoxLayout(branchesContainer);
    branchesLayout->setSpacing(10);
    neutralVBox->addWidget(branchesContainer);
    neutralVBox->addStretch();

    // 初始化分支组
    for (int i = 0; i < 3; ++i) {
        QGroupBox *group = new QGroupBox(QString("中性点第%1分支组").arg(i+1));
        group->setStyleSheet(groupBoxStyle);
        QGridLayout *layout = new QGridLayout(group);
        layout->setSpacing(10);
        layout->setContentsMargins(12, 15, 12, 10);

        // 第1行：一次额定电流 + 二次额定电流
        layout->addWidget(new QLabel("一次额定电流(A):"), 0, 0);
        QDoubleSpinBox *primarySpin = new QDoubleSpinBox(this);
        primarySpin->setRange(0, 100000);
        primarySpin->setValue(10000.0);
        primarySpin->setSuffix(" A");
        primarySpin->setMinimumHeight(28);
        primarySpin->setMinimumWidth(90);
        layout->addWidget(primarySpin, 0, 1);

        layout->addWidget(new QLabel("二次额定电流(A):"), 0, 2);
        QDoubleSpinBox *secondarySpin = new QDoubleSpinBox(this);
        secondarySpin->setRange(0, 100);
        secondarySpin->setValue(5.0);
        secondarySpin->setSuffix(" A");
        secondarySpin->setDecimals(3);
        secondarySpin->setMinimumHeight(28);
        secondarySpin->setMinimumWidth(90);
        layout->addWidget(secondarySpin, 0, 3);

        layout->setColumnStretch(4, 0);

        // 第2行：方向 + A/B/C相通道
        layout->addWidget(new QLabel("方向:"), 1, 0);
        QComboBox *dirCombo = new QComboBox(this);
        dirCombo->setMinimumHeight(28);
        dirCombo->setMinimumWidth(90);
        dirCombo->addItem("正向", 0);
        dirCombo->addItem("反向", 1);
        layout->addWidget(dirCombo, 1, 1);

        layout->addWidget(new QLabel(QString("A相:").arg(i+1)), 1, 2);
        QComboBox *aCombo = new QComboBox(this);
        aCombo->setMinimumHeight(28);
        aCombo->setMinimumWidth(comboMinWidth);
        layout->addWidget(aCombo, 1, 3);

        layout->addWidget(new QLabel(QString("B相").arg(i+1)), 1, 4);
        QComboBox *bCombo = new QComboBox(this);
        bCombo->setMinimumHeight(28);
        bCombo->setMinimumWidth(comboMinWidth);
        layout->addWidget(bCombo, 1, 5);

        layout->addWidget(new QLabel(QString("C相:").arg(i+1)), 1, 6);
        QComboBox *cCombo = new QComboBox(this);
        cCombo->setMinimumHeight(28);
        cCombo->setMinimumWidth(comboMinWidth);
        layout->addWidget(cCombo, 1, 7);

        layout->setColumnStretch(2, 0);
        layout->setColumnStretch(3, 0);
        layout->setColumnStretch(4, 0);
        layout->setColumnStretch(5, 0);
        layout->setColumnStretch(6, 0);
        layout->setColumnStretch(7, 0);
        layout->setColumnStretch(8, 1);

        group->setVisible(false);
        branchesLayout->addWidget(group);
        m_neutralBranchWidgets.append(group);
        m_neutralBranchDirectionCombos.append(dirCombo);
        m_neutralBranchACombos.append(aCombo);
        m_neutralBranchBCombos.append(bCombo);
        m_neutralBranchCCombos.append(cCombo);
        m_neutralBranchPrimaryCurrentSpins.append(primarySpin);
        m_neutralBranchSecondaryCurrentSpins.append(secondarySpin);
    }
    mainLayout->addWidget(neutralGroup);

    // ========== 电抗参数 ==========
    QGroupBox *reactanceGroup = new QGroupBox("电抗参数");
    reactanceGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *reactLayout = new QGridLayout(reactanceGroup);
    reactLayout->setSpacing(10);
    reactLayout->setColumnStretch(1, 1);
    reactLayout->setColumnStretch(3, 1);
    reactLayout->setContentsMargins(15, 10, 15, 10);

    reactLayout->addWidget(new QLabel("纵轴同步电抗Xd(pu):"), 0, 0);
    m_xdSpin = new QDoubleSpinBox(this);
    m_xdSpin->setRange(0, 100);
    m_xdSpin->setDecimals(4);
    m_xdSpin->setMinimumHeight(28);
    reactLayout->addWidget(m_xdSpin, 0, 1);

    reactLayout->addWidget(new QLabel("交轴同步电抗Xq(pu):"), 0, 2);
    m_xqSpin = new QDoubleSpinBox(this);
    m_xqSpin->setRange(0, 100);
    m_xqSpin->setDecimals(4);
    m_xqSpin->setMinimumHeight(28);
    reactLayout->addWidget(m_xqSpin, 0, 3);

    reactLayout->addWidget(new QLabel("系统联系电抗Xs(pu):"), 1, 0);
    m_xsSpin = new QDoubleSpinBox(this);
    m_xsSpin->setRange(0, 100);
    m_xsSpin->setDecimals(4);
    m_xsSpin->setMinimumHeight(28);
    reactLayout->addWidget(m_xsSpin, 1, 1);

    reactLayout->addWidget(new QLabel("暂态纵轴同步Xd'(pu):"), 1, 2);
    m_xdPrimeSpin = new QDoubleSpinBox(this);
    m_xdPrimeSpin->setRange(0, 100);
    m_xdPrimeSpin->setDecimals(4);
    m_xdPrimeSpin->setMinimumHeight(28);
    reactLayout->addWidget(m_xdPrimeSpin, 1, 3);
    mainLayout->addWidget(reactanceGroup);

    // ========== 按钮 ==========
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &GeneratorConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &GeneratorConfigDialog::reject);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox);
    buttonLayout->setContentsMargins(15, 5, 15, 5);
    mainLayout->addLayout(buttonLayout);

    // 将容器放入滚动区域
    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);
}

void GeneratorConfigDialog::loadChannelComboBoxes()
{
    // 电压通道
    QList<VoltageModuleChannelConfig> voltageChannels = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();
    auto fillVoltageCombo = [&](QComboBox *combo) {
        combo->clear();
        combo->addItem("无", -1);
        for (const auto &ch : voltageChannels) {
            QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
            combo->addItem(display, ch.id);
            m_voltageChannelMap[display] = ch.id;
        }
    };
    fillVoltageCombo(m_terminalZeroVoltageCombo);
    fillVoltageCombo(m_neutralZeroVoltageCombo);
    fillVoltageCombo(m_longitudinalZeroVoltageCombo);
    fillVoltageCombo(m_interPoleExcitationVoltageCombo);
    fillVoltageCombo(m_positiveGroundExcitationVoltageCombo);
    fillVoltageCombo(m_negativeGroundExcitationVoltageCombo);
    fillVoltageCombo(m_terminalVoltageACombo);
    fillVoltageCombo(m_terminalVoltageBCombo);
    fillVoltageCombo(m_terminalVoltageCCombo);

    // 电流通道
    QList<CurrentModuleChannelConfig> currentChannels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
    auto fillCurrentCombo = [&](QComboBox *combo) {
        combo->clear();
        combo->addItem("无", -1);
        for (const auto &ch : currentChannels) {
            QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
            combo->addItem(display, ch.id);
            m_currentChannelMap[display] = ch.id;
        }
    };
    fillCurrentCombo(m_zeroSequenceCrossCurrentCombo);
    fillCurrentCombo(m_excitationCurrentCombo);
    fillCurrentCombo(m_terminalCurrentACombo);
    fillCurrentCombo(m_terminalCurrentBCombo);
    fillCurrentCombo(m_terminalCurrentCCombo);

    for (int i = 0; i < 3; ++i) {
        fillCurrentCombo(m_neutralBranchACombos[i]);
        fillCurrentCombo(m_neutralBranchBCombos[i]);
        fillCurrentCombo(m_neutralBranchCCombos[i]);
    }
}

void GeneratorConfigDialog::onNeutralBranchCountChanged(int count)
{
    // 防御性检查：确保列表已初始化
    if (m_neutralBranchWidgets.size() < 3) {
        qWarning() << "GeneratorConfigDialog::onNeutralBranchCountChanged: widgets not initialized";
        return;
    }
    for (int i = 0; i < 3; ++i) {
        m_neutralBranchWidgets[i]->setVisible(i < count);
    }
}

void GeneratorConfigDialog::accept()
{
    if (m_nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "警告", "发电机名称不能为空！");
        return;
    }
    if (m_primaryVoltageSpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "额定电压必须大于0！");
        return;
    }
    if (m_ratedCapacitySpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "额定容量必须大于0！");
        return;
    }
    QDialog::accept();
}

QVariantMap GeneratorConfigDialog::getData() const
{
    QVariantMap data;
    data["id"] = m_configId;
    data["component_id"] = m_componentId;
    data["name"] = m_nameEdit->text().trimmed();
    data["category"] = m_categoryCombo->currentText();
    data["primary_voltage"] = m_primaryVoltageSpin->value();
    data["rated_capacity"] = m_ratedCapacitySpin->value();
    data["power_factor"] = m_powerFactorSpin->value();
    data["excitation_voltage"] = m_excitationVoltageSpin->value();
    data["rotor_current"] = m_rotorCurrentSpin->value();
    data["rotor_shunt_secondary"] = m_rotorShuntSecondarySpin->value();
    data["frequency"] = m_frequencySpin->value();
    data["no_load_excitation_voltage"] = m_noLoadExcitationVoltageSpin->value();
    data["terminal_current_direction"] = m_terminalCurrentDirectionCombo->currentData().toInt();
    data["excitation_type"] = m_excitationTypeCombo->currentText();

    auto getSelectedId = [](QComboBox* combo) { return combo ? combo->currentData().toInt() : -1; };
    data["terminal_zero_voltage_channel_id"] = getSelectedId(m_terminalZeroVoltageCombo);
    data["neutral_zero_voltage_channel_id"] = getSelectedId(m_neutralZeroVoltageCombo);
    data["longitudinal_zero_voltage_channel_id"] = getSelectedId(m_longitudinalZeroVoltageCombo);
    data["zero_sequence_cross_current_channel_id"] = getSelectedId(m_zeroSequenceCrossCurrentCombo);
    data["inter_pole_excitation_voltage_channel_id"] = getSelectedId(m_interPoleExcitationVoltageCombo);
    data["positive_ground_excitation_voltage_channel_id"] = getSelectedId(m_positiveGroundExcitationVoltageCombo);
    data["negative_ground_excitation_voltage_channel_id"] = getSelectedId(m_negativeGroundExcitationVoltageCombo);
    data["excitation_current_channel_id"] = getSelectedId(m_excitationCurrentCombo);
    data["terminal_voltage_a_channel_id"] = getSelectedId(m_terminalVoltageACombo);
    data["terminal_voltage_b_channel_id"] = getSelectedId(m_terminalVoltageBCombo);
    data["terminal_voltage_c_channel_id"] = getSelectedId(m_terminalVoltageCCombo);
    data["terminal_current_direction_flag"] = m_terminalCurrentDirectionFlagCombo->currentData().toInt();
    data["terminal_current_a_channel_id"] = getSelectedId(m_terminalCurrentACombo);
    data["terminal_current_b_channel_id"] = getSelectedId(m_terminalCurrentBCombo);
    data["terminal_current_c_channel_id"] = getSelectedId(m_terminalCurrentCCombo);

    data["neutral_branch_count"] = m_neutralBranchCountSpin->value();

    // 防御性检查：确保列表已初始化
    if (m_neutralBranchDirectionCombos.size() >= 3 &&
        m_neutralBranchACombos.size() >= 3 &&
        m_neutralBranchBCombos.size() >= 3 &&
        m_neutralBranchCCombos.size() >= 3 &&
        m_neutralBranchPrimaryCurrentSpins.size() >= 3 &&
        m_neutralBranchSecondaryCurrentSpins.size() >= 3) {
        for (int i = 0; i < 3; ++i) {
            data[QString("branch%1_direction").arg(i+1)] = m_neutralBranchDirectionCombos[i]->currentData().toInt();
            data[QString("branch%1_a_channel_id").arg(i+1)] = getSelectedId(m_neutralBranchACombos[i]);
            data[QString("branch%1_b_channel_id").arg(i+1)] = getSelectedId(m_neutralBranchBCombos[i]);
            data[QString("branch%1_c_channel_id").arg(i+1)] = getSelectedId(m_neutralBranchCCombos[i]);
            data[QString("branch%1_primary_current").arg(i+1)] = m_neutralBranchPrimaryCurrentSpins[i]->value();
            data[QString("branch%1_secondary_current").arg(i+1)] = m_neutralBranchSecondaryCurrentSpins[i]->value();
        }
    } else {
        qWarning() << "GeneratorConfigDialog::getData: branch combos not properly initialized";
    }

    data["xd"] = m_xdSpin->value();
    data["xq"] = m_xqSpin->value();
    data["xs"] = m_xsSpin->value();
    data["xd_prime"] = m_xdPrimeSpin->value();

    return data;
}

void GeneratorConfigDialog::setData(const QVariantMap &data)
{
    // 防御性检查：确保数据有效
    if (data.isEmpty()) {
        qWarning() << "GeneratorConfigDialog::setData: received empty data map";
        return;
    }

    m_configId = data.value("id").toInt();
    m_componentId = data.value("component_id").toInt();
    m_nameEdit->setText(data.value("name").toString());
    m_categoryCombo->setCurrentText(data.value("category").toString());
    m_primaryVoltageSpin->setValue(data.value("primary_voltage").toDouble());
    m_ratedCapacitySpin->setValue(data.value("rated_capacity").toDouble());
    m_powerFactorSpin->setValue(data.value("power_factor").toDouble());
    m_excitationVoltageSpin->setValue(data.value("excitation_voltage").toDouble());
    m_rotorCurrentSpin->setValue(data.value("rotor_current").toDouble());
    m_rotorShuntSecondarySpin->setValue(data.value("rotor_shunt_secondary").toDouble());
    m_frequencySpin->setValue(data.value("frequency").toDouble());
    m_noLoadExcitationVoltageSpin->setValue(data.value("no_load_excitation_voltage").toDouble());

    int dir = data.value("terminal_current_direction").toInt();
    int idx = m_terminalCurrentDirectionCombo->findData(dir);
    if (idx >= 0) m_terminalCurrentDirectionCombo->setCurrentIndex(idx);
    m_excitationTypeCombo->setCurrentText(data.value("excitation_type").toString());

    auto setComboById = [](QComboBox* combo, int id) {
        if (id <= 0) combo->setCurrentIndex(0);
        else {
            int idx = combo->findData(id);
            combo->setCurrentIndex(idx >= 0 ? idx : 0);
        }
    };
    setComboById(m_terminalZeroVoltageCombo, data.value("terminal_zero_voltage_channel_id").toInt());
    setComboById(m_neutralZeroVoltageCombo, data.value("neutral_zero_voltage_channel_id").toInt());
    setComboById(m_longitudinalZeroVoltageCombo, data.value("longitudinal_zero_voltage_channel_id").toInt());
    setComboById(m_zeroSequenceCrossCurrentCombo, data.value("zero_sequence_cross_current_channel_id").toInt());
    setComboById(m_interPoleExcitationVoltageCombo, data.value("inter_pole_excitation_voltage_channel_id").toInt());
    setComboById(m_positiveGroundExcitationVoltageCombo, data.value("positive_ground_excitation_voltage_channel_id").toInt());
    setComboById(m_negativeGroundExcitationVoltageCombo, data.value("negative_ground_excitation_voltage_channel_id").toInt());
    setComboById(m_excitationCurrentCombo, data.value("excitation_current_channel_id").toInt());
    setComboById(m_terminalVoltageACombo, data.value("terminal_voltage_a_channel_id").toInt());
    setComboById(m_terminalVoltageBCombo, data.value("terminal_voltage_b_channel_id").toInt());
    setComboById(m_terminalVoltageCCombo, data.value("terminal_voltage_c_channel_id").toInt());

    int flag = data.value("terminal_current_direction_flag").toInt();
    idx = m_terminalCurrentDirectionFlagCombo->findData(flag);
    if (idx >= 0) m_terminalCurrentDirectionFlagCombo->setCurrentIndex(idx);
    setComboById(m_terminalCurrentACombo, data.value("terminal_current_a_channel_id").toInt());
    setComboById(m_terminalCurrentBCombo, data.value("terminal_current_b_channel_id").toInt());
    setComboById(m_terminalCurrentCCombo, data.value("terminal_current_c_channel_id").toInt());

    // 防御性检查：确保中性分支数在有效范围内
    int branchCount = qBound(0, data.value("neutral_branch_count").toInt(), 3);
    m_neutralBranchCountSpin->setValue(branchCount);

    // 确保列表已初始化
    if (m_neutralBranchWidgets.size() < 3 || m_neutralBranchDirectionCombos.size() < 3) {
        qWarning() << "GeneratorConfigDialog::setData: branch widgets not properly initialized";
        return;
    }

    for (int i = 0; i < 3; ++i) {
        setComboById(m_neutralBranchDirectionCombos[i], data.value(QString("branch%1_direction").arg(i+1)).toInt());
        setComboById(m_neutralBranchACombos[i], data.value(QString("branch%1_a_channel_id").arg(i+1)).toInt());
        setComboById(m_neutralBranchBCombos[i], data.value(QString("branch%1_b_channel_id").arg(i+1)).toInt());
        setComboById(m_neutralBranchCCombos[i], data.value(QString("branch%1_c_channel_id").arg(i+1)).toInt());
        if (i < m_neutralBranchPrimaryCurrentSpins.size())
            m_neutralBranchPrimaryCurrentSpins[i]->setValue(data.value(QString("branch%1_primary_current").arg(i+1)).toDouble());
        if (i < m_neutralBranchSecondaryCurrentSpins.size())
            m_neutralBranchSecondaryCurrentSpins[i]->setValue(data.value(QString("branch%1_secondary_current").arg(i+1)).toDouble());
    }

    m_xdSpin->setValue(data.value("xd").toDouble());
    m_xqSpin->setValue(data.value("xq").toDouble());
    m_xsSpin->setValue(data.value("xs").toDouble());
    m_xdPrimeSpin->setValue(data.value("xd_prime").toDouble());
}
