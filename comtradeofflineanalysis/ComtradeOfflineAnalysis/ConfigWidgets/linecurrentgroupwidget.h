#ifndef LINECURRENTGROUPWIDGET_H
#define LINECURRENTGROUPWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>

class LineCurrentGroupWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LineCurrentGroupWidget(QWidget *parent = nullptr);
    void refreshData(); // 刷新界面数据

private slots:
    void onSave();

private:
    void setupUI();
    void loadLineList();

    QTableWidget *m_tableWidget;
    QPushButton *m_saveButton;
    QLabel *m_infoLabel;

    // 存储每条线路的组件ID
    QList<int> m_componentIds;
};

#endif // LINECURRENTGROUPWIDGET_H
