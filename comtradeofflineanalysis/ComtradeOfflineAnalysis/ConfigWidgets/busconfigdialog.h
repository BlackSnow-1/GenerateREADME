#ifndef BUSCONFIGDIALOG_H
#define BUSCONFIGDIALOG_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>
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

class BusConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BusConfigDialog(QWidget *parent = nullptr);
    QVariantMap getData() const;
    void setData(const QVariantMap &data);

private slots:
    void accept() override;

private:
    void setupUI();
    void loadChannelComboBoxes();

    QLineEdit *m_busNameEdit;
    QDoubleSpinBox *m_primaryVoltageSpin;
    QDoubleSpinBox *m_secondaryVoltageSpin;
    ChannelComboBox *m_uaCombo;
    ChannelComboBox *m_ubCombo;
    ChannelComboBox *m_ucCombo;
    ChannelComboBox *m_u0Combo;
    ChannelComboBox *m_ulCombo;
    int m_componentId = -1;  // 编辑模式下存储关联的一次元件ID
    int m_configId = -1;
    QMap<QString, int> m_channelIdMap; // 存储通道名称 -> ID
};

#endif // BUSCONFIGDIALOG_H
