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

private:
    QTableView *m_tableView = nullptr;
    QStandardItemModel *m_model = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_syncButton = nullptr;
    QPushButton *m_resetButton = nullptr;
    QPushButton *m_refreshButton = nullptr;

    // 缓存当前配置
    QMap<int, VoltageAnalogChannelConfig> m_configCache;
};

#endif // VOLTAGEANALOGCONFIGWIDGET_H
