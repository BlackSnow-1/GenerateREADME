#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "filewindow.h"
#include <QFileDialog>
#include <QMdiSubWindow>
#include <QDebug>
#include <QSettings>
#include "Dialog/aboutdialog.h"
#include "Dialog/softsettingdlg.h"
#include "globaldefinition.h"
#include <string.h>
#include <QString>
#include <QVector>
#include <QFile>
#include <QTextCodec>
#include <QDataStream>
#include <QFileInfo>
#include <QMessageBox>
#include "Dialog/myprogessbardlg.h"
#include "Database/databasemanager.h"
#include "ConfigWidgets/configmainwindow.h"
QList<ComtradeInfo> gFileList;
void LoadLastOpenPath();
void SaveLastOpenPath();
extern QString g_LastOpenPath;
MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
  m_configWindow(nullptr),
  m_configSubWindow(nullptr)
{
    ui->setupUi(this);
    setupUI();


    connect(ui->actionAbout, SIGNAL(triggered()), this, SLOT(slotAbout()));


//    ui->mdiArea->setTabShape(QTabWidget::Rounded);   // 设置table标签样式
//    ui->mdiArea->setTabsClosable(true);              // 设置table标签没有关闭按钮图标
//    ui->mdiArea->setViewMode(QMdiArea::TabbedView);  // 设置table模式
//    ui->mdiArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
//    ui->mdiArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
//    ui->mdiArea->setBackground(Qt::NoBrush);
//    ui->mdiArea->setStyleSheet("QMdiArea{border-image: url(./image/bkgnd.png);}");

////    if (!DatabaseManager::instance()->isInitialized()) {
////        if (!DatabaseManager::instance()->initialize()) {
////            qDebug() << "Failed to initialize database";
////            QMessageBox::warning(this, "警告", "数据库初始化失败，配置功能可能无法使用");
////        }
////    }

//    QSettings settings("lastOpen.ini",QSettings::IniFormat);
//    settings.beginGroup("SoftSet");
//    m_LastOpenList = settings.allKeys();
//    settings.endGroup();
//    SetMenu();
//    setupConfigMenu();
//    connect(ui->actionAbout,SIGNAL(triggered()),this,SLOT(slotAbout()));
}
void MainWindow::setupUI()
{
    // 设置窗口属性
    setFocusPolicy(Qt::NoFocus);
    showMaximized();

    // 创建主布局
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 创建选项卡控件
    m_tabWidget = new QTabWidget(centralWidget);
    m_tabWidget->setTabPosition(QTabWidget::North);
    m_tabWidget->setTabShape(QTabWidget::Rounded);

    // 创建波形显示页面（使用QMdiArea）
    QWidget *waveTab = new QWidget();
    QVBoxLayout *waveLayout = new QVBoxLayout(waveTab);
    waveLayout->setContentsMargins(0, 0, 0, 0);
    waveLayout->setSpacing(0);

    m_waveMdiArea = new QMdiArea(waveTab);
    m_waveMdiArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_waveMdiArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_waveMdiArea->setViewMode(QMdiArea::TabbedView);
    m_waveMdiArea->setTabShape(QTabWidget::Rounded);
    m_waveMdiArea->setTabsClosable(true);
    m_waveMdiArea->setBackground(Qt::NoBrush);
    m_waveMdiArea->setStyleSheet("QMdiArea{border-image: url(./image/bkgnd.png);}");

    waveLayout->addWidget(m_waveMdiArea);
    m_tabWidget->addTab(waveTab, QIcon(":/res/Icon/Wave.ico"), "波形显示");

    // 创建配置页面
    m_configWindow = new ConfigMainWindow(centralWidget);
    m_tabWidget->addTab(m_configWindow, QIcon(":/res/Icon/Setting.ico"), "参数配置");

    // 连接选项卡切换信号
    connect(m_tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);

    // 添加到主布局
    mainLayout->addWidget(m_tabWidget);

    // 设置中心部件
    setCentralWidget(centralWidget);

    // 设置菜单（原逻辑）
    QSettings settings("lastOpen.ini",QSettings::IniFormat);
    settings.beginGroup("SoftSet");
    m_LastOpenList = settings.allKeys();
    settings.endGroup();
    SetMenu();
}
void MainWindow::onTabChanged(int index)
{
    qDebug() << "切换到标签页:" << index;

    if (index == 0) {
        // 切换到波形显示页面
        qDebug() << "显示波形页面";
    } else if (index == 1) {
        // 切换到配置页面
        qDebug() << "显示配置页面";
    }
}
MainWindow::~MainWindow()
{
    delete ui;
}
void MainWindow::closeEvent(QCloseEvent *e)
{
    if(Messagebox(tr("comtrade analysis"),tr("Quit?")))
    {
        e->accept();
    }
    else
        e->ignore();  //忽略退出信号，程序继续运行
}
void getline(QFile &file,QStringList &data,bool split=true);
void getline(QFile &file,QStringList &data,bool split)
{
    char tmpData[1024];
    qint64 len = file.readLine(tmpData,1024);
//    qDebug()<<tmpData;
    QTextCodec *codec = QTextCodec::codecForName("GBK");
    QString str = codec->toUnicode(tmpData);
    str.replace("\n","\0");
    if(split)
       data =str.split(QString(","));
    else
       data<<str;
}
bool isFileExists_fopen(QString name)
{
    QFileInfo info(name);
    if (info.isFile())
    {
        return true;
    } else
    {
        return false;
    }
}

void MainWindow::SetMenu()
{
    ui->menuFile_F->clear();
    QAction *pAction = new QAction(QIcon(QPixmap(":res/Icon/Open.ico")),tr("Open File"));
    ui->menuFile_F->addAction(pAction);
    connect(pAction,SIGNAL(triggered()),this,SLOT(slotOpenFile()));

    ui->menuFile_F->addSeparator();

    for(int i = m_LastOpenList.size()-1;i>=0;i--)
    {
        QAction *pA = new QAction(QIcon(QPixmap(":res/Icon/File.ico")),m_LastOpenList[i]);
        pA->setObjectName(m_LastOpenList[i]);
        connect(pA,SIGNAL(triggered()),this,SLOT(slotOpenLast()));
        ui->menuFile_F->addAction(pA);
    }
    if(m_LastOpenList.size() !=0)
        ui->menuFile_F->addSeparator();
    QAction *pSet = new QAction(QIcon(QPixmap(":res/Icon/Setting.ico")),tr("Options"));
    connect(pSet,SIGNAL(triggered()),this,SLOT(slotOptions()));
    QAction *pESC = new QAction(QIcon(QPixmap(":res/Icon/Exit.ico")),tr("Exit"));
    connect(pESC,SIGNAL(triggered()),this,SLOT(slotESC()));
    ui->menuFile_F->addAction(pSet);
    ui->menuFile_F->addAction(pESC);
}
void MainWindow::setupConfigMenu()
{
    // 创建配置菜单
    QMenu *configMenu = menuBar()->addMenu(tr("配置(&C)"));

    m_actionConfig = new QAction(QIcon(":/res/Icon/Setting.ico"), tr("参数配置"), this);
    m_actionConfig->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_P));
    connect(m_actionConfig, &QAction::triggered, this, &MainWindow::onConfigActionTriggered);
    configMenu->addAction(m_actionConfig);
}
void MainWindow::onConfigActionTriggered()
{
    qDebug() << "=== Config menu clicked ===";
    qDebug() << "m_configWindow:" << m_configWindow;
    qDebug() << "m_configSubWindow:" << m_configSubWindow;
    
    // 如果配置窗口已存在，则激活
    if (m_configWindow) {
        qDebug() << "Config window already exists";
        if (m_configSubWindow) {
            qDebug() << "Activating existing subwindow";
            ui->mdiArea->setActiveSubWindow(m_configSubWindow);
        }
        return;
    }
    
    qDebug() << "Creating new ConfigMainWindow...";
    
    try {
        // 创建配置窗口
        m_configWindow = new ConfigMainWindow(this);  // 添加父窗口
        qDebug() << "ConfigMainWindow created";
        
        // 添加到 MDI 区域
        m_configSubWindow = ui->mdiArea->addSubWindow(m_configWindow);
        if (!m_configSubWindow) {
            qDebug() << "Failed to create subwindow!";
            delete m_configWindow;
            m_configWindow = nullptr;
            return;
        }
        
        qDebug() << "Subwindow added to MDI area";
        
        // 设置窗口属性
        m_configSubWindow->setWindowTitle(tr("故障录波参数配置"));
        m_configSubWindow->setAttribute(Qt::WA_DeleteOnClose);
        m_configSubWindow->resize(800, 600);
        
        // 显示窗口前先设置一些标志
        m_configWindow->setAttribute(Qt::WA_DeleteOnClose, false);
        
        qDebug() << "About to show config window...";
        m_configSubWindow->show();
        qDebug() << "Config window shown";
        
        // 窗口关闭时清理
        connect(m_configSubWindow, &QMdiSubWindow::destroyed, this, [this]() {
            qDebug() << "Config subwindow destroyed";
            m_configWindow = nullptr;
            m_configSubWindow = nullptr;
        });
        
        qDebug() << "=== Config window setup complete ===";
    } 
    catch (const std::exception& e) {
        qDebug() << "Exception creating config window:" << e.what();
        QMessageBox::critical(this, "错误", QString("创建配置窗口时出错: %1").arg(e.what()));
    } 
    catch (...) {
        qDebug() << "Unknown exception creating config window";
        QMessageBox::critical(this, "错误", "创建配置窗口时出现未知错误");
    }
}/*
void MainWindow::onConfigActionTriggered()
{
    qDebug() << "=== Config menu clicked ===";
    qDebug() << "m_configWindow:" << m_configWindow;
    qDebug() << "m_configSubWindow:" << m_configSubWindow;

    // 如果配置窗口已存在，则激活
    if (m_configWindow) {
        qDebug() << "Config window already exists";
        if (m_configSubWindow) {
            qDebug() << "Activating existing subwindow";
            ui->mdiArea->setActiveSubWindow(m_configSubWindow);
        }
        return;
    }

    qDebug() << "Creating new ConfigMainWindow...";

    try {
        // 创建配置窗口
        m_configWindow = new ConfigMainWindow();
        qDebug() << "ConfigMainWindow created";

        m_configSubWindow = ui->mdiArea->addSubWindow(m_configWindow);
        qDebug() << "Subwindow added to MDI area";

        m_configSubWindow->setWindowTitle(tr("故障录波参数配置"));
        m_configSubWindow->setWindowIcon(QIcon(":/res/Icon/Setting.ico"));
        m_configSubWindow->setAttribute(Qt::WA_DeleteOnClose, false);
        m_configSubWindow->resize(800, 600);
        m_configSubWindow->show();

        qDebug() << "Config window shown";

        // 窗口关闭时清理
        connect(m_configSubWindow, &QMdiSubWindow::destroyed, this, [this]() {
            qDebug() << "Config subwindow destroyed";
            m_configWindow = nullptr;
            m_configSubWindow = nullptr;
        });

        qDebug() << "=== Config window setup complete ===";
    } catch (const std::exception& e) {
        qDebug() << "Exception creating config window:" << e.what();
        QMessageBox::critical(this, "错误", QString("创建配置窗口时出错: %1").arg(e.what()));
    } catch (...) {
        qDebug() << "Unknown exception creating config window";
        QMessageBox::critical(this, "错误", "创建配置窗口时出现未知错误");
    }
}*/
/*
void MainWindow::onConfigActionTriggered()
{
    // 如果配置窗口已存在，则激活
    if (m_configWindow) {
        if (m_configSubWindow) {
            ui->mdiArea->setActiveSubWindow(m_configSubWindow);
        }
        return;
    }

    // 创建配置窗口
    m_configWindow = new ConfigMainWindow();
    m_configSubWindow = ui->mdiArea->addSubWindow(m_configWindow);
    m_configSubWindow->setWindowTitle(tr("故障录波参数配置"));
    m_configSubWindow->setWindowIcon(QIcon(":/res/Icon/Setting.ico"));
    m_configSubWindow->setAttribute(Qt::WA_DeleteOnClose, false);
    m_configSubWindow->resize(1000, 700);
    m_configSubWindow->show();

    // 窗口关闭时清理
    connect(m_configSubWindow, &QMdiSubWindow::destroyed, this, [this]() {
        m_configWindow = nullptr;
        m_configSubWindow = nullptr;
    });
}*/
void MainWindow::slotOpenLast()
{
    QObject *pSender = sender();
    QString strPath = pSender->objectName();
    QFileInfo fileInfo(strPath);
    QString absolutePath = fileInfo.absoluteFilePath();

    qDebug() << "slotOpenLast - Original path:" << strPath;
    qDebug() << "slotOpenLast - Absolute path:" << absolutePath;

    QString strFilename = absolutePath.left(absolutePath.size()-4);
    QString str = strPath.left(strPath.size()-4);
    SetMdiArea(str);
}
void MainWindow::slotOptions()
{
    SoftSettingDlg dlg;
    dlg.exec();
}
void MainWindow::slotESC()
{
    if(Messagebox(tr("comtrade analysis"),tr("Quit?")))
    {
        MainWindow::close();
    }
}
#include"Dialog/hadlg.h"
void MainWindow::slotOpenFile()
{
    QString path=QFileDialog::getOpenFileName(this,tr("Select cfg"),g_LastOpenPath,"*.cfg");
    if(path.isEmpty())
        return;
    QString strFilename = path.left(path.size()-4);
    int index = path.lastIndexOf(QRegExp("/"));
    if(index == -1)
        index = path.lastIndexOf(QRegExp("\\"));
    if(index != -1)
    {
        g_LastOpenPath =  path.left(index);
        SaveLastOpenPath();
    }

//    qDebug()<<strFilename;
    SetMdiArea(strFilename);
    QFileInfo newFileInfo(path);
    QString newAbsolutePath = newFileInfo.absoluteFilePath();

    for(int i = 0; i < m_LastOpenList.size(); i++)
    {
        QFileInfo existingInfo(m_LastOpenList[i]);
        if(existingInfo.absoluteFilePath().compare(newAbsolutePath) == 0)
            return;
    }
     m_LastOpenList.push_back(path);
    if(m_LastOpenList.size()>7)
        m_LastOpenList.pop_front();
    QSettings settings("lastOpen.ini",QSettings::IniFormat);
    settings.clear();
    settings.beginGroup("SoftSet");
    for(int i = 0;i<m_LastOpenList.size();i++)
    {
        settings.setValue(m_LastOpenList[i],0);
    }
    settings.endGroup();
    SetMenu();

}

void MainWindow::keyPressEvent(QKeyEvent *e)
{
    int a = 0;
    int b = 1;
    int c = a+b;
}
int MainWindow::SetMdiArea(QString &strFileName)
{
    // 确保切换到波形页面
    m_tabWidget->setCurrentIndex(0);

    // 使用 m_waveMdiArea 替代 ui->mdiArea
    QStringList deleteList;
    for(int i = 0;i<gFileList.size();i++)
    {
        bool del = true;
        foreach (QMdiSubWindow *window, m_waveMdiArea->subWindowList())
        {
            FileWindow *mdiChild = qobject_cast<FileWindow *>(window->widget());
            if(mdiChild->m_strFileName.compare(gFileList[i].m_FileName) == 0)
                del = false;
        }
        if(del)
            deleteList.push_back(gFileList[i].m_FileName);
    }

    for(int i = 0;i<deleteList.size();i++)
    {
        for(int j = 0;j<gFileList.size();j++)
        {
            if(gFileList[j].m_FileName.compare(deleteList[i]) == 0)
            {
                gFileList[j].FreeData();
                gFileList.removeAt(j);
                break;
            }
        }
    }
    deleteList.clear();

    bool bNew= true;
    foreach (QMdiSubWindow *window, m_waveMdiArea->subWindowList())
    {
        FileWindow *mdiChild = qobject_cast<FileWindow *>(window->widget());
        if(mdiChild->m_strFileName.compare(strFileName) == 0)
        {
            bNew = false;
            m_waveMdiArea->setActiveSubWindow(window);
            break;
        }
    }

    if(bNew)
    {
        ComtradeInfo tmp;
        gFileList.push_back(tmp);
        QList<ComtradeInfo>::iterator iter = gFileList.end()-1;
        QString cfg = strFileName +".cfg";
        QString dat = strFileName +".dat";

        bool brt = CheckComtradeFile(&iter->m_Data,cfg,dat);
        if(!brt)
        {
            QMessageBox::warning(this,tr("Read Comtrade File"),tr("Read Comtrade File failed!"));
            iter->FreeData();
            gFileList.removeAt(gFileList.size()-1);
            return 0;
        }
        //先读取CFG
        errunit rt = ReadCFG(&iter->m_Data,cfg);
        if(rt.rt != 0)
        {
            qDebug()<<rt.errstr.c_str();
            QMessageBox::warning(this,tr("Read Comtrade File"),tr("Read Comtrade File failed!Read *.cfg failed!"));
            iter->FreeData();
            gFileList.removeAt(gFileList.size()-1);
            return 0;
        }
        //判断读取点数如果大于32万点则显示进度条对话框。如果不大于三十二万点则一直等待
        ReadFileThread *pReadThread = new ReadFileThread(&iter->m_Data,dat);
        pReadThread->start();
        if(iter->m_Data.m_nTotalSection>320000)
        {
            MyProgessBarDlg dlg(dat);
            connect(&dlg,SIGNAL(stopRead()),pReadThread,SLOT(slotStopRead()));
            connect(pReadThread,SIGNAL(progress(int)),&dlg,SLOT(slotBarVal(int)));
            if(QDialog::Rejected==dlg.exec())
            {
                QMessageBox::warning(this,tr("Read Comtrade File"),tr("Read Comtrade File failed!Read *.cfg failed!"));
                pReadThread->wait();
                iter->FreeData();
                gFileList.removeAt(gFileList.size()-1);
                return 0;
            }
        }
        else
        {
            while(pReadThread->m_State == 1)
            {
                QThread::usleep(1000);
            }
        }
        iter->m_FileName = strFileName;
        iter->GetWaveInfo();
        iter->SetPos();
        
        FileWindow *pFileWindow = new FileWindow(&*iter, m_waveMdiArea);
        m_waveMdiArea->addSubWindow(pFileWindow);
        pFileWindow->show();

        if(g_SoftSetting.m_AutoHideD)
            pFileWindow->slotHideDChn();
        return 2;
    }

    return 1;
}
//int MainWindow::SetMdiArea(QString &strFileName)
//{
//    QStringList deleteList;
//    for(int i = 0;i<gFileList.size();i++)
//    {
//        bool del = true;
//        foreach (QMdiSubWindow *window, ui->mdiArea->subWindowList())
//        {
//            FileWindow *mdiChild = qobject_cast<FileWindow *>(window->widget());
//            if(mdiChild && mdiChild->m_strFileName.compare(gFileList[i].m_FileName) == 0)
//                del = false;
//                break;
//        }
//        if(del)
//            deleteList.push_back(gFileList[i].m_FileName);
//    }
//    for(int i = 0;i<deleteList.size();i++)
//    {
//        for(int j = 0;j<gFileList.size();j++)
//        {
//            if(gFileList[j].m_FileName.compare(deleteList[i]) == 0)
//            {
//                gFileList[j].FreeData();
//                gFileList.removeAt(j);
//                break;
//            }
//        }
//    }
//    deleteList.clear();
//    bool bNew= true;
//    foreach (QMdiSubWindow *window, ui->mdiArea->subWindowList())
//    {
//        FileWindow *mdiChild = qobject_cast<FileWindow *>(window->widget());
//        if(mdiChild && mdiChild->m_strFileName.compare(strFileName) == 0)
//        {
//            bNew = false;
//            ui->mdiArea->setActiveSubWindow(window);
//            break;
//        }
//    }
//    if(bNew)
//    {
//        ComtradeInfo tmp;
//        gFileList.push_back(tmp);
//        QList<ComtradeInfo>::iterator iter = gFileList.end()-1;
//        QString cfg = strFileName +".cfg";
//        QString dat = strFileName +".dat";

////        errunit rt = ReadComtradeFile(&iter->m_Data,cfg,dat);
//        bool brt = CheckComtradeFile(&iter->m_Data,cfg,dat);
//        if(!brt)
//        {
//            QMessageBox::warning(this,tr("Read Comtrade File"),tr("Read Comtrade File failed!"));
//            iter->FreeData();
//            gFileList.removeAt(gFileList.size()-1);
//            return 0;
//        }
//        //先读取CFG
//        errunit rt = ReadCFG(&iter->m_Data,cfg);
//        if(rt.rt != 0)
//        {
//            qDebug()<<rt.errstr.c_str();
//            QMessageBox::warning(this,tr("Read Comtrade File"),tr("Read Comtrade File failed!Read *.cfg failed!"));
//            iter->FreeData();
//            gFileList.removeAt(gFileList.size()-1);
//            return 0;
//        }
//        //判断读取点数如果大于32万点则显示进度条对话框。如果不大于三十二万点则一直等待
//        ReadFileThread *pReadThread = new ReadFileThread(&iter->m_Data,dat);
//        pReadThread->start();
//        if(iter->m_Data.m_nTotalSection>320000)
//        {
//            MyProgessBarDlg dlg(dat);
//            connect(&dlg,SIGNAL(stopRead()),pReadThread,SLOT(slotStopRead()));
//            connect(pReadThread,SIGNAL(progress(int)),&dlg,SLOT(slotBarVal(int)));
//            if(QDialog::Rejected==dlg.exec())
//            {
//                QMessageBox::warning(this,tr("Read Comtrade File"),tr("Read Comtrade File failed!Read *.cfg failed!"));
//                pReadThread->wait();
//                iter->FreeData();
//                gFileList.removeAt(gFileList.size()-1);
//                return 0;
//            }
//        }
//        else
//        {
//            while(pReadThread->m_State == 1)
//            {
//                QThread::usleep(1000);
//            }
//        }
//        iter->m_FileName = strFileName;
//        iter->GetWaveInfo();
//        iter->SetPos();
//        FileWindow *pFileWindow = new FileWindow(&*iter,ui->mdiArea);
//        ui->mdiArea->addSubWindow(pFileWindow);
//        pFileWindow->show();
//        if(g_SoftSetting.m_AutoHideD)
//            pFileWindow->slotHideDChn();
//        return 2;
//    }
//    return 1;
//}
bool MainWindow::CheckComtradeFile(ComtradeData *pComtradeData,QString cfgpath,QString datapath)
{
    bool b1 = (pComtradeData == nullptr);
    bool b2 = (cfgpath == nullptr);
    bool b3 = (datapath == nullptr);
    bool b4 = !isFileExists_fopen(cfgpath);
    bool b5 = !isFileExists_fopen(datapath);
    if(pComtradeData == nullptr || cfgpath == nullptr || datapath == nullptr ||!isFileExists_fopen(cfgpath) || !isFileExists_fopen(datapath))
    {
        return  false;
    }
    return true;
}
void MainWindow::slotAbout()
{
    AboutDialog dlg;
    dlg.exec();
}
void MainWindow::slotCloseFile(QString &strFileName)
{

}
struct errunit MainWindow::ReadCFG(ComtradeData *pComtradeData,const QString &path)
{
    QFile file(path);
    if(!file.open(QIODevice::Text|QIODevice::ReadOnly))
    {
        return  errunit(_err_nofile,"File error Open *.cfg");
    }


    QStringList strData;
    strData.clear();

    //第一行
    getline(file,strData);

    if(strData.size() >=1)
        pComtradeData->m_Str1 = strData[0];//站编号
    if(strData.size() >=2)
        pComtradeData->m_str2 = strData[1];//站名称
    if(strData.size() >=3)
        pComtradeData->m_nRevyear = atoi(strData[2].toStdString().c_str());//标准修改年份
    //通道信息
    strData.clear();
    getline(file,strData);
    if(strData.size() != 3)
    {
        file.close();
        return errunit(_err_lostline,"bad channelline");
    }
    pComtradeData->m_nTotalChn = atoi(strData.at(0).toStdString().c_str());
    pComtradeData->m_nChnA = atoi(strData.at(1).toStdString().c_str());
    pComtradeData->m_nChnD = atoi(strData.at(2).toStdString().c_str());
    if(pComtradeData->m_nChnA+pComtradeData->m_nChnD != pComtradeData->m_nTotalChn)
    {
        file.close();
        return errunit(_err_lostline,"bad channelline");
    }

    for(int i = 0;i<pComtradeData->m_nChnA;i++)
    {
        strData.clear();
        getline(file,strData);
        int An =1;
        if(strData.size()>=1)
            An = atoi(strData.at(0).toStdString().c_str());
//        if(An != i+1)
//        {
//            file.close();
//            return errunit(_err_badAnline,"bad An channelline: bad ID");
//        }
        ChnDataA tmp;//只能实例插入队列，不能再该临时变量里处理指针
        pComtradeData->ChannelA.push_back(tmp);
        vector<ChnDataA>::iterator iter = pComtradeData->ChannelA.end()-1;
        iter->m_nAn = An;
        if(strData.size()>=2)
            iter->m_strChnName = strData.at(1);
        if(strData.size()>=3)
            iter->m_strChnPhase = strData.at(2);
        if(strData.size()>=4)
            iter->m_strChnccbm = strData.at(3);
        if(strData.size()>=5)
            iter->m_strUu = strData.at(4).toStdString().c_str();
        if(strData.size()>=6)
            iter->m_fA = atof(strData.at(5).toStdString().c_str());
        if(strData.size()>=7)
            iter->m_fB = atof(strData.at(6).toStdString().c_str());
        if(strData.size()>=8)
            iter->m_nSkew = atoi(strData.at(7).toStdString().c_str());
        if(strData.size()>=9)
            iter->m_nMin = atoi(strData.at(8).toStdString().c_str());
        if(strData.size()>=10)
            iter->m_nMax = atoi(strData.at(9).toStdString().c_str());
        if(strData.size()>=11)
            iter->m_fPrimary = atof(strData.at(10).toStdString().c_str());
        if(strData.size()>=12)
            iter->m_fSecondary = atof(strData.at(11).toStdString().c_str());
        if(strData.size()>=13)
        {
            if(strData.at(12).toStdString().c_str()[0] == 'p' || strData.at(12).toStdString().c_str()[0] == 'P')
            {
                iter->m_nPS = 0;
                iter->m_max = iter->m_fPrimary;
            }
            else
            {
                iter->m_nPS = 1;
                iter->m_max = iter->m_fSecondary;
            }
        }
    }
    for(int i= 0;i<pComtradeData->m_nChnD;i++)
    {
        strData.clear();
        getline(file,strData);
//        if(strData.size() != 5)
//        {
//            file.close();
//            return errunit(_err_badDnline,"bad dn channelline");
//        }
        int Dn = 1;
        if(strData.size()>=1)
           Dn = atoi(strData.at(0).toStdString().c_str());
//        if(Dn != i+1)
//        {
//            file.close();
//            return errunit(_err_badDnline,"bad Dn channelline ID");
//        }
        ChnDataD tmp;
        pComtradeData->ChannelD.push_back(tmp);
        vector<ChnDataD>::iterator iter = pComtradeData->ChannelD.end() -1;
        iter->m_nDn = Dn;
        if(strData.size()>=2)
            iter->m_strChnName = strData.at(1);
        if(strData.size()>=3)
            iter->m_strChnPhase = strData.at(2);
        if(strData.size()>=4)
            iter->m_strChnccbm = strData.at(3);
        if(strData.size()>=5)
            iter->m_nState = atoi(strData.at(4).toStdString().c_str());
    }
    //线路频率
    strData.clear();
    getline(file,strData);
    if(strData.size() != 1)
    {
        file.close();
        return errunit(_err_badLineFreq,"bad LineFreq");
    }
    pComtradeData->m_nLineFreq = atof(strData.at(0).toStdString().c_str());
    //频率数量
    strData.clear();
    getline(file,strData);
    if(strData.size() != 1)
    {
        file.close();
        return errunit(_err_badfrenum,"bad frenum");
    }
    pComtradeData->m_nFreqNum = atoi(strData.at(0).toStdString().c_str());
    if(pComtradeData->m_nFreqNum == 0)pComtradeData->m_nFreqNum = 1;//兼容西门子Comtrade文件
    pComtradeData->m_nTotalSection = 0;
    for(int i = 0;i<pComtradeData->m_nFreqNum;i++)
    {
        strData.clear();
        getline(file,strData);
        if(strData.size() != 2)
        {
            file.close();
            return errunit(_err_badfrenum,"bad frenum Unit");
        }
        FreqInfoUnit tmp;
        tmp.m_nFreq = atoi(strData.at(0).toStdString().c_str());
        if(tmp.m_nFreq == 0) tmp.m_nFreq = 800;//兼容西门子Comtrade文件
        tmp.m_nNum = atoi(strData.at(1).toStdString().c_str());
        tmp.m_nWaveNum = tmp.m_nFreq/pComtradeData->m_nLineFreq;
        pComtradeData->m_nTotalSection += tmp.m_nNum;
        tmp.m_nSideNum = pComtradeData->m_nTotalSection;
        pComtradeData->m_FreqInfo.push_back(tmp);
    }
    //根据频率确定断面数量并申请空间
    pComtradeData->callocBasicData();
    //时间
    strData.clear();
    getline(file,strData,false);
    if(strData.size() != 1)
    {
        file.close();
        return errunit(_err_badtime,"bad time1");
    }
    pComtradeData->time1 = strData.at(0);
    strData.clear();
    getline(file,strData,false);
    if(strData.size() != 1)
    {
        file.close();
        return  errunit(_err_badtime,"bad time2");
    }
    pComtradeData->time2 = strData.at(0);
    //数据文件结构
    strData.clear();
    getline(file,strData,false);
    if(strData.size() != 1)
    {
        file.close();
        return errunit(_err_baddatatype,"bad data type");
    }
    pComtradeData->m_strFT = strData.at(0);
    //系数
//暂不处理
    file.close();
    return errunit();

}
bool isFileWindow(QWidget *widget) {
    return qobject_cast<FileWindow*>(widget) != nullptr;
}

bool isConfigWindow(QWidget *widget) {
    // 假设 ConfigMainWindow 或 ConfigDialog 类
    ConfigMainWindow* configWindow = qobject_cast<ConfigMainWindow*>(widget);
    // 如果使用对话框方式，这里需要调整
    return configWindow != nullptr;
}
void MainWindow::on_mdiArea_subWindowActivated(QMdiSubWindow *arg1)
{
    // 这个函数需要适配新的m_waveMdiArea
    if(arg1 == nullptr)
        return;

    FileWindow *mdiSel = qobject_cast<FileWindow *>(arg1->widget());
    if (mdiSel == nullptr) {
        qDebug() << "Activated window is not a FileWindow, skipping dock state update";
        return;
    }

    foreach (QMdiSubWindow *window, m_waveMdiArea->subWindowList())
    {
        FileWindow *p = qobject_cast<FileWindow *>(window->widget());
        if(p->m_strFileName.compare(mdiSel->m_strFileName) == 0)
        {
            p->SetDockState(true);
        }
        else
            p->SetDockState(false);
    }
}
//void MainWindow::on_mdiArea_subWindowActivated(QMdiSubWindow *arg1)
//{
//    if (arg1 == nullptr) {
//        return;
//    }

//    QWidget *activeWidget = arg1->widget();
//    qDebug() << "Active subwindow widget type:" << activeWidget->metaObject()->className();

//    // 如果是 FileWindow 类型
//    if (isFileWindow(activeWidget)) {
//        FileWindow *mdiSel = static_cast<FileWindow*>(activeWidget);
//        qDebug() << "Activated FileWindow:" << mdiSel->m_strFileName;

//        // 遍历所有子窗口，只对 FileWindow 类型设置 dock 状态
//        foreach (QMdiSubWindow *window, ui->mdiArea->subWindowList()) {
//            QWidget *widget = window->widget();
//            if (isFileWindow(widget)) {
//                FileWindow *p = static_cast<FileWindow*>(widget);
//                if (p->m_strFileName.compare(mdiSel->m_strFileName) == 0) {
//                    p->SetDockState(true);
//                } else {
//                    p->SetDockState(false);
//                }
//            }
//        }
//    }
//    // 如果是配置窗口类型
//    else if (isConfigWindow(activeWidget)) {
//        qDebug() << "Activated config window, no dock state update needed";
//        // 配置窗口不需要设置 dock 状态，所以什么都不做
//    }
//    else {
//        qDebug() << "Unknown window type activated";
//    }
//}
//void MainWindow::on_mdiArea_subWindowActivated(QMdiSubWindow *arg1)
//{
//    if(arg1 == nullptr)
//        return;
////    SetDockState(bool isShow)
//    FileWindow *mdiSel = qobject_cast<FileWindow *>(arg1->widget());

//    if (mdiSel == nullptr) {
//        qDebug() << "Activated window is not a FileWindow, skipping dock state update";
//        return;
//    }

//    foreach (QMdiSubWindow *window, ui->mdiArea->subWindowList())
//    {
//        FileWindow *p = qobject_cast<FileWindow *>(window->widget());
//        if(p->m_strFileName.compare(mdiSel->m_strFileName) == 0)
//        {
//            p->SetDockState(true);
//        }
//        else
//            p->SetDockState(false);
//    }
//}
/////////////////////////////////////////////////////////////////////////////////
ReadFileThread::ReadFileThread(ComtradeData *pComtradeData,const QString &datapath)
{
    m_State = 1;
    m_pInfo = pComtradeData;
    m_strPath = datapath;
}


struct errunit ReadFileThread::ReadDatANSI(ComtradeData *pComtradeData,const QString &path)
{
    QFile file(path);
    if(!file.open(QIODevice::Truncate|QIODevice::ReadOnly))
    {
        return  errunit(_err_nofile,"File error Open *cfg");
    }
    emit progress(40);
    int ps1 = pComtradeData->m_nTotalSection/20000;
    double pis = 60.0/ps1;
    int index = 0;
    int oldindex=-1;
    QStringList strData;
    int oneSectionSize = 2 +pComtradeData->m_nChnA + pComtradeData->m_nChnD;
    for(int section = 0;section<pComtradeData->m_nTotalSection;section++)
    {
        if(m_State != 1)
        {
            file.close();
            return  errunit(_err_exit,"forced return");
        }
        strData.clear();
        getline(file,strData);
        if(strData.size() != oneSectionSize)
        {
            pComtradeData->m_nTotalSection = section;
            for(vector<FreqInfoUnit>::iterator iter = pComtradeData->m_FreqInfo.begin();iter != pComtradeData->m_FreqInfo.end();++iter)
            {
                if(iter->m_nSideNum > pComtradeData->m_nTotalSection)
                {
                    iter->m_nNum = pComtradeData->m_nTotalSection- (iter->m_nSideNum - iter->m_nNum);
                    iter->m_nSideNum = pComtradeData->m_nTotalSection;

                    if(iter != pComtradeData->m_FreqInfo.end()-1)//存在整段的未录取数据
                    {
                        if(iter->m_nNum == 0)
                        {
                            pComtradeData->m_FreqInfo.erase(iter,pComtradeData->m_FreqInfo.end());
                        }
                        else
                            pComtradeData->m_FreqInfo.erase(++iter,pComtradeData->m_FreqInfo.end());
                    }
                    break;
                }
            }
            pComtradeData->m_nFreqNum = pComtradeData->m_FreqInfo.size();
            file.close();
            return errunit();
        }//if(strData.size() != oneSectionSize)

        for(int i=0;i<pComtradeData->m_nChnA;i++)
        {
            int val = atoi(strData.at(i+2).toStdString().c_str());
            pComtradeData->ChannelA[i].m_pFData[section] = val * pComtradeData->ChannelA[i].m_fA + pComtradeData->ChannelA[i].m_fB;
            if(pComtradeData->ChannelA[i].m_max < fabs(pComtradeData->ChannelA[i].m_pFData[section]))
            {
                pComtradeData->ChannelA[i].m_max = fabs(pComtradeData->ChannelA[i].m_pFData[section]);
            }
            if(pComtradeData->ChannelA[i].m_valMax < pComtradeData->ChannelA[i].m_pFData[section])
                pComtradeData->ChannelA[i].m_valMax = pComtradeData->ChannelA[i].m_pFData[section];
            if(pComtradeData->ChannelA[i].m_valMin > pComtradeData->ChannelA[i].m_pFData[section])
                pComtradeData->ChannelA[i].m_valMin = pComtradeData->ChannelA[i].m_pFData[section];
        }
        int sec1 = section/16;
        int sec2 = section%16;
        for(int i = 0;i<pComtradeData->m_nChnD;i++)
        {
            int val = atoi(strData.at(i+2+pComtradeData->m_nChnA).toStdString().c_str());
            if(val == 0)
                pComtradeData->ChannelD[i].m_pBasicData[sec1] &= (~(0x0001<<sec2));
            else
                pComtradeData->ChannelD[i].m_pBasicData[sec1] |= 0x0001<<sec2;
            if(pComtradeData->ChannelD[i].m_DChangeList.empty())
            {
                DChange tmp;
                tmp.index = 0;
                tmp.val = val;
                pComtradeData->ChannelD[i].m_DChangeList.push_back(tmp);
            }
//            qDebug()<<pComtradeData->ChannelD[i].m_DChangeList.size()<<pComtradeData->ChannelD[i].m_DChangeList.last().val;
            if(val != pComtradeData->ChannelD[i].m_DChangeList.last().val)//发生变化
            {
                pComtradeData->ChannelD[i].m_bChange = true;
                DChange tmpAdd;
                tmpAdd.index = section;
                tmpAdd.val = val;
                pComtradeData->ChannelD[i].m_DChangeList.push_back(tmpAdd);
            }
        }
        int section1 = index*20000;
        if(section>section1)
            index++;
        if(oldindex != index)
        {
            int val = pis*index + 40;
            emit progress(val);
            oldindex = index;
        }
    }
    emit progress(100);
    usleep(10000);
    file.close();
    return errunit();
}

struct errunit ReadFileThread::ReadDatBinary(ComtradeData *pComtradeData,const QString &path)
{
  ////////////////////////////////////
   QFile file(path);
   if(!file.open(QIODevice::ReadOnly))
   {
       return  errunit(_err_nofile,"File error Open *.dat");
   }
   emit progress(40);
   QByteArray byt =  file.readAll();
   size_t filesize = byt.size();

   int dn = pComtradeData->m_nChnD/16;
   if(pComtradeData->m_nChnD%16 != 0)
       dn++;
   int secUnitSize = 4 + 4 +pComtradeData->m_nChnA*2 + dn*2;
   char* pSt = byt.data();
   char* pD = (char*)calloc(pComtradeData->m_nChnD,sizeof(char));
   memset(pD,0,sizeof(char)*pComtradeData->m_nChnD);
   char tmpchar[2];
   short tmpshort;

   int ps1 = pComtradeData->m_nTotalSection/20000;
   double pis = 60.0/ps1;
   int index = 0;
   int oldindex=-1;

   for(int section = 0;section<pComtradeData->m_nTotalSection;section++)//断面处理
   {
       if(m_State != 1)
       {
           if(pD)
               free(pD);
           file.close();
           return  errunit(_err_exit,"forced return");
       }
       if(secUnitSize*(section+1)>filesize)
       {
           pComtradeData->m_nTotalSection = section;
           for(vector<FreqInfoUnit>::iterator iter = pComtradeData->m_FreqInfo.begin();iter != pComtradeData->m_FreqInfo.end();++iter)
           {
               if(iter->m_nSideNum > pComtradeData->m_nTotalSection)
               {
                   iter->m_nNum = pComtradeData->m_nTotalSection- (iter->m_nSideNum - iter->m_nNum);
                   iter->m_nSideNum = pComtradeData->m_nTotalSection;

                   if(iter != pComtradeData->m_FreqInfo.end()-1)//存在整段的未录取数据
                   {
                       if(iter->m_nNum == 0)
                       {
                           pComtradeData->m_FreqInfo.erase(iter,pComtradeData->m_FreqInfo.end());
                       }
                       else
                           pComtradeData->m_FreqInfo.erase(++iter,pComtradeData->m_FreqInfo.end());
                   }
                   break;
               }
           }
           pComtradeData->m_nFreqNum = pComtradeData->m_FreqInfo.size();
           if(pD)
               free(pD);
           file.close();
           return errunit();
       }
       pSt = byt.data() + secUnitSize*section;

       for(int i = 0;i<pComtradeData->m_nChnA;i++)//处理模拟通道
       {
           tmpchar[0] = pSt[8+i*2];
           tmpchar[1] = pSt[9+i*2];
           memcpy(&tmpshort,tmpchar,2);
 //          memcpy(&pComtradeData->ChannelA.at(i).m_pBasicData[section],tmpshort,2);
           pComtradeData->ChannelA[i].m_pFData[section] = tmpshort *
                                                          pComtradeData->ChannelA[i].m_fA +
                                                          pComtradeData->ChannelA[i].m_fB;

            if(pComtradeData->ChannelA[i].m_max < fabs(pComtradeData->ChannelA[i].m_pFData[section]))
            {
                pComtradeData->ChannelA[i].m_max = fabs(pComtradeData->ChannelA[i].m_pFData[section]);
            }
            if(pComtradeData->ChannelA[i].m_valMax < pComtradeData->ChannelA[i].m_pFData[section])
                pComtradeData->ChannelA[i].m_valMax = pComtradeData->ChannelA[i].m_pFData[section];
            if(pComtradeData->ChannelA[i].m_valMin > pComtradeData->ChannelA[i].m_pFData[section])
                pComtradeData->ChannelA[i].m_valMin = pComtradeData->ChannelA[i].m_pFData[section];

       }
       int dst = 8+ pComtradeData->m_nChnA*2;
//       if(section == 288)
//           qDebug()<<"warning:"<< QString("%1").arg(pSt[dst],8,);
       //将数字通道从位转换为byte
       for(int i = 0;i<dn;i++)
       {
           tmpchar[0] = pSt[dst+i*2];
           tmpchar[1] = pSt[dst+i*2+1];
           memcpy(&tmpshort,tmpchar,2);
           for(int j = 0;j<16;j++)
           {
               if(i*16+j<pComtradeData->m_nChnD)
               {
                   //pD[i*16+j] = (char)((pSt[dst + i]>>j) & 0x0001);
                   pD[i*16+j] = (char)((tmpshort>>j)&0x0001);
               }
           }
       }
       //将当前截面保存到数字通道中去
       int sec1 = section/16;
       int sec2 = section%16;
       for(int i = 0;i<pComtradeData->m_nChnD;i++)
       {
            int val = 0;
            if(pD[i] == 1)
                val = 1;

            if(pD[i] == 1)
                pComtradeData->ChannelD[i].m_pBasicData[sec1] |= (0x0001<<sec2);
            else
                pComtradeData->ChannelD[i].m_pBasicData[sec1] &= (~(0x0001<<sec2));
            if(pComtradeData->ChannelD[i].m_DChangeList.empty())
            {
                DChange tmp;
                tmp.index = 0;
                tmp.val = val;
                pComtradeData->ChannelD[i].m_DChangeList.push_back(tmp);
            }
            else
            {
                if(val != pComtradeData->ChannelD[i].m_DChangeList.last().val)//发生变化
                {
                    pComtradeData->ChannelD[i].m_bChange = true;
                    DChange tmpAdd;
                    tmpAdd.index = section;
                    tmpAdd.val = val;
                    pComtradeData->ChannelD[i].m_DChangeList.push_back(tmpAdd);
                }
            }
       }
       int section1 = index*20000;
       if(section>section1)
           index++;
       if(oldindex != index)
       {
           int val = pis*index + 40;
           emit progress(val);
           oldindex = index;
       }
    }

    emit progress(100);
    usleep(10000);
    if(pD)
        free(pD);
    file.close();
    return errunit();
}
struct errunit ReadFileThread::ReadDat(ComtradeData *pComtradeData,const QString &datapath)
{
    if(0==pComtradeData->m_strFT.compare("BINARY",Qt::CaseInsensitive))
    {
        errunit rt = ReadDatBinary(pComtradeData,datapath);
        return rt;
    }
    else
        return ReadDatANSI(pComtradeData,datapath);
    return errunit();
}

struct errunit ReadFileThread::ReadComtradeFile(ComtradeData *pComtradeData,QString cfgpath,QString datapath)
{
    bool b1 = (pComtradeData == nullptr);
    bool b2 = (cfgpath == nullptr);
    bool b3 = (datapath == nullptr);
    bool b4 = !isFileExists_fopen(cfgpath);
    bool b5 = !isFileExists_fopen(datapath);
    if(pComtradeData == nullptr || cfgpath == nullptr || datapath == nullptr ||!isFileExists_fopen(cfgpath) || !isFileExists_fopen(datapath))
    {
        return  errunit(_err_nofile,"File error");
    }
 /*
验证CRC
*/
    pComtradeData->freeData();
    errunit rt;
//    errunit rt = ReadCFG(pComtradeData,cfgpath);
    if(rt.rt != 0)
    {
        qDebug()<<rt.errstr.c_str();
        return rt;
    }
    else
    {

        errunit rt = ReadDat(pComtradeData,datapath.toStdString().c_str());
        if(rt.rt != 0)
        {
            qDebug()<<rt.errstr.c_str();
            return rt;
        }
    }
    return errunit();
}

void ReadFileThread::run()
{
    usleep(1000);
    emit progress(20);
    struct errunit rt = ReadDat(m_pInfo,m_strPath);
    if(rt.rt == 0)
    {
        emit progress(101);
        m_State = 0;
    }
    else
    {
        m_State = -1;
    }
}
void ReadFileThread::slotStopRead()
{
    m_State = -1;
    exit();
//    emit progress(-1);

}
