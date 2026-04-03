#include "transformerconfigdialog.h"
#include <QScrollArea>
#include <QTimer>
#include <QDialogButtonBox>
#include <QLabel>

TransformerConfigDialog::TransformerConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadCurrentChannelComboBoxes();
    loadVoltageChannelComboBoxes();
}

void TransformerConfigDialog::setupUI()
{
    setWindowTitle("变压器配置（两卷变）");
    setMinimumWidth(900);
    setMinimumHeight(700);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(15);

    // ========== 变压器基本参数 ==========
    QGroupBox *basicGroup = new QGroupBox("变压器基本参数");
    QGridLayout *basicLayout = new QGridLayout(basicGroup);
    basicLayout->setColumnStretch(1, 1);
    basicLayout->setColumnStretch(3, 1);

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
    m_windingCombo->addItems({"两卷变"});
    m_windingCombo->addItems({"三卷变"});
    basicLayout->addWidget(m_windingCombo, row, 3);

    row++;
    basicLayout->addWidget(new QLabel("额定容量(MVA):"), row, 0);
    m_ratedCapacitySpin = new QDoubleSpinBox;
    m_ratedCapacitySpin->setRange(0, 10000);
    m_ratedCapacitySpin->setSuffix(" MVA");
    basicLayout->addWidget(m_ratedCapacitySpin, row, 1);

    mainLayout->addWidget(basicGroup);

    // ========== 高压侧参数分组 ==========
    QGroupBox *hvGroup = new QGroupBox("高压侧");
    QGridLayout *hvLayout = new QGridLayout(hvGroup);
    hvLayout->setColumnStretch(1, 1);
    hvLayout->setColumnStretch(3, 1);

    row = 0;
    hvLayout->addWidget(new QLabel("一次额定电压(kV):"), row, 0);
    m_hvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_hvPrimaryVoltageSpin->setRange(0, 1000);
    m_hvPrimaryVoltageSpin->setSuffix(" kV");
    hvLayout->addWidget(m_hvPrimaryVoltageSpin, row, 1);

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
    m_hvConnectionCombo->addItems({"Y", "D", "Yn"});
    hvLayout->addWidget(m_hvConnectionCombo, row, 1);

    row++;
    // 零序电流通道
    hvLayout->addWidget(new QLabel("零序电流通道:"), row, 0);
    m_hvZeroSeqCurrentCombo = new QComboBox;
    hvLayout->addWidget(m_hvZeroSeqCurrentCombo, row, 1);
    hvLayout->addWidget(new QLabel("间隙零序电流通道:"), row, 2);
    m_hvGapZeroSeqCurrentCombo = new QComboBox;
    hvLayout->addWidget(m_hvGapZeroSeqCurrentCombo, row, 3);

    row++;
    hvLayout->addWidget(new QLabel("零序电压通道:"), row, 0);
    m_hvZeroSeqVoltageCombo = new QComboBox;
    hvLayout->addWidget(m_hvZeroSeqVoltageCombo, row, 1);

    row++;
    // 高压侧电压通道
    QGroupBox *hvVoltageGroup = new QGroupBox("高压侧电压");
    QHBoxLayout *hvVoltageLayout = new QHBoxLayout(hvVoltageGroup);
    hvVoltageLayout->addWidget(new QLabel("A相:"));
    m_hvVoltageACombo = new QComboBox;
    hvVoltageLayout->addWidget(m_hvVoltageACombo);
    hvVoltageLayout->addWidget(new QLabel("B相:"));
    m_hvVoltageBCombo = new QComboBox;
    hvVoltageLayout->addWidget(m_hvVoltageBCombo);
    hvVoltageLayout->addWidget(new QLabel("C相:"));
    m_hvVoltageCCombo = new QComboBox;
    hvVoltageLayout->addWidget(m_hvVoltageCCombo);
    hvLayout->addWidget(hvVoltageGroup, row, 0, 1, 4);

    // 高压侧分支电流区域（动态）
    m_hvBranchGroupWidget = new QWidget;
    m_hvBranchLayout = new QVBoxLayout(m_hvBranchGroupWidget);
    m_hvBranchLayout->setContentsMargins(0, 0, 0, 0);
    hvLayout->addWidget(new QLabel("高压侧分支电流:"), ++row, 0, 1, 4);
    hvLayout->addWidget(m_hvBranchGroupWidget, ++row, 0, 1, 4);

    mainLayout->addWidget(hvGroup);

    // ========== 低压侧参数分组 ==========
    QGroupBox *lvGroup = new QGroupBox("低压侧");
    QGridLayout *lvLayout = new QGridLayout(lvGroup);
    lvLayout->setColumnStretch(1, 1);
    lvLayout->setColumnStretch(3, 1);

    row = 0;
    lvLayout->addWidget(new QLabel("一次额定电压(kV):"), row, 0);
    m_lvPrimaryVoltageSpin = new QDoubleSpinBox;
    m_lvPrimaryVoltageSpin->setRange(0, 1000);
    m_lvPrimaryVoltageSpin->setSuffix(" kV");
    lvLayout->addWidget(m_lvPrimaryVoltageSpin, row, 1);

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
    m_lvConnectionCombo->addItems({"y0", "yn0", "d11", "d1"});
    lvLayout->addWidget(m_lvConnectionCombo, row, 1);

    row++;
    lvLayout->addWidget(new QLabel("零序电流通道:"), row, 0);
    m_lvZeroSeqCurrentCombo = new QComboBox;
    lvLayout->addWidget(m_lvZeroSeqCurrentCombo, row, 1);
    lvLayout->addWidget(new QLabel("间隙零序电流通道:"), row, 2);
    m_lvGapZeroSeqCurrentCombo = new QComboBox;
    lvLayout->addWidget(m_lvGapZeroSeqCurrentCombo, row, 3);

    row++;
    lvLayout->addWidget(new QLabel("零序电压通道:"), row, 0);
    m_lvZeroSeqVoltageCombo = new QComboBox;
    lvLayout->addWidget(m_lvZeroSeqVoltageCombo, row, 1);

    row++;
    QGroupBox *lvVoltageGroup = new QGroupBox("低压侧电压");
    QHBoxLayout *lvVoltageLayout = new QHBoxLayout(lvVoltageGroup);
    lvVoltageLayout->addWidget(new QLabel("A相:"));
    m_lvVoltageACombo = new QComboBox;
    lvVoltageLayout->addWidget(m_lvVoltageACombo);
    lvVoltageLayout->addWidget(new QLabel("B相:"));
    m_lvVoltageBCombo = new QComboBox;
    lvVoltageLayout->addWidget(m_lvVoltageBCombo);
    lvVoltageLayout->addWidget(new QLabel("C相:"));
    m_lvVoltageCCombo = new QComboBox;
    lvVoltageLayout->addWidget(m_lvVoltageCCombo);
    lvLayout->addWidget(lvVoltageGroup, row, 0, 1, 4);

    // 低压侧分支电流区域
    m_lvBranchGroupWidget = new QWidget;
    m_lvBranchLayout = new QVBoxLayout(m_lvBranchGroupWidget);
    m_lvBranchLayout->setContentsMargins(0, 0, 0, 0);
    lvLayout->addWidget(new QLabel("低压侧分支电流:"), ++row, 0, 1, 4);
    lvLayout->addWidget(m_lvBranchGroupWidget, ++row, 0, 1, 4);

    mainLayout->addWidget(lvGroup);

    // 按钮
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);

    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);

    // 初始创建分支组
    onHvBranchCountChanged(1);
    onLvBranchCountChanged(1);
    updateVisibilityBasedOnType();

    // 加载通道列表
    loadCurrentChannelComboBoxes();
    loadVoltageChannelComboBoxes();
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
    // 所有电流相关下拉框
    fillCombo(m_hvZeroSeqCurrentCombo);
    fillCombo(m_hvGapZeroSeqCurrentCombo);
    fillCombo(m_lvZeroSeqCurrentCombo);
    fillCombo(m_lvGapZeroSeqCurrentCombo);
    // 分支中的电流通道会在创建分支时填充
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
    fillCombo(m_lvZeroSeqVoltageCombo);
    fillCombo(m_lvVoltageACombo);
    fillCombo(m_lvVoltageBCombo);
    fillCombo(m_lvVoltageCCombo);
}

void TransformerConfigDialog::createHvBranchGroups(int count)
{
    // 清除现有分支组
    qDeleteAll(m_hvBranchGroups);
    m_hvBranchGroups.clear();
    m_hvBranches.clear();

    for (int i = 0; i < count; ++i) {
        QGroupBox *branchBox = new QGroupBox(QString("分支 %1").arg(i+1));
        QFormLayout *branchLayout = new QFormLayout(branchBox);

        QComboBox *dirCombo = new QComboBox;
        dirCombo->addItem("正向", 0);
        dirCombo->addItem("反向", 1);
        branchLayout->addRow("电流方向:", dirCombo);

        QComboBox *chA = new QComboBox;
        QComboBox *chB = new QComboBox;
        QComboBox *chC = new QComboBox;

        // 填充电流通道
        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fillCombo = [&](QComboBox *combo) {
            combo->clear();
            combo->addItem("无", -1);
            for (const auto &ch : channels) {
                QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
                combo->addItem(display, ch.id);
            }
        };
        fillCombo(chA);
        fillCombo(chB);
        fillCombo(chC);

        branchLayout->addRow("A相电流通道:", chA);
        branchLayout->addRow("B相电流通道:", chB);
        branchLayout->addRow("C相电流通道:", chC);

        m_hvBranchLayout->addWidget(branchBox);
        m_hvBranchGroups.append(branchBox);
        m_hvBranches.append({dirCombo, chA, chB, chC});
    }
}

void TransformerConfigDialog::createLvBranchGroups(int count)
{
    qDeleteAll(m_lvBranchGroups);
    m_lvBranchGroups.clear();
    m_lvBranches.clear();

    for (int i = 0; i < count; ++i) {
        QGroupBox *branchBox = new QGroupBox(QString("分支 %1").arg(i+1));
        QFormLayout *branchLayout = new QFormLayout(branchBox);

        QComboBox *dirCombo = new QComboBox;
        dirCombo->addItem("正向", 0);
        dirCombo->addItem("反向", 1);
        branchLayout->addRow("电流方向:", dirCombo);

        QComboBox *chA = new QComboBox;
        QComboBox *chB = new QComboBox;
        QComboBox *chC = new QComboBox;

        QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
        auto fillCombo = [&](QComboBox *combo) {
            combo->clear();
            combo->addItem("无", -1);
            for (const auto &ch : channels) {
                QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
                combo->addItem(display, ch.id);
            }
        };
        fillCombo(chA);
        fillCombo(chB);
        fillCombo(chC);

        branchLayout->addRow("A相电流通道:", chA);
        branchLayout->addRow("B相电流通道:", chB);
        branchLayout->addRow("C相电流通道:", chC);

        m_lvBranchLayout->addWidget(branchBox);
        m_lvBranchGroups.append(branchBox);
        m_lvBranches.append({dirCombo, chA, chB, chC});
    }
}

void TransformerConfigDialog::onHvBranchCountChanged(int count)
{
    createHvBranchGroups(count);
}

void TransformerConfigDialog::onLvBranchCountChanged(int count)
{
    createLvBranchGroups(count);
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
    // 零序电压通道：所有类型都显示
    m_hvZeroSeqVoltageCombo->setVisible(true);
    m_lvZeroSeqVoltageCombo->setVisible(true);

    // 普通零序电流通道：主变和厂用变显示，励磁变不显示
    m_hvZeroSeqCurrentCombo->setVisible(isMain || isStation);
    m_lvZeroSeqCurrentCombo->setVisible(isMain || isStation);

    // 间隙零序电流通道：仅主变显示
    m_hvGapZeroSeqCurrentCombo->setVisible(isMain);
    m_lvGapZeroSeqCurrentCombo->setVisible(isMain);


    // 实际上电压通道应该仍然显示，但需求说"只显示高压侧零序电压通道和低压侧零序电压通道"，所以其他电流通道不显示，但三相电压通道应该保留？这里按需求只显示零序电压。
    if (isExciter) {
//        // 隐藏三相电压通道（？需求未明确，但为了安全，我们隐藏三相电压）
//        m_hvVoltageACombo->setVisible(false);
//        m_hvVoltageBCombo->setVisible(false);
//        m_hvVoltageCCombo->setVisible(false);
//        m_lvVoltageACombo->setVisible(false);
//        m_lvVoltageBCombo->setVisible(false);
//        m_lvVoltageCCombo->setVisible(false);
//        // 分支电流组也隐藏
//        m_hvBranchGroupWidget->setVisible(false);
//        m_lvBranchGroupWidget->setVisible(false);
        // 零序电压保留
        m_hvZeroSeqVoltageCombo->setVisible(true);
        m_lvZeroSeqVoltageCombo->setVisible(true);
    } else {
        // 非励磁变，全部显示
        m_hvVoltageACombo->setVisible(true);
        m_hvVoltageBCombo->setVisible(true);
        m_hvVoltageCCombo->setVisible(true);
        m_lvVoltageACombo->setVisible(true);
        m_lvVoltageBCombo->setVisible(true);
        m_lvVoltageCCombo->setVisible(true);
        m_hvBranchGroupWidget->setVisible(true);
        m_lvBranchGroupWidget->setVisible(true);
        m_hvZeroSeqVoltageCombo->setVisible(true);
        m_lvZeroSeqVoltageCombo->setVisible(true);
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
    data["hv_branch_count"] = m_hvBranchCountSpin->value();
    data["hv_connection"] = m_hvConnectionCombo->currentText();
    data["hv_zero_seq_current_id"] = m_hvZeroSeqCurrentCombo->currentData().toInt();
    data["hv_gap_zero_seq_current_id"] = m_hvGapZeroSeqCurrentCombo->currentData().toInt();
    data["hv_zero_seq_voltage_id"] = m_hvZeroSeqVoltageCombo->currentData().toInt();
    data["hv_voltage_a_id"] = m_hvVoltageACombo->currentData().toInt();
    data["hv_voltage_b_id"] = m_hvVoltageBCombo->currentData().toInt();
    data["hv_voltage_c_id"] = m_hvVoltageCCombo->currentData().toInt();

    // 高压侧分支（动态）
    for (int i = 0; i < m_hvBranches.size(); ++i) {
        const auto &branch = m_hvBranches[i];
        data[QString("hv_branch%1_direction").arg(i+1)] = branch.directionCombo->currentData().toInt();
        data[QString("hv_branch%1_channel_a_id").arg(i+1)] = branch.channelACombo->currentData().toInt();
        data[QString("hv_branch%1_channel_b_id").arg(i+1)] = branch.channelBCombo->currentData().toInt();
        data[QString("hv_branch%1_channel_c_id").arg(i+1)] = branch.channelCCombo->currentData().toInt();
    }
    // 如果分支数小于2，剩余分支用默认值（-1表示无）
    for (int i = m_hvBranches.size(); i < 2; ++i) {
        data[QString("hv_branch%1_direction").arg(i+1)] = 0;
        data[QString("hv_branch%1_channel_a_id").arg(i+1)] = -1;
        data[QString("hv_branch%1_channel_b_id").arg(i+1)] = -1;
        data[QString("hv_branch%1_channel_c_id").arg(i+1)] = -1;
    }

    // 低压侧
    data["lv_primary_voltage"] = m_lvPrimaryVoltageSpin->value();
    data["lv_branch_count"] = m_lvBranchCountSpin->value();
    data["lv_connection"] = m_lvConnectionCombo->currentText();
    data["lv_zero_seq_current_id"] = m_lvZeroSeqCurrentCombo->currentData().toInt();
    data["lv_gap_zero_seq_current_id"] = m_lvGapZeroSeqCurrentCombo->currentData().toInt();
    data["lv_zero_seq_voltage_id"] = m_lvZeroSeqVoltageCombo->currentData().toInt();
    data["lv_voltage_a_id"] = m_lvVoltageACombo->currentData().toInt();
    data["lv_voltage_b_id"] = m_lvVoltageBCombo->currentData().toInt();
    data["lv_voltage_c_id"] = m_lvVoltageCCombo->currentData().toInt();

    // 低压侧分支
    for (int i = 0; i < m_lvBranches.size(); ++i) {
        const auto &branch = m_lvBranches[i];
        data[QString("lv_branch%1_direction").arg(i+1)] = branch.directionCombo->currentData().toInt();
        data[QString("lv_branch%1_channel_a_id").arg(i+1)] = branch.channelACombo->currentData().toInt();
        data[QString("lv_branch%1_channel_b_id").arg(i+1)] = branch.channelBCombo->currentData().toInt();
        data[QString("lv_branch%1_channel_c_id").arg(i+1)] = branch.channelCCombo->currentData().toInt();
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
    int hvBranchCount = data["hv_branch_count"].toInt();
    m_hvBranchCountSpin->setValue(hvBranchCount);
    m_hvConnectionCombo->setCurrentText(data["hv_connection"].toString());

    // 定义辅助 lambda（注意：现在将其定义为普通函数对象，供后续捕获）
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

    // 延迟设置分支数据（因为分支控件是在分支数改变时动态创建的，需要等待事件循环）
        // 捕获 setComboById 以及必要的 this 和 data
        QTimer::singleShot(0, [this, data, setComboById]() {
            for (int i = 0; i < m_hvBranches.size(); ++i) {
                auto &b = m_hvBranches[i];
                int dir = data[QString("hv_branch%1_direction").arg(i+1)].toInt();
                b.directionCombo->setCurrentIndex(b.directionCombo->findData(dir));
                setComboById(b.channelACombo, data[QString("hv_branch%1_channel_a_id").arg(i+1)].toInt());
                setComboById(b.channelBCombo, data[QString("hv_branch%1_channel_b_id").arg(i+1)].toInt());
                setComboById(b.channelCCombo, data[QString("hv_branch%1_channel_c_id").arg(i+1)].toInt());
            }
        });

    // 低压侧
    m_lvPrimaryVoltageSpin->setValue(data["lv_primary_voltage"].toDouble());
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
                auto &b = m_lvBranches[i];
                int dir = data[QString("lv_branch%1_direction").arg(i+1)].toInt();
                b.directionCombo->setCurrentIndex(b.directionCombo->findData(dir));
                setComboById(b.channelACombo, data[QString("lv_branch%1_channel_a_id").arg(i+1)].toInt());
                setComboById(b.channelBCombo, data[QString("lv_branch%1_channel_b_id").arg(i+1)].toInt());
                setComboById(b.channelCCombo, data[QString("lv_branch%1_channel_c_id").arg(i+1)].toInt());
            }
        });
}
