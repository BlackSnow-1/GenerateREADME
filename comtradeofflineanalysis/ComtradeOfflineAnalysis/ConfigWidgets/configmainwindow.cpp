#include "configmainwindow.h"
#include "systemconfigwidget.h"
#include <QTabWidget>
#include <QVBoxLayout>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QDebug>

ConfigMainWindow::ConfigMainWindow(QWidget *parent)
    : QWidget(parent)  // 注意：改为继承自QWidget
{
    qDebug() << "ConfigMainWindow constructor started";
    setupUI();
    qDebug() << "ConfigMainWindow constructor finished";
}

void ConfigMainWindow::setupUI()
{
    qDebug() << "Setting up ConfigMainWindow UI...";

    // 使用垂直布局
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(5);

    // 创建标签页控件
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setTabPosition(QTabWidget::North);

    // 创建系统参数配置页面
    qDebug() << "Creating SystemConfigWidget...";
    m_systemConfigWidget = new SystemConfigWidget(this);
    m_tabWidget->addTab(m_systemConfigWidget, "系统参数配置");

    // 添加其他配置标签页
    QWidget *networkTab = new QWidget();
    QLabel *networkLabel = new QLabel("网络连接配置（开发中...）", networkTab);
    QVBoxLayout *networkLayout = new QVBoxLayout(networkTab);
    networkLayout->addWidget(networkLabel);
    networkLayout->addStretch();
    m_tabWidget->addTab(networkTab, "网络连接配置");

    QWidget *voltageTab = new QWidget();
    QLabel *voltageLabel = new QLabel("电压模拟量通道配置（开发中...）", voltageTab);
    QVBoxLayout *voltageLayout = new QVBoxLayout(voltageTab);
    voltageLayout->addWidget(voltageLabel);
    voltageLayout->addStretch();
    m_tabWidget->addTab(voltageTab, "电压模拟量通道");

    // 添加到主布局
    mainLayout->addWidget(m_tabWidget);

    // 不需要设置中央部件，因为现在是QWidget

    qDebug() << "ConfigMainWindow UI setup completed";
}
