#ifndef TRANSFORMERCONFIGDIALOG_H
#define TRANSFORMERCONFIGDIALOG_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QGroupBox>
#include <QStackedWidget>
#include <QScrollArea>
#include <QMessageBox>
#include "../Database/databasemanager.h"

class TransformerConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TransformerConfigDialog(QWidget *parent = nullptr);
    QVariantMap getData() const;
    void setData(const QVariantMap &data);

private slots:
    void accept() override;
    void onTypeChanged(const QString &type);
    void onHvBranchCountChanged(int count);
    void onLvBranchCountChanged(int count);

private:
    void setupUI();
    void loadCurrentChannelComboBoxes();
    void loadVoltageChannelComboBoxes();
    void createHvBranchGroups(int count);
    void createLvBranchGroups(int count);
    void updateVisibilityBasedOnType();

    // 基本控件
    QLineEdit *m_nameEdit;
    QComboBox *m_typeCombo;
    QComboBox *m_windingCombo;
    QDoubleSpinBox *m_ratedCapacitySpin;

    // 高压侧
    QDoubleSpinBox *m_hvPrimaryVoltageSpin;
    QSpinBox *m_hvBranchCountSpin;
    QComboBox *m_hvConnectionCombo;
    QComboBox *m_hvZeroSeqCurrentCombo;
    QComboBox *m_hvGapZeroSeqCurrentCombo;
    QComboBox *m_hvZeroSeqVoltageCombo;
    QComboBox *m_hvVoltageACombo;
    QComboBox *m_hvVoltageBCombo;
    QComboBox *m_hvVoltageCCombo;

    QWidget *m_hvBranchGroupWidget;
    QVBoxLayout *m_hvBranchLayout;
    QList<QWidget*> m_hvBranchGroups; // 每个分支的控件组

    // 低压侧
    QDoubleSpinBox *m_lvPrimaryVoltageSpin;
    QSpinBox *m_lvBranchCountSpin;
    QComboBox *m_lvConnectionCombo;
    QComboBox *m_lvZeroSeqCurrentCombo;
    QComboBox *m_lvGapZeroSeqCurrentCombo;
    QComboBox *m_lvZeroSeqVoltageCombo;
    QComboBox *m_lvVoltageACombo;
    QComboBox *m_lvVoltageBCombo;
    QComboBox *m_lvVoltageCCombo;

    QWidget *m_lvBranchGroupWidget;
    QVBoxLayout *m_lvBranchLayout;
    QList<QWidget*> m_lvBranchGroups;

    // 存储分支控件的结构
    struct BranchControls {
        QComboBox *directionCombo;
        QComboBox *channelACombo;
        QComboBox *channelBCombo;
        QComboBox *channelCCombo;
    };
    QList<BranchControls> m_hvBranches;
    QList<BranchControls> m_lvBranches;

    int m_componentId = -1;
    int m_configId = -1;
};

#endif // TRANSFORMERCONFIGDIALOG_H
