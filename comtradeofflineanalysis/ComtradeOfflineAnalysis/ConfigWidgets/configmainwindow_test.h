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
#include "currentmoduleconfigwidget.h"
#include "voltagemoduleconfigwidget.h"
#include "digitalmoduleconfigwidget.h"
#include "voltageanalogconfigwidget.h"
#include "currentanalogconfigwidget.h"
#include "digitalchannelconfigwidget.h"
#include "primarycomponentwidget.h"
#include "busvoltagegroupwidget.h"
#include "linecurrentgroupwidget.h"
#include "generatorprotectionwidget.h"
#include "exciterprotectionwidget.h"
#include "transformerprotectionwidget.h"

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
    QTabWidget *m_tabWidget = nullptr;

    // Kafka服务器配置
    QLineEdit *m_configNameEdit = nullptr;
    QLineEdit *m_urlEdit = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_resetButton = nullptr;
    QPushButton *m_loadButton = nullptr;
    ConfigModel *m_configModel = nullptr;

    // Kafka通道配置
    CurrentModuleConfigWidget *m_currentModuleWidget = nullptr;
    VoltageModuleConfigWidget *m_voltageModuleWidget = nullptr;
    DigitalModuleConfigWidget *m_digitalModuleWidget = nullptr;


};

class ConfigMainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ConfigMainWindow(QWidget *parent = nullptr);

public slots:
    // 刷新所有子Widget（供外部调用，如配置回滚后）


private slots:
    void onPrimaryComponentDataChanged();   // 响应数据变化

private:
    void setupUI();
    void updateBusVoltageGroupTab();        // 动态管理 Tab
    void updateLineCurrentGroupTab();       // 动态管理线路电流组 Tab
    void updateGeneratorProtectionTab();
    void updateExciterProtectionTab();
    void updateTransformerProtectionTab();

    QTabWidget *m_tabWidget = nullptr;
    SystemConfigWidget *m_systemConfigWidget = nullptr;
    VoltageAnalogConfigWidget *m_voltageAnalogWidget = nullptr;
    CurrentAnalogConfigWidget *m_currentAnalogWidget = nullptr;
    DigitalChannelConfigWidget *m_digitalChannelWidget = nullptr;
    //一次元件配置
    PrimaryComponentWidget *m_primaryComponentWidget = nullptr;

    // 母线电压组界面
    BusVoltageGroupWidget *m_busVoltageGroupWidget = nullptr;
    int m_busVoltageGroupTabIndex = -1;   // Tab 索引，-1 表示不存在

    // 线路电流组界面
    LineCurrentGroupWidget *m_lineCurrentGroupWidget = nullptr;
    int m_lineCurrentGroupTabIndex = -1;   // Tab 索引，-1 表示不存在

    // 发电机组界面
    GeneratorProtectionWidget *m_generatorProtectionWidget = nullptr;
    int m_generatorProtectionTabIndex = -1;

    ExciterProtectionWidget *m_exciterProtectionWidget = nullptr;
    int m_exciterProtectionTabIndex = -1;

    TransformerProtectionWidget *m_transformerProtectionWidget = nullptr;
    int m_transformerProtectionTabIndex = -1;

};

#endif // CONFIGMAINWINDOW_H
