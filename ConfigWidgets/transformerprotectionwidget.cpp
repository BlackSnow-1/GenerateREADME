#include "transformerprotectionwidget.h"
#include "../Database/databasemanager.h"
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QHeaderView>

TransformerProtectionWidget::TransformerProtectionWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    refreshData();
}

void TransformerProtectionWidget::setupUI()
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
    connect(m_saveButton, &QPushButton::clicked, this, &TransformerProtectionWidget::onSave);
    buttonLayout->addWidget(m_saveButton);
    mainLayout->addLayout(buttonLayout);
}

void TransformerProtectionWidget::refreshData()
{
    m_tableWidget->clear();
    m_componentIds.clear();

    QList<QVariantMap> transformers;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "变压器") {
            transformers.append(comp);
        }
    }

    if (transformers.isEmpty()) {
        m_infoLabel->setText("当前没有变压器数据，请先添加变压器。");
        m_infoLabel->setVisible(true);
        m_tableWidget->setVisible(false);
        m_saveButton->setVisible(false);
        return;
    }

    m_infoLabel->setVisible(false);
    m_tableWidget->setVisible(true);
    m_saveButton->setVisible(true);

    int columnCount = 1 + 4 * 2; // 名称 + 4个判据(值+投入)
    m_tableWidget->setColumnCount(columnCount);
    QStringList headers;
    headers << "变压器名称";
    headers << "纵向差流保护(%)" << "投入";
    headers << "分侧保护(%)" << "投入";
    headers << "零序差流保护(%)" << "投入";
    headers << "过励磁保护(%)" << "投入";
    m_tableWidget->setHorizontalHeaderLabels(headers);

    // 表头样式 - 文字加粗
    m_tableWidget->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { font-weight: bold; padding: 4px; }"
    );
    m_tableWidget->horizontalHeader()->setStretchLastSection(false);
    // 列宽：名称240，判据值95，投入85
    m_tableWidget->setColumnWidth(0, 240);  // 变压器名称
    m_tableWidget->setColumnWidth(1, 105);  // 纵向差流保护(%)
    m_tableWidget->setColumnWidth(2, 85);   // 投入
    m_tableWidget->setColumnWidth(3, 95);   // 分侧保护(%)
    m_tableWidget->setColumnWidth(4, 85);   // 投入
    m_tableWidget->setColumnWidth(5, 105);  // 零序差流保护(%)
    m_tableWidget->setColumnWidth(6, 85);   // 投入
    m_tableWidget->setColumnWidth(7, 95);   // 过励磁保护(%)
    m_tableWidget->setColumnWidth(8, 85);   // 投入

    m_tableWidget->setRowCount(transformers.size());

    for (int i = 0; i < transformers.size(); ++i) {
        int componentId = transformers[i]["id"].toInt();
        QString name = transformers[i]["name"].toString();
        m_componentIds.append(componentId);

        QVariantMap config = DatabaseManager::instance()->loadTransformerProtection(componentId);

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

        QDoubleSpinBox *diffLongSpin = addDoubleSpinBox(i, 1, config["diff_longitudinal"].toDouble(), config["diff_longitudinal_enabled"].toBool());
        addCheckBox(i, 2, config["diff_longitudinal_enabled"].toBool(), diffLongSpin);
        QDoubleSpinBox *diffSideSpin = addDoubleSpinBox(i, 3, config["diff_side"].toDouble(), config["diff_side_enabled"].toBool());
        addCheckBox(i, 4, config["diff_side_enabled"].toBool(), diffSideSpin);
        QDoubleSpinBox *zeroSeqDiffSpin = addDoubleSpinBox(i, 5, config["zero_seq_diff"].toDouble(), config["zero_seq_diff_enabled"].toBool());
        addCheckBox(i, 6, config["zero_seq_diff_enabled"].toBool(), zeroSeqDiffSpin);
        QDoubleSpinBox *overExcSpin = addDoubleSpinBox(i, 7, config["over_excitation"].toDouble(), config["over_excitation_enabled"].toBool());
        addCheckBox(i, 8, config["over_excitation_enabled"].toBool(), overExcSpin);
    }

    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        m_tableWidget->setRowHeight(i, 30);
    }
}

void TransformerProtectionWidget::onSave()
{
    if (m_componentIds.isEmpty()) return;

    bool success = true;
    for (int i = 0; i < m_tableWidget->rowCount(); ++i) {
        int componentId = m_componentIds[i];

        QDoubleSpinBox *diffLongSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 1));
        QCheckBox *diffLongChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 2));
        QDoubleSpinBox *diffSideSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 3));
        QCheckBox *diffSideChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 4));
        QDoubleSpinBox *zeroSeqDiffSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 5));
        QCheckBox *zeroSeqDiffChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 6));
        QDoubleSpinBox *overExcSpin = qobject_cast<QDoubleSpinBox*>(m_tableWidget->cellWidget(i, 7));
        QCheckBox *overExcChk = qobject_cast<QCheckBox*>(m_tableWidget->cellWidget(i, 8));

        if (!diffLongSpin || !diffLongChk || !diffSideSpin || !diffSideChk ||
            !zeroSeqDiffSpin || !zeroSeqDiffChk || !overExcSpin || !overExcChk) {
            success = false;
            break;
        }

        QVariantMap config;
        config["diff_longitudinal"] = diffLongSpin->value();
        config["diff_longitudinal_enabled"] = diffLongChk->isChecked() ? 1 : 0;
        config["diff_side"] = diffSideSpin->value();
        config["diff_side_enabled"] = diffSideChk->isChecked() ? 1 : 0;
        config["zero_seq_diff"] = zeroSeqDiffSpin->value();
        config["zero_seq_diff_enabled"] = zeroSeqDiffChk->isChecked() ? 1 : 0;
        config["over_excitation"] = overExcSpin->value();
        config["over_excitation_enabled"] = overExcChk->isChecked() ? 1 : 0;

        if (!DatabaseManager::instance()->saveTransformerProtection(componentId, config)) {
            success = false;
            break;
        }
    }

    if (success) {
        if (!DatabaseManager::instance()->syncTransformerJudgmentConfigs()) {
            QMessageBox::warning(this, "警告", "变压器判据同步失败！但配置已保存。");
        } else {
            QMessageBox::information(this, "提示", "变压器保护配置保存成功！");
        }
    } else {
        QMessageBox::warning(this, "警告", "保存失败，请检查数据库连接。");
    }
}
