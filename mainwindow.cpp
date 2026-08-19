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
#include <QDataStream>
#include <QFileInfo>
#include <QMessageBox>
#include <QMenu>
#include <QMenuBar>
#include <QShortcut>
#include <QInputDialog>

#include "debugmanagerdialog.h"
#include "Dialog/myprogessbardlg.h"
#include "Database/databasemanager.h"
#include "ConfigWidgets/configmainwindow.h"
#include "ConfigWidgets/createbackupdialog.h"
#include "ConfigWidgets/versionmanagerdialog.h"
#include "ConfigWidgets/backupsettingsdialog.h"
#include "RealTimeModule/realtimemonitor.h"
#include "Config/recordmanagerdialog.h"

void MainWindow::onBackupSettings() {
    BackupSettingsDialog dlg(this);
    dlg.exec();
}

void MainWindow::onCreateBackup() {
    CreateBackupDialog dlg(this);
    dlg.exec();
}

void MainWindow::onOpenVersionManager() {
    VersionManagerDialog dlg(this);
    if (m_realTimeMonitor) {
        dlg.setRealTimeDataClient(m_realTimeMonitor->getRealTimeDataClient());
    }
    dlg.exec();
}

QList<ComtradeInfo> gFileList;

void LoadLastOpenPath();

void SaveLastOpenPath();

extern QString g_LastOpenPath;

// 辅助函数
void getline(QFile &file, QStringList &data, bool split = true);

// 字节序检测和转换辅助函数
inline bool isLittleEndian() {
    volatile uint16_t i = 0x1234;
    volatile uint8_t *p = (volatile uint8_t *) &i;
    return (p[0] == 0x34 && p[1] == 0x12);
}

inline short readInt16BE(const char *p) {
    // 读取大端序的16位整数
    return (short) ((((uint8_t) p[0]) << 8) | ((uint8_t) p[1]));
}

inline int readInt32BE(const char *p) {
    // 读取大端序的32位整数
    return (int) ((((uint8_t) p[0]) << 24) | (((uint8_t) p[1]) << 16) |
                  (((uint8_t) p[2]) << 8) | ((uint8_t) p[3]));
}

void getline(QFile &file, QStringList &data, bool split) {
    char tmpData[1024];
    qint64 len = file.readLine(tmpData, 1024);
    QStringDecoder decoder(QStringConverter::Utf8);
    QString str = decoder(tmpData);
    str.replace("\n", "\0");
    if (split)
        data = str.split(QString(","));
    else
        data << str;
}

bool isFileExists_fopen(QString name) {
    QFileInfo info(name);
    if (info.isFile())
        return true;
    else
        return false;
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent),
                                          ui(new Ui::MainWindow),
                                          m_configWindow(nullptr),
                                          m_configSubWindow(nullptr),
                                          m_realTimeMonitor(nullptr) {
    ui->setupUi(this);
    LoadRecentFiles();
    setupUI();
    connect(ui->actionAbout, SIGNAL(triggered()), this, SLOT(slotAbout()));

    // ================= 新增配置管理菜单 =================
    QMenuBar *menuBar = this->menuBar();
    QAction *helpMenuAction = menuBar->actions().isEmpty() ? nullptr : menuBar->actions().last();
    // 找到 Help 菜单位置，在其前面插入 Config 菜单
    for (int i = 0; i < menuBar->actions().size(); ++i) {
        if (menuBar->actions()[i]->text().contains(QString::fromUtf8("帮助")) ||
            (menuBar->actions()[i]->menu() != nullptr && menuBar->actions()[i]->menu()->title().contains(
                 QString::fromUtf8("帮助")))) {
            helpMenuAction = menuBar->actions()[i];
            break;
        }
    }

    QMenu *configMenu = new QMenu(QString::fromUtf8("配置管理(&C)"), menuBar);
    menuBar->insertMenu(helpMenuAction, configMenu);

    auto registerWindowAction = [this](QAction *action) {
        action->setShortcutContext(Qt::WindowShortcut);
        this->addAction(action);
    };

    auto *createBackupAction = new QAction(QIcon(QPixmap(":res/Icon/Insert.ico")), QString::fromUtf8("创建备份版本..."),
                                           this);
    createBackupAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_B));
    registerWindowAction(createBackupAction);
    connect(createBackupAction, &QAction::triggered, this, &MainWindow::onCreateBackup);
    configMenu->addAction(createBackupAction);

    QAction *versionMgrAction = new QAction(QIcon(QPixmap(":res/Icon/Note.ico")), QString::fromUtf8("版本历史..."), this);
    versionMgrAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_H));
    registerWindowAction(versionMgrAction);
    connect(versionMgrAction, &QAction::triggered, this, &MainWindow::onOpenVersionManager);
    configMenu->addAction(versionMgrAction);

    configMenu->addSeparator();

    QAction *backupSettingsAction = new QAction(QIcon(QPixmap(":res/Icon/Setting.ico")), QString::fromUtf8("备份设置..."),
                                                this);
    connect(backupSettingsAction, &QAction::triggered, this, &MainWindow::onBackupSettings);
    configMenu->addAction(backupSettingsAction);

    // 录波管理菜单（在配置管理和Help之间）
    QMenu *recordMenu = new QMenu(QString::fromUtf8("录波管理(&R)"), menuBar);
    menuBar->insertMenu(helpMenuAction, recordMenu);

    QAction *recordMgrAction = new QAction(QIcon(QPixmap(":res/Icon/File.ico")), QString::fromUtf8("录波文件管理..."), this);
    connect(recordMgrAction, &QAction::triggered, this, [this]() {
        RecordManagerDialog dlg(this);
        dlg.exec();
    });
    recordMenu->addAction(recordMgrAction);

    QAction *manualRecordAction = new QAction(QIcon(QPixmap(":res/Icon/ASet.ico")), QString::fromUtf8("手动录波..."), this);
    manualRecordAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R));
    registerWindowAction(manualRecordAction);
    connect(manualRecordAction, &QAction::triggered, this, [this]() {
        if (!m_realTimeMonitor)
            return;

        DebugManagerDialog dlg(m_realTimeMonitor, this);
        dlg.setSinglePage(DebugManagerDialog::ManualRecordingPage);
        dlg.exec();
    });
    recordMenu->addAction(manualRecordAction);

    QAction *recordServiceAction = new QAction(QIcon(QPixmap(":res/Icon/Setting.ico")), QString::fromUtf8("录波服务参数..."),
                                               this);
    connect(recordServiceAction, &QAction::triggered, this, [this]() {
        if (!m_realTimeMonitor)
            return;

        DebugManagerDialog dlg(m_realTimeMonitor, this);
        dlg.setSinglePage(DebugManagerDialog::RecordingServicePage);
        dlg.exec();
    });
    recordMenu->addAction(recordServiceAction);

    recordMenu->addSeparator();

    QAction *timeCalibrationAction = new
            QAction(QIcon(QPixmap(":res/Icon/T0.ico")), QString::fromUtf8("校时管理..."), this);
    connect(timeCalibrationAction, &QAction::triggered, this, [this]() {
        if (!m_realTimeMonitor)
            return;

        DebugManagerDialog dlg(m_realTimeMonitor, this);
        dlg.setSinglePage(DebugManagerDialog::TimeCalibrationPage);
        dlg.exec();
    });
    recordMenu->addAction(timeCalibrationAction);

    auto addMenuShortcut = [this](QMenu *menu, const QKeySequence &shortcut) {
        QShortcut *menuShortcut = new QShortcut(shortcut, this);
        menuShortcut->setContext(Qt::WindowShortcut);

        auto showMenu = [this, menu]() {
            if (!menu)
                return;

            QRect actionRect = this->menuBar()->actionGeometry(menu->menuAction());
            QPoint popupPos = this->menuBar()->mapToGlobal(QPoint(actionRect.left(), actionRect.bottom()));
            menu->popup(popupPos);
        };

        connect(menuShortcut, &QShortcut::activated, this, showMenu);
        connect(menuShortcut, &QShortcut::activatedAmbiguously, this, showMenu);
    };

    addMenuShortcut(ui->menuFile_F, QKeySequence(Qt::ALT | Qt::Key_F));
    addMenuShortcut(configMenu, QKeySequence(Qt::ALT | Qt::Key_C));
    addMenuShortcut(recordMenu, QKeySequence(Qt::ALT | Qt::Key_R));
    addMenuShortcut(ui->menuHelp_H, QKeySequence(Qt::ALT | Qt::Key_H));
}

void MainWindow::setupUI() {
    setFocusPolicy(Qt::NoFocus);
    showMaximized();

    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    m_tabWidget = new QTabWidget(centralWidget);
    m_tabWidget->setTabPosition(QTabWidget::North);
    m_tabWidget->setTabShape(QTabWidget::Rounded);
    m_tabWidget->setIconSize(QSize(18, 18));

    // 创建实时监视页面
    m_realTimeMonitor = new RealTimeMonitor(this);
    m_realTimeMonitor->start();
    m_tabWidget->addTab(m_realTimeMonitor,
                        QIcon(":/FaultRecorderSystem/res/FaultRecorderSystemIcons/Real-timeMonitoring.ico"), u8"实时监视");


    connect(m_realTimeMonitor, &RealTimeMonitor::openRecordingFileRequested, this, [this](const QString &cfgPath) {
        const QString fileName = cfgPath.left(cfgPath.size() - 4);
        this->openExternalFile(fileName);
    });

    // 参数配置页面
    m_configWindow = new ConfigMainWindow(centralWidget);
    m_tabWidget->addTab(m_configWindow,
                        QIcon(":/FaultRecorderSystem/res/FaultRecorderSystemIcons/ParameterConfiguration.ico"),
                        u8"参数配置");

    // 波形显示页面（TabbedView）
    QWidget *waveTab = new QWidget();
    QVBoxLayout *waveLayout = new QVBoxLayout(waveTab);
    waveLayout->setContentsMargins(0, 0, 0, 0);
    waveLayout->setSpacing(0);

    m_waveMdiArea = ui->mdiArea;
    m_waveMdiArea->setParent(waveTab);
    m_waveMdiArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_waveMdiArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_waveMdiArea->setViewMode(QMdiArea::TabbedView);
    m_waveMdiArea->setTabShape(QTabWidget::Rounded);
    m_waveMdiArea->setTabsClosable(true);
    m_waveMdiArea->setBackground(Qt::NoBrush);
    m_waveMdiArea->setStyleSheet("QMdiArea{border-image: url(./image/bkgnd.png);}");
    waveLayout->addWidget(m_waveMdiArea);
    m_tabWidget->addTab(waveTab, QIcon(":/FaultRecorderSystem/res/FaultRecorderSystemIcons/WaveformDisplay.ico"),
                        u8"波形显示");

    // 默认显示实时监视页面（Tab 0）
    m_tabWidget->setCurrentIndex(0);

    connect(m_tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
    mainLayout->addWidget(m_tabWidget);
    setCentralWidget(centralWidget);

    SetMenu();
}

void MainWindow::onTabChanged(int index) {
    if (m_realTimeMonitor) {
        m_realTimeMonitor->setRealtimePageActive(index == 0);
    }

    qDebug() << "切换到标签页:" << index;
    if (index == 0) {
        qDebug() << "显示实时监视页面";
    } else if (index == 1) {
        qDebug() << "显示配置页面";
    } else if (index == 2) {
        qDebug() << "显示波形页面";
    }
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent *e) {
    if (Messagebox(tr("comtrade analysis"), tr("Quit?")))
        e->accept();
    else
        e->ignore();
}

void MainWindow::SetMenu() {
    ui->menuFile_F->clear();
    auto *pAction = new QAction(QIcon(QPixmap(":res/Icon/Open.ico")), tr("Open File"), this);
    pAction->setShortcut(QKeySequence::Open);
    ui->menuFile_F->addAction(pAction);
    connect(pAction, SIGNAL(triggered()), this, SLOT(slotOpenFile()));

    ui->menuFile_F->addSeparator();

    for (int i = 0; i < m_LastOpenList.size(); i++) {
        QString filePath = m_LastOpenList[i];
        QFileInfo fileInfo(filePath);
        if (!fileInfo.exists())
            continue;

        QString fileName = fileInfo.fileName();
        QString dirPath = fileInfo.absolutePath();
        QString displayPath;
        if (dirPath.length() > 30) {
            QStringList parts = dirPath.split('/');
            if (parts.size() >= 2)
                displayPath = ".../" + parts[parts.size() - 2] + "/" + parts[parts.size() - 1];
            else
                displayPath = dirPath;
        } else {
            displayPath = dirPath;
        }

        QString menuText = QString("%1 - %2").arg(fileName).arg(displayPath);
        QAction *pA = new QAction(QIcon(QPixmap(":res/Icon/File.ico")), menuText, this);
        pA->setData(filePath);
        connect(pA, SIGNAL(triggered()), this, SLOT(slotOpenLast()));
        ui->menuFile_F->addAction(pA);
    }

    if (m_LastOpenList.size() != 0)
        ui->menuFile_F->addSeparator();

    QAction *pSet = new QAction(QIcon(QPixmap(":res/Icon/Setting.ico")), tr("Options"), this);
    pSet->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Comma));
    connect(pSet, SIGNAL(triggered()), this, SLOT(slotOptions()));
    QAction *pESC = new QAction(QIcon(QPixmap(":res/Icon/Exit.ico")), tr("Exit"), this);
    pESC->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));
    connect(pESC, SIGNAL(triggered()), this, SLOT(slotESC()));
    ui->menuFile_F->addAction(pSet);
    ui->menuFile_F->addAction(pESC);
}

void MainWindow::slotOpenLast() {
    QAction *action = qobject_cast<QAction *>(sender());
    if (!action) return;
    QString strPath = action->data().toString();
    if (strPath.isEmpty()) return;

    QFileInfo fileInfo(strPath);
    if (!fileInfo.exists()) {
        for (int i = 0; i < m_LastOpenList.size(); i++) {
            if (m_LastOpenList[i] == strPath) {
                m_LastOpenList.removeAt(i);
                SaveRecentFiles();
                SetMenu();
                break;
            }
        }
        QMessageBox::warning(this, tr("Error"), tr("File does not exist: %1").arg(strPath));
        return;
    }

    QString absolutePath = fileInfo.absoluteFilePath();
    qDebug() << "Opening file:" << absolutePath;
    QString strFilename = absolutePath.left(absolutePath.size() - 4);
    SetMdiArea(strFilename);
}

void MainWindow::slotOptions() {
    SoftSettingDlg dlg;
    dlg.exec();
}

void MainWindow::slotESC() {
    if (Messagebox(tr("comtrade analysis"), tr("Quit?")))
        MainWindow::close();
}

#include"Dialog/hadlg.h"

void MainWindow::slotOpenFile() {
    QString path = QFileDialog::getOpenFileName(this, tr("Select cfg"), g_LastOpenPath, "*.cfg");
    if (path.isEmpty()) return;

    QFileInfo fileInfo(path);
    QString absolutePath = fileInfo.absoluteFilePath();
    QFileInfo dirInfo(absolutePath);
    g_LastOpenPath = dirInfo.absolutePath();
    SaveLastOpenPath();

    QString strFilename = absolutePath.left(absolutePath.size() - 4);
    SetMdiArea(strFilename);

    QString pathToStore = absolutePath;
    int existingIndex = -1;
    for (int i = 0; i < m_LastOpenList.size(); i++) {
        QFileInfo existingInfo(m_LastOpenList[i]);
        if (existingInfo.absoluteFilePath().compare(absolutePath, Qt::CaseInsensitive) == 0) {
            existingIndex = i;
            break;
        }
    }
    if (existingIndex >= 0)
        m_LastOpenList.removeAt(existingIndex);
    m_LastOpenList.prepend(pathToStore);
    while (m_LastOpenList.size() > 7)
        m_LastOpenList.removeLast();
    SaveRecentFiles();
    SetMenu();
}

void MainWindow::SaveRecentFiles() {
    QSettings settings("lastOpen.ini", QSettings::IniFormat);
    settings.beginGroup("RecentFiles");
    settings.remove("");
    for (int i = 0; i < m_LastOpenList.size(); i++) {
        QString key = QString("%1").arg(i, 2, 10, QChar('0'));
        settings.setValue(key, m_LastOpenList[i]);
    }
    settings.endGroup();
}

void MainWindow::LoadRecentFiles() {
    QSettings settings("lastOpen.ini", QSettings::IniFormat);
    settings.beginGroup("RecentFiles");
    m_LastOpenList.clear();
    for (int i = 0; i < 7; i++) {
        QString key = QString("%1").arg(i, 2, 10, QChar('0'));
        if (settings.contains(key)) {
            QString filePath = settings.value(key).toString();
            if (!filePath.isEmpty()) {
                QFileInfo fileInfo(filePath);
                if (fileInfo.exists() && fileInfo.isFile())
                    m_LastOpenList.append(filePath);
            }
        }
    }
    settings.endGroup();
}

void MainWindow::keyPressEvent(QKeyEvent *e) {
    // 未使用
}

int MainWindow::SetMdiArea(const QString &strFileName) {
    // 打开文件时切换到波形显示页面（Tab 2）
    m_tabWidget->setCurrentIndex(2);

    QStringList deleteList;
    for (int i = 0; i < gFileList.size(); i++) {
        bool del = true;
        foreach(QMdiSubWindow *window, m_waveMdiArea->subWindowList()) {
            FileWindow *mdiChild = qobject_cast<FileWindow *>(window->widget());
            if (mdiChild && mdiChild->m_strFileName.compare(gFileList[i].m_FileName) == 0)
                del = false;
        }
        if (del)
            deleteList.push_back(gFileList[i].m_FileName);
    }

    for (int i = 0; i < deleteList.size(); i++) {
        for (int j = 0; j < gFileList.size(); j++) {
            if (gFileList[j].m_FileName.compare(deleteList[i]) == 0) {
                gFileList[j].FreeData();
                gFileList.removeAt(j);
                break;
            }
        }
    }
    deleteList.clear();

    bool bNew = true;
    foreach(QMdiSubWindow *window, m_waveMdiArea->subWindowList()) {
        FileWindow *mdiChild = qobject_cast<FileWindow *>(window->widget());
        if (mdiChild && mdiChild->m_strFileName.compare(strFileName) == 0) {
            bNew = false;
            m_waveMdiArea->setActiveSubWindow(window);
            break;
        }
    }

    if (bNew) {
        ComtradeInfo tmp;
        gFileList.push_back(tmp);
        QList<ComtradeInfo>::iterator iter = gFileList.end() - 1;
        QString cfg = strFileName + ".cfg";
        QString dat = strFileName + ".dat";

        bool brt = CheckComtradeFile(&iter->m_Data, cfg, dat);
        if (!brt) {
            QMessageBox::warning(this, tr("Read Comtrade File"), tr("Read Comtrade File failed!"));
            iter->FreeData();
            gFileList.removeAt(gFileList.size() - 1);
            return 0;
        }
        errunit rt = ReadCFG(&iter->m_Data, cfg);
        if (rt.rt != 0) {
            qDebug() << rt.errstr.c_str();
            QMessageBox::warning(this, tr("Read Comtrade File"), tr("Read Comtrade File failed!Read *.cfg failed!"));
            iter->FreeData();
            gFileList.removeAt(gFileList.size() - 1);
            return 0;
        }
        auto *pReadThread = new ReadFileThread(&iter->m_Data, dat);
        pReadThread->start();
        if (iter->m_Data.m_nTotalSection > 320000) {
            MyProgessBarDlg dlg(dat);
            connect(&dlg,SIGNAL(stopRead()), pReadThread,SLOT(slotStopRead()));
            connect(pReadThread,SIGNAL(progress(int)), &dlg,SLOT(slotBarVal(int)));
            if (QDialog::Rejected == dlg.exec()) {
                QMessageBox::warning(this, tr("Read Comtrade File"),
                                     tr("Read Comtrade File failed!Read *.cfg failed!"));
                pReadThread->wait();
                iter->FreeData();
                gFileList.removeAt(gFileList.size() - 1);
                return 0;
            }
        } else {
            while (pReadThread->m_State == 1)
                QThread::usleep(1000);
        }
        iter->m_FileName = strFileName;
        iter->GetWaveInfo();
        iter->SetPos();

        FileWindow *pFileWindow = new FileWindow(&*iter, m_waveMdiArea);
        m_waveMdiArea->addSubWindow(pFileWindow);
        pFileWindow->show();

        if (g_SoftSetting.m_AutoHideD)
            pFileWindow->slotHideDChn();
        return 2;
    }
    return 1;
}

void MainWindow::openExternalFile(const QString &strFileName) {
    SetMdiArea(strFileName); // 复用原有加载逻辑
    // 更新最近文件列表
    QString cfgPath = strFileName + ".cfg";
    QFileInfo fileInfo(cfgPath);
    QString absolutePath = fileInfo.absoluteFilePath();
    int existingIndex = -1;
    for (int i = 0; i < m_LastOpenList.size(); ++i) {
        QFileInfo existingInfo(m_LastOpenList[i]);
        if (existingInfo.absoluteFilePath().compare(absolutePath, Qt::CaseInsensitive) == 0) {
            existingIndex = i;
            break;
        }
    }
    if (existingIndex >= 0)
        m_LastOpenList.removeAt(existingIndex);
    m_LastOpenList.prepend(absolutePath);
    while (m_LastOpenList.size() > 7)
        m_LastOpenList.removeLast();
    SaveRecentFiles();
    SetMenu();
}

bool MainWindow::CheckComtradeFile(ComtradeData *pComtradeData, QString cfgpath, QString datapath) {
    if (pComtradeData == nullptr || cfgpath == nullptr || datapath == nullptr || !isFileExists_fopen(cfgpath) || !
        isFileExists_fopen(datapath))
        return false;
    return true;
}

void MainWindow::slotAbout() {
    auto dlg = new AboutDialog();
    dlg->show();
}

void MainWindow::slotCloseFile(QString &strFileName) {
    // 空实现
}

struct errunit MainWindow::ReadCFG(ComtradeData *pComtradeData, const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::Text | QIODevice::ReadOnly))
        return errunit(_err_nofile, "File error Open *.cfg");

    QStringList strData;
    strData.clear();

    getline(file, strData);
    if (strData.size() >= 1) pComtradeData->m_Str1 = strData[0];
    if (strData.size() >= 2) pComtradeData->m_str2 = strData[1];
    if (strData.size() >= 3) pComtradeData->m_nRevyear = atoi(strData[2].toStdString().c_str());

    strData.clear();
    getline(file, strData);
    if (strData.size() != 3) {
        file.close();
        return errunit(_err_lostline, "bad channelline");
    }
    pComtradeData->m_nTotalChn = atoi(strData.at(0).toStdString().c_str());
    pComtradeData->m_nChnA = atoi(strData.at(1).toStdString().c_str());
    pComtradeData->m_nChnD = atoi(strData.at(2).toStdString().c_str());
    if (pComtradeData->m_nChnA + pComtradeData->m_nChnD != pComtradeData->m_nTotalChn) {
        file.close();
        return errunit(_err_lostline, "bad channelline");
    }

    for (int i = 0; i < pComtradeData->m_nChnA; i++) {
        strData.clear();
        getline(file, strData);
        int An = 1;
        if (strData.size() >= 1) An = atoi(strData.at(0).toStdString().c_str());
        ChnDataA tmp;
        pComtradeData->ChannelA.push_back(tmp);
        vector<ChnDataA>::iterator iter = pComtradeData->ChannelA.end() - 1;
        iter->m_nAn = An;
        if (strData.size() >= 2) iter->m_strChnName = strData.at(1);
        if (strData.size() >= 3) iter->m_strChnPhase = strData.at(2);
        if (strData.size() >= 4) iter->m_strChnccbm = strData.at(3);
        if (strData.size() >= 5) iter->m_strUu = strData.at(4).toStdString().c_str();
        if (strData.size() >= 6) iter->m_fA = atof(strData.at(5).toStdString().c_str());
        if (strData.size() >= 7) iter->m_fB = atof(strData.at(6).toStdString().c_str());
        if (strData.size() >= 8) iter->m_nSkew = atoi(strData.at(7).toStdString().c_str());
        if (strData.size() >= 9) iter->m_nMin = atoi(strData.at(8).toStdString().c_str());
        if (strData.size() >= 10) iter->m_nMax = atoi(strData.at(9).toStdString().c_str());
        if (strData.size() >= 11) iter->m_fPrimary = atof(strData.at(10).toStdString().c_str());
        if (strData.size() >= 12) iter->m_fSecondary = atof(strData.at(11).toStdString().c_str());
        if (strData.size() >= 13) {
            if (strData.at(12).toStdString().c_str()[0] == 'p' || strData.at(12).toStdString().c_str()[0] == 'P') {
                iter->m_nPS = 0;
                iter->m_max = iter->m_fPrimary;
            } else {
                iter->m_nPS = 1;
                iter->m_max = iter->m_fSecondary;
            }
        }
    }

    for (int i = 0; i < pComtradeData->m_nChnD; i++) {
        strData.clear();
        getline(file, strData);
        int Dn = 1;
        if (strData.size() >= 1) Dn = atoi(strData.at(0).toStdString().c_str());
        ChnDataD tmp;
        pComtradeData->ChannelD.push_back(tmp);
        vector<ChnDataD>::iterator iter = pComtradeData->ChannelD.end() - 1;
        iter->m_nDn = Dn;
        if (strData.size() >= 2) iter->m_strChnName = strData.at(1);
        if (strData.size() >= 3) iter->m_strChnPhase = strData.at(2);
        if (strData.size() >= 4) iter->m_strChnccbm = strData.at(3);
        if (strData.size() >= 5) iter->m_nState = atoi(strData.at(4).toStdString().c_str());
    }

    strData.clear();
    getline(file, strData);
    if (strData.size() != 1) {
        file.close();
        return errunit(_err_badLineFreq, "bad LineFreq");
    }
    pComtradeData->m_nLineFreq = atof(strData.at(0).toStdString().c_str());

    strData.clear();
    getline(file, strData);
    if (strData.size() != 1) {
        file.close();
        return errunit(_err_badfrenum, "bad frenum");
    }
    pComtradeData->m_nFreqNum = atoi(strData.at(0).toStdString().c_str());
    if (pComtradeData->m_nFreqNum == 0) pComtradeData->m_nFreqNum = 1;
    pComtradeData->m_nTotalSection = 0;
    for (int i = 0; i < pComtradeData->m_nFreqNum; i++) {
        strData.clear();
        getline(file, strData);
        if (strData.size() != 2) {
            file.close();
            return errunit(_err_badfrenum, "bad frenum Unit");
        }
        FreqInfoUnit tmp;
        tmp.m_nFreq = atoi(strData.at(0).toStdString().c_str());
        if (tmp.m_nFreq == 0) tmp.m_nFreq = 800;
        tmp.m_nNum = atoi(strData.at(1).toStdString().c_str());
        tmp.m_nWaveNum = tmp.m_nFreq / pComtradeData->m_nLineFreq;
        pComtradeData->m_nTotalSection += tmp.m_nNum;
        tmp.m_nSideNum = pComtradeData->m_nTotalSection;
        pComtradeData->m_FreqInfo.push_back(tmp);
    }
    pComtradeData->callocBasicData();

    strData.clear();
    getline(file, strData, false);
    if (strData.size() != 1) {
        file.close();
        return errunit(_err_badtime, "bad time1");
    }
    pComtradeData->time1 = strData.at(0);
    strData.clear();
    getline(file, strData, false);
    if (strData.size() != 1) {
        file.close();
        return errunit(_err_badtime, "bad time2");
    }
    pComtradeData->time2 = strData.at(0);
    strData.clear();
    getline(file, strData, false);
    if (strData.size() != 1) {
        file.close();
        return errunit(_err_baddatatype, "bad data type");
    }
    pComtradeData->m_strFT = strData.at(0);
    file.close();
    return errunit();
}

void MainWindow::on_mdiArea_subWindowActivated(QMdiSubWindow *arg1) {
    if (arg1 == nullptr) return;
    FileWindow *mdiSel = qobject_cast<FileWindow *>(arg1->widget());
    if (mdiSel == nullptr) {
        qDebug() << "Activated window is not a FileWindow, skipping dock state update";
        return;
    }
    foreach(QMdiSubWindow *window, m_waveMdiArea->subWindowList()) {
        FileWindow *p = qobject_cast<FileWindow *>(window->widget());
        if (p->m_strFileName.compare(mdiSel->m_strFileName) == 0)
            p->SetDockState(true);
        else
            p->SetDockState(false);
    }
}

// ================= ReadFileThread 实现（完全原样） =================
ReadFileThread::ReadFileThread(ComtradeData *pComtradeData, const QString &datapath) {
    m_State = 1;
    m_pInfo = pComtradeData;
    m_strPath = datapath;
}

struct errunit ReadFileThread::ReadDatANSI(ComtradeData *pComtradeData, const QString &path) {
    QFile file(path);
    // 修复：移除 QIODevice::Truncate，使用只读模式打开
    if (!file.open(QIODevice::ReadOnly))
        return errunit(_err_nofile, "File error Open *.dat");

    // 新增：检查文件是否为空
    qint64 fileSize = file.size();
    if (fileSize == 0) {
        file.close();
        return errunit(_err_nofile, "File is empty");
    }

    emit progress(40);
    int ps1 = pComtradeData->m_nTotalSection / 20000;
    if (ps1 <= 0) ps1 = 1;
    double pis = 60.0 / ps1;
    int index = 0;
    int oldindex = -1;
    QStringList strData;
    int oneSectionSize = 2 + pComtradeData->m_nChnA + pComtradeData->m_nChnD;

    // 新增：估算文件应有的最小大小
    qint64 minExpectedSize = (qint64) oneSectionSize * 20; // 至少应该有20行数据
    if (fileSize < minExpectedSize && pComtradeData->m_nTotalSection > 20) {
        qWarning() << "File size" << fileSize << "is smaller than expected minimum" << minExpectedSize;
        qWarning() << "This may indicate a truncated .dat file";
    }
    for (int section = 0; section < pComtradeData->m_nTotalSection; section++) {
        if (m_State != 1) {
            file.close();
            return errunit(_err_exit, "forced return");
        }
        strData.clear();
        getline(file, strData);
        // 检查数据行完整性
        if (strData.size() != oneSectionSize) {
            // 新增：如果section为0说明完全没有有效数据，报错
            if (section == 0) {
                qWarning() << "First data line is invalid, expected" << oneSectionSize << "fields, got" << strData.
                        size();
                qWarning() << "This may indicate the .dat file is empty or corrupted";
                file.close();
                return errunit(_err_nofile, "dat file is empty or corrupted");
            }

            pComtradeData->m_nTotalSection = section;
            for (vector<FreqInfoUnit>::iterator iter = pComtradeData->m_FreqInfo.begin();
                 iter != pComtradeData->m_FreqInfo.end(); ++iter) {
                if (iter->m_nSideNum > pComtradeData->m_nTotalSection) {
                    iter->m_nNum = pComtradeData->m_nTotalSection - (iter->m_nSideNum - iter->m_nNum);
                    iter->m_nSideNum = pComtradeData->m_nTotalSection;
                    if (iter != pComtradeData->m_FreqInfo.end() - 1) {
                        if (iter->m_nNum == 0)
                            pComtradeData->m_FreqInfo.erase(iter, pComtradeData->m_FreqInfo.end());
                        else
                            pComtradeData->m_FreqInfo.erase(++iter, pComtradeData->m_FreqInfo.end());
                    }
                    break;
                }
            }
            pComtradeData->m_nFreqNum = pComtradeData->m_FreqInfo.size();
            qWarning() << "dat file ended early at section" << section << ", expected" << pComtradeData->
                    m_nTotalSection;
            file.close();
            return errunit();
        }
        for (int i = 0; i < pComtradeData->m_nChnA; i++) {

            double val = strData.at(i + 2).toDouble();

            pComtradeData->ChannelA[i].m_pFData[section] =
                    val * pComtradeData->ChannelA[i].m_fA + pComtradeData->ChannelA[i].m_fB;
            if (pComtradeData->ChannelA[i].m_max < fabs(pComtradeData->ChannelA[i].m_pFData[section])) {
                pComtradeData->ChannelA[i].m_max = fabs(pComtradeData->ChannelA[i].m_pFData[section]);
            }

            if (pComtradeData->ChannelA[i].m_valMax < pComtradeData->ChannelA[i].m_pFData[section]) {
                pComtradeData->ChannelA[i].m_valMax = pComtradeData->ChannelA[i].m_pFData[section];
            }
            if (pComtradeData->ChannelA[i].m_valMin > pComtradeData->ChannelA[i].m_pFData[section]) {
                pComtradeData->ChannelA[i].m_valMin = pComtradeData->ChannelA[i].m_pFData[section];
            }
        }


        int sec1 = section / 16;
        int sec2 = section % 16;
        for (int i = 0; i < pComtradeData->m_nChnD; i++) {
            int val = atoi(strData.at(i + 2 + pComtradeData->m_nChnA).toStdString().c_str());
            if (val == 0)
                pComtradeData->ChannelD[i].m_pBasicData[sec1] &= (~(0x0001 << sec2));
            else
                pComtradeData->ChannelD[i].m_pBasicData[sec1] |= 0x0001 << sec2;
            if (pComtradeData->ChannelD[i].m_DChangeList.empty()) {
                DChange tmp;
                tmp.index = 0;
                tmp.val = val;
                pComtradeData->ChannelD[i].m_DChangeList.push_back(tmp);
            }
            if (val != pComtradeData->ChannelD[i].m_DChangeList.last().val) {
                pComtradeData->ChannelD[i].m_bChange = true;
                DChange tmpAdd;
                tmpAdd.index = section;
                tmpAdd.val = val;
                pComtradeData->ChannelD[i].m_DChangeList.push_back(tmpAdd);
            }
        }
        int section1 = index * 20000;
        if (section > section1)
            index++;
        if (oldindex != index) {
            int val = pis * index + 40;
            emit progress(val);
            oldindex = index;
        }
    }
    emit progress(100);
    usleep(10000);
    file.close();
    return errunit();
}

struct errunit ReadFileThread::ReadDatBinary(ComtradeData *pComtradeData, const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return errunit(_err_nofile, "File error Open *.dat");

    // 新增：检查文件是否为空
    qint64 filesize = file.size();
    if (filesize == 0) {
        file.close();
        return errunit(_err_nofile, "File is empty");
    }

    emit progress(40);
    QByteArray byt = file.readAll();
    filesize = byt.size();
    int dn = pComtradeData->m_nChnD / 16;
    if (pComtradeData->m_nChnD % 16 != 0) dn++;
    int secUnitSize = 4 + 4 + pComtradeData->m_nChnA * 2 + dn * 2;

    // 新增：检查文件大小是否满足最小要求
    if (filesize < secUnitSize) {
        qWarning() << "Binary file size" << filesize << "is smaller than one section size" << secUnitSize;
        qWarning() << "This may indicate a truncated .dat file";
        file.close();
        return errunit(_err_nofile, "Binary dat file is too small or corrupted");
    }

    char *pSt = byt.data();
    char *pD = (char *) calloc(pComtradeData->m_nChnD, sizeof(char));
    if (!pD) {
        file.close();
        return errunit(_err_nofile, "Memory allocation failed");
    }
    memset(pD, 0, sizeof(char) * pComtradeData->m_nChnD);

    int ps1 = pComtradeData->m_nTotalSection / 20000;
    if (ps1 <= 0) ps1 = 1;
    double pis = 60.0 / ps1;
    int index = 0;
    int oldindex = -1;
    for (int section = 0; section < pComtradeData->m_nTotalSection; section++) {
        if (m_State != 1) {
            if (pD) free(pD);
            file.close();
            return errunit(_err_exit, "forced return");
        }
        if (secUnitSize * (section + 1) > filesize) {
            pComtradeData->m_nTotalSection = section;
            for (vector<FreqInfoUnit>::iterator iter = pComtradeData->m_FreqInfo.begin();
                 iter != pComtradeData->m_FreqInfo.end(); ++iter) {
                if (iter->m_nSideNum > pComtradeData->m_nTotalSection) {
                    iter->m_nNum = pComtradeData->m_nTotalSection - (iter->m_nSideNum - iter->m_nNum);
                    iter->m_nSideNum = pComtradeData->m_nTotalSection;
                    if (iter != pComtradeData->m_FreqInfo.end() - 1) {
                        if (iter->m_nNum == 0)
                            pComtradeData->m_FreqInfo.erase(iter, pComtradeData->m_FreqInfo.end());
                        else
                            pComtradeData->m_FreqInfo.erase(++iter, pComtradeData->m_FreqInfo.end());
                    }
                    break;
                }
            }
            pComtradeData->m_nFreqNum = pComtradeData->m_FreqInfo.size();
            if (pD) free(pD);
            file.close();
            return errunit();
        }
        pSt = byt.data() + secUnitSize * section;

        // 读取时间戳 (大端序)
        int timestamp = readInt32BE(pSt);

        for (int i = 0; i < pComtradeData->m_nChnA; i++) {
            // Comtrade标准要求大端序传输，但某些系统可能生成小端序数据
            short tmpshort;
            if (isLittleEndian()) {
                // 当前系统是小端序，直接memcpy
                memcpy(&tmpshort, pSt + 4 + i * 2, 2);
            } else {
                // 当前系统是大端序，需要读取大端数据
                tmpshort = readInt16BE(pSt + 4 + i * 2);
            }
            pComtradeData->ChannelA[i].m_pFData[section] =
                    tmpshort * pComtradeData->ChannelA[i].m_fA + pComtradeData->ChannelA[i].m_fB;
            if (pComtradeData->ChannelA[i].m_max < fabs(pComtradeData->ChannelA[i].m_pFData[section]))
                pComtradeData->ChannelA[i].m_max = fabs(pComtradeData->ChannelA[i].m_pFData[section]);
            if (pComtradeData->ChannelA[i].m_valMax < pComtradeData->ChannelA[i].m_pFData[section])
                pComtradeData->ChannelA[i].m_valMax = pComtradeData->ChannelA[i].m_pFData[section];
            if (pComtradeData->ChannelA[i].m_valMin > pComtradeData->ChannelA[i].m_pFData[section])
                pComtradeData->ChannelA[i].m_valMin = pComtradeData->ChannelA[i].m_pFData[section];
        }
        int dst = 4 + pComtradeData->m_nChnA * 2;
        for (int i = 0; i < dn; i++) {
            short tmpshort;
            if (isLittleEndian()) {
                memcpy(&tmpshort, pSt + dst + i * 2, 2);
            } else {
                tmpshort = readInt16BE(pSt + dst + i * 2);
            }
            for (int j = 0; j < 16; j++) {
                if (i * 16 + j < pComtradeData->m_nChnD)
                    pD[i * 16 + j] = (char) ((tmpshort >> j) & 0x0001);
            }
        }
        int sec1 = section / 16;
        int sec2 = section % 16;
        for (int i = 0; i < pComtradeData->m_nChnD; i++) {
            int val = 0;
            if (pD[i] == 1) val = 1;
            if (pD[i] == 1)
                pComtradeData->ChannelD[i].m_pBasicData[sec1] |= (0x0001 << sec2);
            else
                pComtradeData->ChannelD[i].m_pBasicData[sec1] &= (~(0x0001 << sec2));
            if (pComtradeData->ChannelD[i].m_DChangeList.empty()) {
                DChange tmp;
                tmp.index = 0;
                tmp.val = val;
                pComtradeData->ChannelD[i].m_DChangeList.push_back(tmp);
            } else {
                if (val != pComtradeData->ChannelD[i].m_DChangeList.last().val) {
                    pComtradeData->ChannelD[i].m_bChange = true;
                    DChange tmpAdd;
                    tmpAdd.index = section;
                    tmpAdd.val = val;
                    pComtradeData->ChannelD[i].m_DChangeList.push_back(tmpAdd);
                }
            }
        }
        int section1 = index * 20000;
        if (section > section1)
            index++;
        if (oldindex != index) {
            int val = pis * index + 40;
            emit progress(val);
            oldindex = index;
        }
    }
    emit progress(100);
    usleep(10000);
    if (pD) free(pD);
    file.close();
    return errunit();
}

struct errunit ReadFileThread::ReadDat(ComtradeData *pComtradeData, const QString &datapath) {
    if (0 == pComtradeData->m_strFT.compare("BINARY", Qt::CaseInsensitive))
        return ReadDatBinary(pComtradeData, datapath);
    else
        return ReadDatANSI(pComtradeData, datapath);
}

void ReadFileThread::run() {
    usleep(1000);
    emit progress(20);
    struct errunit rt = ReadDat(m_pInfo, m_strPath);
    if (rt.rt == 0) {
        emit progress(101);
        m_State = 0;
    } else
        m_State = -1;
}

void ReadFileThread::slotStopRead() {
    m_State = -1;
    exit();
}

// 将特定通道的数据导出到外部文件
void ReadFileThread::ExportChannelDataToFile(ComtradeData *pComtradeData, int channelIndex, const QString &outputPath) {
    if (pComtradeData == nullptr || channelIndex >= pComtradeData->m_nChnA) {
        return;
    }

    QFile file(outputPath);
    // 以写入模式和纯文本模式打开
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);

        out << "Section,Value,AbsValue\n"; // 写入表头

        for (int sec = 0; sec < pComtradeData->m_nTotalSection; sec++) {
            double val = pComtradeData->ChannelA[channelIndex].m_pFData[sec];
            out << sec << "," << val << "," << fabs(val) << "\n";
        }

        file.close();
        qDebug() << "数据已成功导出到：" << outputPath;
    } else {
        qDebug() << "无法打开文件进行写入：" << outputPath;
    }
}