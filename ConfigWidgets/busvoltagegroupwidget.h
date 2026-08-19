#ifndef BUSVOLTAGEGROUPWIDGET_H
#define BUSVOLTAGEGROUPWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>

class BusVoltageGroupWidget : public QWidget
{
    Q_OBJECT

public:
    explicit BusVoltageGroupWidget(QWidget *parent = nullptr);
    void refreshData(); // 刷新界面数据

private slots:
    void onSave();

private:
    void setupUI();
    void loadBusList();

    QTableWidget *m_tableWidget;
    QPushButton *m_saveButton;
    QLabel *m_infoLabel;

    // 存储每个母线的组件ID，用于更新数据库
    QList<int> m_componentIds;
};

#endif // BUSVOLTAGEGROUPWIDGET_H
