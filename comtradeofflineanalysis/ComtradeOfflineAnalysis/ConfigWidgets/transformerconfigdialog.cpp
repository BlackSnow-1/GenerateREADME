#include "transformerconfigdialog.h"
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QDebug>
#include <QDialogButtonBox>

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
    setMinimumWidth(950);
    setMinimumHeight(800);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(15);

    // 一级GroupBox样式（标题在框内）
    QString groupBoxStyle = R"(
        QGroupBox {
            font-weight: bold;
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

    // 二级分组样式：使用QFrame + 标题标签，更简洁
    m_frameStyle = R"(
        QFrame#nestedFrame {
            border: 1px solid #bbb;
            border-radius: 4px;
            background-color: transparent;
            margin-top: 8px;
        }
    )";

    // ========== 基本信息 ==========
    QGroupBox *basicGroup = new QGroupBox("基本信息");
    basicGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *basicLayout = new QGridLayout(basicGroup);
    basicLayout->setSpacing(10);
    basicLayout->setColumnStretch(1, 1);
    basicLayout->setColumnStretch(3, 1);
    basicLayout->setContentsMargins(15, 10, 15, 10);
    int row = 0;
    basicLayout->addWidget(new QLabel("名称:"), row, 0);
    m_nameEdit = new QLineEdit;
    basicLayout->addWidget(m_nameEdit, row, 1);
    basicLayout->addWidget(new QLabel("系统ID:"), row, 2);
    QLabel *systemIdLabel = new QLabel("自动生成");
    basicLayout->addWidget(systemIdLabel, row, 3);
    row++;
    basicLayout->addWidget(new QLabel("类别:"), row, 0);
    m_typeCombo = new QComboBox;
    m_typeCombo->addItems({"主变", "厂用变", "励磁变"});
    connect(m_typeCombo, &QComboBox::currentTextChanged, this, &TransformerConfigDialog::onTypeChanged);
    basicLayout->addWidget(m_typeCombo, row, 1);
    basicLayout->addWidget(new QLabel("绕组类型:"), row, 2);
    m_windingCombo = new QComboBox;
    m_windingCombo->addItems({"两卷变", "三卷变"});
    connect(m_windingCombo, &QComboBox::currentTextChanged, this, &TransformerConfigDialog::onWindingTypeChanged);
    basicLayout->addWidget(m_windingCombo, row, 3);
    row++;
    basicLayout->addWidget(new QLabel("额定容量(MVA):"), row, 0);
    m_ratedCapacitySpin = new QDoubleSpinBox;
    m_ratedCapacitySpin->setRange(0, 10000);
    m_ratedCapacitySpin->setSuffix(" MVA");
    basicLayout->addWidget(m_ratedCapacitySpin, row, 1);
    mainLayout->addWidget(basicGroup);

    // ========== 高压侧 ==========
    QGroupBox *hvGroup = new QGroupBox("高压侧");
    hvGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *hvLayout = new QGridLayout(hvGroup);
    hvLayout->setSpacing(10);
    hvLayout->setColumnStretch(1, 1);
    hvLayout->setColumnStretch(3, 1);
    hvLayout->setContentsMargins(15, 10, 15, 10);
    row = 0;
    hvLayout->addWidget(new QLabel("一次额定电压(kV):"), row, 0);
    m_hvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_hvPrimaryVoltageSpin->setRange(0, 1000);
    m_hvPrimaryVoltageSpin->setSuffix(" kV");
    hvLayout->addWidget(m_hvPrimaryVoltageSpin, row, 1);
    hvLayout->addWidget(new QLabel("一次额定电流(A):"), row, 2);
    m_hvPrimaryCurrentSpin = new QDoubleSpinBox;
    m_hvPrimaryCurrentSpin->setRange(0, 10000);
    m_hvPrimaryCurrentSpin->setSuffix(" A");
    m_hvPrimaryCurrentSpin->setValue(1000);
    hvLayout->addWidget(m_hvPrimaryCurrentSpin, row, 3);
    row++;
    hvLayout->addWidget(new QLabel("二次额定电流(A):"), row, 0);
    m_hvSecondaryCurrentSpin = new QDoubleSpinBox;
    m_hvSecondaryCurrentSpin->setRange(0, 10000);
    m_hvSecondaryCurrentSpin->setSuffix(" A");
    m_hvSecondaryCurrentSpin->setValue(5);
    hvLayout->addWidget(m_hvSecondaryCurrentSpin, row, 1);
    hvLayout->addWidget(new QLabel("分支数:"), row, 2);
    m_hvBranchCountSpin = new QSpinBox;
    m_hvBranchCountSpin->setRange(1, 2);
    m_hvBranchCountSpin->setValue(1);
    connect(m_hvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onHvBranchCountChanged);
    hvLayout->addWidget(m_hvBranchCountSpin, row, 3);
    row++;
    hvLayout->addWidget(new QLabel("接线方式:"), row, 0);
    m_hvConnectionCombo = new QComboBox;
    m_hvConnectionCombo->addItems({"Y", "D"});
    hvLayout->addWidget(m_hvConnectionCombo, row, 1);
    row++;
    // 高压侧 - 零序电流通道
    m_hvZeroSeqCurrentLabel = new QLabel("零序电流通道:");
    hvLayout->addWidget(m_hvZeroSeqCurrentLabel, row, 0);
    m_hvZeroSeqCurrentCombo = new QComboBox;
    hvLayout->addWidget(m_hvZeroSeqCurrentCombo, row, 1);
    // 间隙零序电流通道
    m_hvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流通道:");
    hvLayout->addWidget(m_hvGapZeroSeqCurrentLabel, row, 2);
    m_hvGapZeroSeqCurrentCombo = new QComboBox;
    hvLayout->addWidget(m_hvGapZeroSeqCurrentCombo, row, 3);
    row++;
    // 零序电压通道
    m_hvZeroSeqVoltageLabel = new QLabel("零序电压通道:");
    hvLayout->addWidget(m_hvZeroSeqVoltageLabel, row, 0);
    m_hvZeroSeqVoltageCombo = new QComboBox;
    hvLayout->addWidget(m_hvZeroSeqVoltageCombo, row, 1);
    row++;

    // 高压侧电压 - 使用带标题的Frame
    QFrame *hvVoltageFrame = new QFrame;
    hvVoltageFrame->setObjectName("nestedFrame");
    hvVoltageFrame->setStyleSheet(m_frameStyle);
    QGridLayout *hvVoltageLayout = new QGridLayout(hvVoltageFrame);
    hvVoltageLayout->setSpacing(10);
    hvVoltageLayout->setContentsMargins(12, 10, 12, 10);
    QLabel *hvVoltageTitle = new QLabel("高压侧电压");
    hvVoltageTitle->setStyleSheet("font-weight: bold; color: #333;");
    hvVoltageLayout->addWidget(hvVoltageTitle, 0, 0, 1, 6);
    hvVoltageLayout->addWidget(new QLabel("A相:"), 1, 0);
    m_hvVoltageACombo = new QComboBox;
    hvVoltageLayout->addWidget(m_hvVoltageACombo, 1, 1);
    hvVoltageLayout->addWidget(new QLabel("B相:"), 1, 2);
    m_hvVoltageBCombo = new QComboBox;
    hvVoltageLayout->addWidget(m_hvVoltageBCombo, 1, 3);
    hvVoltageLayout->addWidget(new QLabel("C相:"), 1, 4);
    m_hvVoltageCCombo = new QComboBox;
    hvVoltageLayout->addWidget(m_hvVoltageCCombo, 1, 5);
    hvLayout->addWidget(hvVoltageFrame, row, 0, 1, 4);
    row++;

    // 高压侧分支电流
    hvLayout->addWidget(new QLabel("高压侧分支电流:"), row, 0, 1, 4);
    m_hvBranchGroupWidget = new QWidget;
    m_hvBranchLayout = new QVBoxLayout(m_hvBranchGroupWidget);
    m_hvBranchLayout->setSpacing(8);
    m_hvBranchLayout->setContentsMargins(0, 4, 0, 0);
    hvLayout->addWidget(m_hvBranchGroupWidget, ++row, 0, 1, 4);
    mainLayout->addWidget(hvGroup);

    // 中压侧样式
    QString mvFrameStyle = R"(
        QFrame#mvGroup {
            border: 1px solid #999;
            border-radius: 4px;
            margin-top: 10px;
            padding: 12px 12px 10px 12px;
        }
    )";

    // ========== 中压侧 ==========
    m_mvGroup = new QFrame;
    m_mvGroup->setObjectName("mvGroup");
    m_mvGroup->setStyleSheet(mvFrameStyle);
    QGridLayout *mvLayout = new QGridLayout(m_mvGroup);
    mvLayout->setSpacing(10);
    mvLayout->setColumnStretch(1, 1);
    mvLayout->setColumnStretch(3, 1);
    mvLayout->setContentsMargins(15, 10, 15, 10);

    // 中压侧标题
    QLabel *mvTitle = new QLabel("中压侧");
    mvTitle->setStyleSheet("font-weight: bold;");
    mvLayout->addWidget(mvTitle, 0, 0, 1, 4);
    row = 1;
    mvLayout->addWidget(new QLabel("一次额定电压(kV):"), row, 0);
    m_mvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_mvPrimaryVoltageSpin->setRange(0, 1000);
    m_mvPrimaryVoltageSpin->setSuffix(" kV");
    mvLayout->addWidget(m_mvPrimaryVoltageSpin, row, 1);
    mvLayout->addWidget(new QLabel("一次额定电流(A):"), row, 2);
    m_mvPrimaryCurrentSpin = new QDoubleSpinBox;
    m_mvPrimaryCurrentSpin->setRange(0, 10000);
    m_mvPrimaryCurrentSpin->setSuffix(" A");
    m_mvPrimaryCurrentSpin->setValue(1000);
    mvLayout->addWidget(m_mvPrimaryCurrentSpin, row, 3);
    row++;
    mvLayout->addWidget(new QLabel("二次额定电流(A):"), row, 0);
    m_mvSecondaryCurrentSpin = new QDoubleSpinBox;
    m_mvSecondaryCurrentSpin->setRange(0, 10000);
    m_mvSecondaryCurrentSpin->setSuffix(" A");
    m_mvSecondaryCurrentSpin->setValue(5);
    mvLayout->addWidget(m_mvSecondaryCurrentSpin, row, 1);
    mvLayout->addWidget(new QLabel("分支数:"), row, 2);
    m_mvBranchCountSpin = new QSpinBox;
    m_mvBranchCountSpin->setRange(1, 2);
    m_mvBranchCountSpin->setValue(1);
    connect(m_mvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onMvBranchCountChanged);
    mvLayout->addWidget(m_mvBranchCountSpin, row, 3);
    row++;
    mvLayout->addWidget(new QLabel("接线方式:"), row, 0);
    m_mvConnectionCombo = new QComboBox;
    m_mvConnectionCombo->addItems({"Y12", "Y6", "D1", "D5","D7","D11"});
    mvLayout->addWidget(m_mvConnectionCombo, row, 1);
    row++;
    // 中压侧 - 零序电流通道
    m_mvZeroSeqCurrentLabel = new QLabel("零序电流通道:");
    mvLayout->addWidget(m_mvZeroSeqCurrentLabel, row, 0);
    m_mvZeroSeqCurrentCombo = new QComboBox;
    mvLayout->addWidget(m_mvZeroSeqCurrentCombo, row, 1);

    // 间隙零序电流通道
    m_mvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流通道:");
    mvLayout->addWidget(m_mvGapZeroSeqCurrentLabel, row, 2);
    m_mvGapZeroSeqCurrentCombo = new QComboBox;
    mvLayout->addWidget(m_mvGapZeroSeqCurrentCombo, row, 3);
    row++;

    // 零序电压通道
    m_mvZeroSeqVoltageLabel = new QLabel("零序电压通道:");
    mvLayout->addWidget(m_mvZeroSeqVoltageLabel, row, 0);
    m_mvZeroSeqVoltageCombo = new QComboBox;
    mvLayout->addWidget(m_mvZeroSeqVoltageCombo, row, 1);
    row++;
    // 中压侧电压
    QFrame *mvVoltageFrame = new QFrame;
    mvVoltageFrame->setObjectName("nestedFrame");
    mvVoltageFrame->setStyleSheet(m_frameStyle);
    QGridLayout *mvVoltageLayout = new QGridLayout(mvVoltageFrame);
    mvVoltageLayout->setSpacing(10);
    mvVoltageLayout->setContentsMargins(12, 10, 12, 10);
    QLabel *mvVoltageTitle = new QLabel("中压侧电压");
    mvVoltageTitle->setStyleSheet("font-weight: bold; color: #333;");
    mvVoltageLayout->addWidget(mvVoltageTitle, 0, 0, 1, 6);
    mvVoltageLayout->addWidget(new QLabel("A相:"), 1, 0);
    m_mvVoltageACombo = new QComboBox;
    mvVoltageLayout->addWidget(m_mvVoltageACombo, 1, 1);
    mvVoltageLayout->addWidget(new QLabel("B相:"), 1, 2);
    m_mvVoltageBCombo = new QComboBox;
    mvVoltageLayout->addWidget(m_mvVoltageBCombo, 1, 3);
    mvVoltageLayout->addWidget(new QLabel("C相:"), 1, 4);
    m_mvVoltageCCombo = new QComboBox;
    mvVoltageLayout->addWidget(m_mvVoltageCCombo, 1, 5);
    mvLayout->addWidget(mvVoltageFrame, row, 0, 1, 4);
    row++;

    // 中压侧分支电流
    mvLayout->addWidget(new QLabel("中压侧分支电流:"), row, 0, 1, 4);
    m_mvBranchGroupWidget = new QWidget;
    m_mvBranchLayout = new QVBoxLayout(m_mvBranchGroupWidget);
    m_mvBranchLayout->setSpacing(8);
    m_mvBranchLayout->setContentsMargins(0, 4, 0, 0);
    mvLayout->addWidget(m_mvBranchGroupWidget, ++row, 0, 1, 4);
    m_mvGroup->setVisible(false); // 初始隐藏
    mainLayout->addWidget(m_mvGroup);

    // ========== 低压侧 ==========
    QGroupBox *lvGroup = new QGroupBox("低压侧");
    lvGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *lvLayout = new QGridLayout(lvGroup);
    lvLayout->setSpacing(10);
    lvLayout->setColumnStretch(1, 1);
    lvLayout->setColumnStretch(3, 1);
    lvLayout->setContentsMargins(15, 10, 15, 10);
    row = 0;
    lvLayout->addWidget(new QLabel("一次额定电压(kV):"), row, 0);
    m_lvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_lvPrimaryVoltageSpin->setRange(0, 1000);
    m_lvPrimaryVoltageSpin->setSuffix(" kV");
    lvLayout->addWidget(m_lvPrimaryVoltageSpin, row, 1);
    lvLayout->addWidget(new QLabel("一次额定电流(A):"), row, 2);
    m_lvPrimaryCurrentSpin = new QDoubleSpinBox;
    m_lvPrimaryCurrentSpin->setRange(0, 10000);
    m_lvPrimaryCurrentSpin->setSuffix(" A");
    m_lvPrimaryCurrentSpin->setValue(1000);
    lvLayout->addWidget(m_lvPrimaryCurrentSpin, row, 3);
    row++;
    lvLayout->addWidget(new QLabel("二次额定电流(A):"), row, 0);
    m_lvSecondaryCurrentSpin = new QDoubleSpinBox;
    m_lvSecondaryCurrentSpin->setRange(0, 10000);
    m_lvSecondaryCurrentSpin->setSuffix(" A");
    m_lvSecondaryCurrentSpin->setValue(5);
    lvLayout->addWidget(m_lvSecondaryCurrentSpin, row, 1);
    lvLayout->addWidget(new QLabel("分支数:"), row, 2);
    m_lvBranchCountSpin = new QSpinBox;
    m_lvBranchCountSpin->setRange(1, 3);
    m_lvBranchCountSpin->setValue(1);
    connect(m_lvBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TransformerConfigDialog::onLvBranchCountChanged);
    lvLayout->addWidget(m_lvBranchCountSpin, row, 3);
    row++;
    lvLayout->addWidget(new QLabel("接线方式:"), row, 0);
    m_lvConnectionCombo = new QComboBox;
    m_lvConnectionCombo->addItems({"Y12", "Y6", "D1", "D5","D7","D11"});
    lvLayout->addWidget(m_lvConnectionCombo, row, 1);
    row++;
    m_lvZeroSeqCurrentLabel = new QLabel("零序电流通道:");
    lvLayout->addWidget(m_lvZeroSeqCurrentLabel, row, 0);
    m_lvZeroSeqCurrentCombo = new QComboBox;
    lvLayout->addWidget(m_lvZeroSeqCurrentCombo, row, 1);
    m_lvGapZeroSeqCurrentLabel = new QLabel("间隙零序电流通道:");
    lvLayout->addWidget(m_lvGapZeroSeqCurrentLabel, row, 2);
    m_lvGapZeroSeqCurrentCombo = new QComboBox;   
    lvLayout->addWidget(m_lvGapZeroSeqCurrentCombo, row, 3);
    row++;
    m_lvZeroSeqVoltageLabel = new QLabel("零序电压通道:");
    lvLayout->addWidget(m_lvZeroSeqVoltageLabel, row, 0);
    m_lvZeroSeqVoltageCombo = new QComboBox;
    lvLayout->addWidget(m_lvZeroSeqVoltageCombo, row, 1);
    row++;
    // 低压侧电压
    QFrame *lvVoltageFrame = new QFrame;
    lvVoltageFrame->setObjectName("nestedFrame");
    lvVoltageFrame->setStyleSheet(m_frameStyle);
    QGridLayout *lvVoltageLayout = new QGridLayout(lvVoltageFrame);
    lvVoltageLayout->setSpacing(10);
    lvVoltageLayout->setContentsMargins(12, 10, 12, 10);
    QLabel *lvVoltageTitle = new QLabel("低压侧电压");
    lvVoltageTitle->setStyleSheet("font-weight: bold; color: #333;");
    lvVoltageLayout->addWidget(lvVoltageTitle, 0, 0, 1, 6);
    lvVoltageLayout->addWidget(new QLabel("A相:"), 1, 0);
    m_lvVoltageACombo = new QComboBox;
    lvVoltageLayout->addWidget(m_lvVoltageACombo, 1, 1);
    lvVoltageLayout->addWidget(new QLabel("B相:"), 1, 2);
    m_lvVoltageBCombo = new QComboBox;
    lvVoltageLayout->addWidget(m_lvVoltageBCombo, 1, 3);
    lvVoltageLayout->addWidget(new QLabel("C相:"), 1, 4);
    m_lvVoltageCCombo = new QComboBox;
    lvVoltageLayout->addWidget(m_lvVoltageCCombo, 1, 5);
    lvLayout->addWidget(lvVoltageFrame, row, 0, 1, 4);
    row++;

    // 低压侧分支电流
    lvLayout->addWidget(new QLabel("低压侧分支电流:"), row, 0, 1, 4);
    m_lvBranchGroupWidget = new QWidget;
    m_lvBranchLayout = new QVBoxLayout(m_lvBranchGroupWidget);
    m_lvBranchLayout->setSpacing(8);
    m_lvBranchLayout->setContentsMargins(0, 4, 0, 0);
    lvLayout->addWidget(m_lvBranchGroupWidget, ++row, 0, 1, 4);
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
    auto fillCombo = [&](QComboBox *combo) {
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
    // 分支中的通道会在创建分支时填充
}

void TransformerConfigDialog::loadVoltageChannelComboBoxes()
{
    QList<VoltageModuleChannelConfig> channels = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();
    auto fillCombo = [&](QComboBox *combo) {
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
        branchFrame->setStyleSheet(m_frameStyle);
        QGridLayout *branchLayout = new QGridLayout(branchFrame);
        branchLayout->setSpacing(10);
        branchLayout->setContentsMargins(12, 10, 12, 10);
        QLabel *branchTitle = new QLabel(QString("高压侧 %1 分支电流").arg(i+1));
        branchTitle->setStyleSheet("font-weight: bold; color: #333;");
        branchLayout->addWidget(branchTitle, 0, 0, 1, 8);
        QComboBox *dirCombo = new QComboBox;
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        branchLayout->addWidget(dirCombo, 1, 0);
        QComboBox *chA = new QComboBox;
        QComboBox *chB = new QComboBox;
        QComboBox *chC = new QComboBox;
        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](QComboBox *cb) {
            cb->clear();
            cb->addItem("无", -1);
            for (const auto &ch : channels) {
                QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
                cb->addItem(display, ch.id);
            }
        };
        fill(chA);
        fill(chB);
        fill(chC);
        branchLayout->addWidget(new QLabel("A相:"), 1, 1);
        branchLayout->addWidget(chA, 1, 2);
        branchLayout->addWidget(new QLabel("B相:"), 1, 3);
        branchLayout->addWidget(chB, 1, 4);
        branchLayout->addWidget(new QLabel("C相:"), 1, 5);
        branchLayout->addWidget(chC, 1, 6);
        m_hvBranchLayout->addWidget(branchFrame);
        m_hvBranchGroups.append(branchFrame);
        m_hvBranches.append({dirCombo, chA, chB, chC});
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
        branchFrame->setStyleSheet(m_frameStyle);
        QGridLayout *branchLayout = new QGridLayout(branchFrame);
        branchLayout->setSpacing(10);
        branchLayout->setContentsMargins(12, 10, 12, 10);
        QLabel *branchTitle = new QLabel(QString("中压侧 %1 分支电流").arg(i+1));
        branchTitle->setStyleSheet("font-weight: bold; color: #333;");
        branchLayout->addWidget(branchTitle, 0, 0, 1, 8);
        QComboBox *dirCombo = new QComboBox;
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        branchLayout->addWidget(dirCombo, 1, 0);
        QComboBox *chA = new QComboBox;
        QComboBox *chB = new QComboBox;
        QComboBox *chC = new QComboBox;
        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](QComboBox *cb) {
            cb->clear();
            cb->addItem("无", -1);
            for (const auto &ch : channels) {
                QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
                cb->addItem(display, ch.id);
            }
        };
        fill(chA);
        fill(chB);
        fill(chC);
        branchLayout->addWidget(new QLabel("A相:"), 1, 1);
        branchLayout->addWidget(chA, 1, 2);
        branchLayout->addWidget(new QLabel("B相:"), 1, 3);
        branchLayout->addWidget(chB, 1, 4);
        branchLayout->addWidget(new QLabel("C相:"), 1, 5);
        branchLayout->addWidget(chC, 1, 6);
        m_mvBranchLayout->addWidget(branchFrame);
        m_mvBranchGroups.append(branchFrame);
        m_mvBranches.append({dirCombo, chA, chB, chC});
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
        branchFrame->setStyleSheet(m_frameStyle);
        QGridLayout *branchLayout = new QGridLayout(branchFrame);
        branchLayout->setSpacing(10);
        branchLayout->setContentsMargins(12, 10, 12, 10);
        QLabel *branchTitle = new QLabel(QString("低压侧 %1 分支电流").arg(i+1));
        branchTitle->setStyleSheet("font-weight: bold; color: #333;");
        branchLayout->addWidget(branchTitle, 0, 0, 1, 8);
        QComboBox *dirCombo = new QComboBox;
        dirCombo->addItem("TA正向", 0);
        dirCombo->addItem("TA反向", 1);
        branchLayout->addWidget(dirCombo, 1, 0);
        QComboBox *chA = new QComboBox;
        QComboBox *chB = new QComboBox;
        QComboBox *chC = new QComboBox;
        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fill = [&](QComboBox *cb) {
            cb->clear();
            cb->addItem("无", -1);
            for (const auto &ch : channels) {
                QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
                cb->addItem(display, ch.id);
            }
        };
        fill(chA);
        fill(chB);
        fill(chC);
        branchLayout->addWidget(new QLabel("A相:"), 1, 1);
        branchLayout->addWidget(chA, 1, 2);
        branchLayout->addWidget(new QLabel("B相:"), 1, 3);
        branchLayout->addWidget(chB, 1, 4);
        branchLayout->addWidget(new QLabel("C相:"), 1, 5);
        branchLayout->addWidget(chC, 1, 6);
        m_lvBranchLayout->addWidget(branchFrame);
        m_lvBranchGroups.append(branchFrame);
        m_lvBranches.append({dirCombo, chA, chB, chC});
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
    // 刷新中压侧控件的可见性（基于类型和绕组）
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

    // ========== 高压侧 ==========
    // 零序电流通道（主变、厂用变显示）
    m_hvZeroSeqCurrentLabel->setVisible(isMain || isStation);
    m_hvZeroSeqCurrentCombo->setVisible(isMain || isStation);
    // 间隙零序电流通道（仅主变显示）
    m_hvGapZeroSeqCurrentLabel->setVisible(isMain);
    m_hvGapZeroSeqCurrentCombo->setVisible(isMain);
    // 零序电压通道（始终显示）
    m_hvZeroSeqVoltageLabel->setVisible(true);
    m_hvZeroSeqVoltageCombo->setVisible(true);

    // ========== 低压侧 ==========
    m_lvZeroSeqCurrentLabel->setVisible(isMain || isStation);
    m_lvZeroSeqCurrentCombo->setVisible(isMain || isStation);
    m_lvGapZeroSeqCurrentLabel->setVisible(isMain);
    m_lvGapZeroSeqCurrentCombo->setVisible(isMain);
    m_lvZeroSeqVoltageLabel->setVisible(true);
    m_lvZeroSeqVoltageCombo->setVisible(true);

    // ========== 中压侧 ==========
    // 仅当三卷变且中压侧分组可见时配置
    if (m_mvGroup && m_mvGroup->isVisible() && isThreeWinding) {
        if (isMain) {
            // 主变：全部显示
            m_mvZeroSeqCurrentLabel->setVisible(true);
            m_mvZeroSeqCurrentCombo->setVisible(true);
            m_mvGapZeroSeqCurrentLabel->setVisible(true);
            m_mvGapZeroSeqCurrentCombo->setVisible(true);
            m_mvZeroSeqVoltageLabel->setVisible(true);
            m_mvZeroSeqVoltageCombo->setVisible(true);
        } else if (isStation) {
            // 厂用变：显示零序电流和零序电压，不显示间隙
            m_mvZeroSeqCurrentLabel->setVisible(true);
            m_mvZeroSeqCurrentCombo->setVisible(true);
            m_mvGapZeroSeqCurrentLabel->setVisible(false);
            m_mvGapZeroSeqCurrentCombo->setVisible(false);
            m_mvZeroSeqVoltageLabel->setVisible(true);
            m_mvZeroSeqVoltageCombo->setVisible(true);
        } else if (isExciter) {
            // 励磁变：仅显示零序电压
            m_mvZeroSeqCurrentLabel->setVisible(false);
            m_mvZeroSeqCurrentCombo->setVisible(false);
            m_mvGapZeroSeqCurrentLabel->setVisible(false);
            m_mvGapZeroSeqCurrentCombo->setVisible(false);
            m_mvZeroSeqVoltageLabel->setVisible(true);
            m_mvZeroSeqVoltageCombo->setVisible(true);
        }
    } else {
        // 非三卷变或中压侧不可见时，全部隐藏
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
    }
    for (int i = m_hvBranches.size(); i < 2; ++i) {
        data[QString("hv_branch%1_direction").arg(i+1)] = 0;
        data[QString("hv_branch%1_channel_a_id").arg(i+1)] = -1;
        data[QString("hv_branch%1_channel_b_id").arg(i+1)] = -1;
        data[QString("hv_branch%1_channel_c_id").arg(i+1)] = -1;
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
    }
    for (int i = m_mvBranches.size(); i < 2; ++i) {
        data[QString("mv_branch%1_direction").arg(i+1)] = 0;
        data[QString("mv_branch%1_channel_a_id").arg(i+1)] = -1;
        data[QString("mv_branch%1_channel_b_id").arg(i+1)] = -1;
        data[QString("mv_branch%1_channel_c_id").arg(i+1)] = -1;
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
    }
    for (int i = m_lvBranches.size(); i < 3; ++i) {
        data[QString("lv_branch%1_direction").arg(i+1)] = 0;
        data[QString("lv_branch%1_channel_a_id").arg(i+1)] = -1;
        data[QString("lv_branch%1_channel_b_id").arg(i+1)] = -1;
        data[QString("lv_branch%1_channel_c_id").arg(i+1)] = -1;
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

    auto setComboById = [](QComboBox* combo, int id) {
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
        }
    });
}
