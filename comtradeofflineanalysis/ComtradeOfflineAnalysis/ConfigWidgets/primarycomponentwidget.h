#ifndef PRIMARYCOMPONENTWIDGET_H
#define PRIMARYCOMPONENTWIDGET_H

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QMenu>
#include <QAction>
#include "../Database/databasemanager.h"

class PrimaryComponentWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PrimaryComponentWidget(QWidget *parent = nullptr);
    void loadComponents();  // 公开供回滚后刷新使用

private slots:
    void onCustomContextMenu(const QPoint &pos);
    void onAddBus();
    // 预留其他添加类型的槽函数
    void onAddLine();
    void onAddTransformerTwoWinding();
    void onAddTransformerThreeWinding();
    void onAddGenerator();
    void onAddExciter();
    void onDeleteClicked();
    void onTableDoubleClicked(const QModelIndex &index);
signals:
    void dataChanged();  // 一次元件数据发生变化时发射
private:
    void setupUI();

private:
    QTableView *m_tableView;
    QStandardItemModel *m_model;
    QPushButton *m_deleteButton;
};

#endif // PRIMARYCOMPONENTWIDGET_H
