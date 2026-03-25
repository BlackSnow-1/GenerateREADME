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

private slots:
    void onSaveClicked();
    void onSyncClicked();
    void onResetClicked();
    void onRefreshClicked();
    void onCellChanged(QStandardItem *item);

private:
    void setupUI();
    void loadConfigs();
    void loadChannelsFromModuleConfig();
    void updateConfigFromRow(int row);
    bool validateConfig(int row);
    int getDeviceChannelNumber(int channelId);  // 新增辅助函数

private:
    QTableView *m_tableView = nullptr;
    QStandardItemModel *m_model = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_syncButton = nullptr;
    QPushButton *m_resetButton = nullptr;
    QPushButton *m_refreshButton = nullptr;

    QMap<int, VoltageAnalogChannelConfig> m_configCache;
    QMap<int, int> m_deviceChannelNumberCache;  // 缓存模块配置的设备内通道号
};

#endif // VOLTAGEANALOGCONFIGWIDGET_H
