#ifndef DIGITALCHANNELCONFIGWIDGET_H
#define DIGITALCHANNELCONFIGWIDGET_H

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QComboBox>
#include <QItemDelegate>
#include "../Database/databasemanager.h"

class ComboBoxDelegate : public QItemDelegate
{
    Q_OBJECT
public:
    ComboBoxDelegate(QObject *parent = nullptr);
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;
};

class DigitalChannelConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DigitalChannelConfigWidget(QWidget *parent = nullptr);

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
    int getDeviceChannelNumber(int channelId);  // 新增

private:
    QTableView *m_tableView = nullptr;
    QStandardItemModel *m_model = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_syncButton = nullptr;
    QPushButton *m_resetButton = nullptr;
    QPushButton *m_refreshButton = nullptr;
    ComboBoxDelegate *m_comboBoxDelegate = nullptr;

    QMap<int, DigitalChannelConfig> m_configCache;
    QMap<int, int> m_deviceChannelNumberCache;  // 缓存

    QStringList m_triggerOptions;
};

#endif // DIGITALCHANNELCONFIGWIDGET_H
