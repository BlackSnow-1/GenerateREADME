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
    setMinimumWidth(1250);
    setMinimumHeight(800);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(15);

    // 通用样式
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
    const int comboMinWidth = 160;

    // ========== 基本信息 ==========
    QGroupBox *basicGroup = new QGroupBox("基本信息");
    basicGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *basicLayout = new QGridLayout(basicGroup);
    basicLayout->setSpacing(10);
    basicLayout->setColumnStretch(1, 1);
    basicLayout->setColumnStretch(3, 1);
    basicLayout->setColumnStretch(5, 1);
    basicLayout->setContentsMargins(15, 10, 15, 10);
    basicLayout->addWidget(new QLabel("名称:"), 0, 0);
    m_nameEdit = new QLineEdit;
    m_nameEdit->setMinimumHeight(28);
    m_nameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicLayout->addWidget(m_nameEdit, 0, 1);
    basicLayout->addWidget(new QLabel("类别:"), 0, 2);
    m_typeCombo = new QComboBox;
    m_typeCombo->setMinimumHeight(28);
    m_typeCombo->addItems({"主变", "厂用变", "励磁变"});
    connect(m_typeCombo, &QComboBox::currentTextChanged, this, &TransformerConfigDialog::onTypeChanged);
    basicLayout->addWidget(m_typeCombo, 0, 3);
    basicLayout->addWidget(new QLabel("绕组类型:"), 0, 4);
    m_windingCombo = new QComboBox;
    m_windingCombo->setMinimumHeight(28);
    m_windingCombo->addItems({"两卷变", "三卷变"});
    connect(m_windingCombo, &QComboBox::currentTextChanged, this, &TransformerConfigDialog::onWindingTypeChanged);
    basicLayout->addWidget(m_windingCombo, 0, 5);
    basicLayout->addWidget(new QLabel("额定容量:"), 0, 6);
    m_ratedCapacitySpin = new QDoubleSpinBox;
    m_ratedCapacitySpin->setRange(0, 10000);
    m_ratedCapacitySpin->setSuffix(" MVA");
    m_ratedCapacitySpin->setMinimumHeight(28);
    basicLayout->addWidget(m_ratedCapacitySpin, 0, 7);
    mainLayout->addWidget(basicGroup);

    // ========== 高压侧 ==========
    QGroupBox *hvGroup = new QGroupBox("高压侧");
    hvGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *hvLayout = new QGridLayout(hvGroup);
    hvLayout->setSpacing(6);
    hvLayout->setContentsMargins(15, 10, 15, 10);

    // 第1行：所有额定参数在一行
    hvLayout->addWidget(new QLabel("一次额定电压:"), 0, 0);
    m_hvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_hvPrimaryVoltageSpin->setRange(0, 1000);
    m_hvPrimaryVoltageSpin->setSuffix(" kV");
    m_hvPrimaryVoltageSpin->setMinimumHeight(28);
    m_hvPrimaryVoltageSpin->setMinimumWidth(80);
    hvLayout->addWidget(m_hvPrimaryVoltageSpin, 0, 1);

    hvLayout->addWidget(new QLabel("一次额定电流:"), 0, 2);
    m_hvPrimaryCurrentSpin = new QDoubleSpinBox;
    m_hvPrimaryCurrentSpin->setRange(0, 10000);
    m_hvPrimaryCurrentSpin->setSuffix(" A");
    m_hvPrimaryCurrentSpin->setValue(1000);
    m_hvPrimaryCurrentSpin->setMinimumHeight(28);
    m_hvPrimaryCurrentSpin->setMinimumWidth(80);
    hvLayout->addWidget(m_hvPrimaryCurrentSpin, 0, 3);

    hvLayout->addWidget(new QLabel("二次额定电流:"), 0, 4);
    m_hvSecondaryCurrentSpin = new QDoubleSpinBox;
    m_hvSecondaryCurrentSpin->setRange(0, 10000);
    m_hvSecondaryCurrentSpin->setSuffix(" A");
    m_hvSecondaryCurrentSpin->setValue(5);
    m_hvSecondaryCurrentSpin->setMinimumHeight(28);
    m_hvSecondaryCurrentSpin->setMinimumWidth(80);
    hvLayout->addWidget(m_hvSecondaryCurrentSpin, 0, 5);

    hvLayout->addWidget(new QLabel("电流分支数:"), 0, 6);
    m_hvBranchCountSpin = new QSpinBox;
    m_hvBranchCountSpin->setRange(1, 2);
    m_hvBranchCountSpin->setValue(1);
    m_hvBranchCountSpin->setMinimumHeight(28);
    m_hvBranchCountSpin->setMinimumWidth(60);
    connect(m_hvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onHvBranchCountChanged);
    hvLayout->addWidget(m_hvBranchCountSpin, 0, 7);

    hvLayout->addWidget(new QLabel("接线方式:"), 0, 8);
    m_hvConnectionCombo = new QComboBox;
    m_hvConnectionCombo->setMinimumHeight(28);
    m_hvConnectionCombo->setMinimumWidth(60);
    m_hvConnectionCombo->addItems({"Y", "D"});
    hvLayout->addWidget(m_hvConnectionCombo, 0, 9);
    hvLayout->setColumnStretch(10, 1);

    // 第2行：零序电流通道（嵌套Frame）
    QFrame *hvZeroSeqFrame = new QFrame;
    hvZeroSeqFrame->setObjectName("nestedFrame");
    hvZeroSeqFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *hvZeroLayout = new QGridLayout(hvZeroSeqFrame);
    hvZeroLayout->setSpacing(10);
    hvZeroLayout->setContentsMargins(12, 8, 12, 8);
    QLabel *hvZeroTitle = new QLabel("零序通道");
    hvZeroTitle->setStyleSheet(subTitleStyle);
    hvZeroLayout->addWidget(hvZeroTitle, 0, 0, 1, 6);

    hvLayout->addWidget(hvZeroSeqFrame, 1, 0, 1, 10);

    // 零序电流标签和控件
    m_hvZeroSeqCurrentLabel = new QLabel("零序电流:");
    hvZeroLayout->addWidget(m_hvZeroSeqCurrentLabel, 1, 0);
    m_hvZeroSeqCurrentCombo = new ChannelComboBox;
    m_hvZeroSeqCurrentCombo->setMinimumHeight(28);
    m_hvZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    hvZeroLayout->addWidget(m_hvZeroSeqCurrentCombo, 1, 1);

    m_hvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流:");
    hvZeroLayout->addWidget(m_hvGapZeroSeqCurrentLabel, 1, 2);
    m_hvGapZeroSeqCurrentCombo = new ChannelComboBox;
    m_hvGapZeroSeqCurrentCombo->setMinimumHeight(28);
    m_hvGapZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    hvZeroLayout->addWidget(m_hvGapZeroSeqCurrentCombo, 1, 3);

    m_hvZeroSeqVoltageLabel = new QLabel("零序电压:");
    hvZeroLayout->addWidget(m_hvZeroSeqVoltageLabel, 1, 4);
    m_hvZeroSeqVoltageCombo = new ChannelComboBox;
    m_hvZeroSeqVoltageCombo->setMinimumHeight(28);
    m_hvZeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    hvZeroLayout->addWidget(m_hvZeroSeqVoltageCombo, 1, 5);

    // 第3行：相电压通道（嵌套Frame）
    QFrame *hvVoltageFrame = new QFrame;
    hvVoltageFrame->setObjectName("nestedFrame");
    hvVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *hvVoltageLayout = new QGridLayout(hvVoltageFrame);
    hvVoltageLayout->setSpacing(10);
    hvVoltageLayout->setContentsMargins(12, 8, 12, 8);
    QLabel *hvVoltageTitle = new QLabel("相电压通道");
    hvVoltageTitle->setStyleSheet(subTitleStyle);
    hvVoltageLayout->addWidget(hvVoltageTitle, 0, 0, 1, 6);
    hvLayout->addWidget(hvVoltageFrame, 2, 0, 1, 10);

    hvVoltageLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    m_hvVoltageACombo = new ChannelComboBox;
    m_hvVoltageACombo->setMinimumHeight(28);
    m_hvVoltageACombo->setMinimumWidth(comboMinWidth);
    hvVoltageLayout->addWidget(m_hvVoltageACombo, 1, 1);
    hvVoltageLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    m_hvVoltageBCombo = new ChannelComboBox;
    m_hvVoltageBCombo->setMinimumHeight(28);
    m_hvVoltageBCombo->setMinimumWidth(comboMinWidth);
    hvVoltageLayout->addWidget(m_hvVoltageBCombo, 1, 3);
    hvVoltageLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    m_hvVoltageCCombo = new ChannelComboBox;
    m_hvVoltageCCombo->setMinimumHeight(28);
    m_hvVoltageCCombo->setMinimumWidth(comboMinWidth);
    hvVoltageLayout->addWidget(m_hvVoltageCCombo, 1, 5);

    // 第4行：分支电流（嵌套Frame）
//    hvLayout->addWidget(new QLabel("分支电流:"), 5, 0);
    m_hvBranchGroupWidget = new QWidget;
    m_hvBranchLayout = new QVBoxLayout(m_hvBranchGroupWidget);
    m_hvBranchLayout->setSpacing(8);
    m_hvBranchLayout->setContentsMargins(0, 4, 0, 0);
    hvLayout->addWidget(m_hvBranchGroupWidget, 3, 0, 1, 10);

    mainLayout->addWidget(hvGroup);

    // ========== 中压侧 ==========
    m_mvGroup = new QFrame;
    m_mvGroup->setObjectName("mvGroup");
    m_mvGroup->setStyleSheet(R"(
        QFrame#mvGroup {
            border: 1px solid #999;
            border-radius: 4px;
            margin-top: 10px;
            padding: 10px;
        }
    )");
    QGridLayout *mvLayout = new QGridLayout(m_mvGroup);
    mvLayout->setSpacing(6);
    mvLayout->setContentsMargins(15, 10, 15, 10);

    QLabel *mvTitle = new QLabel("中压侧");
    mvTitle->setStyleSheet("font-weight: bold; font-size: 14px;");
    mvLayout->addWidget(mvTitle, 0, 0, 1, 10);

    // 第1行：所有额定参数在一行
    mvLayout->addWidget(new QLabel("一次额定电压:"), 1, 0);
    m_mvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_mvPrimaryVoltageSpin->setRange(0, 1000);
    m_mvPrimaryVoltageSpin->setSuffix(" kV");
    m_mvPrimaryVoltageSpin->setMinimumHeight(28);
    m_mvPrimaryVoltageSpin->setMinimumWidth(80);
    mvLayout->addWidget(m_mvPrimaryVoltageSpin, 1, 1);

    mvLayout->addWidget(new QLabel("一次额定电流:"), 1, 2);
    m_mvPrimaryCurrentSpin = new QDoubleSpinBox;
    m_mvPrimaryCurrentSpin->setRange(0, 10000);
    m_mvPrimaryCurrentSpin->setSuffix(" A");
    m_mvPrimaryCurrentSpin->setValue(1000);
    m_mvPrimaryCurrentSpin->setMinimumHeight(28);
    m_mvPrimaryCurrentSpin->setMinimumWidth(80);
    mvLayout->addWidget(m_mvPrimaryCurrentSpin, 1, 3);

    mvLayout->addWidget(new QLabel("二次额定电流:"), 1, 4);
    m_mvSecondaryCurrentSpin = new QDoubleSpinBox;
    m_mvSecondaryCurrentSpin->setRange(0, 10000);
    m_mvSecondaryCurrentSpin->setSuffix(" A");
    m_mvSecondaryCurrentSpin->setValue(5);
    m_mvSecondaryCurrentSpin->setMinimumHeight(28);
    m_mvSecondaryCurrentSpin->setMinimumWidth(80);
    mvLayout->addWidget(m_mvSecondaryCurrentSpin, 1, 5);

    mvLayout->addWidget(new QLabel("电流分支数:"), 1, 6);
    m_mvBranchCountSpin = new QSpinBox;
    m_mvBranchCountSpin->setRange(1, 2);
    m_mvBranchCountSpin->setValue(1);
    m_mvBranchCountSpin->setMinimumHeight(28);
    m_mvBranchCountSpin->setMinimumWidth(60);
    connect(m_mvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onMvBranchCountChanged);
    mvLayout->addWidget(m_mvBranchCountSpin, 1, 7);

    mvLayout->addWidget(new QLabel("接线方式:"), 1, 8);
    m_mvConnectionCombo = new QComboBox;
    m_mvConnectionCombo->setMinimumHeight(28);
    m_mvConnectionCombo->setMinimumWidth(60);
    m_mvConnectionCombo->addItems({"Y12", "Y6", "D1", "D5","D7","D11"});
    mvLayout->addWidget(m_mvConnectionCombo, 1, 9);
    mvLayout->setColumnStretch(10, 1);

    // 零序通道
    QFrame *mvZeroSeqFrame = new QFrame;
    mvZeroSeqFrame->setObjectName("nestedFrame");
    mvZeroSeqFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *mvZeroLayout = new QGridLayout(mvZeroSeqFrame);
    mvZeroLayout->setSpacing(10);
    mvZeroLayout->setContentsMargins(12, 8, 12, 8);
    QLabel *mvZeroTitle = new QLabel("零序通道");
    mvZeroTitle->setStyleSheet(subTitleStyle);
    mvZeroLayout->addWidget(mvZeroTitle, 0, 0, 1, 6);
    mvLayout->addWidget(mvZeroSeqFrame, 2, 0, 1, 10);

    m_mvZeroSeqCurrentLabel = new QLabel("零序电流:");
    mvZeroLayout->addWidget(m_mvZeroSeqCurrentLabel, 1, 0);
    m_mvZeroSeqCurrentCombo = new ChannelComboBox;
    m_mvZeroSeqCurrentCombo->setMinimumHeight(28);
    m_mvZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    mvZeroLayout->addWidget(m_mvZeroSeqCurrentCombo, 1, 1);

    m_mvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流:");
    mvZeroLayout->addWidget(m_mvGapZeroSeqCurrentLabel, 1, 2);
    m_mvGapZeroSeqCurrentCombo = new ChannelComboBox;
    m_mvGapZeroSeqCurrentCombo->setMinimumHeight(28);
    m_mvGapZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    mvZeroLayout->addWidget(m_mvGapZeroSeqCurrentCombo, 1, 3);

    m_mvZeroSeqVoltageLabel = new QLabel("零序电压:");
    mvZeroLayout->addWidget(m_mvZeroSeqVoltageLabel, 1, 4);
    m_mvZeroSeqVoltageCombo = new ChannelComboBox;
    m_mvZeroSeqVoltageCombo->setMinimumHeight(28);
    m_mvZeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    mvZeroLayout->addWidget(m_mvZeroSeqVoltageCombo, 1, 5);

    // 相电压通道
    QFrame *mvVoltageFrame = new QFrame;
    mvVoltageFrame->setObjectName("nestedFrame");
    mvVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *mvVoltageLayout = new QGridLayout(mvVoltageFrame);
    mvVoltageLayout->setSpacing(10);
    mvVoltageLayout->setContentsMargins(12, 8, 12, 8);
    QLabel *mvVoltageTitle = new QLabel("相电压通道");
    mvVoltageTitle->setStyleSheet(subTitleStyle);
    mvVoltageLayout->addWidget(mvVoltageTitle, 0, 0, 1, 6);
    mvLayout->addWidget(mvVoltageFrame, 3, 0, 1, 10);

    mvVoltageLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    m_mvVoltageACombo = new ChannelComboBox;
    m_mvVoltageACombo->setMinimumHeight(28);
    m_mvVoltageACombo->setMinimumWidth(comboMinWidth);
    mvVoltageLayout->addWidget(m_mvVoltageACombo, 1, 1);
    mvVoltageLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    m_mvVoltageBCombo = new ChannelComboBox;
    m_mvVoltageBCombo->setMinimumHeight(28);
    m_mvVoltageBCombo->setMinimumWidth(comboMinWidth);
    mvVoltageLayout->addWidget(m_mvVoltageBCombo, 1, 3);
    mvVoltageLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    m_mvVoltageCCombo = new ChannelComboBox;
    m_mvVoltageCCombo->setMinimumHeight(28);
    m_mvVoltageCCombo->setMinimumWidth(comboMinWidth);
    mvVoltageLayout->addWidget(m_mvVoltageCCombo, 1, 5);

//    mvLayout->addWidget(new QLabel("分支电流:"), 6, 0);
    m_mvBranchGroupWidget = new QWidget;
    m_mvBranchLayout = new QVBoxLayout(m_mvBranchGroupWidget);
    m_mvBranchLayout->setSpacing(8);
    m_mvBranchLayout->setContentsMargins(0, 4, 0, 0);
    mvLayout->addWidget(m_mvBranchGroupWidget, 4, 0, 1, 10);

    m_mvGroup->setVisible(false);
    mainLayout->addWidget(m_mvGroup);

    // ========== 低压侧 ==========
    QGroupBox *lvGroup = new QGroupBox("低压侧");
    lvGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *lvLayout = new QGridLayout(lvGroup);
    lvLayout->setSpacing(6);
    lvLayout->setContentsMargins(15, 10, 15, 10);

    // 第1行：所有额定参数在一行
    lvLayout->addWidget(new QLabel("一次额定电压:"), 0, 0);
    m_lvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_lvPrimaryVoltageSpin->setRange(0, 1000);
    m_lvPrimaryVoltageSpin->setSuffix(" kV");
    m_lvPrimaryVoltageSpin->setMinimumHeight(28);
    m_lvPrimaryVoltageSpin->setMinimumWidth(80);
    lvLayout->addWidget(m_lvPrimaryVoltageSpin, 0, 1);

    lvLayout->addWidget(new QLabel("一次额定电流:"), 0, 2);
    m_lvPrimaryCurrentSpin = new QDoubleSpinBox;
    m_lvPrimaryCurrentSpin->setRange(0, 10000);
    m_lvPrimaryCurrentSpin->setSuffix(" A");
    m_lvPrimaryCurrentSpin->setValue(1000);
    m_lvPrimaryCurrentSpin->setMinimumHeight(28);
    m_lvPrimaryCurrentSpin->setMinimumWidth(80);
    lvLayout->addWidget(m_lvPrimaryCurrentSpin, 0, 3);

    lvLayout->addWidget(new QLabel("二次额定电流:"), 0, 4);
    m_lvSecondaryCurrentSpin = new QDoubleSpinBox;
    m_lvSecondaryCurrentSpin->setRange(0, 10000);
    m_lvSecondaryCurrentSpin->setSuffix(" A");
    m_lvSecondaryCurrentSpin->setValue(5);
    m_lvSecondaryCurrentSpin->setMinimumHeight(28);
    m_lvSecondaryCurrentSpin->setMinimumWidth(80);
    lvLayout->addWidget(m_lvSecondaryCurrentSpin, 0, 5);

    lvLayout->addWidget(new QLabel("电流分支数:"), 0, 6);
    m_lvBranchCountSpin = new QSpinBox;
    m_lvBranchCountSpin->setRange(1, 3);
    m_lvBranchCountSpin->setValue(1);
    m_lvBranchCountSpin->setMinimumHeight(28);
    m_lvBranchCountSpin->setMinimumWidth(60);
    connect(m_lvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onLvBranchCountChanged);
    lvLayout->addWidget(m_lvBranchCountSpin, 0, 7);

    lvLayout->addWidget(new QLabel("接线方式:"), 0, 8);
    m_lvConnectionCombo = new QComboBox;
    m_lvConnectionCombo->setMinimumHeight(28);
    m_lvConnectionCombo->setMinimumWidth(60);
    m_lvConnectionCombo->addItems({"Y12", "Y6", "D1", "D5","D7","D11"});
    lvLayout->addWidget(m_lvConnectionCombo, 0, 9);
    lvLayout->setColumnStretch(10, 1);

    // 零序通道
    QFrame *lvZeroSeqFrame = new QFrame;
    lvZeroSeqFrame->setObjectName("nestedFrame");
    lvZeroSeqFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *lvZeroLayout = new QGridLayout(lvZeroSeqFrame);
    lvZeroLayout->setSpacing(10);
    lvZeroLayout->setContentsMargins(12, 8, 12, 8);
    QLabel *lvZeroTitle = new QLabel("零序通道");
    lvZeroTitle->setStyleSheet(subTitleStyle);
    lvZeroLayout->addWidget(lvZeroTitle, 0, 0, 1, 6);
    lvLayout->addWidget(lvZeroSeqFrame, 1, 0, 1, 10);

    m_lvZeroSeqCurrentLabel = new QLabel("零序电流:");
    lvZeroLayout->addWidget(m_lvZeroSeqCurrentLabel, 1, 0);
    m_lvZeroSeqCurrentCombo = new ChannelComboBox;
    m_lvZeroSeqCurrentCombo->setMinimumHeight(28);
    m_lvZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    lvZeroLayout->addWidget(m_lvZeroSeqCurrentCombo, 1, 1);

    m_lvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流:");
    lvZeroLayout->addWidget(m_lvGapZeroSeqCurrentLabel, 1, 2);
    m_lvGapZeroSeqCurrentCombo = new ChannelComboBox;
    m_lvGapZeroSeqCurrentCombo->setMinimumHeight(28);
    m_lvGapZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    lvZeroLayout->addWidget(m_lvGapZeroSeqCurrentCombo, 1, 3);

    m_lvZeroSeqVoltageLabel = new QLabel("零序电压:");
    lvZeroLayout->addWidget(m_lvZeroSeqVoltageLabel, 1, 4);
    m_lvZeroSeqVoltageCombo = new ChannelComboBox;
    m_lvZeroSeqVoltageCombo->setMinimumHeight(28);
    m_lvZeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    lvZeroLayout->addWidget(m_lvZeroSeqVoltageCombo, 1, 5);

    // 相电压通道
    QFrame *lvVoltageFrame = new QFrame;
    lvVoltageFrame->setObjectName("nestedFrame");
    lvVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *lvVoltageLayout = new QGridLayout(lvVoltageFrame);
    lvVoltageLayout->setSpacing(10);
    lvVoltageLayout->setContentsMargins(12, 8, 12, 8);
    QLabel *lvVoltageTitle = new QLabel("相电压通道");
    lvVoltageTitle->setStyleSheet(subTitleStyle);
    lvVoltageLayout->addWidget(lvVoltageTitle, 0, 0, 1, 6);
    lvLayout->addWidget(lvVoltageFrame, 2, 0, 1, 10);

    lvVoltageLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    m_lvVoltageACombo = new ChannelComboBox;
    m_lvVoltageACombo->setMinimumHeight(28);
    m_lvVoltageACombo->setMinimumWidth(comboMinWidth);
    lvVoltageLayout->addWidget(m_lvVoltageACombo, 1, 1);
    lvVoltageLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    m_lvVoltageBCombo = new ChannelComboBox;
    m_lvVoltageBCombo->setMinimumHeight(28);
    m_lvVoltageBCombo->setMinimumWidth(comboMinWidth);
    lvVoltageLayout->addWidget(m_lvVoltageBCombo, 1, 3);
    lvVoltageLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    m_lvVoltageCCombo = new ChannelComboBox;
    m_lvVoltageCCombo->setMinimumHeight(28);
    m_lvVoltageCCombo->setMinimumWidth(comboMinWidth);
    lvVoltageLayout->addWidget(m_lvVoltageCCombo, 1, 5);

//    lvLayout->addWidget(new QLabel("分支电流:"), 5, 0);
    m_lvBranchGroupWidget = new QWidget;
    m_lvBranchLayout = new QVBoxLayout(m_lvBranchGroupWidget);
    m_lvBranchLayout->setSpacing(8);
    m_lvBranchLayout->setContentsMargins(0, 4, 0, 0);
    lvLayout->addWidget(m_lvBranchGroupWidget, 3, 0, 1, 10);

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
        priCurrentSpin->setMinimumHeight(28);
        priCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(priCurrentSpin, 1, 1);

        branchLayout->addWidget(new QLabel("二次额定电流:"), 1, 2);
        QDoubleSpinBox *secCurrentSpin = new QDoubleSpinBox;
        secCurrentSpin->setRange(0, 10000);
        secCurrentSpin->setSuffix(" A");
        secCurrentSpin->setValue(5);
        secCurrentSpin->setMinimumHeight(28);
        secCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(secCurrentSpin, 1, 3);

        branchLayout->addWidget(new QLabel("方向:"), 1, 4);
        QComboBox *dirCombo = new QComboBox;
        dirCombo->setMinimumHeight(28);
        dirCombo->setMinimumWidth(90);
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        branchLayout->addWidget(dirCombo, 1, 5);

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](ChannelComboBox *cb) {
            cb->setMinimumHeight(28);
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
        priCurrentSpin->setMinimumHeight(28);
        priCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(priCurrentSpin, 1, 1);

        branchLayout->addWidget(new QLabel("二次额定电流:"), 1, 2);
        QDoubleSpinBox *secCurrentSpin = new QDoubleSpinBox;
        secCurrentSpin->setRange(0, 10000);
        secCurrentSpin->setSuffix(" A");
        secCurrentSpin->setValue(5);
        secCurrentSpin->setMinimumHeight(28);
        secCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(secCurrentSpin, 1, 3);

        branchLayout->addWidget(new QLabel("方向:"), 1, 4);
        QComboBox *dirCombo = new QComboBox;
        dirCombo->setMinimumHeight(28);
        dirCombo->setMinimumWidth(90);
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        branchLayout->addWidget(dirCombo, 1, 5);

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](ChannelComboBox *cb) {
            cb->setMinimumHeight(28);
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
        priCurrentSpin->setMinimumHeight(28);
        priCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(priCurrentSpin, 1, 1);

        branchLayout->addWidget(new QLabel("二次额定电流:"), 1, 2);
        QDoubleSpinBox *secCurrentSpin = new QDoubleSpinBox;
        secCurrentSpin->setRange(0, 10000);
        secCurrentSpin->setSuffix(" A");
        secCurrentSpin->setValue(5);
        secCurrentSpin->setMinimumHeight(28);
        secCurrentSpin->setMinimumWidth(90);
        branchLayout->addWidget(secCurrentSpin, 1, 3);

        branchLayout->addWidget(new QLabel("方向:"), 1, 4);
        QComboBox *dirCombo = new QComboBox;
        dirCombo->setMinimumHeight(28);
        dirCombo->setMinimumWidth(90);
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        branchLayout->addWidget(dirCombo, 1, 5);

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](ChannelComboBox *cb) {
            cb->setMinimumHeight(28);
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
    data["hv_primary_current"] = m_hvPrimaryCurrentSpin->value();
    data["hv_secondary_current"] = m_hvSecondaryCurrentSpin->value();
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
    data["mv_primary_current"] = m_mvPrimaryCurrentSpin->value();
    data["mv_secondary_current"] = m_mvSecondaryCurrentSpin->value();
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
    data["lv_primary_current"] = m_lvPrimaryCurrentSpin->value();
    data["lv_secondary_current"] = m_lvSecondaryCurrentSpin->value();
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
    m_hvPrimaryCurrentSpin->setValue(data["hv_primary_current"].toDouble());
    m_hvSecondaryCurrentSpin->setValue(data["hv_secondary_current"].toDouble());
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
    m_mvPrimaryCurrentSpin->setValue(data["mv_primary_current"].toDouble());
    m_mvSecondaryCurrentSpin->setValue(data["mv_secondary_current"].toDouble());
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
    m_lvPrimaryCurrentSpin->setValue(data["lv_primary_current"].toDouble());
    m_lvSecondaryCurrentSpin->setValue(data["lv_secondary_current"].toDouble());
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
