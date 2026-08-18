#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "globaldefinition.h"
#include "DrawDefinition.h"
#include <QList>
#include <QMdiSubWindow>
#include <QMap>
#include <QFile>
#include <QThread>
#include <QProcess>
#include <QMenuBar>
#include <QAction>
#include "ConfigWidgets/configmainwindow.h"
#include "ConfigWidgets/createbackupdialog.h"
#include "ConfigWidgets/versionmanagerdialog.h"
#include "ConfigWidgets/backupsettingsdialog.h"

// 前向声明，避免循环依赖
class RealTimeMonitor;

#define     _read_success   0
#define     _err_nofile     1
#define     _err_lostline   2
#define     _err_badAnline  3
#define     _err_badDnline  4
#define     _err_badLineFreq    5
#define     _err_badfrenum      6
#define     _err_badtime        7
#define     _err_baddatatype    8
#define     _err_badbinary      9
#define     _err_exit           10

using namespace std;

struct errunit{
    int rt;
    string errstr;
    errunit():rt(0),errstr("successed") {}
    errunit(int rt1,string str):rt(rt1),errstr(str) {}
};

class ReadFileThread:public QThread
{
    Q_OBJECT
public:
    ReadFileThread(ComtradeData *pComtradeData,const QString &datapath);
    int m_State;
    void run();
    ComtradeData *m_pInfo;
    QString m_strPath;
private:
    struct errunit ReadDatANSI(ComtradeData *pComtradeData,const QString &path);
    struct errunit ReadDatBinary(ComtradeData *pComtradeData,const QString &path);
    struct errunit ReadDat(ComtradeData *pComtradeData,const QString &datapath);
    struct errunit ReadComtradeFile(ComtradeData *pComtradeData,QString cfgpath,QString datapath);
    void ExportChannelDataToFile(ComtradeData *pComtradeData, int channelIndex, const QString &outputPath);

public slots:
    void slotStopRead();
signals:
    void progress(int);
};

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void keyPressEvent(QKeyEvent *e);
    void closeEvent(QCloseEvent *e);
    int SetMdiArea(const  QString &strFileName); // 0失败 1已存在 2新建
    void openExternalFile(const QString &strFileName);   // 新增：供外部调用打开录波文件并更新最近文件列表

private:
    Ui::MainWindow *ui;
    QStringList m_LastOpenList;
    QTabWidget *m_tabWidget;
    QMdiArea *m_waveMdiArea;
    ConfigMainWindow *m_configWindow;
    QMdiSubWindow *m_configSubWindow;
    RealTimeMonitor *m_realTimeMonitor;

    void setupUI();
    void SetMenu();
    void SaveRecentFiles();
    void LoadRecentFiles();
    bool CheckComtradeFile(ComtradeData *pComtradeData,QString cfgpath,QString datapath);
    struct errunit ReadCFG(ComtradeData *pComtradeData,const QString &path);

public slots:
    void slotOpenFile();
    void slotCloseFile(QString &strFileName);
    void slotOpenLast();
    void slotAbout();
    void slotOptions();
    void slotESC();
    void onTabChanged(int index);
    // 配置管理菜单
    void onCreateBackup();
    void onOpenVersionManager();
    void onBackupSettings();
private slots:
    void on_mdiArea_subWindowActivated(QMdiSubWindow *arg1);
signals:
    void process(int);
};

#endif // MAINWINDOW_H
