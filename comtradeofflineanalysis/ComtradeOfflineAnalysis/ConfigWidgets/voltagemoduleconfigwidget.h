#ifndef VOLTAGEMODULECONFIGWIDGET_H
#define VOLTAGEMODULECONFIGWIDGET_H

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include "../Database/databasemanager.h"

class VoltageModuleConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit VoltageModuleConfigWidget(QWidget *parent = nullptr);

private slots:
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onRefreshClicked();
    void onTableDoubleClicked(const QModelIndex &index);

private:
    void setupUI();
    void loadConfigs();
    void showEditDialog(const VoltageModuleChannelConfig& config = VoltageModuleChannelConfig());
    bool validateConfig(const VoltageModuleChannelConfig& config);

private:
    QTableView *m_tableView = nullptr;
    QStandardItemModel *m_model = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QPushButton *m_refreshButton = nullptr;
};

#endif // VOLTAGEMODULECONFIGWIDGET_H
