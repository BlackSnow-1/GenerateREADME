#include "configmainwindow.h"
#include "systemconfigwidget.h"
#include "primarycomponentwidget.h"
#include "../Config/configmodel.h"
#include <QDebug>
#include <qhostaddress.h>

// NetworkConfigWidget 实现
NetworkConfigWidget::NetworkConfigWidget(QWidget *parent)
    : QWidget(parent)
{
    m_configModel = new ConfigModel(this);
    setupUI();
    loadCurrentConfig();
}

void NetworkConfigWidget::setupUI()
{
    // 创建主布局
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // 创建标签页控件
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setTabPosition(QTabWidget::North);
    // 移除子Tab的特殊样式，与主Tab页保持一致
    m_tabWidget->setDocumentMode(true);
    m_tabWidget->setStyleSheet("");

    // ========== 第一个标签页：Kafka服务器配置 ==========
    QWidget *kafkaServerTab = new QWidget();
    QVBoxLayout *serverLayout = new QVBoxLayout(kafkaServerTab);
    serverLayout->setContentsMargins(10, 10, 10, 10);
    serverLayout->setSpacing(10);

    // Kafka服务器配置组
    QGroupBox *kafkaGroup = new QGroupBox("Kafka服务器配置", kafkaServerTab);
    QFormLayout *kafkaLayout = new QFormLayout(kafkaGroup);
    kafkaLayout->setSpacing(8);

    m_configNameEdit = new QLineEdit(kafkaServerTab);
    m_configNameEdit->setPlaceholderText("请输入配置名称");
    m_configNameEdit->setText("默认Kafka配置");
    m_configNameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    kafkaLayout->addRow("配置名称:", m_configNameEdit);

    m_urlEdit = new QLineEdit(kafkaServerTab);
    m_urlEdit->setPlaceholderText("例如: 192.168.1.1:9094");
    m_urlEdit->setText("192.168.1.1:9094");
    m_urlEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    kafkaLayout->addRow("Kafka服务器地址:", m_urlEdit);

    // 添加格式说明
    QLabel *hintLabel = new QLabel("格式: IP地址:端口号 (例如: 192.168.1.1:9094)", kafkaServerTab);
    hintLabel->setStyleSheet("color: #666; font-size: 12px;");
    kafkaLayout->addRow("", hintLabel);

    // 按钮组
    QWidget *buttonWidget = new QWidget(kafkaServerTab);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 10, 0, 0);

    m_saveButton = new QPushButton("保存", kafkaServerTab);
    m_resetButton = new QPushButton("重置", kafkaServerTab);
    m_loadButton = new QPushButton("加载", kafkaServerTab);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_loadButton);
    buttonLayout->addWidget(m_resetButton);
    buttonLayout->addWidget(m_saveButton);

    // 连接槽函数
    connect(m_saveButton, &QPushButton::clicked, this, &NetworkConfigWidget::onSaveClicked);
    connect(m_resetButton, &QPushButton::clicked, this, &NetworkConfigWidget::onResetClicked);
    connect(m_loadButton, &QPushButton::clicked, this, &NetworkConfigWidget::onLoadClicked);

    // 添加到服务器标签页布局
    serverLayout->addWidget(kafkaGroup);
    serverLayout->addWidget(buttonWidget);
    serverLayout->addStretch();

    // ========== 第二个标签页：Kafka电流模块通道配置 ==========
    m_currentModuleWidget = new CurrentModuleConfigWidget();

    // ========== 第三个标签页：Kafka电压模块通道配置 ==========
    m_voltageModuleWidget = new VoltageModuleConfigWidget();

    // ========== 第四个标签页：Kafka开关量模块通道配置 ==========
    m_digitalModuleWidget = new DigitalModuleConfigWidget();


    // 添加所有标签页
    m_tabWidget->addTab(kafkaServerTab, "Kafka服务器配置");
    m_tabWidget->addTab(m_voltageModuleWidget, "Kafka电压模块通道配置");
    m_tabWidget->addTab(m_currentModuleWidget, "Kafka电流模块通道配置");
    m_tabWidget->addTab(m_digitalModuleWidget, "Kafka开关量模块通道配置");

    // 添加到主布局
    mainLayout->addWidget(m_tabWidget);
}

void NetworkConfigWidget::onSaveClicked()
{
    KafkaConfigData config;
    config.configName = m_configNameEdit->text().trimmed();
    if (config.configName.isEmpty()) {
        config.configName = "默认Kafka配置";
        m_configNameEdit->setText(config.configName);
    }

    config.URL = m_urlEdit->text().trimmed();
    if (config.URL.isEmpty()) {
        QMessageBox::warning(this, "警告", "Kafka服务器地址不能为空！");
        m_urlEdit->setFocus();
        return;
    }

    // 验证URL格式
    if (!isValidUrl(config.URL)) {
        QMessageBox::warning(this, "警告", "Kafka服务器地址格式不正确！\n格式应为: IP地址:端口号 (例如: 192.168.1.1:9094)");
        m_urlEdit->setFocus();
        return;
    }

    // 使用当前配置的ID
    config.id = m_configModel->kafkaConfig().id;

    m_configModel->setKafkaConfig(config);

    if (m_configModel->saveKafkaConfig()) {
        QMessageBox::information(this, "提示", "Kafka配置保存成功！");        
    } else {
        QMessageBox::warning(this, "警告", "Kafka配置保存失败！");        
    }
}

void NetworkConfigWidget::onResetClicked()
{
    int result = QMessageBox::question(this, "确认", "确定要重置为默认值吗？",
                                      QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        m_configNameEdit->setText("默认Kafka配置");
        m_urlEdit->setText("192.168.1.1:9094");       
    }
}

void NetworkConfigWidget::onLoadClicked()
{
    if (m_configModel->loadKafkaConfig(1)) { // 加载ID为1的配置
        KafkaConfigData config = m_configModel->kafkaConfig();

        m_configNameEdit->setText(config.configName);
        m_urlEdit->setText(config.URL);

        QMessageBox::information(this, "提示", "Kafka配置加载成功！");        
    } else {
        QMessageBox::warning(this, "警告", "Kafka配置加载失败！");       
    }
}

void NetworkConfigWidget::loadCurrentConfig()
{
    // 尝试加载配置
    if (m_configModel->loadKafkaConfig(1)) {
        KafkaConfigData config = m_configModel->kafkaConfig();

        m_configNameEdit->setText(config.configName);
        m_urlEdit->setText(config.URL);

        qDebug() << "Current Kafka configuration loaded";
    } else {
        qDebug() << "Using default Kafka configuration values";
    }
}

void NetworkConfigWidget::refreshAllConfigs()
{
    loadCurrentConfig();

    if (m_voltageModuleWidget) {
        m_voltageModuleWidget->refreshData();
    }
    if (m_currentModuleWidget) {
        m_currentModuleWidget->refreshData();
    }
    if (m_digitalModuleWidget) {
        m_digitalModuleWidget->refreshData();
    }
}

bool NetworkConfigWidget::isValidUrl(const QString& url)
{
    QStringList parts = url.split(':');
    if (parts.size() != 2) {
        return false;
    }

    // 1. 验证 IP 地址是否合法 (严格校验，过滤掉 999.999.999.999 这种)
    QHostAddress address;
    if (!address.setAddress(parts[0])) {
        return false;
    }

    // 2. 验证端口号是否在合法范围 (1-65535)
    bool ok;
    const int port = parts[1].toInt(&ok);
    if (!ok || port <= 0 || port > 65535) {
        return false;
    }

    return true;
}

// ConfigMainWindow 实现
ConfigMainWindow::ConfigMainWindow(QWidget *parent)
    : QWidget(parent)
{
    qDebug() << "ConfigMainWindow constructor started";
    setupUI();
    // 连接数据变化信号
    connect(m_primaryComponentWidget, &PrimaryComponentWidget::dataChanged,
                this, &ConfigMainWindow::onPrimaryComponentDataChanged);
    // 连接配置回滚信号
    connect(g_Signals, &GlobalSignals::configRolledBack,
                this, &ConfigMainWindow::onConfigRolledBack);
    qDebug() << "ConfigMainWindow constructor finished";
}

void ConfigMainWindow::setupUI()
{   

    // 使用垂直布局
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(5);

    // 创建标签页控件
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setTabPosition(QTabWidget::North);

    // 创建系统参数配置页面
    m_systemConfigWidget = new SystemConfigWidget(this);
    m_tabWidget->addTab(m_systemConfigWidget, "系统参数配置");


    // 创建网络连接配置页面
    m_networkConfigWidget = new NetworkConfigWidget(this);
    m_tabWidget->addTab(m_networkConfigWidget, "Kafka参数配置");

    m_voltageAnalogWidget = new VoltageAnalogConfigWidget(this);
    m_tabWidget->addTab(m_voltageAnalogWidget,"电压模拟量通道配置");

    // 创建电流模拟量通道配置页面
    m_currentAnalogWidget = new CurrentAnalogConfigWidget(this);
    m_tabWidget->addTab(m_currentAnalogWidget, "电流模拟量通道配置");

    // 创建开关量通道配置页面
    m_digitalChannelWidget = new DigitalChannelConfigWidget(this);
    m_tabWidget->addTab(m_digitalChannelWidget, "开关量通道配置");

    m_primaryComponentWidget = new PrimaryComponentWidget(this);
    m_tabWidget->addTab(m_primaryComponentWidget, "一次元件配置");

    // 添加到主布局
    mainLayout->addWidget(m_tabWidget);
    // 初始更新一次 Tab 状态
    updateBusVoltageGroupTab();
    updateLineCurrentGroupTab();
    updateGeneratorProtectionTab();
    updateExciterProtectionTab();
    updateTransformerProtectionTab();

}
void ConfigMainWindow::updateBusVoltageGroupTab()
{
    // 获取所有母线数量
    int busCount = 0;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "母线") {
            busCount++;
        }
    }

    if (busCount > 0 && m_busVoltageGroupTabIndex == -1) {
        // 存在母线且 Tab 未添加 → 添加
        m_busVoltageGroupWidget = new BusVoltageGroupWidget(this);
        m_busVoltageGroupTabIndex = m_tabWidget->addTab(m_busVoltageGroupWidget, "母线电压组界面");
        // 可选：将新 Tab 放在一次元件配置之后
        // int primaryIdx = m_tabWidget->indexOf(m_primaryComponentWidget);
        // m_tabWidget->tabBar()->moveTab(m_busVoltageGroupTabIndex, primaryIdx + 1);
    } else if (busCount > 0 && m_busVoltageGroupTabIndex != -1) {
        // 存在母线且 Tab 已存在 → 刷新数据
        if (m_busVoltageGroupWidget) {
            m_busVoltageGroupWidget->refreshData();
        }
    } else if (busCount == 0 && m_busVoltageGroupTabIndex != -1) {
        // 无母线且 Tab 存在 → 移除
        if (m_busVoltageGroupWidget) {
            m_tabWidget->removeTab(m_busVoltageGroupTabIndex);
            delete m_busVoltageGroupWidget;
            m_busVoltageGroupWidget = nullptr;
            m_busVoltageGroupTabIndex = -1;
        }
    }
}

void ConfigMainWindow::updateLineCurrentGroupTab()
{
    // 获取所有线路数量
    int lineCount = 0;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "线路") {
            lineCount++;
        }
    }

    if (lineCount > 0 && m_lineCurrentGroupTabIndex == -1) {
        // 存在线路且 Tab 未添加 → 添加
        m_lineCurrentGroupWidget = new LineCurrentGroupWidget(this);
        m_lineCurrentGroupTabIndex = m_tabWidget->addTab(m_lineCurrentGroupWidget, "线路电流组界面");
        // 可选：将新 Tab 放在一次元件配置之后（可与母线电压组并列）
        // int primaryIdx = m_tabWidget->indexOf(m_primaryComponentWidget);
        // m_tabWidget->tabBar()->moveTab(m_lineCurrentGroupTabIndex, primaryIdx + 1);
    } else if (lineCount > 0 && m_lineCurrentGroupTabIndex != -1) {
        // 存在线路且 Tab 已存在 → 刷新数据
        if (m_lineCurrentGroupWidget) {
            m_lineCurrentGroupWidget->refreshData();
        }
    } else if (lineCount == 0 && m_lineCurrentGroupTabIndex != -1) {
        // 无线路且 Tab 存在 → 移除
        if (m_lineCurrentGroupWidget) {
            m_tabWidget->removeTab(m_lineCurrentGroupTabIndex);
            delete m_lineCurrentGroupWidget;
            m_lineCurrentGroupWidget = nullptr;
            m_lineCurrentGroupTabIndex = -1;
        }
    }
}

void ConfigMainWindow::updateGeneratorProtectionTab()
{
    int generatorCount = 0;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "发电机") {
            generatorCount++;
        }
    }

    if (generatorCount > 0 && m_generatorProtectionTabIndex == -1) {
        m_generatorProtectionWidget = new GeneratorProtectionWidget(this);
        m_generatorProtectionTabIndex = m_tabWidget->addTab(m_generatorProtectionWidget, "发电机组界面");
    } else if (generatorCount > 0 && m_generatorProtectionTabIndex != -1) {
        if (m_generatorProtectionWidget) {
            m_generatorProtectionWidget->refreshData();
        }
    } else if (generatorCount == 0 && m_generatorProtectionTabIndex != -1) {
        if (m_generatorProtectionWidget) {
            m_tabWidget->removeTab(m_generatorProtectionTabIndex);
            delete m_generatorProtectionWidget;
            m_generatorProtectionWidget = nullptr;
            m_generatorProtectionTabIndex = -1;
        }
    }
}
void ConfigMainWindow::updateExciterProtectionTab()
{
    int exciterCount = 0;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "励磁机") {
            exciterCount++;
        }
    }

    if (exciterCount > 0 && m_exciterProtectionTabIndex == -1) {
        m_exciterProtectionWidget = new ExciterProtectionWidget(this);
        m_exciterProtectionTabIndex = m_tabWidget->addTab(m_exciterProtectionWidget, "励磁机保护界面");
    } else if (exciterCount > 0 && m_exciterProtectionTabIndex != -1) {
        if (m_exciterProtectionWidget) {
            m_exciterProtectionWidget->refreshData();
        }
    } else if (exciterCount == 0 && m_exciterProtectionTabIndex != -1) {
        if (m_exciterProtectionWidget) {
            m_tabWidget->removeTab(m_exciterProtectionTabIndex);
            delete m_exciterProtectionWidget;
            m_exciterProtectionWidget = nullptr;
            m_exciterProtectionTabIndex = -1;
        }
    }
}
void ConfigMainWindow::updateTransformerProtectionTab()
{
    // 统计变压器数量
    int transformerCount = 0;
    QList<QVariantMap> allComponents = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &comp : allComponents) {
        if (comp["type"].toString() == "变压器") {
            transformerCount++;
        }
    }

    if (transformerCount > 0 && m_transformerProtectionTabIndex == -1) {
        // 添加标签页
        m_transformerProtectionWidget = new TransformerProtectionWidget(this);
        m_transformerProtectionTabIndex = m_tabWidget->addTab(m_transformerProtectionWidget, "变压器保护界面");
    } else if (transformerCount > 0 && m_transformerProtectionTabIndex != -1) {
        // 刷新数据
        if (m_transformerProtectionWidget) {
            m_transformerProtectionWidget->refreshData();
        }
    } else if (transformerCount == 0 && m_transformerProtectionTabIndex != -1) {
        // 移除标签页
        if (m_transformerProtectionWidget) {
            m_tabWidget->removeTab(m_transformerProtectionTabIndex);
            delete m_transformerProtectionWidget;
            m_transformerProtectionWidget = nullptr;
            m_transformerProtectionTabIndex = -1;
        }
    }
}
void ConfigMainWindow::onPrimaryComponentDataChanged()
{
    updateBusVoltageGroupTab();
    updateLineCurrentGroupTab();
    updateGeneratorProtectionTab();
    updateExciterProtectionTab();
    updateTransformerProtectionTab();
}

void ConfigMainWindow::refreshAllFixedWidgets()
{
    // 刷新所有固定Tab的数据（直接调用刷新方法）
    if (m_systemConfigWidget) {
        m_systemConfigWidget->loadCurrentConfig();
    }
    if (m_networkConfigWidget) {
        m_networkConfigWidget->refreshAllConfigs();
    }
    if (m_voltageAnalogWidget) {
        m_voltageAnalogWidget->loadChannelsFromModuleConfig();
        m_voltageAnalogWidget->loadConfigs();
    }
    if (m_currentAnalogWidget) {
        m_currentAnalogWidget->loadChannelsFromModuleConfig();
        m_currentAnalogWidget->loadConfigs();
    }
    if (m_digitalChannelWidget) {
        m_digitalChannelWidget->loadChannelsFromModuleConfig();
        m_digitalChannelWidget->loadConfigs();
    }
    if (m_primaryComponentWidget) {
        m_primaryComponentWidget->loadComponents();
    }
}

void ConfigMainWindow::onConfigRolledBack()
{
    qDebug() << "Config rolled back, refreshing all tabs...";

    // 重置所有动态Tab索引，强制重新检测
    m_busVoltageGroupTabIndex = -1;
    m_lineCurrentGroupTabIndex = -1;
    m_generatorProtectionTabIndex = -1;
    m_exciterProtectionTabIndex = -1;
    m_transformerProtectionTabIndex = -1;

    // 移除所有动态Tab（从后往前删避免索引偏移）
    auto removeWidget = [&](QWidget*& w) {
        if (w) {
            int idx = m_tabWidget->indexOf(w);
            if (idx >= 0) m_tabWidget->removeTab(idx);
            delete w;
            w = nullptr;
        }
    };
    removeWidget(reinterpret_cast<QWidget*&>(m_transformerProtectionWidget));
    removeWidget(reinterpret_cast<QWidget*&>(m_exciterProtectionWidget));
    removeWidget(reinterpret_cast<QWidget*&>(m_generatorProtectionWidget));
    removeWidget(reinterpret_cast<QWidget*&>(m_lineCurrentGroupWidget));
    removeWidget(reinterpret_cast<QWidget*&>(m_busVoltageGroupWidget));

    // 刷新固定Tab的数据
    refreshAllFixedWidgets();

    // 重新检测并创建动态Tab
    onPrimaryComponentDataChanged();

    qDebug() << "All tabs refreshed after rollback.";
}
