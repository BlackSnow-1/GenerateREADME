#ifndef EXCITERCONFIGDIALOG_H
#define EXCITERCONFIGDIALOG_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QMessageBox>
#include "../Database/databasemanager.h"

class ExciterConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ExciterConfigDialog(QWidget *parent = nullptr);
    QVariantMap getData() const;
    void setData(const QVariantMap &data);

private slots:
    void accept() override;

private:
    void setupUI();
    void loadGeneratorComboBox();
    void loadVoltageChannelComboBoxes();
    void loadCurrentChannelComboBoxes();

    // 基本属性
    QLineEdit *m_nameEdit;
    QComboBox *m_categoryCombo;
    QDoubleSpinBox *m_primaryVoltageSpin;
    QDoubleSpinBox *m_primaryCurrentSpin;
    QDoubleSpinBox *m_secondaryCurrentSpin;
    QDoubleSpinBox *m_ratedFrequencySpin;
    QComboBox *m_relatedGeneratorCombo;

    // 电压通道
    QComboBox *m_zeroSeqVoltageCombo;
    QComboBox *m_terminalVoltageACombo;
    QComboBox *m_terminalVoltageBCombo;
    QComboBox *m_terminalVoltageCCombo;

    // 机端电流
    QComboBox *m_terminalCurrentDirCombo;
    QComboBox *m_terminalCurrentACombo;
    QComboBox *m_terminalCurrentBCombo;
    QComboBox *m_terminalCurrentCCombo;

    // 中性点电流
    QComboBox *m_neutralCurrentDirCombo;
    QComboBox *m_neutralCurrentACombo;
    QComboBox *m_neutralCurrentBCombo;
    QComboBox *m_neutralCurrentCCombo;

    int m_componentId = -1;
    int m_configId = -1;
    QMap<QString, int> m_voltageChannelMap;
    QMap<QString, int> m_currentChannelMap;
};

#endif // EXCITERCONFIGDIALOG_H
