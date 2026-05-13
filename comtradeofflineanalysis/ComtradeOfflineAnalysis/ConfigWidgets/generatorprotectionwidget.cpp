#include "generatorprotectionwidget.h"
#include "../Database/databasemanager.h"
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QHeaderView>

GeneratorProtectionWidget::GeneratorProtectionWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    refreshData();
}

void GeneratorProtectionWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    m_infoLabel = new QLabel(this);
    m_infoLabel->setAlignment(Qt::AlignCenter);
    m_infoLabel->setVisible(false);
    mainLayout->addWidget(m_infoLabel);

    m_tableWidget = new QTableWidget(this);
    m_tableWidget->setAlternatingRowColors(true);
    m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    mainLayout->addWidget(m_tableWidget);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    m_saveButton = new QPushButton("保存", this);
    connect(m_saveButton, &QPushButton::clicked, this, &GeneratorProtectionWidget::onSave);
    buttonLayout->addWidget(m_saveButton);
    mainLayout->addLayout(buttonLayout);
}

void GeneratorProtectionWidget::refreshData()
{
    m_tableWidget->clear();
    m_componentIds.clear();

    QList<QVariantMap> generators;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "发电机") {
            generators.append(comp);
        }
    }

    if (generators.isEmpty()) {
        m_infoLabel->setText("当前没有发电机数据，请先添加发电机。");
        m_infoLabel->setVisible(true);
        m_tableWidget->setVisible(false);
        m_saveButton->setVisible(false);
        return;
    }

    m_infoLabel->setVisible(false);
    m_tableWidget->setVisible(true);
    m_saveButton->setVisible(true);

    // 表头：发电机名称 + 4个判据（横向差流、逆功率、频率、无功），每个判据包含值和投入，频率有高低两个阈值
    int columnCount = 1 + 4 * 2 + 1; // 名称 + 4组(值+投入) + 频率低阈值
    // 更直观地：横向差流(值+投入), 逆功率(值+投入), 频率高(值+投入), 频率低(值+投入), 无功(值+投入)
    // 频率高低共享一个投入，但有两个值，需要两列值 + 一列投入。为简化，我们设计频率高值、频率低值、频率投入三列。
    // 重新定义列：
    // 0: 名称
    // 1: 横向差流值
    // 2: 横向差流投入
    // 3: 逆功率值
    // 4: 逆功率投入
    // 5: 频率高值
    // 6: 频率低值
    // 7: 频率投入
    // 8: 无功值
    // 9: 无功投入
    int colCount = 1 + 4*2 + 1; // 实际上频率有两个值，但投入只有一个，所以列数 = 1 + 3*2 + 2 = 1+6+2=9? 算了，按实际列数来。
    // 直接用固定列数（增加低频过流判据：2列）
    m_tableWidget->setColumnCount(14);
    QStringList headers;
    headers << "发电机名称"
            << "纵向差流(%)" << "投入"
            << "横向差流(%)" << "投入"
            << "逆功率保护(%)" << "投入"
            << "频率高越限(Hz)" << "频率低越限(Hz)" << "频率保护投入"
            << "无功反向(%)" << "投入"
            << "低频过流(%)" << "投入";
    m_tableWidget->setHorizontalHeaderLabels(headers);

    // 表头样式 - 文字加粗
    m_tableWidget->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { font-weight: bold; padding: 4px; }"
    );
    m_tableWidget->horizontalHeader()->setStretchLastSection(false);
    // 列宽：名称240，判据值95，投入85
    m_tableWidget->setColumnWidth(0, 200);  // 发电机名称
    m_tableWidget->setColumnWidth(1, 85);   // 纵向差流值
    m_tableWidget->setColumnWidth(2, 60);    // 投入
    m_tableWidget->setColumnWidth(3, 85);   // 横向差流值
    m_tableWidget->setColumnWidth(4, 60);   // 投入
    m_tableWidget->setColumnWidth(5, 85);   // 逆功率值
    m_tableWidget->setColumnWidth(6, 60);   // 投入
    m_tableWidget->setColumnWidth(7, 85);   // 频率高越限(Hz)
    m_tableWidget->setColumnWidth(8, 85);   // 频率低越限(Hz)
    m_tableWidget->setColumnWidth(9, 60);   // 频率保护投入
    m_tableWidget->setColumnWidth(10, 85);  // 无功保护(%)
    m_tableWidget->setColumnWidth(11, 60);  // 投入
    m_tableWidget->setColumnWidth(12, 85);  // 低频过流(%)
    m_tableWidget->setColumnWidth(13, 60);  // 投入

    m_tableWidget->setRowCount(generators.size());

    for (int i = 0; i < generators.size(); ++i) {
        int componentId = generators[i]["id"].toInt();
        QString name = generators[i]["name"].toString();
        m_componentIds.append(componentId);

        QVariantMap config = DatabaseManager::instance()->loadGeneratorProtection(componentId);

        QTableWidgetItem *nameItem = new QTableWidgetItem(name);
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        m_tableWidget->setItem(i, 0, nameItem);

        auto addDoubleSpinBox = [&](int row, int col, double value, bool enabled) {
            QDoubleSpinBox *spin = new QDoubleSpinBox();
            spin->setRange(0, 9999);
            spin->setDecimals(2);
            spin->setValue(value);
            spin->setEnabled(enabled);
            m_tableWidget->setCellWidget(row, col, spin);
            return spin;
        };
        auto addCheckBox = [&](int row, int col, bool checked, QDoubleSpinBox *linkedSpin = nullptr) {
            QCheckBox *chk = new QCheckBox();
            chk->setChecked(checked);
            if (linkedSpin) {
                connect(chk, &QCheckBox::toggled, [linkedSpin](bool on) {
                    linkedSpin->setEnabled(on);
                });
                linkedSpin->setEnabled(checked);
            }
            m_tableWidget->setCellWidget(row, col, chk);
            return chk;
        };

        // 纵向差流（新增，列1-2）
        QDoubleSpinBox *longDiffSpin = addDoubleSpinBox(i, 1, config["longitudinal_diff_limit"].toDouble(), config["longitudinal_diff_enabled"].toBool());
        addCheckBox(i, 2, config["longitudinal_diff_enabled"].toBool(), longDiffSpin);
        // 横向差流（列3-4）
        QDoubleSpinBox *transDiffSpin = addDoubleSpinBox(i, 3, config["transverse_diff_limit"].toDouble(), config["transverse_diff_enabled"].toBool());
        addCheckBox(i, 4, config["transverse_diff_enabled"].toBool(), transDiffSpin);
        // 逆功率（列5-6）
        QDoubleSpinBox *revPowerSpin = addDoubleSpinBox(i, 5, config["reverse_power_limit"].toDouble(), config["reverse_power_enabled"].toBool());
        addCheckBox(i, 6, config["reverse_power_enabled"].toBool(), revPowerSpin);
        // 频率高（列7）
        QDoubleSpinBox *freqHighSpin = addDoubleSpinBox(i, 7, config["freq_high_limit"].toDouble(), config["freq_enabled"].toBool());
        // 频率低（列8）
        QDoubleSpinBox *freqLowSpin = addDoubleSpinBox(i, 8, config["freq_low_limit"].toDouble(), config["freq_enabled"].toBool());
        // 频率投入（列9，控制两个 spin 的启用）
        QCheckBox *freqChk = new QCheckBox();
        freqChk->setChecked(config["freq_enabled"].toBool());
        connect(freqChk, &QCheckBox::toggled, [freqHighSpin, freqLowSpin](bool on) {
            freqHighSpin->setEnabled(on);
            freqLowSpin->setEnabled(on);
        });
        freqHighSpin->setEnabled(config["freq_enabled"].toBool());
        freqLowSpin->setEnabled(config["freq_enabled"].toBool());
        m_tableWidget->setCellWidget(i, 9, freqChk);
        // 无功（列10-11）
        QDoubleSpinBox *reactiveSpin = addDoubleSpinBox(i, 10, config["reactive_power_limit"].toDouble(), config["reactive_power_enabled"].toBool());
        addCheckBox(i, 11, config["reactive_power_enabled"].toBool(), reactiveSpin);
        // 低频过流（列12-13，在无功反向前面）
        QDoubleSpinBox *lowFreqOverSpin = addDoubleSpinBox(i, 12, config["low_freq_overcurrent_limit"].toDouble(), config["low_freq_overcurrent_enabled"].toBool());
        addCheckBox(i, 13, config["low_freq_overcurrent_enabled"].toBool(), lowFreqOverSpin);
    }

    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        m_tableWidget->setRowHeight(i, 30);
    }
}

void GeneratorProtectionWidget::onSave()
{
    if (m_componentIds.isEmpty()) return;

    bool success = true;
    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        int componentId = m_componentIds[i];

        QDoubleSpinBox *longDiffSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 1));
        QCheckBox *longDiffChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 2));
        QDoubleSpinBox *transDiffSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 3));
        QCheckBox *transDiffChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 4));
        QDoubleSpinBox *revPowerSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 5));
        QCheckBox *revPowerChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 6));
        QDoubleSpinBox *freqHighSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 7));
        QDoubleSpinBox *freqLowSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 8));
        QCheckBox *freqChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 9));
        QDoubleSpinBox *reactiveSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 10));
        QCheckBox *reactiveChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 11));
        QDoubleSpinBox *lowFreqOverSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 12));
        QCheckBox *lowFreqOverChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 13));

        QVariantMap config;
        config["longitudinal_diff_limit"] = longDiffSpin->value();
        config["longitudinal_diff_enabled"] = longDiffChk->isChecked() ? 1 : 0;
        config["transverse_diff_limit"] = transDiffSpin->value();
        config["transverse_diff_enabled"] = transDiffChk->isChecked() ? 1 : 0;
        config["reverse_power_limit"] = revPowerSpin->value();
        config["reverse_power_enabled"] = revPowerChk->isChecked() ? 1 : 0;
        config["freq_high_limit"] = freqHighSpin->value();
        config["freq_low_limit"] = freqLowSpin->value();
        config["freq_enabled"] = freqChk->isChecked() ? 1 : 0;
        config["reactive_power_limit"] = reactiveSpin->value();
        config["reactive_power_enabled"] = reactiveChk->isChecked() ? 1 : 0;
        config["low_freq_overcurrent_limit"] = lowFreqOverSpin->value();
        config["low_freq_overcurrent_enabled"] = lowFreqOverChk->isChecked() ? 1 : 0;

        if (!DatabaseManager::instance()->saveGeneratorProtection(componentId, config)) {
            success = false;
            break;
        }
    }

    if (success) {
        if (!DatabaseManager::instance()->syncGeneratorJudgmentConfigs()) {
            QMessageBox::warning(this, "警告", "发电机判据同步失败！但配置已保存。");
        } else {
            QMessageBox::information(this, "提示", "发电机保护配置保存成功！");
        }
    } else {
        QMessageBox::warning(this, "警告", "保存失败，请检查数据库连接。");
    }
}
