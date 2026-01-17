#include "DrawDefinition.h"
#include "mainwindow.h"
#include <QApplication>
#include <QString>
#include <QDebug>
#include <QMessageBox>
#include <QTranslator>
#include <QSettings>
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
    QApplication a(argc, argv);
    QFont f("Arial",10);
    a.setFont(f);

    g_LastOpenPath =".";
    LoadLastOpenPath();
    g_SoftSetting.LoadSetting();

    // 初始化数据库
    if (!DatabaseManager::instance()->initialize()) {
        qDebug() << "Failed to initialize database!";
        QMessageBox::critical(nullptr, "错误", "数据库初始化失败，某些功能可能无法使用！");

    } else {
        qDebug() << "Database initialized successfully";
    }

    QTranslator translator;
    if(g_SoftSetting.m_Language == SoftSetting::Chinese)
    {
        translator.load("zh_CN.qm");
        a.installTranslator(&translator);
    }
    else
    {
        translator.load("zh_EN.qm");
        a.installTranslator(&translator);
    }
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

    return a.exec();
}
