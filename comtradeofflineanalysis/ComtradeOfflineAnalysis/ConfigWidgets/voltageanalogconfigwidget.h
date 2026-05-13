#ifndef VOLTAGEANALOGCONFIGWIDGET_H
#define VOLTAGEANALOGCONFIGWIDGET_H

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QLabel>
#include "../Database/databasemanager.h"

class VoltageAnalogConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit VoltageAnalogConfigWidget(QWidget *parent = nullptr);
    void loadConfigs();  // 公开供回滚后刷新使用
    void loadChannelsFromModuleConfig();  // 公开供回滚后刷新使用

private slots:
    void onSaveClicked();
    void onSyncClicked();
    void onResetClicked();
    void onCellChanged(QStandardItem *item);

private:
    void setupUI();
    void updateConfigFromRow(int row);
    bool validateConfig(int row);
    int getDeviceChannelNumber(int channelId);

private:
    QTableView *m_tableView = nullptr;
    QStandardItemModel *m_model = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_syncButton = nullptr;
    QPushButton *m_resetButton = nullptr;

    QMap<int, VoltageAnalogChannelConfig> m_configCache;
    QMap<int, int> m_deviceChannelNumberCache;
};

#endif // VOLTAGEANALOGCONFIGWIDGET_H
