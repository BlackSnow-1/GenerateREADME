#include "excitervconfigdialog.h"
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFrame>
#include <QDialogButtonBox>
#include <QMessageBox>

ExciterConfigDialog::ExciterConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadGeneratorComboBox();
    loadVoltageChannelComboBoxes();
    loadCurrentChannelComboBoxes();
}

void ExciterConfigDialog::setupUI()
{
    setWindowTitle("励磁机配置");
    setMinimumWidth(830);
    setMinimumHeight(700);

    // ========== 公共样式（与母线界面完全一致）==========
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

    // 嵌套区域内小标题样式
    const QString subTitleStyle = "font-weight: bold; color: #333;";

    // 下拉框最小宽度
    const int comboMinWidth = 170;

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
    basicLayout->setContentsMargins(15, 10, 15, 10);

    basicLayout->addWidget(new QLabel("励磁机名称:"), 0, 0);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setMinimumHeight(28);
    basicLayout->addWidget(m_nameEdit, 0, 1);

    basicLayout->addWidget(new QLabel("类别:"), 0, 2);
    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setMinimumHeight(28);
    m_categoryCombo->setMinimumWidth(150);
    m_categoryCombo->addItems({"主励磁", "副励磁"});
    basicLayout->addWidget(m_categoryCombo, 0, 3);

    basicLayout->addWidget(new QLabel("相关发电机:"), 1, 0);
    m_relatedGeneratorCombo = new QComboBox(this);
    m_relatedGeneratorCombo->setMinimumHeight(28);
    m_relatedGeneratorCombo->setMinimumWidth(comboMinWidth);
    basicLayout->addWidget(m_relatedGeneratorCombo, 1, 1);
    mainLayout->addWidget(basicGroup);

    // ========== 额定参数 ==========
    QGroupBox *paramGroup = new QGroupBox("额定参数");
    paramGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *paramLayout = new QGridLayout(paramGroup);
    paramLayout->setSpacing(10);
    paramLayout->setColumnStretch(1, 1);
    paramLayout->setColumnStretch(3, 1);
    paramLayout->setContentsMargins(15, 10, 15, 10);

    paramLayout->addWidget(new QLabel("一次额定电压(kV):"), 0, 0);
    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(10.5);
    m_primaryVoltageSpin->setMinimumHeight(28);
    paramLayout->addWidget(m_primaryVoltageSpin, 0, 1);

    paramLayout->addWidget(new QLabel("额定频率(Hz):"), 0, 2);
    m_ratedFrequencySpin = new QDoubleSpinBox(this);
    m_ratedFrequencySpin->setRange(0, 100);
    m_ratedFrequencySpin->setSuffix(" Hz");
    m_ratedFrequencySpin->setValue(50.0);
    m_ratedFrequencySpin->setMinimumHeight(28);
    paramLayout->addWidget(m_ratedFrequencySpin, 0, 3);

    paramLayout->addWidget(new QLabel("一次额定电流(A):"), 1, 0);
    m_primaryCurrentSpin = new QDoubleSpinBox(this);
    m_primaryCurrentSpin->setRange(0, 10000);
    m_primaryCurrentSpin->setSuffix(" A");
    m_primaryCurrentSpin->setValue(1000.0);
    m_primaryCurrentSpin->setMinimumHeight(28);
    paramLayout->addWidget(m_primaryCurrentSpin, 1, 1);

    paramLayout->addWidget(new QLabel("二次额定电流(A):"), 1, 2);
    m_secondaryCurrentSpin = new QDoubleSpinBox(this);
    m_secondaryCurrentSpin->setRange(0, 100);
    m_secondaryCurrentSpin->setSuffix(" A");
    m_secondaryCurrentSpin->setValue(5.0);
    m_secondaryCurrentSpin->setMinimumHeight(28);
    paramLayout->addWidget(m_secondaryCurrentSpin, 1, 3);
    mainLayout->addWidget(paramGroup);

    // ========== 电压通道配置 ==========
    QGroupBox *voltageGroup = new QGroupBox("电压通道配置");
    voltageGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *voltageLayout = new QVBoxLayout(voltageGroup);
    voltageLayout->setSpacing(12);
    voltageLayout->setContentsMargins(12, 10, 12, 10);

    // --- 机端相电压通道 ---
    QFrame *terminalVoltageFrame = new QFrame;
    terminalVoltageFrame->setObjectName("nestedFrame");
    terminalVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *terminalLayout = new QGridLayout(terminalVoltageFrame);
    terminalLayout->setSpacing(10);
    terminalLayout->setContentsMargins(12, 10, 12, 10);

    QLabel *terminalTitle = new QLabel("机端电压通道");
    terminalTitle->setStyleSheet(subTitleStyle);
    terminalLayout->addWidget(terminalTitle, 0, 0, 1, 6);

    terminalLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    m_terminalVoltageACombo = new QComboBox(this);
    m_terminalVoltageACombo->setMinimumHeight(28);
    m_terminalVoltageACombo->setMinimumWidth(comboMinWidth);
    terminalLayout->addWidget(m_terminalVoltageACombo, 1, 1);

    terminalLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    m_terminalVoltageBCombo = new QComboBox(this);
    m_terminalVoltageBCombo->setMinimumHeight(28);
    m_terminalVoltageBCombo->setMinimumWidth(comboMinWidth);
    terminalLayout->addWidget(m_terminalVoltageBCombo, 1, 3);

    terminalLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    m_terminalVoltageCCombo = new QComboBox(this);
    m_terminalVoltageCCombo->setMinimumHeight(28);
    m_terminalVoltageCCombo->setMinimumWidth(comboMinWidth);
    terminalLayout->addWidget(m_terminalVoltageCCombo, 1, 5);

    voltageLayout->addWidget(terminalVoltageFrame);

    // --- 其他电压通道 ---
    QFrame *otherVoltageFrame = new QFrame;
    otherVoltageFrame->setObjectName("nestedFrame");
    otherVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *otherLayout = new QGridLayout(otherVoltageFrame);
    otherLayout->setSpacing(10);
    otherLayout->setContentsMargins(12, 10, 12, 10);

    QLabel *otherTitle = new QLabel("其他电压通道");
    otherTitle->setStyleSheet(subTitleStyle);
    otherLayout->addWidget(otherTitle, 0, 0, 1, 4);

    otherLayout->addWidget(new QLabel("零序电压[3U0]:"), 1, 0);
    m_zeroSeqVoltageCombo = new QComboBox(this);
    m_zeroSeqVoltageCombo->setMinimumHeight(28);
    m_zeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    otherLayout->addWidget(m_zeroSeqVoltageCombo, 1, 1);
    otherLayout->setColumnStretch(2, 1);
    otherLayout->setColumnStretch(3, 1);

    voltageLayout->addWidget(otherVoltageFrame);
    mainLayout->addWidget(voltageGroup);

    // ========== 机端电流配置 ==========
    QGroupBox *terminalCurrentGroup = new QGroupBox("机端电流配置");
    terminalCurrentGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *terminalCurrentLayout = new QVBoxLayout(terminalCurrentGroup);
    terminalCurrentLayout->setSpacing(12);
    terminalCurrentLayout->setContentsMargins(12, 10, 12, 10);

    QFrame *terminalCurrentFrame = new QFrame;
    terminalCurrentFrame->setObjectName("nestedFrame");
    terminalCurrentFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *tcLayout = new QGridLayout(terminalCurrentFrame);
    tcLayout->setSpacing(10);
    tcLayout->setContentsMargins(12, 10, 12, 10);

    QLabel *tcTitle = new QLabel("机端电流通道");
    tcTitle->setStyleSheet(subTitleStyle);
    tcLayout->addWidget(tcTitle, 0, 0, 1, 6);

    tcLayout->addWidget(new QLabel("电流方向:"), 1, 0);
    m_terminalCurrentDirCombo = new QComboBox(this);
    m_terminalCurrentDirCombo->setMinimumHeight(28);
    m_terminalCurrentDirCombo->setMinimumWidth(100);
    m_terminalCurrentDirCombo->addItem("正向", 0);
    m_terminalCurrentDirCombo->addItem("反向", 1);
    tcLayout->addWidget(m_terminalCurrentDirCombo, 1, 1);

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

    tcLayout->addWidget(new QLabel("C相[Ic]:"), 2, 0);
    m_terminalCurrentCCombo = new QComboBox(this);
    m_terminalCurrentCCombo->setMinimumHeight(28);
    m_terminalCurrentCCombo->setMinimumWidth(comboMinWidth);
    tcLayout->addWidget(m_terminalCurrentCCombo, 2, 1);
    tcLayout->setColumnStretch(2, 1);
    tcLayout->setColumnStretch(3, 1);
    tcLayout->setColumnStretch(4, 1);
    tcLayout->setColumnStretch(5, 1);

    terminalCurrentLayout->addWidget(terminalCurrentFrame);
    mainLayout->addWidget(terminalCurrentGroup);

    // ========== 中性点电流配置 ==========
    QGroupBox *neutralCurrentGroup = new QGroupBox("中性点电流配置");
    neutralCurrentGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *neutralCurrentLayout = new QVBoxLayout(neutralCurrentGroup);
    neutralCurrentLayout->setSpacing(12);
    neutralCurrentLayout->setContentsMargins(12, 10, 12, 10);

    QFrame *neutralCurrentFrame = new QFrame;
    neutralCurrentFrame->setObjectName("nestedFrame");
    neutralCurrentFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *ncLayout = new QGridLayout(neutralCurrentFrame);
    ncLayout->setSpacing(10);
    ncLayout->setContentsMargins(12, 10, 12, 10);

    QLabel *ncTitle = new QLabel("中性点电流通道");
    ncTitle->setStyleSheet(subTitleStyle);
    ncLayout->addWidget(ncTitle, 0, 0, 1, 6);

    ncLayout->addWidget(new QLabel("电流方向:"), 1, 0);
    m_neutralCurrentDirCombo = new QComboBox(this);
    m_neutralCurrentDirCombo->setMinimumHeight(28);
    m_neutralCurrentDirCombo->setMinimumWidth(100);
    m_neutralCurrentDirCombo->addItem("正向", 0);
    m_neutralCurrentDirCombo->addItem("反向", 1);
    ncLayout->addWidget(m_neutralCurrentDirCombo, 1, 1);

    ncLayout->addWidget(new QLabel("A相[Ia]:"), 1, 2);
    m_neutralCurrentACombo = new QComboBox(this);
    m_neutralCurrentACombo->setMinimumHeight(28);
    m_neutralCurrentACombo->setMinimumWidth(comboMinWidth);
    ncLayout->addWidget(m_neutralCurrentACombo, 1, 3);

    ncLayout->addWidget(new QLabel("B相[Ib]:"), 1, 4);
    m_neutralCurrentBCombo = new QComboBox(this);
    m_neutralCurrentBCombo->setMinimumHeight(28);
    m_neutralCurrentBCombo->setMinimumWidth(comboMinWidth);
    ncLayout->addWidget(m_neutralCurrentBCombo, 1, 5);

    ncLayout->addWidget(new QLabel("C相[Ic]:"), 2, 0);
    m_neutralCurrentCCombo = new QComboBox(this);
    m_neutralCurrentCCombo->setMinimumHeight(28);
    m_neutralCurrentCCombo->setMinimumWidth(comboMinWidth);
    ncLayout->addWidget(m_neutralCurrentCCombo, 2, 1);
    ncLayout->setColumnStretch(2, 1);
    ncLayout->setColumnStretch(3, 1);
    ncLayout->setColumnStretch(4, 1);
    ncLayout->setColumnStretch(5, 1);

    neutralCurrentLayout->addWidget(neutralCurrentFrame);
    mainLayout->addWidget(neutralCurrentGroup);

    // ========== 按钮 ==========
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &ExciterConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &ExciterConfigDialog::reject);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox);
    buttonLayout->setContentsMargins(15, 5, 15, 5);
    mainLayout->addLayout(buttonLayout);

    // 将容器放入滚动区域，并设置为对话框的主布局
    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);
}

void ExciterConfigDialog::loadGeneratorComboBox()
{
    m_relatedGeneratorCombo->clear();
    m_relatedGeneratorCombo->addItem("无", -1);
    QList<QVariantMap> components = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : components) {
        if (comp["type"].toString() == "发电机") {
            int id = comp["id"].toInt();
            QString name = comp["name"].toString();
            m_relatedGeneratorCombo->addItem(name, id);
        }
    }
}

void ExciterConfigDialog::loadVoltageChannelComboBoxes()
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

    fillCombo(m_zeroSeqVoltageCombo);
    fillCombo(m_terminalVoltageACombo);
    fillCombo(m_terminalVoltageBCombo);
    fillCombo(m_terminalVoltageCCombo);
}

void ExciterConfigDialog::loadCurrentChannelComboBoxes()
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

    fillCombo(m_terminalCurrentACombo);
    fillCombo(m_terminalCurrentBCombo);
    fillCombo(m_terminalCurrentCCombo);
    fillCombo(m_neutralCurrentACombo);
    fillCombo(m_neutralCurrentBCombo);
    fillCombo(m_neutralCurrentCCombo);
}

void ExciterConfigDialog::accept()
{
    if (m_nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "警告", "励磁机名称不能为空！");
        return;
    }
    if (m_primaryVoltageSpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "一次额定电压必须大于0！");
        return;
    }
    QDialog::accept();
}

QVariantMap ExciterConfigDialog::getData() const
{
    QVariantMap data;
    data["id"] = m_configId;
    data["component_id"] = m_componentId;
    data["name"] = m_nameEdit->text().trimmed();
    data["category"] = m_categoryCombo->currentText();
    data["primary_voltage"] = m_primaryVoltageSpin->value();
    data["primary_current"] = m_primaryCurrentSpin->value();
    data["secondary_current"] = m_secondaryCurrentSpin->value();
    data["rated_frequency"] = m_ratedFrequencySpin->value();
    data["related_generator_id"] = m_relatedGeneratorCombo->currentData().toInt();

    auto getSelectedId = [](QComboBox* combo) { return combo->currentData().toInt(); };
    data["channel_zero_seq_voltage"] = getSelectedId(m_zeroSeqVoltageCombo);
    data["channel_terminal_voltage_a"] = getSelectedId(m_terminalVoltageACombo);
    data["channel_terminal_voltage_b"] = getSelectedId(m_terminalVoltageBCombo);
    data["channel_terminal_voltage_c"] = getSelectedId(m_terminalVoltageCCombo);
    data["terminal_current_direction"] = m_terminalCurrentDirCombo->currentData().toInt();
    data["channel_terminal_current_a"] = getSelectedId(m_terminalCurrentACombo);
    data["channel_terminal_current_b"] = getSelectedId(m_terminalCurrentBCombo);
    data["channel_terminal_current_c"] = getSelectedId(m_terminalCurrentCCombo);
    data["neutral_current_direction"] = m_neutralCurrentDirCombo->currentData().toInt();
    data["channel_neutral_current_a"] = getSelectedId(m_neutralCurrentACombo);
    data["channel_neutral_current_b"] = getSelectedId(m_neutralCurrentBCombo);
    data["channel_neutral_current_c"] = getSelectedId(m_neutralCurrentCCombo);

    return data;
}

void ExciterConfigDialog::setData(const QVariantMap &data)
{
    m_configId = data["id"].toInt();
    m_componentId = data["component_id"].toInt();
    m_nameEdit->setText(data["name"].toString());
    m_categoryCombo->setCurrentText(data["category"].toString());
    m_primaryVoltageSpin->setValue(data["primary_voltage"].toDouble());
    m_primaryCurrentSpin->setValue(data["primary_current"].toDouble());
    m_secondaryCurrentSpin->setValue(data["secondary_current"].toDouble());
    m_ratedFrequencySpin->setValue(data["rated_frequency"].toDouble());

    int genId = data["related_generator_id"].toInt();
    int idx = m_relatedGeneratorCombo->findData(genId);
    if (idx >= 0) m_relatedGeneratorCombo->setCurrentIndex(idx);

    auto setComboById = [](QComboBox* combo, int id) {
        if (id <= 0) combo->setCurrentIndex(0);
        else {
            int i = combo->findData(id);
            combo->setCurrentIndex(i >= 0 ? i : 0);
        }
    };

    setComboById(m_zeroSeqVoltageCombo, data["channel_zero_seq_voltage"].toInt());
    setComboById(m_terminalVoltageACombo, data["channel_terminal_voltage_a"].toInt());
    setComboById(m_terminalVoltageBCombo, data["channel_terminal_voltage_b"].toInt());
    setComboById(m_terminalVoltageCCombo, data["channel_terminal_voltage_c"].toInt());
    setComboById(m_terminalCurrentDirCombo, data["terminal_current_direction"].toInt());
    setComboById(m_terminalCurrentACombo, data["channel_terminal_current_a"].toInt());
    setComboById(m_terminalCurrentBCombo, data["channel_terminal_current_b"].toInt());
    setComboById(m_terminalCurrentCCombo, data["channel_terminal_current_c"].toInt());
    setComboById(m_neutralCurrentDirCombo, data["neutral_current_direction"].toInt());
    setComboById(m_neutralCurrentACombo, data["channel_neutral_current_a"].toInt());
    setComboById(m_neutralCurrentBCombo, data["channel_neutral_current_b"].toInt());
    setComboById(m_neutralCurrentCCombo, data["channel_neutral_current_c"].toInt());
}
