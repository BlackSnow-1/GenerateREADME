#ifndef CURRENTANALOGCONFIGWIDGET_H
#define CURRENTANALOGCONFIGWIDGET_H

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QMap>
#include "../Database/databasemanager.h"

class CurrentAnalogConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CurrentAnalogConfigWidget(QWidget *parent = nullptr);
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

    QMap<int, CurrentAnalogChannelConfig> m_configCache;
    QMap<int, int> m_deviceChannelNumberCache;
};

#endif // CURRENTANALOGCONFIGWIDGET_H
