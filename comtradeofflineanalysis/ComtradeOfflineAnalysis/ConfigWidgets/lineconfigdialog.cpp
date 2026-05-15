#include "lineconfigdialog.h"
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

LineConfigDialog::LineConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadBusComboBox();
    loadChannelComboBoxes();
}

void LineConfigDialog::setupUI()
{
    setWindowTitle("线路配置");
    setMinimumWidth(900);
    setMinimumHeight(730);

    // ========== 与母线完全一致的样式 ==========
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

    // ========== 滚动区域容器 ==========
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ---------- 基本信息 ----------
    QGroupBox *basicGroup = new QGroupBox("基本信息");
    basicGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *basicLayout = new QGridLayout(basicGroup);
    basicLayout->setSpacing(10);
    basicLayout->setColumnStretch(1, 1);
    basicLayout->setContentsMargins(15, 10, 15, 10);

    basicLayout->addWidget(new QLabel("线路名称:"), 0, 0);
    m_lineNameEdit = new QLineEdit(this);
    m_lineNameEdit->setMinimumHeight(28);
    m_lineNameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicLayout->addWidget(m_lineNameEdit, 0, 1);

    basicLayout->addWidget(new QLabel("相关母线:"), 1, 0);
    m_relatedBusCombo = new QComboBox(this);
    m_relatedBusCombo->setMinimumHeight(28);
    basicLayout->addWidget(m_relatedBusCombo, 1, 1);
    mainLayout->addWidget(basicGroup);

    // ---------- 额定参数 ----------
    QGroupBox *paramGroup = new QGroupBox("额定参数");
    paramGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *paramLayout = new QGridLayout(paramGroup);
    paramLayout->setSpacing(20);
    paramLayout->setContentsMargins(15, 10, 15, 10);

    // 一行显示所有额定参数（参考变压器风格）
    paramLayout->addWidget(new QLabel("一次额定电压(kV):"), 0, 0);
    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(220.0);
    m_primaryVoltageSpin->setMinimumHeight(28);
    m_primaryVoltageSpin->setMinimumWidth(80);
    paramLayout->addWidget(m_primaryVoltageSpin, 0, 1);

    paramLayout->addWidget(new QLabel("一次额定电流(A):"), 0, 2);
    m_primaryCurrentSpin = new QDoubleSpinBox(this);
    m_primaryCurrentSpin->setRange(0, 10000);
    m_primaryCurrentSpin->setSuffix(" A");
    m_primaryCurrentSpin->setValue(500.0);
    m_primaryCurrentSpin->setMinimumHeight(28);
    m_primaryCurrentSpin->setMinimumWidth(80);
    paramLayout->addWidget(m_primaryCurrentSpin, 0, 3);

    paramLayout->addWidget(new QLabel("二次额定电流(A):"), 0, 4);
    m_secondaryCurrentSpin = new QDoubleSpinBox(this);
    m_secondaryCurrentSpin->setRange(0, 100);
    m_secondaryCurrentSpin->setSuffix(" A");
    m_secondaryCurrentSpin->setValue(5.0);
    m_secondaryCurrentSpin->setMinimumHeight(28);
    m_secondaryCurrentSpin->setMinimumWidth(80);
    paramLayout->addWidget(m_secondaryCurrentSpin, 0, 5);
    paramLayout->setColumnStretch(6, 1);
    mainLayout->addWidget(paramGroup);

    // ---------- 电流分支配置 ----------
    QGroupBox *branchGroup = new QGroupBox("电流分支配置");
    branchGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *branchOuterLayout = new QVBoxLayout(branchGroup);
    branchOuterLayout->setSpacing(12);
    branchOuterLayout->setContentsMargins(12, 10, 12, 10);

    // 分支数控制行
    QHBoxLayout *branchCountLayout = new QHBoxLayout();
    branchCountLayout->addWidget(new QLabel("电流分支数:"));
    m_branchCountSpin = new QSpinBox(this);
    m_branchCountSpin->setRange(0, 2);
    m_branchCountSpin->setValue(1);
    m_branchCountSpin->setMinimumHeight(28);
    m_branchCountSpin->setFixedWidth(80);
    branchCountLayout->addWidget(m_branchCountSpin);
    branchCountLayout->addStretch();
    branchOuterLayout->addLayout(branchCountLayout);

    connect(m_branchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &LineConfigDialog::onBranchCountChanged);

    const int comboMinWidth = 150;

    // ===== 分支 1 =====
    m_branch1Widget = new QFrame(this);
    m_branch1Widget->setObjectName("nestedFrame");
    m_branch1Widget->setStyleSheet(nestedFrameStyle);
    QGridLayout *b1Layout = new QGridLayout(m_branch1Widget);
    b1Layout->setSpacing(10);
    b1Layout->setContentsMargins(12, 8, 12, 8);

    QLabel *b1Title = new QLabel("分支 1");
    b1Title->setStyleSheet(subTitleStyle);
    b1Layout->addWidget(b1Title, 0, 0, 1, 2);

    // 方向选择 + ABC相 + 3I0（同一行）
    b1Layout->addWidget(new QLabel("方向:"), 1, 0);
    m_branch1DirCombo = new QComboBox();
    m_branch1DirCombo->addItem("TA正向", 0);
    m_branch1DirCombo->addItem("TA反向", 1);
    m_branch1DirCombo->setMinimumHeight(28);
    m_branch1DirCombo->setMinimumWidth(90);
    b1Layout->addWidget(m_branch1DirCombo, 1, 1);

    m_branch1IaCombo = new ChannelComboBox(); m_branch1IaCombo->setMinimumHeight(28); m_branch1IaCombo->setMinimumWidth(comboMinWidth);
    m_branch1IbCombo = new ChannelComboBox(); m_branch1IbCombo->setMinimumHeight(28); m_branch1IbCombo->setMinimumWidth(comboMinWidth);
    m_branch1IcCombo = new ChannelComboBox(); m_branch1IcCombo->setMinimumHeight(28); m_branch1IcCombo->setMinimumWidth(comboMinWidth);
    m_branch1I0Combo = new ChannelComboBox(); m_branch1I0Combo->setMinimumHeight(28); m_branch1I0Combo->setMinimumWidth(comboMinWidth);

    b1Layout->addWidget(new QLabel("A相:"), 1, 2);
    b1Layout->addWidget(m_branch1IaCombo, 1, 3);
    b1Layout->addWidget(new QLabel("B相:"), 1, 4);
    b1Layout->addWidget(m_branch1IbCombo, 1, 5);
    b1Layout->addWidget(new QLabel("C相:"), 1, 6);
    b1Layout->addWidget(m_branch1IcCombo, 1, 7);
    b1Layout->addWidget(new QLabel("3I0:"), 2, 0);
    b1Layout->addWidget(m_branch1I0Combo, 2, 1);
    b1Layout->setColumnStretch(2, 0);
    b1Layout->setColumnStretch(3, 0);
    b1Layout->setColumnStretch(4, 0);
    b1Layout->setColumnStretch(5, 0);
    b1Layout->setColumnStretch(6, 0);
    b1Layout->setColumnStretch(7, 0);
    b1Layout->setColumnStretch(8, 1);

    branchOuterLayout->addWidget(m_branch1Widget);

    // ===== 分支 2 =====
    m_branch2Widget = new QFrame(this);
    m_branch2Widget->setObjectName("nestedFrame");
    m_branch2Widget->setStyleSheet(nestedFrameStyle);
    QGridLayout *b2Layout = new QGridLayout(m_branch2Widget);
    b2Layout->setSpacing(10);
    b2Layout->setContentsMargins(12, 8, 12, 8);

    QLabel *b2Title = new QLabel("分支 2");
    b2Title->setStyleSheet(subTitleStyle);
    b2Layout->addWidget(b2Title, 0, 0, 1, 2);

    b2Layout->addWidget(new QLabel("方向:"), 1, 0);
    m_branch2DirCombo = new QComboBox();
    m_branch2DirCombo->addItem("TA正向", 0);
    m_branch2DirCombo->addItem("TA反向", 1);
    m_branch2DirCombo->setMinimumHeight(28);
    m_branch2DirCombo->setMinimumWidth(90);
    b2Layout->addWidget(m_branch2DirCombo, 1, 1);

    m_branch2IaCombo = new ChannelComboBox(); m_branch2IaCombo->setMinimumHeight(28); m_branch2IaCombo->setMinimumWidth(comboMinWidth);
    m_branch2IbCombo = new ChannelComboBox(); m_branch2IbCombo->setMinimumHeight(28); m_branch2IbCombo->setMinimumWidth(comboMinWidth);
    m_branch2IcCombo = new ChannelComboBox(); m_branch2IcCombo->setMinimumHeight(28); m_branch2IcCombo->setMinimumWidth(comboMinWidth);
    m_branch2I0Combo = new ChannelComboBox(); m_branch2I0Combo->setMinimumHeight(28); m_branch2I0Combo->setMinimumWidth(comboMinWidth);

    b2Layout->addWidget(new QLabel("A相:"), 1, 2);
    b2Layout->addWidget(m_branch2IaCombo, 1, 3);
    b2Layout->addWidget(new QLabel("B相:"), 1, 4);
    b2Layout->addWidget(m_branch2IbCombo, 1, 5);
    b2Layout->addWidget(new QLabel("C相:"), 1, 6);
    b2Layout->addWidget(m_branch2IcCombo, 1, 7);
    b2Layout->addWidget(new QLabel("3I0:"), 2, 0);
    b2Layout->addWidget(m_branch2I0Combo, 2, 1);
    b2Layout->setColumnStretch(2, 0);
    b2Layout->setColumnStretch(3, 0);
    b2Layout->setColumnStretch(4, 0);
    b2Layout->setColumnStretch(5, 0);
    b2Layout->setColumnStretch(6, 0);
    b2Layout->setColumnStretch(7, 0);
    b2Layout->setColumnStretch(8, 1);

    branchOuterLayout->addWidget(m_branch2Widget);

    mainLayout->addWidget(branchGroup);

    // ========== 按钮 ==========
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &LineConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &LineConfigDialog::reject);
    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox);
    buttonLayout->setContentsMargins(15, 5, 15, 5);
    mainLayout->addLayout(buttonLayout);

    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);

    onBranchCountChanged(m_branchCountSpin->value());
}

void LineConfigDialog::loadBusComboBox()
{
    m_relatedBusCombo->clear();
    m_relatedBusCombo->addItem("无", -1);
    QList<QVariantMap> buses = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &bus : buses) {
        if (bus["type"].toString() == "母线") {
            int id = bus["id"].toInt();
            QString name = bus["name"].toString();
            m_relatedBusCombo->addItem(name, id);
        }
    }
}

void LineConfigDialog::loadChannelComboBoxes()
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

    fillCombo(m_branch1IaCombo);
    fillCombo(m_branch1IbCombo);
    fillCombo(m_branch1IcCombo);
    fillCombo(m_branch1I0Combo);
    fillCombo(m_branch2IaCombo);
    fillCombo(m_branch2IbCombo);
    fillCombo(m_branch2IcCombo);
    fillCombo(m_branch2I0Combo);
}

void LineConfigDialog::onBranchCountChanged(int count)
{
    bool enableBranch1 = (count >= 1);
    bool enableBranch2 = (count >= 2);

    m_branch1Widget->setEnabled(enableBranch1);
    m_branch2Widget->setEnabled(enableBranch2);
}

void LineConfigDialog::accept()
{
    if (m_lineNameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "警告", "线路名称不能为空！");
        return;
    }
    if (m_primaryVoltageSpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "一次额定电压必须大于0！");
        return;
    }
    if (m_primaryCurrentSpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "一次额定电流必须大于0！");
        return;
    }
    if (m_secondaryCurrentSpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "二次额定电流必须大于0！");
        return;
    }

    QDialog::accept();
}

QVariantMap LineConfigDialog::getData() const
{
    QVariantMap data;
    data["id"] = m_configId;
    data["component_id"] = m_componentId;
    data["lineName"] = m_lineNameEdit->text().trimmed();
    data["relatedBusId"] = m_relatedBusCombo->currentData().toInt();
    data["primaryVoltage"] = m_primaryVoltageSpin->value();
    data["branchCount"] = m_branchCountSpin->value();
    data["primaryCurrent"] = m_primaryCurrentSpin->value();
    data["secondaryCurrent"] = m_secondaryCurrentSpin->value();

    auto getSelectedId = [](QComboBox* combo) { return combo->currentData().toInt(); };

    data["branch1Direction"] = m_branch1DirCombo->currentData().toInt();
    data["branch1IaId"] = getSelectedId(m_branch1IaCombo);
    data["branch1IbId"] = getSelectedId(m_branch1IbCombo);
    data["branch1IcId"] = getSelectedId(m_branch1IcCombo);
    data["branch1I0Id"] = getSelectedId(m_branch1I0Combo);

    data["branch2Direction"] = m_branch2DirCombo->currentData().toInt();
    data["branch2IaId"] = getSelectedId(m_branch2IaCombo);
    data["branch2IbId"] = getSelectedId(m_branch2IbCombo);
    data["branch2IcId"] = getSelectedId(m_branch2IcCombo);
    data["branch2I0Id"] = getSelectedId(m_branch2I0Combo);

    return data;
}

void LineConfigDialog::setData(const QVariantMap &data)
{
    m_configId = data["id"].toInt();
    m_componentId = data["component_id"].toInt();
    m_lineNameEdit->setText(data["lineName"].toString());
    int busId = data["relatedBusId"].toInt();
    int index = m_relatedBusCombo->findData(busId);
    if (index >= 0) m_relatedBusCombo->setCurrentIndex(index);
    m_primaryVoltageSpin->setValue(data["primaryVoltage"].toDouble());
    m_branchCountSpin->setValue(data["branchCount"].toInt());
    m_primaryCurrentSpin->setValue(data["primaryCurrent"].toDouble());
    m_secondaryCurrentSpin->setValue(data["secondaryCurrent"].toDouble());

    auto setComboById = [](ChannelComboBox* combo, int id) {
        if (id <= 0) combo->setCurrentIndex(0);
        else {
            int idx = combo->findData(id);
            combo->setCurrentIndex(idx >= 0 ? idx : 0);
        }
    };

    setComboById(m_branch1IaCombo, data["branch1IaId"].toInt());
    setComboById(m_branch1IbCombo, data["branch1IbId"].toInt());
    setComboById(m_branch1IcCombo, data["branch1IcId"].toInt());
    setComboById(m_branch1I0Combo, data["branch1I0Id"].toInt());

    setComboById(m_branch2IaCombo, data["branch2IaId"].toInt());
    setComboById(m_branch2IbCombo, data["branch2IbId"].toInt());
    setComboById(m_branch2IcCombo, data["branch2IcId"].toInt());
    setComboById(m_branch2I0Combo, data["branch2I0Id"].toInt());

    for (auto combo : {m_branch1IaCombo, m_branch1IbCombo, m_branch1IcCombo, m_branch1I0Combo,
                       m_branch2IaCombo, m_branch2IbCombo, m_branch2IcCombo, m_branch2I0Combo}) {
        combo->resetFilter();
    }
}
