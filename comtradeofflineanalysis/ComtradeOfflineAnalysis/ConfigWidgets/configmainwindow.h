#ifndef CONFIGMAINWINDOW_H
#define CONFIGMAINWINDOW_H

#include <QWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QRegExp>

class SystemConfigWidget;
class ConfigModel;

// 网络连接配置界面类
class NetworkConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit NetworkConfigWidget(QWidget *parent = nullptr);

private:
    void setupUI();
    void loadCurrentConfig();
    bool isValidUrl(const QString& url);

private slots:
    void onSaveClicked();
    void onResetClicked();
    void onLoadClicked();

private:
    QLineEdit *m_configNameEdit = nullptr;
    QLineEdit *m_urlEdit = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_resetButton = nullptr;
    QPushButton *m_loadButton = nullptr;
    ConfigModel *m_configModel = nullptr;
};

class ConfigMainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ConfigMainWindow(QWidget *parent = nullptr);

private:
    void setupUI();

    QTabWidget *m_tabWidget = nullptr;
    SystemConfigWidget *m_systemConfigWidget = nullptr;
};

#endif // CONFIGMAINWINDOW_H
