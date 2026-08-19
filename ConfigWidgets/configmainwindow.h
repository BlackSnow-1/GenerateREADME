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
#include <QRegularExpression>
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
#include "GlobalSignals.h"

class SystemConfigWidget;
class ConfigModel;

// 网络连接配置界面类
class NetworkConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit NetworkConfigWidget(QWidget *parent = nullptr);
    void loadCurrentConfig();  // 公开供回滚后刷新使用
    void refreshAllConfigs();

private:
    void setupUI();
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

private:
    void setupUI();
    void updateBusVoltageGroupTab();
    void updateLineCurrentGroupTab();
    void updateGeneratorProtectionTab();
    void updateExciterProtectionTab();
    void updateTransformerProtectionTab();
    void refreshAllFixedWidgets();

private slots:
    void onPrimaryComponentDataChanged();
    void onConfigRolledBack();

private:
    QTabWidget *m_tabWidget = nullptr;
    SystemConfigWidget *m_systemConfigWidget = nullptr;
    VoltageAnalogConfigWidget *m_voltageAnalogWidget = nullptr;
    CurrentAnalogConfigWidget *m_currentAnalogWidget = nullptr;
    DigitalChannelConfigWidget *m_digitalChannelWidget = nullptr;
    PrimaryComponentWidget *m_primaryComponentWidget = nullptr;
    NetworkConfigWidget *m_networkConfigWidget = nullptr;

    BusVoltageGroupWidget *m_busVoltageGroupWidget = nullptr;
    int m_busVoltageGroupTabIndex = -1;

    LineCurrentGroupWidget *m_lineCurrentGroupWidget = nullptr;
    int m_lineCurrentGroupTabIndex = -1;

    GeneratorProtectionWidget *m_generatorProtectionWidget = nullptr;
    int m_generatorProtectionTabIndex = -1;

    ExciterProtectionWidget *m_exciterProtectionWidget = nullptr;
    int m_exciterProtectionTabIndex = -1;

    TransformerProtectionWidget *m_transformerProtectionWidget = nullptr;
    int m_transformerProtectionTabIndex = -1;
};

#endif // CONFIGMAINWINDOW_H
