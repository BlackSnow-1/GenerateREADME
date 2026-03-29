#include "generatorconfigdialog.h"

GeneratorConfigDialog::GeneratorConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadChannelComboBoxes();
}

void GeneratorConfigDialog::setupUI()
{
    setWindowTitle("发电机配置");
    setMinimumWidth(700);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QTabWidget *tabWidget = new QTabWidget(this);

    // ========== 基本信息页 ==========
    QWidget *basicTab = new QWidget();
    QFormLayout *basicLayout = new QFormLayout(basicTab);

    m_nameEdit = new QLineEdit();
    basicLayout->addRow("名称:", m_nameEdit);

    m_categoryCombo = new QComboBox();
    m_categoryCombo->addItems({"汽轮机", "水轮机"});
    basicLayout->addRow("类别:", m_categoryCombo);

    tabWidget->addTab(basicTab, "基本信息");

    // ========== 额定值页 ==========
    QWidget *ratedTab = new QWidget();
    QFormLayout *ratedLayout = new QFormLayout(ratedTab);

    m_primaryVoltageSpin = new QDoubleSpinBox();
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    ratedLayout->addRow("一次电压:", m_primaryVoltageSpin);

    m_ratedCapacitySpin = new QDoubleSpinBox();
    m_ratedCapacitySpin->setRange(0, 10000);
    m_ratedCapacitySpin->setSuffix(" MVA");
    ratedLayout->addRow("额定容量:", m_ratedCapacitySpin);

    m_powerFactorSpin = new QDoubleSpinBox();
    m_powerFactorSpin->setRange(0, 1);
    m_powerFactorSpin->setSingleStep(0.01);
    m_powerFactorSpin->setDecimals(3);
    ratedLayout->addRow("功率因数:", m_powerFactorSpin);

    m_excitationVoltageSpin = new QDoubleSpinBox();
    m_excitationVoltageSpin->setRange(0, 10000);
    m_excitationVoltageSpin->setSuffix(" V");
    ratedLayout->addRow("励磁电压:", m_excitationVoltageSpin);

    m_rotorCurrentSpin = new QDoubleSpinBox();
    m_rotorCurrentSpin->setRange(0, 10000);
    m_rotorCurrentSpin->setSuffix(" A");
    ratedLayout->addRow("转子电流:", m_rotorCurrentSpin);

    m_rotorShuntSecondarySpin = new QDoubleSpinBox();
    m_rotorShuntSecondarySpin->setRange(0, 100);
    m_rotorShuntSecondarySpin->setDecimals(3);
    ratedLayout->addRow("转子分流二次值:", m_rotorShuntSecondarySpin);

    m_frequencySpin = new QDoubleSpinBox();
    m_frequencySpin->setRange(0, 100);
    m_frequencySpin->setSuffix(" Hz");
    ratedLayout->addRow("频率:", m_frequencySpin);

    m_noLoadExcitationVoltageSpin = new QDoubleSpinBox();
    m_noLoadExcitationVoltageSpin->setRange(0, 10000);
    m_noLoadExcitationVoltageSpin->setSuffix(" V");
    ratedLayout->addRow("空载励磁电压:", m_noLoadExcitationVoltageSpin);

    tabWidget->addTab(ratedTab, "额定值");

    // ========== 运行参数页 ==========
    QWidget *operationTab = new QWidget();
    QFormLayout *operationLayout = new QFormLayout(operationTab);

    m_terminalCurrentDirectionCombo = new QComboBox();
    m_terminalCurrentDirectionCombo->addItem("流入", 0);
    m_terminalCurrentDirectionCombo->addItem("流出", 1);
    operationLayout->addRow("机端电流方向:", m_terminalCurrentDirectionCombo);

    m_excitationTypeCombo = new QComboBox();
    m_excitationTypeCombo->addItems({"励磁变静止励磁方式", "主副励磁机励磁方式", "励磁变+励磁机励磁方式"});
    operationLayout->addRow("励磁方式:", m_excitationTypeCombo);

    tabWidget->addTab(operationTab, "运行参数");

    // ========== 通道配置页 ==========
    QWidget *channelTab = new QWidget();
    QFormLayout *channelLayout = new QFormLayout(channelTab);
    channelLayout->setSpacing(10);

    m_terminalZeroVoltageCombo = new QComboBox();
    channelLayout->addRow("机端零序电压通道:", m_terminalZeroVoltageCombo);

    m_neutralZeroVoltageCombo = new QComboBox();
    channelLayout->addRow("中性点零序电压通道:", m_neutralZeroVoltageCombo);

    m_longitudinalZeroVoltageCombo = new QComboBox();
    channelLayout->addRow("纵向零序电压通道:", m_longitudinalZeroVoltageCombo);

    m_zeroSequenceCrossCurrentCombo = new QComboBox();
    channelLayout->addRow("零序横差电流通道:", m_zeroSequenceCrossCurrentCombo);

    m_interPoleExcitationVoltageCombo = new QComboBox();
    channelLayout->addRow("极间励磁电压通道:", m_interPoleExcitationVoltageCombo);

    m_positiveGroundExcitationVoltageCombo = new QComboBox();
    channelLayout->addRow("正对地励磁电压通道:", m_positiveGroundExcitationVoltageCombo);

    m_negativeGroundExcitationVoltageCombo = new QComboBox();
    channelLayout->addRow("负对地励磁电压通道:", m_negativeGroundExcitationVoltageCombo);

    m_excitationCurrentCombo = new QComboBox();
    channelLayout->addRow("励磁电流通道:", m_excitationCurrentCombo);

    // 机端电压
    m_terminalVoltageACombo = new QComboBox();
    m_terminalVoltageBCombo = new QComboBox();
    m_terminalVoltageCCombo = new QComboBox();
    channelLayout->addRow("机端电压A相通道:", m_terminalVoltageACombo);
    channelLayout->addRow("机端电压B相通道:", m_terminalVoltageBCombo);
    channelLayout->addRow("机端电压C相通道:", m_terminalVoltageCCombo);

    // 机端电流方向
    m_terminalCurrentDirectionFlagCombo = new QComboBox();
    m_terminalCurrentDirectionFlagCombo->addItem("正向", 0);
    m_terminalCurrentDirectionFlagCombo->addItem("反向", 1);
    channelLayout->addRow("机端电流方向:", m_terminalCurrentDirectionFlagCombo);

    m_terminalCurrentACombo = new QComboBox();
    m_terminalCurrentBCombo = new QComboBox();
    m_terminalCurrentCCombo = new QComboBox();
    channelLayout->addRow("机端电流A相通道:", m_terminalCurrentACombo);
    channelLayout->addRow("机端电流B相通道:", m_terminalCurrentBCombo);
    channelLayout->addRow("机端电流C相通道:", m_terminalCurrentCCombo);

    tabWidget->addTab(channelTab, "通道配置");

    // ========== 中性点配置页 ==========
    QWidget *neutralTab = new QWidget();
    QVBoxLayout *neutralMainLayout = new QVBoxLayout(neutralTab);
    QFormLayout *neutralForm = new QFormLayout();
    m_neutralBranchCountSpin = new QSpinBox();
    m_neutralBranchCountSpin->setRange(0, 3);
    connect(m_neutralBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &GeneratorConfigDialog::onNeutralBranchCountChanged);
    neutralForm->addRow("中性点分支数:", m_neutralBranchCountSpin);
    neutralMainLayout->addLayout(neutralForm);

    // 动态分支组容器
    QWidget *branchesContainer = new QWidget();
    QVBoxLayout *branchesLayout = new QVBoxLayout(branchesContainer);
    branchesLayout->setSpacing(15);
    neutralMainLayout->addWidget(branchesContainer);
    neutralMainLayout->addStretch();

    // 初始化分支组列表
    for (int i = 0; i < 3; ++i) {
        QGroupBox *group = new QGroupBox(QString("分支%1").arg(i+1));
        QFormLayout *layout = new QFormLayout(group);
        QComboBox *dirCombo = new QComboBox();
        dirCombo->addItem("正向", 0);
        dirCombo->addItem("反向", 1);
        layout->addRow("电流方向:", dirCombo);
        QComboBox *aCombo = new QComboBox();
        QComboBox *bCombo = new QComboBox();
        QComboBox *cCombo = new QComboBox();
        layout->addRow("A相通道:", aCombo);
        layout->addRow("B相通道:", bCombo);
        layout->addRow("C相通道:", cCombo);
        group->setVisible(false);
        branchesLayout->addWidget(group);
        m_neutralBranchWidgets.append(group);
        m_neutralBranchDirectionCombos.append(dirCombo);
        m_neutralBranchACombos.append(aCombo);
        m_neutralBranchBCombos.append(bCombo);
        m_neutralBranchCCombos.append(cCombo);
    }
    tabWidget->addTab(neutralTab, "中性点配置");

    // ========== 电抗参数页 ==========
    QWidget *reactanceTab = new QWidget();
    QFormLayout *reactanceLayout = new QFormLayout(reactanceTab);

    m_xdSpin = new QDoubleSpinBox();
    m_xdSpin->setRange(0, 100);
    m_xdSpin->setDecimals(4);
    reactanceLayout->addRow("纵轴同步电抗标么值:", m_xdSpin);

    m_xqSpin = new QDoubleSpinBox();
    m_xqSpin->setRange(0, 100);
    m_xqSpin->setDecimals(4);
    reactanceLayout->addRow("交轴同步电抗标么值:", m_xqSpin);

    m_xsSpin = new QDoubleSpinBox();
    m_xsSpin->setRange(0, 100);
    m_xsSpin->setDecimals(4);
    reactanceLayout->addRow("系统联系电抗标么值:", m_xsSpin);

    m_xdPrimeSpin = new QDoubleSpinBox();
    m_xdPrimeSpin->setRange(0, 100);
    m_xdPrimeSpin->setDecimals(4);
    reactanceLayout->addRow("暂态纵轴同步标么值:", m_xdPrimeSpin);

    tabWidget->addTab(reactanceTab, "电抗参数");

    // 按钮
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &GeneratorConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &GeneratorConfigDialog::reject);

    mainLayout->addWidget(tabWidget);
    mainLayout->addWidget(buttonBox);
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

    auto getSelectedId = [](QComboBox* combo) { return combo->currentData().toInt(); };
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
    for (int i = 0; i < 3; ++i) {
        data[QString("branch%1_direction").arg(i+1)] = m_neutralBranchDirectionCombos[i]->currentData().toInt();
        data[QString("branch%1_a_channel_id").arg(i+1)] = getSelectedId(m_neutralBranchACombos[i]);
        data[QString("branch%1_b_channel_id").arg(i+1)] = getSelectedId(m_neutralBranchBCombos[i]);
        data[QString("branch%1_c_channel_id").arg(i+1)] = getSelectedId(m_neutralBranchCCombos[i]);
    }

    data["xd"] = m_xdSpin->value();
    data["xq"] = m_xqSpin->value();
    data["xs"] = m_xsSpin->value();
    data["xd_prime"] = m_xdPrimeSpin->value();

    return data;
}

void GeneratorConfigDialog::setData(const QVariantMap &data)
{
    m_configId = data["id"].toInt();
    m_componentId = data["component_id"].toInt();
    m_nameEdit->setText(data["name"].toString());
    m_categoryCombo->setCurrentText(data["category"].toString());
    m_primaryVoltageSpin->setValue(data["primary_voltage"].toDouble());
    m_ratedCapacitySpin->setValue(data["rated_capacity"].toDouble());
    m_powerFactorSpin->setValue(data["power_factor"].toDouble());
    m_excitationVoltageSpin->setValue(data["excitation_voltage"].toDouble());
    m_rotorCurrentSpin->setValue(data["rotor_current"].toDouble());
    m_rotorShuntSecondarySpin->setValue(data["rotor_shunt_secondary"].toDouble());
    m_frequencySpin->setValue(data["frequency"].toDouble());
    m_noLoadExcitationVoltageSpin->setValue(data["no_load_excitation_voltage"].toDouble());

    int dir = data["terminal_current_direction"].toInt();
    int idx = m_terminalCurrentDirectionCombo->findData(dir);
    if (idx >= 0) m_terminalCurrentDirectionCombo->setCurrentIndex(idx);
    m_excitationTypeCombo->setCurrentText(data["excitation_type"].toString());

    auto setComboById = [](QComboBox* combo, int id) {
        if (id <= 0) combo->setCurrentIndex(0);
        else {
            int idx = combo->findData(id);
            combo->setCurrentIndex(idx >= 0 ? idx : 0);
        }
    };
    setComboById(m_terminalZeroVoltageCombo, data["terminal_zero_voltage_channel_id"].toInt());
    setComboById(m_neutralZeroVoltageCombo, data["neutral_zero_voltage_channel_id"].toInt());
    setComboById(m_longitudinalZeroVoltageCombo, data["longitudinal_zero_voltage_channel_id"].toInt());
    setComboById(m_zeroSequenceCrossCurrentCombo, data["zero_sequence_cross_current_channel_id"].toInt());
    setComboById(m_interPoleExcitationVoltageCombo, data["inter_pole_excitation_voltage_channel_id"].toInt());
    setComboById(m_positiveGroundExcitationVoltageCombo, data["positive_ground_excitation_voltage_channel_id"].toInt());
    setComboById(m_negativeGroundExcitationVoltageCombo, data["negative_ground_excitation_voltage_channel_id"].toInt());
    setComboById(m_excitationCurrentCombo, data["excitation_current_channel_id"].toInt());
    setComboById(m_terminalVoltageACombo, data["terminal_voltage_a_channel_id"].toInt());
    setComboById(m_terminalVoltageBCombo, data["terminal_voltage_b_channel_id"].toInt());
    setComboById(m_terminalVoltageCCombo, data["terminal_voltage_c_channel_id"].toInt());

    int flag = data["terminal_current_direction_flag"].toInt();
    idx = m_terminalCurrentDirectionFlagCombo->findData(flag);
    if (idx >= 0) m_terminalCurrentDirectionFlagCombo->setCurrentIndex(idx);
    setComboById(m_terminalCurrentACombo, data["terminal_current_a_channel_id"].toInt());
    setComboById(m_terminalCurrentBCombo, data["terminal_current_b_channel_id"].toInt());
    setComboById(m_terminalCurrentCCombo, data["terminal_current_c_channel_id"].toInt());

    int branchCount = data["neutral_branch_count"].toInt();
    m_neutralBranchCountSpin->setValue(branchCount);
    for (int i = 0; i < 3; ++i) {
        setComboById(m_neutralBranchDirectionCombos[i], data[QString("branch%1_direction").arg(i+1)].toInt());
        setComboById(m_neutralBranchACombos[i], data[QString("branch%1_a_channel_id").arg(i+1)].toInt());
        setComboById(m_neutralBranchBCombos[i], data[QString("branch%1_b_channel_id").arg(i+1)].toInt());
        setComboById(m_neutralBranchCCombos[i], data[QString("branch%1_c_channel_id").arg(i+1)].toInt());
    }

    m_xdSpin->setValue(data["xd"].toDouble());
    m_xqSpin->setValue(data["xq"].toDouble());
    m_xsSpin->setValue(data["xs"].toDouble());
    m_xdPrimeSpin->setValue(data["xd_prime"].toDouble());
}
