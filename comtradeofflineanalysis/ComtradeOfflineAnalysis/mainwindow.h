#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "globaldefinition.h"
#include "DrawDefinition.h"
//#include "readcomtrade.h"
#include <QList>
#include<QMdiSubWindow>
#include <QMap>
#include <QFile>
#include <QThread>
#include <QProcess>
#include "ConfigWidgets/configmainwindow.h"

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
    errunit():rt(0),errstr("successed")
    {

    }
    errunit(int rt1,string str):rt(rt1),errstr(str)
    {

    }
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
//    struct errunit ReadCFG(ComtradeData *pComtradeData,const QString &path);
    struct errunit ReadDatANSI(ComtradeData *pComtradeData,const QString &path);
    struct errunit ReadDatBinary(ComtradeData *pComtradeData,const QString &path);
    struct errunit ReadDat(ComtradeData *pComtradeData,const QString &datapath);
    struct errunit ReadComtradeFile(ComtradeData *pComtradeData,QString cfgpath,QString datapath);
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
    
    int SetMdiArea(QString &strFileName);//0failed  1 open exist  2 new


private:
    Ui::MainWindow *ui;
    QStringList m_LastOpenList;
    
    // 添加标签页控件
    QTabWidget *m_tabWidget;
    QMdiArea *m_waveMdiArea;    // 波形显示区域
    ConfigMainWindow *m_configWindow;  // 配置窗口
    


    // 配置相关的成员变量
    QAction *m_actionConfig = nullptr;         // 配置菜单动作

    QMdiSubWindow *m_configSubWindow = nullptr; // MDI子窗口
    
    void setupUI();
    void SetMenu();
    void setupConfigMenu();
    void SaveRecentFiles();
    void LoadRecentFiles();
    bool CheckComtradeFile(ComtradeData *pComtradeData,QString cfgpath,QString datapath);
    struct errunit ReadCFG(ComtradeData *pComtradeData,const QString &path);//读取CFG


public slots:
    void slotOpenFile();
    void slotCloseFile(QString &strFileName);
    void slotOpenLast();
    void slotAbout();
    void slotOptions();
    void slotESC();
    void onConfigActionTriggered();  // 配置菜单槽函数
    void onTabChanged(int index);
private slots:
    void on_mdiArea_subWindowActivated(QMdiSubWindow *arg1);
signals:
    void process(int);
};

#endif // MAINWINDOW_H
