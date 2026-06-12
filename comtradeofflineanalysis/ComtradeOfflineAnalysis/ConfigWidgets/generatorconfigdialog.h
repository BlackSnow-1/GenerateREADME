#ifndef GENERATORCONFIGDIALOG_H
#define GENERATORCONFIGDIALOG_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QResizeEvent>
#include <QKeyEvent>
#include <QEvent>
#include <QListView>
#include <QSignalBlocker>
#include "../Database/databasemanager.h"

// 支持输入即过滤的通道下拉框
class ChannelComboBox : public QComboBox
{
    Q_OBJECT
public:
    explicit ChannelComboBox(QWidget *parent = nullptr);
    void setSearchable(bool on);
    void resetFilter();
    void showPopup() override;

private slots:
    void onEditTextChanged(const QString &text);
    void onActivated(int index);

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool hasValidSelection() const;
    bool isNoneItem(int row) const;
};

class GeneratorConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GeneratorConfigDialog(QWidget *parent = nullptr);
    QVariantMap getData() const;
    void setData(const QVariantMap &data);

private slots:
    void accept() override;
    void onNeutralBranchCountChanged(int count);

private:
    void setupUI();
    void loadChannelComboBoxes();
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void syncRatedGroupWidth();

    // 基本信息
    QLineEdit *m_nameEdit;
    QComboBox *m_categoryCombo;

    // 额定值组
    QDoubleSpinBox *m_primaryVoltageSpin;
    QDoubleSpinBox *m_ratedCapacitySpin;
    QDoubleSpinBox *m_powerFactorSpin;
    QDoubleSpinBox *m_excitationVoltageSpin;
    QDoubleSpinBox *m_rotorCurrentSpin;
    QDoubleSpinBox *m_rotorShuntSecondarySpin;
    QDoubleSpinBox *m_frequencySpin;
    QDoubleSpinBox *m_noLoadExcitationVoltageSpin;
    QGroupBox *m_ratedGroupForWidthSync = nullptr;
    QGroupBox *m_terminalGroupForWidthSync = nullptr;

    // 运行参数组
    QComboBox *m_terminalCurrentDirectionCombo;
    QComboBox *m_excitationTypeCombo;

    // 通道配置组 - 零序电压
    ChannelComboBox *m_terminalZeroVoltageCombo;
    ChannelComboBox *m_neutralZeroVoltageCombo;
    ChannelComboBox *m_longitudinalZeroVoltageCombo;
    ChannelComboBox *m_zeroSequenceCrossCurrentCombo;

    // 通道配置组 - 励磁电压
    ChannelComboBox *m_interPoleExcitationVoltageCombo;
    ChannelComboBox *m_positiveGroundExcitationVoltageCombo;
    ChannelComboBox *m_negativeGroundExcitationVoltageCombo;
    ChannelComboBox *m_excitationCurrentCombo;

    // 通道配置组 - 机端电压
    ChannelComboBox *m_terminalVoltageACombo;
    ChannelComboBox *m_terminalVoltageBCombo;
    ChannelComboBox *m_terminalVoltageCCombo;

    // 通道配置组 - 机端电流
    ChannelComboBox *m_terminalCurrentACombo;
    ChannelComboBox *m_terminalCurrentBCombo;
    ChannelComboBox *m_terminalCurrentCCombo;
    QComboBox *m_terminalCurrentDirectionFlagCombo;

    // 中性点配置组
    QSpinBox *m_neutralBranchCountSpin;
    QSpinBox *m_branch1CountSpin;
    QSpinBox *m_branch2CountSpin;
    QSpinBox *m_branch3CountSpin;
    QList<QWidget*> m_neutralBranchWidgets;
    QList<QComboBox*> m_neutralBranchDirectionCombos;
    QList<ChannelComboBox*> m_neutralBranchACombos;
    QList<ChannelComboBox*> m_neutralBranchBCombos;
    QList<ChannelComboBox*> m_neutralBranchCCombos;
    QList<QDoubleSpinBox*> m_neutralBranchPrimaryCurrentSpins;
    QList<QDoubleSpinBox*> m_neutralBranchSecondaryCurrentSpins;

    // 电抗参数组
    QDoubleSpinBox *m_xdSpin;
    QDoubleSpinBox *m_xqSpin;
    QDoubleSpinBox *m_xsSpin;
    QDoubleSpinBox *m_xdPrimeSpin;

    int m_componentId = -1;
    int m_configId = -1;

    QMap<QString, int> m_voltageChannelMap;
    QMap<QString, int> m_currentChannelMap;
};

#endif // GENERATORCONFIGDIALOG_H
