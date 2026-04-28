#include "excitervconfigdialog.h"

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
    setMinimumWidth(500);

    QFormLayout *formLayout = new QFormLayout(this);

    m_nameEdit = new QLineEdit(this);
    formLayout->addRow("名称:", m_nameEdit);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItems({"主励磁", "副励磁"});
    formLayout->addRow("类别:", m_categoryCombo);

    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(10.5);
    formLayout->addRow("一次额定电压:", m_primaryVoltageSpin);

    m_primaryCurrentSpin = new QDoubleSpinBox(this);
    m_primaryCurrentSpin->setRange(0, 10000);
    m_primaryCurrentSpin->setSuffix(" A");
    m_primaryCurrentSpin->setValue(1000.0);
    formLayout->addRow("一次额定电流:", m_primaryCurrentSpin);

    m_secondaryCurrentSpin = new QDoubleSpinBox(this);
    m_secondaryCurrentSpin->setRange(0, 100);
    m_secondaryCurrentSpin->setSuffix(" A");
    m_secondaryCurrentSpin->setValue(5.0);
    formLayout->addRow("二次额定电流:", m_secondaryCurrentSpin);

    m_ratedFrequencySpin = new QDoubleSpinBox(this);
    m_ratedFrequencySpin->setRange(0, 100);
    m_ratedFrequencySpin->setSuffix(" Hz");
    m_ratedFrequencySpin->setValue(50.0);
    formLayout->addRow("额定频率:", m_ratedFrequencySpin);

    m_relatedGeneratorCombo = new QComboBox(this);
    formLayout->addRow("相关发电机:", m_relatedGeneratorCombo);

    // 电压通道
    m_zeroSeqVoltageCombo = new QComboBox(this);
    m_terminalVoltageACombo = new QComboBox(this);
    m_terminalVoltageBCombo = new QComboBox(this);
    m_terminalVoltageCCombo = new QComboBox(this);
    formLayout->addRow("机端零序电压通道:", m_zeroSeqVoltageCombo);
    formLayout->addRow("机端电压A相通道:", m_terminalVoltageACombo);
    formLayout->addRow("机端电压B相通道:", m_terminalVoltageBCombo);
    formLayout->addRow("机端电压C相通道:", m_terminalVoltageCCombo);

    // 机端电流
    m_terminalCurrentDirCombo = new QComboBox(this);
    m_terminalCurrentDirCombo->addItem("正向", 0);
    m_terminalCurrentDirCombo->addItem("反向", 1);
    formLayout->addRow("机端电流方向:", m_terminalCurrentDirCombo);

    m_terminalCurrentACombo = new QComboBox(this);
    m_terminalCurrentBCombo = new QComboBox(this);
    m_terminalCurrentCCombo = new QComboBox(this);
    formLayout->addRow("机端电流A相通道:", m_terminalCurrentACombo);
    formLayout->addRow("机端电流B相通道:", m_terminalCurrentBCombo);
    formLayout->addRow("机端电流C相通道:", m_terminalCurrentCCombo);

    // 中性点电流
    m_neutralCurrentDirCombo = new QComboBox(this);
    m_neutralCurrentDirCombo->addItem("正向", 0);
    m_neutralCurrentDirCombo->addItem("反向", 1);
    formLayout->addRow("中性点电流方向:", m_neutralCurrentDirCombo);

    m_neutralCurrentACombo = new QComboBox(this);
    m_neutralCurrentBCombo = new QComboBox(this);
    m_neutralCurrentCCombo = new QComboBox(this);
    formLayout->addRow("中性点电流A相通道:", m_neutralCurrentACombo);
    formLayout->addRow("中性点电流B相通道:", m_neutralCurrentBCombo);
    formLayout->addRow("中性点电流C相通道:", m_neutralCurrentCCombo);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &ExciterConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &ExciterConfigDialog::reject);
    formLayout->addRow(buttonBox);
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
