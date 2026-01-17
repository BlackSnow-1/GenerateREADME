#ifndef CONFIGMAINWINDOW_H
#define CONFIGMAINWINDOW_H

#include <QWidget>  // 改为QWidget
#include <QTabWidget>

class SystemConfigWidget;

class ConfigMainWindow : public QWidget  // 改为继承QWidget
{
    Q_OBJECT

public:
    explicit ConfigMainWindow(QWidget *parent = nullptr);

private:
    void setupUI();

    QTabWidget *m_tabWidget;
    SystemConfigWidget *m_systemConfigWidget = nullptr;
};

#endif // CONFIGMAINWINDOW_H
