#include "busvoltagegroupwidget.h"
#include "../Database/databasemanager.h"
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QHeaderView>

BusVoltageGroupWidget::BusVoltageGroupWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    refreshData();
}

void BusVoltageGroupWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // 信息标签，用于提示无母线
    m_infoLabel = new QLabel(this);
    m_infoLabel->setAlignment(Qt::AlignCenter);
    m_infoLabel->setVisible(false);
    mainLayout->addWidget(m_infoLabel);

    // 表格
    m_tableWidget = new QTableWidget(this);
    m_tableWidget->setAlternatingRowColors(true);
    m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    mainLayout->addWidget(m_tableWidget);

    // 按钮
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    m_saveButton = new QPushButton("保存", this);
    connect(m_saveButton, &QPushButton::clicked, this, &BusVoltageGroupWidget::onSave);
    buttonLayout->addWidget(m_saveButton);
    mainLayout->addLayout(buttonLayout);
}

void BusVoltageGroupWidget::refreshData()
{
    // 清除表格
    m_tableWidget->clear();
    m_componentIds.clear();

    // 获取所有母线类型的一次元件
    QList<QVariantMap> buses;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "母线") {
            buses.append(comp);
        }
    }

    if (buses.isEmpty()) {
        m_infoLabel->setText("当前没有母线数据，请先添加母线。");
        m_infoLabel->setVisible(true);
        m_tableWidget->setVisible(false);
        m_saveButton->setVisible(false);
        return;
    }

    m_infoLabel->setVisible(false);
    m_tableWidget->setVisible(true);
    m_saveButton->setVisible(true);

    // 设置表格列
    int columnCount = 1 + 8 * 2; // 母线名称 + 8组(值+投入)
    m_tableWidget->setColumnCount(columnCount);
    QStringList headers;
    headers << "母线名称";
    headers << "正序高越限(V)" << "投入";
    headers << "正序低越限(V)" << "投入";
    headers << "负序越限(V)" << "投入";
    headers << "零序高越限(V)" << "投入";
    headers << "零序低越限(V)" << "投入";
    headers << "零序突变(%)" << "投入";
    headers << "频率高越限(Hz)" << "投入";
    headers << "频率低越限(Hz)" << "投入";
    m_tableWidget->setHorizontalHeaderLabels(headers);

    // 表头样式 - 文字加粗
    m_tableWidget->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { font-weight: bold; padding: 4px; }"
    );
    m_tableWidget->horizontalHeader()->setStretchLastSection(false);
    // 列宽：名称240，判据值95，投入85
    m_tableWidget->setColumnWidth(0, 240);  // 母线名称
    m_tableWidget->setColumnWidth(1, 100);   // 正序高越限(%)
    m_tableWidget->setColumnWidth(2, 85);    // 投入
    m_tableWidget->setColumnWidth(3, 100);   // 正序低越限(%)
    m_tableWidget->setColumnWidth(4, 85);    // 投入
    m_tableWidget->setColumnWidth(5, 95);    // 负序越限(%)
    m_tableWidget->setColumnWidth(6, 85);    // 投入
    m_tableWidget->setColumnWidth(7, 100);   // 零序高越限(%)
    m_tableWidget->setColumnWidth(8, 85);    // 投入
    m_tableWidget->setColumnWidth(9, 100);   // 零序低越限(%)
    m_tableWidget->setColumnWidth(10, 85);   // 投入
    m_tableWidget->setColumnWidth(11, 100);  // 零序突变(%)
    m_tableWidget->setColumnWidth(12, 85);   // 投入
    m_tableWidget->setColumnWidth(13, 105);  // 频率高越限(Hz)
    m_tableWidget->setColumnWidth(14, 85);   // 投入
    m_tableWidget->setColumnWidth(15, 105);  // 频率低越限(Hz)
    m_tableWidget->setColumnWidth(16, 85);   // 投入

    m_tableWidget->setRowCount(buses.size());

    for (int i = 0; i < buses.size(); ++i) {
        int componentId = buses[i]["id"].toInt();
        QString busName = buses[i]["name"].toString();
        m_componentIds.append(componentId);

        // 加载该母线的配置（若没有则返回默认）
        QVariantMap config = DatabaseManager::instance()->loadBusVoltageGroup(componentId);

        // 设置母线名称（只读）
        QTableWidgetItem *nameItem = new QTableWidgetItem(busName);
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        m_tableWidget->setItem(i, 0, nameItem);

        // 辅助函数：添加值控件和投入控件
        auto addDoubleSpinBox = [&](int row, int col, double value, bool enabled) {
            QDoubleSpinBox *spin = new QDoubleSpinBox();
            spin->setRange(0, 9999);
            spin->setDecimals(2);
            spin->setValue(value);
            spin->setEnabled(enabled); // 投入状态控制是否可编辑
            m_tableWidget->setCellWidget(row, col, spin);
            return spin;
        };
        auto addCheckBox = [&](int row, int col, bool checked, QDoubleSpinBox *linkedSpin = nullptr) {
            QCheckBox *chk = new QCheckBox();
            chk->setChecked(checked);
            if (linkedSpin) {
                // 当投入复选框改变时，联动控制对应SpinBox的启用状态
                QObject::connect(chk, &QCheckBox::toggled, [linkedSpin](bool on) {
                    linkedSpin->setEnabled(on);
                });
                linkedSpin->setEnabled(checked);
            }
            m_tableWidget->setCellWidget(row, col, chk);
            return chk;
        };

        // 正序高
        QDoubleSpinBox *posHighSpin = addDoubleSpinBox(i, 1, config["positive_high_limit"].toDouble(), config["positive_high_enabled"].toBool());
        addCheckBox(i, 2, config["positive_high_enabled"].toBool(), posHighSpin);
        // 正序低
        QDoubleSpinBox *posLowSpin = addDoubleSpinBox(i, 3, config["positive_low_limit"].toDouble(), config["positive_low_enabled"].toBool());
        addCheckBox(i, 4, config["positive_low_enabled"].toBool(), posLowSpin);
        // 负序
        QDoubleSpinBox *negSpin = addDoubleSpinBox(i, 5, config["negative_limit"].toDouble(), config["negative_enabled"].toBool());
        addCheckBox(i, 6, config["negative_enabled"].toBool(), negSpin);
        // 零序高
        QDoubleSpinBox *zeroHighSpin = addDoubleSpinBox(i, 7, config["zero_high_limit"].toDouble(), config["zero_high_enabled"].toBool());
        addCheckBox(i, 8, config["zero_high_enabled"].toBool(), zeroHighSpin);
        // 零序低
        QDoubleSpinBox *zeroLowSpin = addDoubleSpinBox(i, 9, config["zero_low_limit"].toDouble(), config["zero_low_enabled"].toBool());
        addCheckBox(i, 10, config["zero_low_enabled"].toBool(), zeroLowSpin);
        // 零序突变
        QDoubleSpinBox *zeroSuddenSpin = addDoubleSpinBox(i, 11, config["zero_sudden_change"].toDouble(), config["zero_sudden_enabled"].toBool());
        QCheckBox *zeroSuddenChk = addCheckBox(i, 12, config["zero_sudden_enabled"].toBool(), zeroSuddenSpin);

        // 强制禁用这两个控件，让它们变灰且不可点击
        zeroSuddenChk->setEnabled(false);
        zeroSuddenSpin->setEnabled(false); // 确保强制禁用（覆盖 addCheckBox 内部的联动逻辑）

        addCheckBox(i, 12, config["zero_sudden_enabled"].toBool(), zeroSuddenSpin);
        // 频率高
        QDoubleSpinBox *freqHighSpin = addDoubleSpinBox(i, 13, config["freq_high_limit"].toDouble(), config["freq_high_enabled"].toBool());
        addCheckBox(i, 14, config["freq_high_enabled"].toBool(), freqHighSpin);
        // 频率低
        QDoubleSpinBox *freqLowSpin = addDoubleSpinBox(i, 15, config["freq_low_limit"].toDouble(), config["freq_low_enabled"].toBool());
        addCheckBox(i, 16, config["freq_low_enabled"].toBool(), freqLowSpin);
    }

    // 调整行高
    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        m_tableWidget->setRowHeight(i, 30);
    }
}

void BusVoltageGroupWidget::onSave()
{
    if (m_componentIds.isEmpty()) {
        return;
    }

    bool success = true;
    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        int componentId = m_componentIds[i];

        // 获取各个控件值
        QDoubleSpinBox *posHighSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 1));
        QCheckBox *posHighChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 2));
        QDoubleSpinBox *posLowSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 3));
        QCheckBox *posLowChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 4));
        QDoubleSpinBox *negSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 5));
        QCheckBox *negChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 6));
        QDoubleSpinBox *zeroHighSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 7));
        QCheckBox *zeroHighChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 8));
        QDoubleSpinBox *zeroLowSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 9));
        QCheckBox *zeroLowChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 10));
        QDoubleSpinBox *zeroSuddenSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 11));
        QCheckBox *zeroSuddenChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 12));
        QDoubleSpinBox *freqHighSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 13));
        QCheckBox *freqHighChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 14));
        QDoubleSpinBox *freqLowSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 15));
        QCheckBox *freqLowChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 16));

        QVariantMap config;
        config["positive_high_limit"] = posHighSpin->value();
        config["positive_high_enabled"] = posHighChk->isChecked() ? 1 : 0;
        config["positive_low_limit"] = posLowSpin->value();
        config["positive_low_enabled"] = posLowChk->isChecked() ? 1 : 0;
        config["negative_limit"] = negSpin->value();
        config["negative_enabled"] = negChk->isChecked() ? 1 : 0;
        config["zero_high_limit"] = zeroHighSpin->value();
        config["zero_high_enabled"] = zeroHighChk->isChecked() ? 1 : 0;
        config["zero_low_limit"] = zeroLowSpin->value();
        config["zero_low_enabled"] = zeroLowChk->isChecked() ? 1 : 0;
        config["zero_sudden_change"] = zeroSuddenSpin->value();
        config["zero_sudden_enabled"] = zeroSuddenChk->isChecked() ? 1 : 0;
        config["freq_high_limit"] = freqHighSpin->value();
        config["freq_high_enabled"] = freqHighChk->isChecked() ? 1 : 0;
        config["freq_low_limit"] = freqLowSpin->value();
        config["freq_low_enabled"] = freqLowChk->isChecked() ? 1 : 0;

        if (!DatabaseManager::instance()->saveBusVoltageGroup(componentId, config)) {
            success = false;
            break;
        }
    }

    if (success) {
        // 同步母线判据到 JudgmentTypeDefinitionTable
        if (!DatabaseManager::instance()->syncBusJudgmentConfigs()) {
            QMessageBox::warning(this, "警告", "母线判据同步失败！但配置已保存。");
        } else {
            QMessageBox::information(this, "提示", "母线电压组配置保存成功！");
        }
    } else {
        QMessageBox::warning(this, "警告", "保存失败，请检查数据库连接。");
    }
}

// loadBusList 方法未被使用，但可保留为空实现以避免警告
void BusVoltageGroupWidget::loadBusList()
{
    // 不需要实现，因为 refreshData 中已处理
}
