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
#include "../Database/databasemanager.h"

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

    // 运行参数组
    QComboBox *m_terminalCurrentDirectionCombo; // 0:流入,1:流出
    QComboBox *m_excitationTypeCombo;

    // 通道配置组
    QComboBox *m_terminalZeroVoltageCombo;
    QComboBox *m_neutralZeroVoltageCombo;
    QComboBox *m_longitudinalZeroVoltageCombo;
    QComboBox *m_zeroSequenceCrossCurrentCombo;
    QComboBox *m_interPoleExcitationVoltageCombo;
    QComboBox *m_positiveGroundExcitationVoltageCombo;
    QComboBox *m_negativeGroundExcitationVoltageCombo;
    QComboBox *m_excitationCurrentCombo;
    QComboBox *m_terminalVoltageACombo;
    QComboBox *m_terminalVoltageBCombo;
    QComboBox *m_terminalVoltageCCombo;
    QComboBox *m_terminalCurrentDirectionFlagCombo; // 电流方向
    QComboBox *m_terminalCurrentACombo;
    QComboBox *m_terminalCurrentBCombo;
    QComboBox *m_terminalCurrentCCombo;

    // 中性点配置组（动态）
    QSpinBox *m_neutralBranchCountSpin;
    QList<QWidget*> m_neutralBranchWidgets; // 用于动态管理
    QList<QComboBox*> m_neutralBranchDirectionCombos;
    QList<QComboBox*> m_neutralBranchACombos;
    QList<QComboBox*> m_neutralBranchBCombos;
    QList<QComboBox*> m_neutralBranchCCombos;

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
