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
#include <QSignalBlocker>
#include <QTimer>
#include <QKeyEvent>
#include <QEvent>
#include <QListView>
#include <QLineEdit>
#include "../Database/databasemanager.h"
#include "generatorconfigdialog.h"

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
    ChannelComboBox *m_zeroSeqVoltageCombo;
    ChannelComboBox *m_terminalVoltageACombo;
    ChannelComboBox *m_terminalVoltageBCombo;
    ChannelComboBox *m_terminalVoltageCCombo;

    // 机端电流
    QComboBox *m_terminalCurrentDirCombo;
    ChannelComboBox *m_terminalCurrentACombo;
    ChannelComboBox *m_terminalCurrentBCombo;
    ChannelComboBox *m_terminalCurrentCCombo;

    // 中性点电流
    QComboBox *m_neutralCurrentDirCombo;
    ChannelComboBox *m_neutralCurrentACombo;
    ChannelComboBox *m_neutralCurrentBCombo;
    ChannelComboBox *m_neutralCurrentCCombo;

    int m_componentId = -1;
    int m_configId = -1;
    QMap<QString, int> m_voltageChannelMap;
    QMap<QString, int> m_currentChannelMap;
};

#endif // EXCITERCONFIGDIALOG_H
