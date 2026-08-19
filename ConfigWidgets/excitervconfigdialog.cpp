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
#include <QSignalBlocker>
#include <QTimer>
#include <QKeyEvent>
#include <QEvent>
#include <QListView>
#include <QLineEdit>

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
    setMinimumWidth(1090);
    setMinimumHeight(470);

    // ========== 公共样式（与线路配置风格一致）==========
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
            margin-top: 6px;
        }
    )";

    // 嵌套区域内小标题样式
    const QString subTitleStyle = "font-weight: bold; color: #333;";

    const int ctrlHeight = 22;
    const int comboMinWidth = 170;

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
    basicRow->addWidget(new QLabel("励磁机名称:"));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setMinimumHeight(ctrlHeight);
    m_nameEdit->setMinimumWidth(200);
    m_nameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicRow->addWidget(m_nameEdit);
    basicRow->addWidget(new QLabel("类别:"));
    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setMinimumHeight(ctrlHeight);
    m_categoryCombo->setMinimumWidth(100);
    m_categoryCombo->addItems({"主励磁", "副励磁"});
    basicRow->addWidget(m_categoryCombo);
    basicRow->addWidget(new QLabel("相关发电机:"));
    m_relatedGeneratorCombo = new QComboBox(this);
    m_relatedGeneratorCombo->setMinimumHeight(ctrlHeight);
    m_relatedGeneratorCombo->setMinimumWidth(comboMinWidth);
    basicRow->addWidget(m_relatedGeneratorCombo);
    basicRow->addStretch();

    basicGroupLayout->addLayout(basicRow);
    basicGroup->setFixedHeight(basicRow->sizeHint().height() + 30);
    mainLayout->addWidget(basicGroup);

    // ========== 额定参数（与线路配置风格一致）==========
    QGroupBox *paramGroup = new QGroupBox("额定参数");
    paramGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *paramGroupLayout = new QVBoxLayout(paramGroup);
    paramGroupLayout->setSpacing(0);
    paramGroupLayout->setContentsMargins(4, 4, 4, 4);

    QHBoxLayout *paramRow = new QHBoxLayout;
    paramRow->setSpacing(12);
    paramRow->setContentsMargins(4, 2, 4, 2);
    paramRow->addWidget(new QLabel("一次额定电压:"));
    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(10.5);
    m_primaryVoltageSpin->setMinimumHeight(ctrlHeight);
    m_primaryVoltageSpin->setMinimumWidth(80);
    paramRow->addWidget(m_primaryVoltageSpin);
    paramRow->addWidget(new QLabel("额定频率:"));
    m_ratedFrequencySpin = new QDoubleSpinBox(this);
    m_ratedFrequencySpin->setRange(0, 100);
    m_ratedFrequencySpin->setSuffix(" Hz");
    m_ratedFrequencySpin->setValue(50.0);
    m_ratedFrequencySpin->setMinimumHeight(ctrlHeight);
    m_ratedFrequencySpin->setMinimumWidth(80);
    paramRow->addWidget(m_ratedFrequencySpin);
    paramRow->addWidget(new QLabel("一次额定电流:"));
    m_primaryCurrentSpin = new QDoubleSpinBox(this);
    m_primaryCurrentSpin->setRange(0, 10000);
    m_primaryCurrentSpin->setSuffix(" A");
    m_primaryCurrentSpin->setValue(1000.0);
    m_primaryCurrentSpin->setMinimumHeight(ctrlHeight);
    m_primaryCurrentSpin->setMinimumWidth(90);
    paramRow->addWidget(m_primaryCurrentSpin);
    paramRow->addWidget(new QLabel("二次额定电流:"));
    m_secondaryCurrentSpin = new QDoubleSpinBox(this);
    m_secondaryCurrentSpin->setRange(0, 100);
    m_secondaryCurrentSpin->setSuffix(" A");
    m_secondaryCurrentSpin->setValue(5.0);
    m_secondaryCurrentSpin->setMinimumHeight(ctrlHeight);
    m_secondaryCurrentSpin->setMinimumWidth(80);
    paramRow->addWidget(m_secondaryCurrentSpin);
    paramRow->addStretch();

    paramGroupLayout->addLayout(paramRow);
    paramGroup->setFixedHeight(paramRow->sizeHint().height() + 30);
    mainLayout->addWidget(paramGroup);

    // ========== 机端电压配置 ==========
    QGroupBox *voltageGroup = new QGroupBox("机端电压配置");
    voltageGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *voltageGroupLayout = new QVBoxLayout(voltageGroup);
    voltageGroupLayout->setSpacing(0);
    voltageGroupLayout->setContentsMargins(4, 4, 4, 4);

    QHBoxLayout *voltageRow = new QHBoxLayout;
    voltageRow->setSpacing(12);
    voltageRow->setContentsMargins(4, 2, 4, 2);
    voltageRow->addWidget(new QLabel("A相[Ua]:"));
    m_terminalVoltageACombo = new ChannelComboBox(this);
    m_terminalVoltageACombo->setMinimumHeight(ctrlHeight);
    m_terminalVoltageACombo->setMinimumWidth(comboMinWidth);
    voltageRow->addWidget(m_terminalVoltageACombo);
    voltageRow->addWidget(new QLabel("B相[Ub]:"));
    m_terminalVoltageBCombo = new ChannelComboBox(this);
    m_terminalVoltageBCombo->setMinimumHeight(ctrlHeight);
    m_terminalVoltageBCombo->setMinimumWidth(comboMinWidth);
    voltageRow->addWidget(m_terminalVoltageBCombo);
    voltageRow->addWidget(new QLabel("C相[Uc]:"));
    m_terminalVoltageCCombo = new ChannelComboBox(this);
    m_terminalVoltageCCombo->setMinimumHeight(ctrlHeight);
    m_terminalVoltageCCombo->setMinimumWidth(comboMinWidth);
    voltageRow->addWidget(m_terminalVoltageCCombo);
    voltageRow->addWidget(new QLabel("零序电压[3U0]:"));
    m_zeroSeqVoltageCombo = new ChannelComboBox(this);
    m_zeroSeqVoltageCombo->setMinimumHeight(ctrlHeight);
    m_zeroSeqVoltageCombo->setMinimumWidth(comboMinWidth);
    voltageRow->addWidget(m_zeroSeqVoltageCombo);
    voltageRow->addStretch();

    voltageGroupLayout->addLayout(voltageRow);
    voltageGroup->setFixedHeight(voltageRow->sizeHint().height() + 50);
    mainLayout->addWidget(voltageGroup);

    // ========== 机端电流配置 ==========
    QGroupBox *terminalCurrentGroup = new QGroupBox("机端电流配置");
    terminalCurrentGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *tcGroupLayout = new QVBoxLayout(terminalCurrentGroup);
    tcGroupLayout->setSpacing(0);
    tcGroupLayout->setContentsMargins(4, 4, 4, 4);

    QHBoxLayout *tcRow = new QHBoxLayout;
    tcRow->setSpacing(12);
    tcRow->setContentsMargins(4, 2, 4, 2);
    tcRow->addWidget(new QLabel("电流方向:"));
    m_terminalCurrentDirCombo = new QComboBox(this);
    m_terminalCurrentDirCombo->setMinimumHeight(ctrlHeight);
    m_terminalCurrentDirCombo->setMinimumWidth(80);
    m_terminalCurrentDirCombo->addItem("正向", 0);
    m_terminalCurrentDirCombo->addItem("反向", 1);
    tcRow->addWidget(m_terminalCurrentDirCombo);
    tcRow->addWidget(new QLabel("A相[Ia]:"));
    m_terminalCurrentACombo = new ChannelComboBox(this);
    m_terminalCurrentACombo->setMinimumHeight(ctrlHeight);
    m_terminalCurrentACombo->setMinimumWidth(comboMinWidth);
    tcRow->addWidget(m_terminalCurrentACombo);
    tcRow->addWidget(new QLabel("B相[Ib]:"));
    m_terminalCurrentBCombo = new ChannelComboBox(this);
    m_terminalCurrentBCombo->setMinimumHeight(ctrlHeight);
    m_terminalCurrentBCombo->setMinimumWidth(comboMinWidth);
    tcRow->addWidget(m_terminalCurrentBCombo);
    tcRow->addWidget(new QLabel("C相[Ic]:"));
    m_terminalCurrentCCombo = new ChannelComboBox(this);
    m_terminalCurrentCCombo->setMinimumHeight(ctrlHeight);
    m_terminalCurrentCCombo->setMinimumWidth(comboMinWidth);
    tcRow->addWidget(m_terminalCurrentCCombo);
    tcRow->addStretch();

    tcGroupLayout->addLayout(tcRow);
    terminalCurrentGroup->setFixedHeight(tcRow->sizeHint().height() + 50);
    mainLayout->addWidget(terminalCurrentGroup);

    // ========== 中性点电流配置 ==========
    QGroupBox *neutralCurrentGroup = new QGroupBox("中性点电流配置");
    neutralCurrentGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *ncGroupLayout = new QVBoxLayout(neutralCurrentGroup);
    ncGroupLayout->setSpacing(0);
    ncGroupLayout->setContentsMargins(4, 4, 4, 4);

    QHBoxLayout *ncRow = new QHBoxLayout;
    ncRow->setSpacing(12);
    ncRow->setContentsMargins(4, 2, 4, 2);
    ncRow->addWidget(new QLabel("电流方向:"));
    m_neutralCurrentDirCombo = new QComboBox(this);
    m_neutralCurrentDirCombo->setMinimumHeight(ctrlHeight);
    m_neutralCurrentDirCombo->setMinimumWidth(80);
    m_neutralCurrentDirCombo->addItem("正向", 0);
    m_neutralCurrentDirCombo->addItem("反向", 1);
    ncRow->addWidget(m_neutralCurrentDirCombo);
    ncRow->addWidget(new QLabel("A相[Ia]:"));
    m_neutralCurrentACombo = new ChannelComboBox(this);
    m_neutralCurrentACombo->setMinimumHeight(ctrlHeight);
    m_neutralCurrentACombo->setMinimumWidth(comboMinWidth);
    ncRow->addWidget(m_neutralCurrentACombo);
    ncRow->addWidget(new QLabel("B相[Ib]:"));
    m_neutralCurrentBCombo = new ChannelComboBox(this);
    m_neutralCurrentBCombo->setMinimumHeight(ctrlHeight);
    m_neutralCurrentBCombo->setMinimumWidth(comboMinWidth);
    ncRow->addWidget(m_neutralCurrentBCombo);
    ncRow->addWidget(new QLabel("C相[Ic]:"));
    m_neutralCurrentCCombo = new ChannelComboBox(this);
    m_neutralCurrentCCombo->setMinimumHeight(ctrlHeight);
    m_neutralCurrentCCombo->setMinimumWidth(comboMinWidth);
    ncRow->addWidget(m_neutralCurrentCCombo);
    ncRow->addStretch();

    ncGroupLayout->addLayout(ncRow);
    neutralCurrentGroup->setFixedHeight(ncRow->sizeHint().height() + 50);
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

    auto fillCombo = [&](ChannelComboBox *combo) {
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

    auto fillCombo = [&](ChannelComboBox *combo) {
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

    auto setComboById = [](ChannelComboBox* combo, int id) {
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
    if (m_terminalCurrentDirCombo->count() > 0) {
        int dirIdx = m_terminalCurrentDirCombo->findData(data["terminal_current_direction"].toInt());
        if (dirIdx >= 0) m_terminalCurrentDirCombo->setCurrentIndex(dirIdx);
    }
    setComboById(m_terminalCurrentACombo, data["channel_terminal_current_a"].toInt());
    setComboById(m_terminalCurrentBCombo, data["channel_terminal_current_b"].toInt());
    setComboById(m_terminalCurrentCCombo, data["channel_terminal_current_c"].toInt());
    if (m_neutralCurrentDirCombo->count() > 0) {
        int dirIdx = m_neutralCurrentDirCombo->findData(data["neutral_current_direction"].toInt());
        if (dirIdx >= 0) m_neutralCurrentDirCombo->setCurrentIndex(dirIdx);
    }
    setComboById(m_neutralCurrentACombo, data["channel_neutral_current_a"].toInt());
    setComboById(m_neutralCurrentBCombo, data["channel_neutral_current_b"].toInt());
    setComboById(m_neutralCurrentCCombo, data["channel_neutral_current_c"].toInt());

    for (auto combo : {m_zeroSeqVoltageCombo, m_terminalVoltageACombo, m_terminalVoltageBCombo, m_terminalVoltageCCombo,
                       m_terminalCurrentACombo, m_terminalCurrentBCombo, m_terminalCurrentCCombo,
                       m_neutralCurrentACombo, m_neutralCurrentBCombo, m_neutralCurrentCCombo}) {
        combo->resetFilter();
    }
}
