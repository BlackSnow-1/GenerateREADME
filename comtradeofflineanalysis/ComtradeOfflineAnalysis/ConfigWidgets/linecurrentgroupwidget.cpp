#include "linecurrentgroupwidget.h"
#include "../Database/databasemanager.h"
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QHeaderView>

LineCurrentGroupWidget::LineCurrentGroupWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    refreshData();
}

void LineCurrentGroupWidget::setupUI()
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
    connect(m_saveButton, &QPushButton::clicked, this, &LineCurrentGroupWidget::onSave);
    buttonLayout->addWidget(m_saveButton);
    mainLayout->addLayout(buttonLayout);
}

void LineCurrentGroupWidget::refreshData()
{
    m_tableWidget->clear();
    m_componentIds.clear();

    // 获取所有线路类型的一次元件
    QList<QVariantMap> lines;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "线路") {
            lines.append(comp);
        }
    }

    if (lines.isEmpty()) {
        m_infoLabel->setText("当前没有线路数据，请先添加线路。");
        m_infoLabel->setVisible(true);
        m_tableWidget->setVisible(false);
        m_saveButton->setVisible(false);
        return;
    }

    m_infoLabel->setVisible(false);
    m_tableWidget->setVisible(true);
    m_saveButton->setVisible(true);

    // 设置表格列：线路名称 + 3组(值+投入)
    int columnCount = 1 + 3 * 2; // 名称 + 3个判据(值+投入)
    m_tableWidget->setColumnCount(columnCount);
    QStringList headers;
    headers << "线路名称";
    headers << "负序高越限(%)" << "投入";
    headers << "零序电流越限(%)" << "投入";
    headers << "零序电流突变(%)" << "投入";
    m_tableWidget->setHorizontalHeaderLabels(headers);

    // 表头样式 - 文字加粗
    m_tableWidget->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { font-weight: bold; padding: 4px; }"
    );
    m_tableWidget->horizontalHeader()->setStretchLastSection(false);
    // 列宽：名称240，判据值95，投入85
    m_tableWidget->setColumnWidth(0, 240);  // 线路名称
    m_tableWidget->setColumnWidth(1, 100);  // 负序高越限(%)
    m_tableWidget->setColumnWidth(2, 85);    // 投入
    m_tableWidget->setColumnWidth(3, 110);  // 零序电流越限(%)
    m_tableWidget->setColumnWidth(4, 85);    // 投入
    m_tableWidget->setColumnWidth(5, 110);  // 零序电流突变(%)
    m_tableWidget->setColumnWidth(6, 85);    // 投入

    m_tableWidget->setRowCount(lines.size());

    for (int i = 0; i < lines.size(); ++i) {
        int componentId = lines[i]["id"].toInt();
        QString lineName = lines[i]["name"].toString();
        m_componentIds.append(componentId);

        QVariantMap config = DatabaseManager::instance()->loadLineCurrentGroup(componentId);

        // 线路名称（只读）
        QTableWidgetItem *nameItem = new QTableWidgetItem(lineName);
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

        // 负序高越限
        QDoubleSpinBox *negHighSpin = addDoubleSpinBox(i, 1, config["negative_high_limit"].toDouble(), config["negative_high_enabled"].toBool());
        addCheckBox(i, 2, config["negative_high_enabled"].toBool(), negHighSpin);
        // 零序电流越限
        QDoubleSpinBox *zeroCurrSpin = addDoubleSpinBox(i, 3, config["zero_current_limit"].toDouble(), config["zero_current_enabled"].toBool());
        addCheckBox(i, 4, config["zero_current_enabled"].toBool(), zeroCurrSpin);
        // 零序电流突变
        QDoubleSpinBox *zeroSuddenSpin = addDoubleSpinBox(i, 5, config["zero_sudden_change"].toDouble(), config["zero_sudden_enabled"].toBool());
        addCheckBox(i, 6, config["zero_sudden_enabled"].toBool(), zeroSuddenSpin);
    }

    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        m_tableWidget->setRowHeight(i, 30);
    }
}

void LineCurrentGroupWidget::onSave()
{
    if (m_componentIds.isEmpty()) {
        return;
    }

    bool success = true;
    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        int componentId = m_componentIds[i];

        // 获取控件
        QDoubleSpinBox *negHighSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 1));
        QCheckBox *negHighChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 2));
        QDoubleSpinBox *zeroCurrSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 3));
        QCheckBox *zeroCurrChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 4));
        QDoubleSpinBox *zeroSuddenSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 5));
        QCheckBox *zeroSuddenChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 6));

        QVariantMap config;
        config["negative_high_limit"] = negHighSpin->value();
        config["negative_high_enabled"] = negHighChk->isChecked() ? 1 : 0;
        config["zero_current_limit"] = zeroCurrSpin->value();
        config["zero_current_enabled"] = zeroCurrChk->isChecked() ? 1 : 0;
        config["zero_sudden_change"] = zeroSuddenSpin->value();
        config["zero_sudden_enabled"] = zeroSuddenChk->isChecked() ? 1 : 0;

        if (!DatabaseManager::instance()->saveLineCurrentGroup(componentId, config)) {
            success = false;
            break;
        }
    }

    if (success) {
        // 同步线路判据到 JudgmentTypeDefinitionTable
        if (!DatabaseManager::instance()->syncLineJudgmentConfigs()) {
            QMessageBox::warning(this, "警告", "线路判据同步失败！但配置已保存。");
        } else {
            QMessageBox::information(this, "提示", "线路电流组配置保存成功！");
        }
    } else {
        QMessageBox::warning(this, "警告", "保存失败，请检查数据库连接。");
    }
}

void LineCurrentGroupWidget::loadLineList()
{
    // 此方法未被使用，保留为空实现
}
