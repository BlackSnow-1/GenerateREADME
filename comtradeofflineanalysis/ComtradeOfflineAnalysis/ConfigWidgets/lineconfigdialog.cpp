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
    setMinimumWidth(840);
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
    paramLayout->setSpacing(10);
    paramLayout->setColumnStretch(1, 1);
    paramLayout->setColumnStretch(3, 1);
    paramLayout->setContentsMargins(15, 10, 15, 10);

    paramLayout->addWidget(new QLabel("一次额定电压:"), 0, 0);
    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(220.0);
    m_primaryVoltageSpin->setMinimumHeight(28);
    paramLayout->addWidget(m_primaryVoltageSpin, 0, 1);

    paramLayout->addWidget(new QLabel("一次额定电流:"), 1, 0);
    m_primaryCurrentSpin = new QDoubleSpinBox(this);
    m_primaryCurrentSpin->setRange(0, 10000);
    m_primaryCurrentSpin->setSuffix(" A");
    m_primaryCurrentSpin->setValue(500.0);
    m_primaryCurrentSpin->setMinimumHeight(28);
    paramLayout->addWidget(m_primaryCurrentSpin, 1, 1);

    paramLayout->addWidget(new QLabel("二次额定电流:"), 0, 2);
    m_secondaryCurrentSpin = new QDoubleSpinBox(this);
    m_secondaryCurrentSpin->setRange(0, 100);
    m_secondaryCurrentSpin->setSuffix(" A");
    m_secondaryCurrentSpin->setValue(5.0);
    m_secondaryCurrentSpin->setMinimumHeight(28);
    paramLayout->addWidget(m_secondaryCurrentSpin, 0, 3);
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

    // ===== 分支 1 紧凑布局 =====
    m_branch1Widget = new QFrame(this);
    m_branch1Widget->setObjectName("nestedFrame");
    m_branch1Widget->setStyleSheet(nestedFrameStyle);
    QVBoxLayout *branch1VBox = new QVBoxLayout(m_branch1Widget);
    branch1VBox->setSpacing(8);

    // 标题 + 方向（水平排列）
    QHBoxLayout *b1HeaderLayout = new QHBoxLayout();
    QLabel *b1Title = new QLabel("分支 1 电流");
    b1Title->setStyleSheet(subTitleStyle);
    b1HeaderLayout->addWidget(b1Title);
    b1HeaderLayout->addStretch();
    b1HeaderLayout->addWidget(new QLabel("方向:"));
    m_branch1DirCombo = new QComboBox();
    m_branch1DirCombo->addItem("正向", 0);
    m_branch1DirCombo->addItem("反向", 1);
    m_branch1DirCombo->setMinimumHeight(28);
    m_branch1DirCombo->setFixedWidth(100);
    b1HeaderLayout->addWidget(m_branch1DirCombo);
    branch1VBox->addLayout(b1HeaderLayout);

    // 通道网格（紧凑，不拉伸）
    QGridLayout *ch1Grid = new QGridLayout();
    ch1Grid->setSpacing(8);
    // 固定控件宽度，让标签与控件紧密贴合
    const int chComboWidth = 150;
    m_branch1IaCombo = new QComboBox(); m_branch1IaCombo->setMinimumHeight(28); m_branch1IaCombo->setFixedWidth(chComboWidth);
    m_branch1IbCombo = new QComboBox(); m_branch1IbCombo->setMinimumHeight(28); m_branch1IbCombo->setFixedWidth(chComboWidth);
    m_branch1IcCombo = new QComboBox(); m_branch1IcCombo->setMinimumHeight(28); m_branch1IcCombo->setFixedWidth(chComboWidth);
    m_branch1I0Combo = new QComboBox(); m_branch1I0Combo->setMinimumHeight(28); m_branch1I0Combo->setFixedWidth(chComboWidth);

    ch1Grid->addWidget(new QLabel("A相:"), 0, 0);
    ch1Grid->addWidget(m_branch1IaCombo, 0, 1);
    ch1Grid->addWidget(new QLabel("B相:"), 0, 2);
    ch1Grid->addWidget(m_branch1IbCombo, 0, 3);

    ch1Grid->addWidget(new QLabel("C相:"), 1, 0);
    ch1Grid->addWidget(m_branch1IcCombo, 1, 1);
    ch1Grid->addWidget(new QLabel("3I0:"), 1, 2);
    ch1Grid->addWidget(m_branch1I0Combo, 1, 3);

    // 列不伸缩，多余空间留在右侧
    ch1Grid->setColumnStretch(2, 0);
    ch1Grid->setColumnStretch(3, 0);
    // 可添加一个拉伸列到最右侧让整体靠左
    ch1Grid->setColumnStretch(4, 1);

    branch1VBox->addLayout(ch1Grid);
    branchOuterLayout->addWidget(m_branch1Widget);

    // ===== 分支 2 紧凑布局（与分支1完全一致） =====
    m_branch2Widget = new QFrame(this);
    m_branch2Widget->setObjectName("nestedFrame");
    m_branch2Widget->setStyleSheet(nestedFrameStyle);
    QVBoxLayout *branch2VBox = new QVBoxLayout(m_branch2Widget);
    branch2VBox->setSpacing(8);

    QHBoxLayout *b2HeaderLayout = new QHBoxLayout();
    QLabel *b2Title = new QLabel("分支 2 电流");
    b2Title->setStyleSheet(subTitleStyle);
    b2HeaderLayout->addWidget(b2Title);
    b2HeaderLayout->addStretch();
    b2HeaderLayout->addWidget(new QLabel("方向:"));
    m_branch2DirCombo = new QComboBox();
    m_branch2DirCombo->addItem("正向", 0);
    m_branch2DirCombo->addItem("反向", 1);
    m_branch2DirCombo->setMinimumHeight(28);
    m_branch2DirCombo->setFixedWidth(100);
    b2HeaderLayout->addWidget(m_branch2DirCombo);
    branch2VBox->addLayout(b2HeaderLayout);

    QGridLayout *ch2Grid = new QGridLayout();
    ch2Grid->setSpacing(8);
    m_branch2IaCombo = new QComboBox(); m_branch2IaCombo->setMinimumHeight(28); m_branch2IaCombo->setFixedWidth(chComboWidth);
    m_branch2IbCombo = new QComboBox(); m_branch2IbCombo->setMinimumHeight(28); m_branch2IbCombo->setFixedWidth(chComboWidth);
    m_branch2IcCombo = new QComboBox(); m_branch2IcCombo->setMinimumHeight(28); m_branch2IcCombo->setFixedWidth(chComboWidth);
    m_branch2I0Combo = new QComboBox(); m_branch2I0Combo->setMinimumHeight(28); m_branch2I0Combo->setFixedWidth(chComboWidth);

    ch2Grid->addWidget(new QLabel("A相:"), 0, 0);
    ch2Grid->addWidget(m_branch2IaCombo, 0, 1);
    ch2Grid->addWidget(new QLabel("B相:"), 0, 2);
    ch2Grid->addWidget(m_branch2IbCombo, 0, 3);

    ch2Grid->addWidget(new QLabel("C相:"), 1, 0);
    ch2Grid->addWidget(m_branch2IcCombo, 1, 1);
    ch2Grid->addWidget(new QLabel("3I0:"), 1, 2);
    ch2Grid->addWidget(m_branch2I0Combo, 1, 3);

    ch2Grid->setColumnStretch(4, 1);

    branch2VBox->addLayout(ch2Grid);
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

    auto fillCombo = [&](QComboBox *combo) {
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

    auto setComboById = [](QComboBox* combo, int id) {
        if (id <= 0) combo->setCurrentIndex(0);
        else {
            int idx = combo->findData(id);
            combo->setCurrentIndex(idx >= 0 ? idx : 0);
        }
    };

    setComboById(m_branch1DirCombo, data["branch1Direction"].toInt());
    setComboById(m_branch1IaCombo, data["branch1IaId"].toInt());
    setComboById(m_branch1IbCombo, data["branch1IbId"].toInt());
    setComboById(m_branch1IcCombo, data["branch1IcId"].toInt());
    setComboById(m_branch1I0Combo, data["branch1I0Id"].toInt());

    setComboById(m_branch2DirCombo, data["branch2Direction"].toInt());
    setComboById(m_branch2IaCombo, data["branch2IaId"].toInt());
    setComboById(m_branch2IbCombo, data["branch2IbId"].toInt());
    setComboById(m_branch2IcCombo, data["branch2IcId"].toInt());
    setComboById(m_branch2I0Combo, data["branch2I0Id"].toInt());
}
