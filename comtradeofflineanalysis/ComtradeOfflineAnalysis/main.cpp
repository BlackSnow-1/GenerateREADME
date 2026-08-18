#include "DrawDefinition.h"
#include "mainwindow.h"
#include <QApplication>
#include <QString>
#include <QDebug>
#include <QMessageBox>
#include <QTranslator>
#include <QSettings>
#include <QProcessEnvironment>
#include <QDir>
#include "Database/databasemanager.h"

QString g_LastOpenPath;
void LoadLastOpenPath()
{
    QSettings settings("LastOpenPath.ini",QSettings::IniFormat);
    settings.beginGroup("LastOpen");
    QByteArray byt = settings.value("LastOpenPath").toByteArray();
    g_LastOpenPath =  QString::fromLocal8Bit(byt);
    settings.endGroup();
}
void SaveLastOpenPath()
{
    QSettings settings("LastOpenPath.ini",QSettings::IniFormat);
    settings.beginGroup("LastOpen");
    QByteArray byt = g_LastOpenPath.toLocal8Bit();
    settings.setValue("LastOpenPath",byt);
    g_LastOpenPath = QString::fromLocal8Bit(byt);
    settings.endGroup();
}
int main(int argc, char *argv[])
{
    // 设置Qt输入法模块和插件路径，支持中文输入
    // qputenv("QT_IM_MODULE", QByteArray("fcitx"));
    // qputenv("QT_QPA_PLATFORM_PLUGIN_PATH",
    //         QFileInfo(argv[0]).absoluteDir().absoluteFilePath("platforminputcontexts").toLocal8Bit());

    QApplication a(argc, argv);
    // 设置全局图标
    QIcon icon{":/FaultRecorderSystem/res/FaultRecorderSystemIcons/FaultRecorderSystem.ico"};
    if (icon.isNull()) {
        qDebug() << "错误：未能找到或加载图标文件 ':/FaultRecorderSystem/res/FaultRecorderSystemIcons/FaultRecorderSystem.ico'";
        return 0;
    }
    QApplication::setWindowIcon(icon);


    // 设置字体
    const QFont f("Arial",10);
    QApplication::setFont(f);

    g_LastOpenPath =".";
    LoadLastOpenPath();
    g_SoftSetting.LoadSetting();

    // 初始化数据库
    if (!DatabaseManager::instance()->initialize()) {
        qDebug() << "Failed to initialize database!";
        QMessageBox::critical(nullptr, "错误", "数据库初始化失败，某些功能可能无法使用！");

    } else {
        qDebug() << "Database initialized successfully";
        // 创建Kafka通道配置表
        if (!DatabaseManager::instance()->createCurrentModuleChannelConfigTable()) {
            qDebug() << "Failed to create current module channel config table!";
            QMessageBox::warning(nullptr, "警告", "Kafka通道配置表创建失败，相关功能可能无法使用！");
        } else {
            qDebug() << "Current module channel config table created successfully";
        }
        if (!DatabaseManager::instance()->createVoltageModuleChannelConfigTable()) {
            qDebug() << "Failed to create voltage module channel config table!";
            QMessageBox::warning(nullptr, "警告", "Kafka电压通道配置表创建失败，相关功能可能无法使用！");
        } else {
            qDebug() << "Voltage module channel config table created successfully";
        }

        if (!DatabaseManager::instance()->createDigitalModuleChannelConfigTable()) {
            qDebug() << "Failed to create digital module channel config table!";
            QMessageBox::warning(nullptr, "警告", "Kafka开关量通道配置表创建失败，相关功能可能无法使用！");
        } else {
            qDebug() << "Digital module channel config table created successfully";
        }
        // 创建电压模拟量通道配置表
        if (!DatabaseManager::instance()->createVoltageAnalogChannelConfigTable()) {
            qDebug() << "Failed to create voltage analog channel config table!";
            QMessageBox::warning(nullptr, "警告", "电压模拟量通道配置表创建失败，相关功能可能无法使用！");
        } else {
            qDebug() << "Voltage analog channel config table created successfully";

            // 同步通道数据
            DatabaseManager::instance()->syncVoltageAnalogChannelsFromModuleConfig();
        }
        // 创建电流模拟量通道配置表
        if (!DatabaseManager::instance()->createCurrentAnalogChannelConfigTable()) {
            qDebug() << "Failed to create current analog channel config table!";
            QMessageBox::warning(nullptr, "警告", "电流模拟量通道配置表创建失败，相关功能可能无法使用！");
        } else {
            qDebug() << "Current analog channel config table created successfully";

            // 同步通道数据
            DatabaseManager::instance()->syncCurrentAnalogChannelsFromModuleConfig();
        }

        // 创建开关量通道配置表
        if (!DatabaseManager::instance()->createDigitalChannelConfigTable()) {
            qDebug() << "Failed to create digital channel config table!";
            QMessageBox::warning(nullptr, "警告", "开关量通道配置表创建失败，相关功能可能无法使用！");
        } else {
            qDebug() << "Digital channel config table created successfully";

            // 同步通道数据
            DatabaseManager::instance()->syncDigitalChannelsFromModuleConfig();
        }
    }

    // 打印当前路径信息，方便排查文件找不到的问题
    qDebug() << "================ 路径信息 ================";
    qDebug() << "当前工作目录 (Current Path):" << QDir::currentPath();
    qDebug() << "程序所在目录 (App Dir):     " << QCoreApplication::applicationDirPath();
    qDebug() << "==========================================";

    QTranslator translator;
    if (g_SoftSetting.m_Language == SoftSetting::Chinese)
    {
        // 尝试加载中文语言包
        if (translator.load("zh_CN.qm")) {
            qDebug() << "成功加载中文语言包 (zh_CN.qm)";
        } else {
            qWarning() << "警告: 无法加载中文语言包 (zh_CN.qm)！请检查文件是否存在或路径是否正确。";
        }
        QApplication::installTranslator(&translator);
    }
    else
    {
        // 尝试加载英文语言包
        if (translator.load("zh_EN.qm")) {
            qDebug() << "成功加载英文语言包 (zh_EN.qm)";
        } else {
            qWarning() << "警告: 无法加载英文语言包 (zh_EN.qm)！请检查文件是否存在或路径是否正确。";
        }
        QApplication::installTranslator(&translator);
    }


    // 主界面
    MainWindow w;
    w.show();

    if(argc >0)
    {
        for(int i = 0;i<argc;i++)
        {
            QString str = QString::fromLocal8Bit(argv[i]);
            if(str.contains(".cfg",Qt::CaseInsensitive))
            {
                 QString strFilename = str.left(str.size()-4);
                 w.SetMdiArea(strFilename);
            }
        }
    }

    return QApplication::exec();
}
