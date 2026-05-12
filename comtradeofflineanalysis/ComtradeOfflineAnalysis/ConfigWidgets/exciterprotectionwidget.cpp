#include "exciterprotectionwidget.h"
#include "../Database/databasemanager.h"
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QHeaderView>
#include <QDebug>

ExciterProtectionWidget::ExciterProtectionWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    refreshData();
}

void ExciterProtectionWidget::setupUI()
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
    connect(m_saveButton, &QPushButton::clicked, this, &ExciterProtectionWidget::onSave);
    buttonLayout->addWidget(m_saveButton);
    mainLayout->addLayout(buttonLayout);
}

void ExciterProtectionWidget::refreshData()
{
    m_tableWidget->clear();
    m_componentIds.clear();

    // 获取所有励磁机一次元件
    QList<QVariantMap> exciters;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "励磁机") {
            exciters.append(comp);
        }
    }

    if (exciters.isEmpty()) {
        m_infoLabel->setText("当前没有励磁机数据，请先添加励磁机。");
        m_infoLabel->setVisible(true);
        m_tableWidget->setVisible(false);
        m_saveButton->setVisible(false);
        return;
    }

    m_infoLabel->setVisible(false);
    m_tableWidget->setVisible(true);
    m_saveButton->setVisible(true);

    // 正确计算列数：名称1列 + 过流(2列) + 过压(2列) + 欠压(2列) + 过励磁(2列) + 失磁(2列) + 频率(3列) = 14列
    int columnCount = 1 + 5 * 2 + 3;  // 5个普通判据各2列 + 频率判据3列
    m_tableWidget->setColumnCount(columnCount);
    QStringList headers;
    headers << "励磁机名称";
    headers << "过流保护(%)" << "投入";
    headers << "过压保护(%)" << "投入";
    headers << "欠压保护(%)" << "投入";
    headers << "过励磁保护(%)" << "投入";
    headers << "失磁保护(%)" << "投入";
    headers << "频率高越限(Hz)" << "频率低越限(Hz)" << "投入";
    m_tableWidget->setHorizontalHeaderLabels(headers);

    // 表头样式 - 文字加粗
    m_tableWidget->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { font-weight: bold; padding: 4px; }"
    );
    m_tableWidget->horizontalHeader()->setStretchLastSection(false);
    // 列宽：名称240，判据值95，投入85
    m_tableWidget->setColumnWidth(0, 240);   // 励磁机名称
    m_tableWidget->setColumnWidth(1, 95);    // 过流保护(%)
    m_tableWidget->setColumnWidth(2, 85);     // 投入
    m_tableWidget->setColumnWidth(3, 95);    // 过压保护(%)
    m_tableWidget->setColumnWidth(4, 85);     // 投入
    m_tableWidget->setColumnWidth(5, 95);    // 欠压保护(%)
    m_tableWidget->setColumnWidth(6, 85);     // 投入
    m_tableWidget->setColumnWidth(7, 100);   // 过励磁保护(%)
    m_tableWidget->setColumnWidth(8, 85);     // 投入
    m_tableWidget->setColumnWidth(9, 95);    // 失磁保护(%)
    m_tableWidget->setColumnWidth(10, 85);    // 投入
    m_tableWidget->setColumnWidth(11, 110);  // 频率高越限(Hz)
    m_tableWidget->setColumnWidth(12, 110);  // 频率低越限(Hz)
    m_tableWidget->setColumnWidth(13, 85);   // 投入

    m_tableWidget->setRowCount(exciters.size());

    for (int i = 0; i < exciters.size(); ++i) {
        int componentId = exciters[i]["id"].toInt();
        QString exciterName = exciters[i]["name"].toString();
        m_componentIds.append(componentId);

        QVariantMap config = DatabaseManager::instance()->loadExciterProtection(componentId);

        // 名称（只读）
        QTableWidgetItem *nameItem = new QTableWidgetItem(exciterName);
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

        // 过流
        QDoubleSpinBox *overCurrentSpin = addDoubleSpinBox(i, 1, config["over_current"].toDouble(), config["over_current_enabled"].toBool());
        addCheckBox(i, 2, config["over_current_enabled"].toBool(), overCurrentSpin);
        // 过压
        QDoubleSpinBox *overVoltageSpin = addDoubleSpinBox(i, 3, config["over_voltage"].toDouble(), config["over_voltage_enabled"].toBool());
        addCheckBox(i, 4, config["over_voltage_enabled"].toBool(), overVoltageSpin);
        // 欠压
        QDoubleSpinBox *underVoltageSpin = addDoubleSpinBox(i, 5, config["under_voltage"].toDouble(), config["under_voltage_enabled"].toBool());
        addCheckBox(i, 6, config["under_voltage_enabled"].toBool(), underVoltageSpin);
        // 过励磁
        QDoubleSpinBox *overExcitationSpin = addDoubleSpinBox(i, 7, config["over_excitation"].toDouble(), config["over_excitation_enabled"].toBool());
        addCheckBox(i, 8, config["over_excitation_enabled"].toBool(), overExcitationSpin);
        // 失磁
        QDoubleSpinBox *lossExcitationSpin = addDoubleSpinBox(i, 9, config["loss_of_excitation"].toDouble(), config["loss_of_excitation_enabled"].toBool());
        addCheckBox(i, 10, config["loss_of_excitation_enabled"].toBool(), lossExcitationSpin);
        // 频率
        QDoubleSpinBox *freqHighSpin = addDoubleSpinBox(i, 11, config["freq_high_limit"].toDouble(), config["freq_enabled"].toBool());
        QDoubleSpinBox *freqLowSpin = addDoubleSpinBox(i, 12, config["freq_low_limit"].toDouble(), config["freq_enabled"].toBool());
        addCheckBox(i, 13, config["freq_enabled"].toBool());
        // 频率投入与两个spin联动（同时控制两个spin的启用）
        QCheckBox *freqChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 13));
        if (freqChk) {
            connect(freqChk, &QCheckBox::toggled, [freqHighSpin, freqLowSpin](bool on) {
                freqHighSpin->setEnabled(on);
                freqLowSpin->setEnabled(on);
            });
            freqHighSpin->setEnabled(config["freq_enabled"].toBool());
            freqLowSpin->setEnabled(config["freq_enabled"].toBool());
        }
    }

    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        m_tableWidget->setRowHeight(i, 30);
    }
}

void ExciterProtectionWidget::onSave()
{
    if (m_componentIds.isEmpty()) return;

    bool success = true;
    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        int componentId = m_componentIds[i];

        // 获取控件并增加空指针检查
        QDoubleSpinBox *overCurrentSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 1));
        QCheckBox *overCurrentChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 2));
        QDoubleSpinBox *overVoltageSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 3));
        QCheckBox *overVoltageChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 4));
        QDoubleSpinBox *underVoltageSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 5));
        QCheckBox *underVoltageChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 6));
        QDoubleSpinBox *overExcitationSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 7));
        QCheckBox *overExcitationChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 8));
        QDoubleSpinBox *lossExcitationSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 9));
        QCheckBox *lossExcitationChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 10));
        QDoubleSpinBox *freqHighSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 11));
        QDoubleSpinBox *freqLowSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 12));
        QCheckBox *freqChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 13));

        // 检查必要的控件是否有效
        if (!overCurrentSpin || !overCurrentChk || !overVoltageSpin || !overVoltageChk ||
            !underVoltageSpin || !underVoltageChk || !overExcitationSpin || !overExcitationChk ||
            !lossExcitationSpin || !lossExcitationChk || !freqHighSpin || !freqLowSpin || !freqChk) {
            qDebug() << "Invalid widget at row" << i;
            success = false;
            break;
        }

        QVariantMap config;
        config["over_current"] = overCurrentSpin->value();
        config["over_current_enabled"] = overCurrentChk->isChecked() ? 1 : 0;
        config["over_voltage"] = overVoltageSpin->value();
        config["over_voltage_enabled"] = overVoltageChk->isChecked() ? 1 : 0;
        config["under_voltage"] = underVoltageSpin->value();
        config["under_voltage_enabled"] = underVoltageChk->isChecked() ? 1 : 0;
        config["over_excitation"] = overExcitationSpin->value();
        config["over_excitation_enabled"] = overExcitationChk->isChecked() ? 1 : 0;
        config["loss_of_excitation"] = lossExcitationSpin->value();
        config["loss_of_excitation_enabled"] = lossExcitationChk->isChecked() ? 1 : 0;
        config["freq_high_limit"] = freqHighSpin->value();
        config["freq_low_limit"] = freqLowSpin->value();
        config["freq_enabled"] = freqChk->isChecked() ? 1 : 0;

        if (!DatabaseManager::instance()->saveExciterProtection(componentId, config)) {
            success = false;
            break;
        }
    }

    if (success) {
        if (!DatabaseManager::instance()->syncExciterJudgmentConfigs()) {
            QMessageBox::warning(this, "警告", "励磁机判据同步失败！但配置已保存。");
        } else {
            QMessageBox::information(this, "提示", "励磁机保护配置保存成功！");
        }
    } else {
        QMessageBox::warning(this, "警告", "保存失败，请检查数据库连接。");
    }
}

void ExciterProtectionWidget::loadExciterList()
{
    // 空实现
}
