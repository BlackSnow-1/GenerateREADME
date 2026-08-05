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
#include <QStandardItemModel>

TransformerConfigDialog::TransformerConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadChannelComboBoxes();
    onHvBranchCountChanged(m_hvBranchCountSpin->value());
    onMvBranchCountChanged(m_mvBranchCountSpin->value());
    onLvBranchCountChanged(m_lvBranchCountSpin->value());
}

void TransformerConfigDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    syncRatedGroupWidth();
}

void TransformerConfigDialog::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    syncRatedGroupWidth();
}

void TransformerConfigDialog::syncRatedGroupWidth()
{
    if (m_ratedGroupForWidthSync && m_basicGroupForWidthSync) {
        int targetWidth = m_basicGroupForWidthSync->width();
        if (targetWidth > 0) {
            m_ratedGroupForWidthSync->setFixedWidth(targetWidth);
        }
    }
}

void TransformerConfigDialog::setupUI()
{
    setWindowTitle("变压器配置");
    setMinimumWidth(1650);
    setMinimumHeight(720);

    // ========== 通用样式（与发电机界面完全一致）==========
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

    const QString nestedFrameStyle = R"(
        QFrame#nestedFrame {
            border: 1px solid #bbb;
            border-radius: 4px;
            background-color: transparent;
            margin-top: 4px;
        }
    )";

    const QString subTitleStyle = "font-weight: bold; color: #333;";
    const int comboMinWidth = 150;

    // ========== 滚动区域容器 ==========
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(6, 6, 6, 6);

    // ========== 基本信息（无GroupBox，直接嵌入主布局）==========
    QFrame *basicFrame = new QFrame;
    basicFrame->setObjectName("nestedFrame");
    basicFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *basicLayout = new QGridLayout(basicFrame);
    basicLayout->setSpacing(10);
    basicLayout->setContentsMargins(10, 6, 10, 6);

    QLabel *basicTitle = new QLabel("基本信息");
    basicTitle->setStyleSheet("font-weight: bold; color: #333;");
    basicLayout->addWidget(basicTitle, 0, 0, 1, 2);

    basicLayout->addWidget(new QLabel("名称:"), 1, 0);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setMinimumHeight(22);
    m_nameEdit->setMinimumWidth(150);
    m_nameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicLayout->addWidget(m_nameEdit, 1, 1);

    basicLayout->addWidget(new QLabel("类别:"), 1, 2);
    m_typeCombo = new QComboBox(this);
    m_typeCombo->setMinimumHeight(22);
    m_typeCombo->setMinimumWidth(100);
    m_typeCombo->addItems({"主变", "厂用变", "励磁变"});
    connect(m_typeCombo, &QComboBox::currentTextChanged, this, &TransformerConfigDialog::onTypeChanged);
    basicLayout->addWidget(m_typeCombo, 1, 3);

    basicLayout->addWidget(new QLabel("绕组类型:"), 1, 4);
    m_windingCombo = new QComboBox(this);
    m_windingCombo->setMinimumHeight(22);
    m_windingCombo->setMinimumWidth(100);
    m_windingCombo->addItems({"两卷变", "三卷变"});
    connect(m_windingCombo, &QComboBox::currentTextChanged, this, &TransformerConfigDialog::onWindingTypeChanged);
    basicLayout->addWidget(m_windingCombo, 1, 5);

    basicLayout->addWidget(new QLabel("额定容量(MVA):"), 1, 6);
    m_ratedCapacitySpin = new QDoubleSpinBox(this);
    m_ratedCapacitySpin->setRange(0, 10000);
    m_ratedCapacitySpin->setSuffix(" MVA");
    m_ratedCapacitySpin->setMinimumHeight(22);
    m_ratedCapacitySpin->setMinimumWidth(90);
    basicLayout->addWidget(m_ratedCapacitySpin, 1, 7);
    basicLayout->setColumnStretch(8, 1);

    mainLayout->addWidget(basicFrame);

    // ========== 高压侧 ==========
    QGroupBox *hvGroup = new QGroupBox("高压侧");
    hvGroup->setStyleSheet(groupBoxStyle);
    m_ratedGroupForWidthSync = hvGroup;
    QVBoxLayout *hvVBox = new QVBoxLayout(hvGroup);
    hvVBox->setSpacing(6);
    hvVBox->setContentsMargins(10, 6, 10, 6);

    // 高压侧额定参数Frame
    QFrame *hvRatedFrame = new QFrame;
    hvRatedFrame->setObjectName("nestedFrame");
    hvRatedFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *hvRatedLayout = new QGridLayout(hvRatedFrame);
    hvRatedLayout->setSpacing(6);
    hvRatedLayout->setContentsMargins(8, 4, 8, 4);

    QLabel *hvRatedTitle = new QLabel("额定参数");
    hvRatedTitle->setStyleSheet(subTitleStyle);
    hvRatedLayout->addWidget(hvRatedTitle, 0, 0, 1, 10);

    hvRatedLayout->addWidget(new QLabel("一次额定电压:"), 1, 0);
    m_hvPrimaryVoltageSpin = new QDoubleSpinBox(this);
    m_hvPrimaryVoltageSpin->setRange(0, 1000);
    m_hvPrimaryVoltageSpin->setSuffix(" kV");
    m_hvPrimaryVoltageSpin->setMinimumHeight(22);
    m_hvPrimaryVoltageSpin->setMinimumWidth(90);
    hvRatedLayout->addWidget(m_hvPrimaryVoltageSpin, 1, 1);

    hvRatedLayout->addWidget(new QLabel("一次额定电流:"), 1, 2);
    m_hvPrimaryCurrentSpin = new QDoubleSpinBox(this);
    m_hvPrimaryCurrentSpin->setRange(0, 10000);
    m_hvPrimaryCurrentSpin->setSuffix(" A");
    m_hvPrimaryCurrentSpin->setValue(1000);
    m_hvPrimaryCurrentSpin->setMinimumHeight(22);
    m_hvPrimaryCurrentSpin->setMinimumWidth(90);
    hvRatedLayout->addWidget(m_hvPrimaryCurrentSpin, 1, 3);

    hvRatedLayout->addWidget(new QLabel("二次额定电流:"), 1, 4);
    m_hvSecondaryCurrentSpin = new QDoubleSpinBox(this);
    m_hvSecondaryCurrentSpin->setRange(0, 10000);
    m_hvSecondaryCurrentSpin->setSuffix(" A");
    m_hvSecondaryCurrentSpin->setValue(5);
    m_hvSecondaryCurrentSpin->setMinimumHeight(22);
    m_hvSecondaryCurrentSpin->setMinimumWidth(90);
    hvRatedLayout->addWidget(m_hvSecondaryCurrentSpin, 1, 5);

    hvRatedLayout->addWidget(new QLabel("电流分支数:"), 1, 6);
    m_hvBranchCountSpin = new QSpinBox(this);
    m_hvBranchCountSpin->setRange(1, 2);
    m_hvBranchCountSpin->setValue(1);
    m_hvBranchCountSpin->setMinimumHeight(22);
    m_hvBranchCountSpin->setMinimumWidth(80);
    connect(m_hvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onHvBranchCountChanged);
    hvRatedLayout->addWidget(m_hvBranchCountSpin, 1, 7);

    hvRatedLayout->addWidget(new QLabel("接线方式:"), 1, 8);
    m_hvConnectionCombo = new QComboBox(this);
    m_hvConnectionCombo->setMinimumHeight(22);
    m_hvConnectionCombo->setMinimumWidth(80);
    m_hvConnectionCombo->addItems({"Y", "D"});
    hvRatedLayout->addWidget(m_hvConnectionCombo, 1, 9);
    hvRatedLayout->setColumnStretch(10, 1);
    hvVBox->addWidget(hvRatedFrame);

    // 高压侧零序通道Frame
    QFrame *hvZeroSeqFrame = new QFrame;
    hvZeroSeqFrame->setObjectName("nestedFrame");
    hvZeroSeqFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *hvZeroLayout = new QGridLayout(hvZeroSeqFrame);
    hvZeroLayout->setSpacing(6);
    hvZeroLayout->setContentsMargins(8, 4, 8, 4);
    QLabel *hvZeroTitle = new QLabel("零序通道");
    hvZeroTitle->setStyleSheet(subTitleStyle);
    hvZeroLayout->addWidget(hvZeroTitle, 0, 0, 1, 6);

    m_hvZeroSeqCurrentLabel = new QLabel("零序电流:");
    hvZeroLayout->addWidget(m_hvZeroSeqCurrentLabel, 1, 0);
    m_hvZeroSeqCurrentCombo = new ChannelComboBox(this);
    m_hvZeroSeqCurrentCombo->setMinimumHeight(22);
    m_hvZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    hvZeroLayout->addWidget(m_hvZeroSeqCurrentCombo, 1, 1);

    m_hvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流:");
    hvZeroLayout->addWidget(m_hvGapZeroSeqCurrentLabel, 1, 2);
    m_hvGapZeroSeqCurrentCombo = new ChannelComboBox(this);
    m_hvGapZeroSeqCurrentCombo->setMinimumHeight(22);
    m_hvGapZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    hvZeroLayout->addWidget(m_hvGapZeroSeqCurrentCombo, 1, 3);

    m_hvZeroSeqVoltageLabel = new QLabel("零序电压:");
    hvZeroLayout->addWidget(m_hvZeroSeqVoltageLabel, 1, 4);
    m_hvZeroSeqVoltageCombo = new ChannelComboBox(this);
    m_hvZeroSeqVoltageCombo->setMinimumHeight(22);
    m_hvZeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    hvZeroLayout->addWidget(m_hvZeroSeqVoltageCombo, 1, 5);
    hvZeroLayout->setColumnStretch(6, 1);
    hvVBox->addWidget(hvZeroSeqFrame);

    // 高压侧相电压通道Frame
    QFrame *hvVoltageFrame = new QFrame;
    hvVoltageFrame->setObjectName("nestedFrame");
    hvVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *hvVoltageLayout = new QGridLayout(hvVoltageFrame);
    hvVoltageLayout->setSpacing(6);
    hvVoltageLayout->setContentsMargins(8, 4, 8, 4);
    QLabel *hvVoltageTitle = new QLabel("相电压通道");
    hvVoltageTitle->setStyleSheet(subTitleStyle);
    hvVoltageLayout->addWidget(hvVoltageTitle, 0, 0, 1, 6);

    hvVoltageLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    m_hvVoltageACombo = new ChannelComboBox(this);
    m_hvVoltageACombo->setMinimumHeight(22);
    m_hvVoltageACombo->setMinimumWidth(comboMinWidth);
    hvVoltageLayout->addWidget(m_hvVoltageACombo, 1, 1);
    hvVoltageLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    m_hvVoltageBCombo = new ChannelComboBox(this);
    m_hvVoltageBCombo->setMinimumHeight(22);
    m_hvVoltageBCombo->setMinimumWidth(comboMinWidth);
    hvVoltageLayout->addWidget(m_hvVoltageBCombo, 1, 3);
    hvVoltageLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    m_hvVoltageCCombo = new ChannelComboBox(this);
    m_hvVoltageCCombo->setMinimumHeight(22);
    m_hvVoltageCCombo->setMinimumWidth(comboMinWidth);
    hvVoltageLayout->addWidget(m_hvVoltageCCombo, 1, 5);
    hvVoltageLayout->setColumnStretch(6, 1);
    hvVBox->addWidget(hvVoltageFrame);

    // 高压侧分支组
    m_hvBranchGroupWidget = new QWidget;
    m_hvBranchLayout = new QVBoxLayout(m_hvBranchGroupWidget);
    m_hvBranchLayout->setSpacing(6);
    m_hvBranchLayout->setContentsMargins(0, 0, 0, 0);
    hvVBox->addWidget(m_hvBranchGroupWidget);

    mainLayout->addWidget(hvGroup);

    // ========== 中压侧 ==========
    m_mvGroup = new QFrame;
    m_mvGroup->setObjectName("nestedFrame");
    m_mvGroup->setStyleSheet(nestedFrameStyle);
    QVBoxLayout *mvVBox = new QVBoxLayout(m_mvGroup);
    mvVBox->setSpacing(6);
    mvVBox->setContentsMargins(10, 6, 10, 6);

    QLabel *mvTitle = new QLabel("中压侧");
    mvTitle->setStyleSheet("font-weight: bold; color: #333;");
    mvVBox->addWidget(mvTitle);

    // 中压侧额定参数Frame
    QFrame *mvRatedFrame = new QFrame;
    mvRatedFrame->setObjectName("nestedFrame");
    mvRatedFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *mvRatedLayout = new QGridLayout(mvRatedFrame);
    mvRatedLayout->setSpacing(6);
    mvRatedLayout->setContentsMargins(8, 4, 8, 4);

    QLabel *mvRatedTitle = new QLabel("额定参数");
    mvRatedTitle->setStyleSheet(subTitleStyle);
    mvRatedLayout->addWidget(mvRatedTitle, 0, 0, 1, 10);

    mvRatedLayout->addWidget(new QLabel("一次额定电压:"), 1, 0);
    m_mvPrimaryVoltageSpin = new QDoubleSpinBox(this);
    m_mvPrimaryVoltageSpin->setRange(0, 1000);
    m_mvPrimaryVoltageSpin->setSuffix(" kV");
    m_mvPrimaryVoltageSpin->setMinimumHeight(22);
    m_mvPrimaryVoltageSpin->setMinimumWidth(90);
    mvRatedLayout->addWidget(m_mvPrimaryVoltageSpin, 1, 1);

    mvRatedLayout->addWidget(new QLabel("一次额定电流:"), 1, 2);
    m_mvPrimaryCurrentSpin = new QDoubleSpinBox(this);
    m_mvPrimaryCurrentSpin->setRange(0, 10000);
    m_mvPrimaryCurrentSpin->setSuffix(" A");
    m_mvPrimaryCurrentSpin->setValue(1000);
    m_mvPrimaryCurrentSpin->setMinimumHeight(22);
    m_mvPrimaryCurrentSpin->setMinimumWidth(90);
    mvRatedLayout->addWidget(m_mvPrimaryCurrentSpin, 1, 3);

    mvRatedLayout->addWidget(new QLabel("二次额定电流:"), 1, 4);
    m_mvSecondaryCurrentSpin = new QDoubleSpinBox(this);
    m_mvSecondaryCurrentSpin->setRange(0, 10000);
    m_mvSecondaryCurrentSpin->setSuffix(" A");
    m_mvSecondaryCurrentSpin->setValue(5);
    m_mvSecondaryCurrentSpin->setMinimumHeight(22);
    m_mvSecondaryCurrentSpin->setMinimumWidth(90);
    mvRatedLayout->addWidget(m_mvSecondaryCurrentSpin, 1, 5);

    mvRatedLayout->addWidget(new QLabel("电流分支数:"), 1, 6);
    m_mvBranchCountSpin = new QSpinBox(this);
    m_mvBranchCountSpin->setRange(1, 2);
    m_mvBranchCountSpin->setValue(1);
    m_mvBranchCountSpin->setMinimumHeight(22);
    m_mvBranchCountSpin->setMinimumWidth(80);
    connect(m_mvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onMvBranchCountChanged);
    mvRatedLayout->addWidget(m_mvBranchCountSpin, 1, 7);

    mvRatedLayout->addWidget(new QLabel("接线方式:"), 1, 8);
    m_mvConnectionCombo = new QComboBox(this);
    m_mvConnectionCombo->setMinimumHeight(22);
    m_mvConnectionCombo->setMinimumWidth(80);
    m_mvConnectionCombo->addItems({"Y12", "Y6", "D1", "D5", "D7", "D11"});
    mvRatedLayout->addWidget(m_mvConnectionCombo, 1, 9);
    mvRatedLayout->setColumnStretch(10, 1);
    mvVBox->addWidget(mvRatedFrame);

    // 中压侧零序通道Frame
    QFrame *mvZeroSeqFrame = new QFrame;
    mvZeroSeqFrame->setObjectName("nestedFrame");
    mvZeroSeqFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *mvZeroLayout = new QGridLayout(mvZeroSeqFrame);
    mvZeroLayout->setSpacing(6);
    mvZeroLayout->setContentsMargins(8, 4, 8, 4);
    QLabel *mvZeroTitle = new QLabel("零序通道");
    mvZeroTitle->setStyleSheet(subTitleStyle);
    mvZeroLayout->addWidget(mvZeroTitle, 0, 0, 1, 6);

    m_mvZeroSeqCurrentLabel = new QLabel("零序电流:");
    mvZeroLayout->addWidget(m_mvZeroSeqCurrentLabel, 1, 0);
    m_mvZeroSeqCurrentCombo = new ChannelComboBox(this);
    m_mvZeroSeqCurrentCombo->setMinimumHeight(22);
    m_mvZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    mvZeroLayout->addWidget(m_mvZeroSeqCurrentCombo, 1, 1);

    m_mvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流:");
    mvZeroLayout->addWidget(m_mvGapZeroSeqCurrentLabel, 1, 2);
    m_mvGapZeroSeqCurrentCombo = new ChannelComboBox(this);
    m_mvGapZeroSeqCurrentCombo->setMinimumHeight(22);
    m_mvGapZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    mvZeroLayout->addWidget(m_mvGapZeroSeqCurrentCombo, 1, 3);

    m_mvZeroSeqVoltageLabel = new QLabel("零序电压:");
    mvZeroLayout->addWidget(m_mvZeroSeqVoltageLabel, 1, 4);
    m_mvZeroSeqVoltageCombo = new ChannelComboBox(this);
    m_mvZeroSeqVoltageCombo->setMinimumHeight(22);
    m_mvZeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    mvZeroLayout->addWidget(m_mvZeroSeqVoltageCombo, 1, 5);
    mvZeroLayout->setColumnStretch(6, 1);
    mvVBox->addWidget(mvZeroSeqFrame);

    // 中压侧相电压通道Frame
    QFrame *mvVoltageFrame = new QFrame;
    mvVoltageFrame->setObjectName("nestedFrame");
    mvVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *mvVoltageLayout = new QGridLayout(mvVoltageFrame);
    mvVoltageLayout->setSpacing(6);
    mvVoltageLayout->setContentsMargins(8, 4, 8, 4);
    QLabel *mvVoltageTitle = new QLabel("相电压通道");
    mvVoltageTitle->setStyleSheet(subTitleStyle);
    mvVoltageLayout->addWidget(mvVoltageTitle, 0, 0, 1, 6);

    mvVoltageLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    m_mvVoltageACombo = new ChannelComboBox(this);
    m_mvVoltageACombo->setMinimumHeight(22);
    m_mvVoltageACombo->setMinimumWidth(comboMinWidth);
    mvVoltageLayout->addWidget(m_mvVoltageACombo, 1, 1);
    mvVoltageLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    m_mvVoltageBCombo = new ChannelComboBox(this);
    m_mvVoltageBCombo->setMinimumHeight(22);
    m_mvVoltageBCombo->setMinimumWidth(comboMinWidth);
    mvVoltageLayout->addWidget(m_mvVoltageBCombo, 1, 3);
    mvVoltageLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    m_mvVoltageCCombo = new ChannelComboBox(this);
    m_mvVoltageCCombo->setMinimumHeight(22);
    m_mvVoltageCCombo->setMinimumWidth(comboMinWidth);
    mvVoltageLayout->addWidget(m_mvVoltageCCombo, 1, 5);
    mvVoltageLayout->setColumnStretch(6, 1);
    mvVBox->addWidget(mvVoltageFrame);

    // 中压侧分支组
    m_mvBranchGroupWidget = new QWidget;
    m_mvBranchLayout = new QVBoxLayout(m_mvBranchGroupWidget);
    m_mvBranchLayout->setSpacing(6);
    m_mvBranchLayout->setContentsMargins(0, 0, 0, 0);
    mvVBox->addWidget(m_mvBranchGroupWidget);

    m_mvGroup->setVisible(false);
    mainLayout->addWidget(m_mvGroup);

    // ========== 低压侧 ==========
    QGroupBox *lvGroup = new QGroupBox("低压侧");
    lvGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *lvVBox = new QVBoxLayout(lvGroup);
    lvVBox->setSpacing(6);
    lvVBox->setContentsMargins(10, 6, 10, 6);

    // 低压侧额定参数Frame
    QFrame *lvRatedFrame = new QFrame;
    lvRatedFrame->setObjectName("nestedFrame");
    lvRatedFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *lvRatedLayout = new QGridLayout(lvRatedFrame);
    lvRatedLayout->setSpacing(6);
    lvRatedLayout->setContentsMargins(8, 4, 8, 4);

    QLabel *lvRatedTitle = new QLabel("额定参数");
    lvRatedTitle->setStyleSheet(subTitleStyle);
    lvRatedLayout->addWidget(lvRatedTitle, 0, 0, 1, 10);

    lvRatedLayout->addWidget(new QLabel("一次额定电压:"), 1, 0);
    m_lvPrimaryVoltageSpin = new QDoubleSpinBox(this);
    m_lvPrimaryVoltageSpin->setRange(0, 1000);
    m_lvPrimaryVoltageSpin->setSuffix(" kV");
    m_lvPrimaryVoltageSpin->setMinimumHeight(22);
    m_lvPrimaryVoltageSpin->setMinimumWidth(90);
    lvRatedLayout->addWidget(m_lvPrimaryVoltageSpin, 1, 1);

    lvRatedLayout->addWidget(new QLabel("一次额定电流:"), 1, 2);
    m_lvPrimaryCurrentSpin = new QDoubleSpinBox(this);
    m_lvPrimaryCurrentSpin->setRange(0, 10000);
    m_lvPrimaryCurrentSpin->setSuffix(" A");
    m_lvPrimaryCurrentSpin->setValue(1000);
    m_lvPrimaryCurrentSpin->setMinimumHeight(22);
    m_lvPrimaryCurrentSpin->setMinimumWidth(90);
    lvRatedLayout->addWidget(m_lvPrimaryCurrentSpin, 1, 3);

    lvRatedLayout->addWidget(new QLabel("二次额定电流:"), 1, 4);
    m_lvSecondaryCurrentSpin = new QDoubleSpinBox(this);
    m_lvSecondaryCurrentSpin->setRange(0, 10000);
    m_lvSecondaryCurrentSpin->setSuffix(" A");
    m_lvSecondaryCurrentSpin->setValue(5);
    m_lvSecondaryCurrentSpin->setMinimumHeight(22);
    m_lvSecondaryCurrentSpin->setMinimumWidth(90);
    lvRatedLayout->addWidget(m_lvSecondaryCurrentSpin, 1, 5);

    lvRatedLayout->addWidget(new QLabel("电流分支数:"), 1, 6);
    m_lvBranchCountSpin = new QSpinBox(this);
    m_lvBranchCountSpin->setRange(1, 3);
    m_lvBranchCountSpin->setValue(1);
    m_lvBranchCountSpin->setMinimumHeight(22);
    m_lvBranchCountSpin->setMinimumWidth(80);
    connect(m_lvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onLvBranchCountChanged);
    lvRatedLayout->addWidget(m_lvBranchCountSpin, 1, 7);

    lvRatedLayout->addWidget(new QLabel("接线方式:"), 1, 8);
    m_lvConnectionCombo = new QComboBox(this);
    m_lvConnectionCombo->setMinimumHeight(22);
    m_lvConnectionCombo->setMinimumWidth(80);
    m_lvConnectionCombo->addItems({"Y12", "Y6", "D1", "D5", "D7", "D11"});
    lvRatedLayout->addWidget(m_lvConnectionCombo, 1, 9);
    lvRatedLayout->setColumnStretch(10, 1);
    lvVBox->addWidget(lvRatedFrame);

    // 低压侧零序通道Frame
    QFrame *lvZeroSeqFrame = new QFrame;
    lvZeroSeqFrame->setObjectName("nestedFrame");
    lvZeroSeqFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *lvZeroLayout = new QGridLayout(lvZeroSeqFrame);
    lvZeroLayout->setSpacing(6);
    lvZeroLayout->setContentsMargins(8, 4, 8, 4);
    QLabel *lvZeroTitle = new QLabel("零序通道");
    lvZeroTitle->setStyleSheet(subTitleStyle);
    lvZeroLayout->addWidget(lvZeroTitle, 0, 0, 1, 6);

    m_lvZeroSeqCurrentLabel = new QLabel("零序电流:");
    lvZeroLayout->addWidget(m_lvZeroSeqCurrentLabel, 1, 0);
    m_lvZeroSeqCurrentCombo = new ChannelComboBox(this);
    m_lvZeroSeqCurrentCombo->setMinimumHeight(22);
    m_lvZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    lvZeroLayout->addWidget(m_lvZeroSeqCurrentCombo, 1, 1);

    m_lvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流:");
    lvZeroLayout->addWidget(m_lvGapZeroSeqCurrentLabel, 1, 2);
    m_lvGapZeroSeqCurrentCombo = new ChannelComboBox(this);
    m_lvGapZeroSeqCurrentCombo->setMinimumHeight(22);
    m_lvGapZeroSeqCurrentCombo->setMinimumWidth(comboMinWidth);
    lvZeroLayout->addWidget(m_lvGapZeroSeqCurrentCombo, 1, 3);

    m_lvZeroSeqVoltageLabel = new QLabel("零序电压:");
    lvZeroLayout->addWidget(m_lvZeroSeqVoltageLabel, 1, 4);
    m_lvZeroSeqVoltageCombo = new ChannelComboBox(this);
    m_lvZeroSeqVoltageCombo->setMinimumHeight(22);
    m_lvZeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    lvZeroLayout->addWidget(m_lvZeroSeqVoltageCombo, 1, 5);
    lvZeroLayout->setColumnStretch(6, 1);
    lvVBox->addWidget(lvZeroSeqFrame);

    // 低压侧相电压通道Frame
    QFrame *lvVoltageFrame = new QFrame;
    lvVoltageFrame->setObjectName("nestedFrame");
    lvVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *lvVoltageLayout = new QGridLayout(lvVoltageFrame);
    lvVoltageLayout->setSpacing(6);
    lvVoltageLayout->setContentsMargins(8, 4, 8, 4);
    QLabel *lvVoltageTitle = new QLabel("相电压通道");
    lvVoltageTitle->setStyleSheet(subTitleStyle);
    lvVoltageLayout->addWidget(lvVoltageTitle, 0, 0, 1, 6);

    lvVoltageLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    m_lvVoltageACombo = new ChannelComboBox(this);
    m_lvVoltageACombo->setMinimumHeight(22);
    m_lvVoltageACombo->setMinimumWidth(comboMinWidth);
    lvVoltageLayout->addWidget(m_lvVoltageACombo, 1, 1);
    lvVoltageLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    m_lvVoltageBCombo = new ChannelComboBox(this);
    m_lvVoltageBCombo->setMinimumHeight(22);
    m_lvVoltageBCombo->setMinimumWidth(comboMinWidth);
    lvVoltageLayout->addWidget(m_lvVoltageBCombo, 1, 3);
    lvVoltageLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    m_lvVoltageCCombo = new ChannelComboBox(this);
    m_lvVoltageCCombo->setMinimumHeight(22);
    m_lvVoltageCCombo->setMinimumWidth(comboMinWidth);
    lvVoltageLayout->addWidget(m_lvVoltageCCombo, 1, 5);
    lvVoltageLayout->setColumnStretch(6, 1);
    lvVBox->addWidget(lvVoltageFrame);

    // 低压侧分支组
    m_lvBranchGroupWidget = new QWidget;
    m_lvBranchLayout = new QVBoxLayout(m_lvBranchGroupWidget);
    m_lvBranchLayout->setSpacing(6);
    m_lvBranchLayout->setContentsMargins(0, 0, 0, 0);
    lvVBox->addWidget(m_lvBranchGroupWidget);

    mainLayout->addWidget(lvGroup);

    // ========== 按钮 ==========
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &TransformerConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &TransformerConfigDialog::reject);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox);
    buttonLayout->setContentsMargins(10, 4, 10, 4);
    mainLayout->addLayout(buttonLayout);

    // 将容器放入滚动区域
    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);

    // 记录宽度同步目标
    m_basicGroupForWidthSync = hvGroup;
}

void TransformerConfigDialog::loadChannelComboBoxes()
{
    QList<CurrentModuleChannelConfig> currentChannels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
    auto fillCurrentCombo = [&](ChannelComboBox *combo) {
        combo->clear();
        combo->addItem("无", -1);
        for (const auto &ch : currentChannels) {
            QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
            combo->addItem(display, ch.id);
        }
    };

    QList<VoltageModuleChannelConfig> voltageChannels = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();
    auto fillVoltageCombo = [&](ChannelComboBox *combo) {
        combo->clear();
        combo->addItem("无", -1);
        for (const auto &ch : voltageChannels) {
            QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
            combo->addItem(display, ch.id);
        }
    };

    // 高压侧
    fillCurrentCombo(m_hvZeroSeqCurrentCombo);
    fillCurrentCombo(m_hvGapZeroSeqCurrentCombo);
    fillVoltageCombo(m_hvZeroSeqVoltageCombo);
    fillVoltageCombo(m_hvVoltageACombo);
    fillVoltageCombo(m_hvVoltageBCombo);
    fillVoltageCombo(m_hvVoltageCCombo);

    // 中压侧
    fillCurrentCombo(m_mvZeroSeqCurrentCombo);
    fillCurrentCombo(m_mvGapZeroSeqCurrentCombo);
    fillVoltageCombo(m_mvZeroSeqVoltageCombo);
    fillVoltageCombo(m_mvVoltageACombo);
    fillVoltageCombo(m_mvVoltageBCombo);
    fillVoltageCombo(m_mvVoltageCCombo);

    // 低压侧
    fillCurrentCombo(m_lvZeroSeqCurrentCombo);
    fillCurrentCombo(m_lvGapZeroSeqCurrentCombo);
    fillVoltageCombo(m_lvZeroSeqVoltageCombo);
    fillVoltageCombo(m_lvVoltageACombo);
    fillVoltageCombo(m_lvVoltageBCombo);
    fillVoltageCombo(m_lvVoltageCCombo);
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
        QGroupBox *group = new QGroupBox(QString("电流分支 %1").arg(i + 1));
        group->setStyleSheet(R"(
            QGroupBox {
                font-weight: bold;
                font-size: 12px;
                border: 1px solid #bbb;
                border-radius: 4px;
                margin-top: 4px;
                padding: 4px 8px 6px 8px;
            }
            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top left;
                left: 8px;
                padding: 0 3px;
            }
        )");
        QHBoxLayout *layout = new QHBoxLayout(group);
        layout->setSpacing(8);
        layout->setContentsMargins(8, 6, 8, 4);

        layout->addWidget(new QLabel("一次额定电流:"));
        QDoubleSpinBox *priCurrentSpin = new QDoubleSpinBox(this);
        priCurrentSpin->setRange(0, 10000);
        priCurrentSpin->setSuffix(" A");
        priCurrentSpin->setValue(1000);
        priCurrentSpin->setMinimumHeight(22);
        priCurrentSpin->setMinimumWidth(90);
        layout->addWidget(priCurrentSpin);

        layout->addWidget(new QLabel("二次额定电流:"));
        QDoubleSpinBox *secCurrentSpin = new QDoubleSpinBox(this);
        secCurrentSpin->setRange(0, 10000);
        secCurrentSpin->setSuffix(" A");
        secCurrentSpin->setValue(5);
        secCurrentSpin->setMinimumHeight(22);
        secCurrentSpin->setMinimumWidth(90);
        layout->addWidget(secCurrentSpin);

        layout->addWidget(new QLabel("方向:"));
        QComboBox *dirCombo = new QComboBox(this);
        dirCombo->setMinimumHeight(22);
        dirCombo->setMinimumWidth(80);
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        layout->addWidget(dirCombo);

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](ChannelComboBox *cb) {
            cb->setMinimumHeight(22);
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
        layout->addWidget(new QLabel("A相:"));
        layout->addWidget(chA);
        layout->addWidget(new QLabel("B相:"));
        layout->addWidget(chB);
        layout->addWidget(new QLabel("C相:"));
        layout->addWidget(chC);
        layout->addStretch();

        m_hvBranchLayout->addWidget(group);
        m_hvBranchGroups.append(group);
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
        QGroupBox *group = new QGroupBox(QString("电流分支 %1").arg(i + 1));
        group->setStyleSheet(R"(
            QGroupBox {
                font-weight: bold;
                font-size: 12px;
                border: 1px solid #bbb;
                border-radius: 4px;
                margin-top: 4px;
                padding: 4px 8px 6px 8px;
            }
            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top left;
                left: 8px;
                padding: 0 3px;
            }
        )");
        QHBoxLayout *layout = new QHBoxLayout(group);
        layout->setSpacing(8);
        layout->setContentsMargins(8, 6, 8, 4);

        layout->addWidget(new QLabel("一次额定电流:"));
        QDoubleSpinBox *priCurrentSpin = new QDoubleSpinBox(this);
        priCurrentSpin->setRange(0, 10000);
        priCurrentSpin->setSuffix(" A");
        priCurrentSpin->setValue(1000);
        priCurrentSpin->setMinimumHeight(22);
        priCurrentSpin->setMinimumWidth(90);
        layout->addWidget(priCurrentSpin);

        layout->addWidget(new QLabel("二次额定电流:"));
        QDoubleSpinBox *secCurrentSpin = new QDoubleSpinBox(this);
        secCurrentSpin->setRange(0, 10000);
        secCurrentSpin->setSuffix(" A");
        secCurrentSpin->setValue(5);
        secCurrentSpin->setMinimumHeight(22);
        secCurrentSpin->setMinimumWidth(90);
        layout->addWidget(secCurrentSpin);

        layout->addWidget(new QLabel("方向:"));
        QComboBox *dirCombo = new QComboBox(this);
        dirCombo->setMinimumHeight(22);
        dirCombo->setMinimumWidth(80);
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        layout->addWidget(dirCombo);

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](ChannelComboBox *cb) {
            cb->setMinimumHeight(22);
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
        layout->addWidget(new QLabel("A相:"));
        layout->addWidget(chA);
        layout->addWidget(new QLabel("B相:"));
        layout->addWidget(chB);
        layout->addWidget(new QLabel("C相:"));
        layout->addWidget(chC);
        layout->addStretch();

        m_mvBranchLayout->addWidget(group);
        m_mvBranchGroups.append(group);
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
        QGroupBox *group = new QGroupBox(QString("电流分支 %1").arg(i + 1));
        group->setStyleSheet(R"(
            QGroupBox {
                font-weight: bold;
                font-size: 12px;
                border: 1px solid #bbb;
                border-radius: 4px;
                margin-top: 4px;
                padding: 4px 8px 6px 8px;
            }
            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top left;
                left: 8px;
                padding: 0 3px;
            }
        )");
        QHBoxLayout *layout = new QHBoxLayout(group);
        layout->setSpacing(8);
        layout->setContentsMargins(8, 6, 8, 4);

        layout->addWidget(new QLabel("一次额定电流:"));
        QDoubleSpinBox *priCurrentSpin = new QDoubleSpinBox(this);
        priCurrentSpin->setRange(0, 10000);
        priCurrentSpin->setSuffix(" A");
        priCurrentSpin->setValue(1000);
        priCurrentSpin->setMinimumHeight(22);
        priCurrentSpin->setMinimumWidth(90);
        layout->addWidget(priCurrentSpin);

        layout->addWidget(new QLabel("二次额定电流:"));
        QDoubleSpinBox *secCurrentSpin = new QDoubleSpinBox(this);
        secCurrentSpin->setRange(0, 10000);
        secCurrentSpin->setSuffix(" A");
        secCurrentSpin->setValue(5);
        secCurrentSpin->setMinimumHeight(22);
        secCurrentSpin->setMinimumWidth(90);
        layout->addWidget(secCurrentSpin);

        layout->addWidget(new QLabel("方向:"));
        QComboBox *dirCombo = new QComboBox(this);
        dirCombo->setMinimumHeight(22);
        dirCombo->setMinimumWidth(80);
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        layout->addWidget(dirCombo);

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](ChannelComboBox *cb) {
            cb->setMinimumHeight(22);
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
        layout->addWidget(new QLabel("A相:"));
        layout->addWidget(chA);
        layout->addWidget(new QLabel("B相:"));
        layout->addWidget(chB);
        layout->addWidget(new QLabel("C相:"));
        layout->addWidget(chC);
        layout->addStretch();

        m_lvBranchLayout->addWidget(group);
        m_lvBranchGroups.append(group);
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
    Q_UNUSED(type);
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
    // 防御性检查
    if (data.isEmpty()) {
        qWarning() << "TransformerConfigDialog::setData: received empty data map";
        return;
    }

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
    int hvBranchCount = qBound(1, data["hv_branch_count"].toInt(), 2);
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
    int mvBranchCount = qBound(1, data["mv_branch_count"].toInt(), 2);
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
    int lvBranchCount = qBound(1, data["lv_branch_count"].toInt(), 3);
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
    });

    updateVisibilityBasedOnType();
}
