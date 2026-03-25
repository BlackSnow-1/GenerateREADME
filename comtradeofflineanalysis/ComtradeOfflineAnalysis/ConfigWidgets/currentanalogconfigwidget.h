// ==================== currentanalogconfigwidget.h ====================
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
    // 辅助函数：根据channelId获取设备内通道号
    int getDeviceChannelNumber(int channelId);

private:
    QTableView *m_tableView = nullptr;
    QStandardItemModel *m_model = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_syncButton = nullptr;
    QPushButton *m_resetButton = nullptr;
    QPushButton *m_refreshButton = nullptr;

    // 缓存当前配置
    QMap<int, CurrentAnalogChannelConfig> m_configCache;
    // 缓存模块配置的设备内通道号
    QMap<int, int> m_deviceChannelNumberCache;
};

#endif // CURRENTANALOGCONFIGWIDGET_H
