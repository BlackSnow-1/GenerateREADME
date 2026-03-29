#ifndef LINECONFIGDIALOG_H
#define LINECONFIGDIALOG_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QMessageBox>
#include "../Database/databasemanager.h"

class LineConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LineConfigDialog(QWidget *parent = nullptr);
    QVariantMap getData() const;
    void setData(const QVariantMap &data);

private slots:
    void accept() override;
    void onBranchCountChanged(int count);

private:
    void setupUI();
    void loadChannelComboBoxes();
    void loadBusComboBox();

    QLineEdit *m_lineNameEdit;
    QComboBox *m_relatedBusCombo;
    QDoubleSpinBox *m_primaryVoltageSpin;
    QSpinBox *m_branchCountSpin;
    QDoubleSpinBox *m_primaryCurrentSpin;
    QDoubleSpinBox *m_secondaryCurrentSpin;

    // 分支1控件
    QComboBox *m_branch1DirCombo;
    QComboBox *m_branch1IaCombo;
    QComboBox *m_branch1IbCombo;
    QComboBox *m_branch1IcCombo;
    QComboBox *m_branch1I0Combo;

    // 分支2控件
    QComboBox *m_branch2DirCombo;
    QComboBox *m_branch2IaCombo;
    QComboBox *m_branch2IbCombo;
    QComboBox *m_branch2IcCombo;
    QComboBox *m_branch2I0Combo;

    QWidget *m_branch1Widget;
    QWidget *m_branch2Widget;

    int m_componentId = -1;  // 关联的一次元件ID
    int m_configId = -1;     // 配置表自身ID

    QMap<QString, int> m_channelIdMap; // 存储通道名称 -> ID
};

#endif // LINECONFIGDIALOG_H
