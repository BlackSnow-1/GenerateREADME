#include "impedancedlg.h"
#include <QLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDebug>
#include <QHeaderView>
#include <QPalette>
#include <QAction>
#include <QMessageBox>
#include "Dialog/impedanceselchn1dlg.h"
#include "Dialog/impedanceselchn2dlg.h"
///////////////////////////////////////////////////////////////////////////
//ImpedanceTableRow::ImpedanceTableRow()
//{
//    m_pBox = nullptr;
//    for(int i = 0;i<3;i++)
//    {
//        m_pItem[i]=nullptr;
//    }

//}
//void ImpedanceTableRow::CallMemory()
//{
//    m_pBox = new QCheckBox;
//    for(int i = 0;i<3;i++)
//    {
//        m_pItem[i]= new QTableWidgetItem;
//    }
//}
//void ImpedanceTableRow::SetItem(int index,const QString& str)
//{
//    if(index <0 || index >2)
//        return;
//    if(m_pItem[index] != nullptr)
//        m_pItem[index]->setData(Qt::DisplayRole,str);
//}
//void ImpedanceTableRow::SetColor(QColor col,QColor colbak)
//{
//    for(int i = 0;i<3;i++)
//    {
//        if(m_pItem[i] != nullptr)
//        {
//            m_pItem[i]->setTextColor(col);
//            m_pItem[i]->setBackgroundColor(colbak);
//        }
//    }
//}
///////////////////////////////////////////////////////////////////////////
ImpedanceDlg::ImpedanceDlg(ComtradeInfo *pInfo,bool ps,QWidget *parent)
    : QWidget{parent}
{
    m_RstList.clear();
    m_stT = m_endT = m_lT = m_rT = 0;
    m_CurShow = 0;
    m_pInfo = pInfo;
    m_startShow = true;
    if(ps)
        m_nPS = 0;
    else
        m_nPS = 1;
    QPushButton *pBtn = new QPushButton(tr("Choose Object"));
    connect(pBtn,SIGNAL(clicked()),this,SLOT(slotChooseObjectBtn()));
//    QPushButton *pBtn1 = new QPushButton(tr("Hide Unrelated"));
//    connect(pBtn1,SIGNAL(clicked()),this,SLOT(slotHideBtn()));
//    QPushButton *pBtn2 = new QPushButton(tr("Boundary Setup"));
//    connect(pBtn2,SIGNAL(clicked()),this,SLOT(slotBoundaryBtn()));
    m_pHideBtn = new QPushButton(tr("Hide Unrelated"));
    m_pHideBtn->setCheckable(true);
    connect(m_pHideBtn,SIGNAL(clicked()),this,SLOT(slotBtnHide()));
    m_pPlay = new QToolButton;
    m_pPlay->setCheckable(true);
    QPixmap mp(":res/Icon/Play.ico");
    m_pPlay->setIcon(mp);
    m_pPlay->setIconSize(QSize(30,30));
    connect(m_pPlay,SIGNAL(toggled(bool)),this,SLOT(slotPlay(bool)));
    for(int i = 0;i<4;i++)
        m_Val[i] = 0;
    for(int i = 0;i<3;i++)
        m_nChk[i] = 0;
    pBtn->setMaximumWidth(120);
    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->addWidget(pBtn);
    pH1->addWidget(m_pHideBtn);
    pH1->addSpacing(160);
    pH1->addWidget(m_pPlay);
    pH1->setAlignment(Qt::AlignLeft);
//    pH1->addStretch();
    QLabel *pLabel1 = new QLabel(tr("Plot Track"));
    m_pSpinBox1 = new QSpinBox;
    m_pSpinBox1->setRange(1,1000);
    m_pSpinBox1->setSingleStep(10);
    m_pSpinBox1->setValue(10);
    m_pSpinBox1->setSuffix(tr(" ms/Point"));
    QLabel *pLabel2 = new QLabel(tr("Sample intervals"));
    m_pSpinBox2 = new QSpinBox;
    int xx = 1000;
    if(xx > pInfo->m_Data.m_nTotalSection/10)
        xx = pInfo->m_Data.m_nTotalSection/10;
    m_pSpinBox2->setRange(0,xx);
    m_pSpinBox2->setValue(0);
    m_pSpinBox2->setSuffix(tr(" Point"));
    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addWidget(pLabel1);
    pH2->addWidget(m_pSpinBox1);
    pH2->addWidget(pLabel2);
    pH2->addWidget(m_pSpinBox2);
//    pH2->addStretch();
    m_pTable1 = new QTableWidget;
    m_pTable1->setMaximumHeight(133);
    m_pTable1->setMinimumHeight(133);
    m_pTable1->setMaximumWidth(380);
    m_pTable1->setMinimumWidth(380);
    m_pTable1->setColumnCount(4);
    QStringList headerDriveList;
    headerDriveList<<""<<tr("Phase")<<tr("Mod.")<<tr("Vector");
    m_pTable1->setHorizontalHeaderLabels(headerDriveList);
    m_pTable1->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTable1->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTable1->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pTable1->verticalHeader()->setHidden(true);
    m_pTable1->setColumnWidth(0,20);
    m_pTable1->setColumnWidth(1,55);
    m_pTable1->setColumnWidth(2,149);
    m_pTable1->setColumnWidth(3,149);
    QColor col[3] ={QColor(192,192,0),QColor(0,200,0),QColor(200,0,0)};
    QColor colbak[3] = {QColor(255,255,255),QColor(210,210,210),QColor(255,255,255)};
    QString strRow[3]={"Za","Zb","Zc"};
//    for(int i = 0;i<3;i++)
//    {
//        m_Row[i].CallMemory();
//        connect(m_Row[i].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotRowCheck(int)));
//        m_Row[i].m_pBox->setChecked(true);
//        m_Row[i].m_pBox->setObjectName(QString("%1").arg(i));
//        m_Row[i].SetColor(col[i],colbak[i]);
//        m_Row[i].SetItem(0,strRow[i]);
//        m_pTable1->insertRow(i);
//        m_pTable1->setCellWidget(i,0,m_Row[i].m_pBox);
//        for(int j = 0;j<3;j++)
//        {
//            if(m_Row[i].m_pItem[j] != nullptr)
//                m_pTable1->setItem(i,j+1,m_Row[i].m_pItem[j]);
//        }
//    }
    for(int i = 0;i<3;i++)
    {
        QCheckBox *pBox = new QCheckBox;
        connect(pBox,SIGNAL(stateChanged(int)),this,SLOT(slotRowCheck(int)));
        pBox->setChecked(true);
        pBox->setObjectName(QString("%1").arg(i));
        m_pTable1->insertRow(i);
        m_pTable1->setCellWidget(i,0,pBox);
        m_pTable1->setItem(i,1,new QTableWidgetItem(strRow[i]));
        m_pTable1->item(i,1)->setTextColor(col[i]);
        m_pTable1->item(i,1)->setBackgroundColor(colbak[i]);
        for(int j = 2;j<4;j++)
        {
            m_pTable1->setItem(i,j,new QTableWidgetItem(""));
            m_pTable1->item(i,j)->setTextColor(col[i]);
            m_pTable1->item(i,j)->setBackgroundColor(colbak[i]);
        }
    }
    m_pTable2 = new QTableWidget;
    m_pTable2->setColumnCount(1);
    m_pTable2->setMaximumWidth(380);
    m_pTable2->setMinimumWidth(380);
    QStringList headerDriveList1;
    headerDriveList1<<tr("Related Channels");
    m_pTable2->setHorizontalHeaderLabels(headerDriveList1);
    m_pTable2->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTable2->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTable2->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pTable2->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_pTable2->verticalHeader()->setHidden(true);
//    QPushButton *pPlot = new QPushButton(tr("Plot Track"));
////    m_pPause = new QPushButton("||");
////    connect(m_pPause,SIGNAL(clicked()),this,SLOT(slotPause()));
////    m_pPause->setEnabled(false);
////    pPause->setCheckable(true);
////    m_pRePlay = new QPushButton("RR");
////    m_pRePlay->setEnabled(false);
////    connect(m_pRePlay,SIGNAL(clicked()),this,SLOT(slotReplay()));

//    QHBoxLayout *pH3 = new QHBoxLayout;
//    pH3->addWidget(pPlot);
//    pH3->addSpacing(40);
//    pH3->addWidget(m_pPlay);
//    pH3->addWidget(m_pPause);
//    pH3->addWidget(m_pRePlay);

    QVBoxLayout *pL = new QVBoxLayout;
    pL->addLayout(pH1);
    pL->addLayout(pH2);
//    pL->addLayout(pH3);
    pL->addWidget(m_pTable1);
    pL->addWidget(m_pTable2);

    m_pChart = new ImpedanceChart;
    connect(this,SIGNAL(signalZoomIn()),m_pChart,SLOT(slotZoomIn()));
    connect(this,SIGNAL(signalZoomOut()),m_pChart,SLOT(slotZoomOut()));
    connect(this,SIGNAL(signalZoomR()),m_pChart,SLOT(slotZoomR()));
    QToolButton *pBtnZ1 = new QToolButton;
    pBtnZ1->setIcon(QIcon(":/res/Icon/ZoomP.ico"));
    pBtnZ1->setIconSize(QSize(40,40));
    pBtnZ1->setFixedSize(40,40);
    connect(pBtnZ1,SIGNAL(clicked()),this,SLOT(slotZoomIn()));

    QToolButton *pBtnZ2 = new QToolButton;
    connect(pBtnZ2,SIGNAL(clicked()),this,SLOT(slotZoomOut()));
    pBtnZ2->setIcon(QIcon(":/res/Icon/ZoomS.ico"));
    pBtnZ2->setIconSize(QSize(40,40));
    pBtnZ2->setFixedSize(40,40);

    QToolButton *pBtnZ3 = new QToolButton;
    connect(pBtnZ3,SIGNAL(clicked()),this,SLOT(slotZoomR()));
    pBtnZ3->setIcon(QIcon(":/res/Icon/ZoomR.ico"));
    pBtnZ3->setIconSize(QSize(40,40));
    pBtnZ3->setFixedSize(40,40);

    QVBoxLayout *pV = new QVBoxLayout;
    pV->addWidget(pBtnZ1);
    pV->addWidget(pBtnZ2);
    pV->addWidget(pBtnZ3);
    pV->setSizeConstraint(QLayout::SetFixedSize);
    pV->addStretch();
    QHBoxLayout *pR = new QHBoxLayout;
    pR->addWidget(m_pChart);
    pR->addLayout(pV);

    QHBoxLayout *pMain = new QHBoxLayout(this);
//    pL->setSizeConstraint(QLayout::SetFixedSize);
    pMain->addLayout(pL);
    pMain->addLayout(pR);
    m_pMenu = new QMenu;
    QAction *pAction1 = new QAction(tr("[Ux / (Ix+kIo)]"));
    connect(pAction1,SIGNAL(triggered()),this,SLOT(slotAction1()));
    m_pMenu->addAction(pAction1);
    QAction *pAction2 = new QAction(tr("[Ux / Ix]"));
    connect(pAction2,SIGNAL(triggered()),this,SLOT(slotAction2()));
    m_pMenu->addAction(pAction2);
    m_pTimer = new QTimer(this);
    m_pTimer->setSingleShot(false);
    connect(m_pTimer,SIGNAL( timeout()),this,SLOT(slotTimerOut()));
}
void ImpedanceDlg::RefreshTable1()
{
    if(m_RstList.size() != 3)
        return;
    for(int i = 0;i<3;i++)
    {
        QString str = QString("%1%2%3%4%5").arg(QString::number(m_RstList[i].val,'f',2))
                                           .arg(tr("-OM"))
                                           .arg(tr("ang"))
                                           .arg(QString::number(m_RstList[i].angle,'f',2))
                                           .arg(tr("deg"));
        m_pTable1->item(i,2)->setData(Qt::DisplayRole,str);
//        qDebug()<<"rst:  "<<str;
        str = QString("%1%2+j%3%4").arg(QString::number(m_RstList[i].xR,'f',2))
                                   .arg(tr("-OM"))
                                   .arg(QString::number(m_RstList[i].xJ,'f',2))
                                   .arg(tr("-OM"));
        m_pTable1->item(i,3)->setData(Qt::DisplayRole,str);
    }

}
void ImpedanceDlg::SetTable2(QStringList &list1,QStringList &list2,QStringList &list3,QStringList &list4)
{
    int c = m_pTable2->rowCount();
    for(int i = c-1;i>=0;i--)
    {
        m_pTable2->removeRow(i);
    }
    QColor col[3] ={QColor(192,192,0),QColor(0,200,0),QColor(200,0,0)};
    QColor colbak[3] = {QColor(255,255,255),QColor(210,210,210),QColor(255,255,255)};
    int index = 0;

    if(list1.size() != 3 && list2.size() != 3 &&list3.size() != 3 &&list4.size() != 3)
        return;
    else
    {
        for(int i = 0;i<3;i++)
        {
            if(list1.size() == 3)
            {
                m_pTable2->insertRow(index);
                QTableWidgetItem *pTmp =new QTableWidgetItem(list1[i]);
                pTmp->setTextColor(col[i]);
                pTmp->setBackgroundColor(colbak[i]);
                m_pTable2->setItem(index,0,pTmp);
                index++;
            }
            if(list2.size() == 3)
            {
                m_pTable2->insertRow(index);
                QTableWidgetItem *pTmp =new QTableWidgetItem(list2[i]);
                pTmp->setTextColor(col[i]);
                pTmp->setBackgroundColor(colbak[i]);
                m_pTable2->setItem(index,0,pTmp);
                index++;
            }
            if(list3.size() == 3)
            {
                m_pTable2->insertRow(index);
                QTableWidgetItem *pTmp =new QTableWidgetItem(list3[i]);
                pTmp->setTextColor(col[i]);
                pTmp->setBackgroundColor(colbak[i]);
                m_pTable2->setItem(index,0,pTmp);
                index++;
            }
            if(list4.size() == 3)
            {
                m_pTable2->insertRow(index);
                QTableWidgetItem *pTmp =new QTableWidgetItem(list4[i]);
                pTmp->setTextColor(col[i]);
                pTmp->setBackgroundColor(colbak[i]);
                m_pTable2->setItem(index,0,pTmp);
                index++;
            }
        }
    }
}
//void ImpedanceDlg::GetComplexData(QStringList &listV,QStringList &listA1,QStringList &listA2,QStringList &listA3)
//{
//    int num = m_strListV1.size();
//    for(int i = 0;i<num;i++)
//    {
//        QStringList list =
//    }
//}
void ImpedanceDlg::GetChnList(QStringList &listV,QStringList &listA1,QStringList &listA2,QStringList &listA3)
{
    m_ChnList.clear();
    if(listV.size() == 3)
    {
        for(int i = 0;i<3;i++)
        {
            QStringList list = listV[i].split(":");
            if(list.size()<=0)
                continue;
            m_ChnList.push_back(list[0].toInt());
        }
    }
    if(listA1.size() == 3)
    {
        for(int i = 0;i<3;i++)
        {
            QStringList list = listA1[i].split(":");
            if(list.size()<=0)
                continue;
            m_ChnList.push_back(list[0].toInt());
        }
    }
    if(listA2.size() == 3)
    {
        for(int i = 0;i<3;i++)
        {
            QStringList list = listA2[i].split(":");
            if(list.size()<=0)
                continue;
            m_ChnList.push_back(list[0].toInt());
        }
    }
    if(listA3.size() == 3)
    {
        for(int i = 0;i<3;i++)
        {
            QStringList list = listA3[i].split(":");
            if(list.size()<=0)
                continue;
            m_ChnList.push_back(list[0].toInt());
        }
    }
}
bool ImpedanceDlg::GetResult()
{
    m_RstList.clear();
    QStringList listV,listA1,listA2,listA3;
    if(m_CurShow  == 1)
    {
        listV = m_strListV1;
        listA1 = m_strListA11;
        listA2 = m_strListA12;
        listA3 = m_strListA13;
    }
    else
    {
        listV = m_strListV2;
        listA1 = m_strListA21;
        listA2 = m_strListA22;
        listA3 = m_strListA23;
    }
    if(listV.size() != 3)
        return false;
    int numA = 0;
    QStringList listA;
    if(listA1.size()==3)
    {
        listA=listA1;
        numA++;
    }
    if(listA2.size()==3)
    {
        for(int i = 0;i<3;i++)
            listA.push_back(listA2[i]);
        numA++;
    }
    if(listA3.size() == 3)
    {
        for(int i = 0;i<3;i++)
            listA.push_back(listA3[i]);
        numA++;
    }
    int numPoint=0;
    int T = m_lT;
    for(int i = 0;i<m_pInfo->m_Data.m_nFreqNum;i++)
    {
        if(T <m_pInfo->m_Data.m_FreqInfo[i].m_nSideNum)
        {
            numPoint = m_pInfo->m_Data.m_FreqInfo[i].m_nFreq/m_pInfo->m_Data.m_nLineFreq;
            break;
        }
    }
    double *pTdata = (double*)calloc(numPoint,sizeof(double));
    if(pTdata == nullptr)
        return false;
    std::complex<double>  V[3],A[9];
    int index = 0;

    int dataps;
    double primary=1,secondary=1;
    bool bonce = true;
    for(int i = 0;i<3;i++)//V A B C
    {
        //找到通道数据V
        QStringList strList = listV[i].split(":");
        if(strList.size() != 2)
            continue;
        int chn = strList[0].toInt();
        if(chn <=0)
            continue;
        for(vector<ChnDataA>::iterator iter = m_pInfo->m_Data.ChannelA.begin();iter != m_pInfo->m_Data.ChannelA.end();++iter)
        {
            if(iter->m_nAn == chn)
            {
                if(bonce)
                {
                    bonce = false;
                    dataps = iter->m_nPS;
                    primary = iter->m_fPrimary;
                    secondary = iter->m_fSecondary;
                }
                memset(pTdata,0,sizeof(double)*numPoint);
                int t = GetCalPoint(m_pInfo,T,iter->m_pFData,numPoint,pTdata);
                double f1 = V[i].real(),f2=V[i].imag();
                get_wave_base_value(numPoint,pTdata,f1,f2);
                if(t != T)
                {
                    int redusePt = T-t;
                    GetCompensate(V[i],redusePt,numPoint,V[i]);
                }
            }
        }
    }
    for(int i = 0;i<listA.size();i++)
    {
        QStringList strList = listA[i].split(":");
        if(strList.size() != 2)
            continue;
        int chn = strList[0].toInt();
        if(chn <=0)
            continue;
        for(vector<ChnDataA>::iterator iter = m_pInfo->m_Data.ChannelA.begin();iter != m_pInfo->m_Data.ChannelA.end();++iter)
        {
            if(iter->m_nAn == chn)
            {
                memset(pTdata,0,sizeof(double)*numPoint);
                int t = GetCalPoint(m_pInfo,T,iter->m_pFData,numPoint,pTdata);
                double f1=A[i].real(),f2=A[i].imag();
                get_wave_base_value(numPoint,pTdata,f1,f2);
                if(t != T)
                {
                    int redusePt = T-t;
                    GetCompensate(A[i],redusePt,numPoint,A[i]);
                }
            }
        }
    }
    QColor col[3] = {Qt::yellow,Qt::green,Qt::red};
//    double angadd = sidePt*360.0/numPoint;
    QString str[3]={"Za","Zb","Zc"};
    if(m_CurShow == 1)
    {
        std::complex<double> rst[3];
        std::complex<double> z1(m_Val[0],m_Val[1]);

        //z1._Val[0] = m_Val[0];
        //z1._Val[1] = m_Val[1];
        std::complex<double> z0(m_Val[2],m_Val[3]);
        //z0._Val[0] = m_Val[2];
        //z0._Val[1] = m_Val[3];
        calc_earth_impedance(V,A,numA,m_nChk,z1,z0,rst);
        for(int i = 0;i<3;i++)
        {
            double valTmp;
            ImpedanceUnit tmp;
            get_complex_amp_ang_1(rst[i],valTmp,tmp.angle);
            if(m_nPS == 0)
            {
                if(dataps == 1)
                {
                    tmp.xR=ComtradeInfo::GetPfromS(rst[i].real(),primary,secondary);
                    tmp.xJ=ComtradeInfo::GetPfromS(rst[i].imag(),primary,secondary);
                    tmp.val=ComtradeInfo::GetPfromS(valTmp,primary,secondary);
                }
                else
                {
                    tmp.xR = rst[i].real();
                    tmp.xJ = rst[i].imag();
                    tmp.val = valTmp;
                }
            }
            else
            {
                if(dataps == 0)
                {
                    tmp.xR=ComtradeInfo::GetSfromP(rst[i].real(),primary,secondary);
                    tmp.xJ=ComtradeInfo::GetSfromP(rst[i].imag(),primary,secondary);
                    tmp.val=ComtradeInfo::GetSfromP(valTmp,primary,secondary);
                }
                else
                {
                    tmp.xR = rst[i].real();
                    tmp.xJ = rst[i].imag();
                    tmp.val = valTmp;
                }
            }
            tmp.R = sqrt(tmp.xR*tmp.xR+tmp.xJ*tmp.xJ);
            tmp.col = col[i];
            tmp.strName = str[i];
            m_RstList.push_back(tmp);
        }
        if(pTdata)
            free(pTdata);
        return true;
    }
    else if(m_CurShow == 2)
    {
        std::complex<double> rst[3];
        calc_phase_impedance(V,A,numA,rst);
        for(int i = 0;i<3;i++)
        {
            double valTmp;
            ImpedanceUnit tmp;
            get_complex_amp_ang_1(rst[i],valTmp,tmp.angle);
            if(m_nPS == 0)
            {
                if(dataps == 1)
                {
                    tmp.xR=ComtradeInfo::GetPfromS(rst[i].real(),primary,secondary);
                    tmp.xJ=ComtradeInfo::GetPfromS(rst[i].imag(),primary,secondary);
                    tmp.val=ComtradeInfo::GetPfromS(valTmp,primary,secondary);
                }
                else
                {
                    tmp.xR = rst[i].real();
                    tmp.xJ = rst[i].imag();
                    tmp.val = valTmp;
                }
            }
            else
            {
                if(dataps == 0)
                {
                    tmp.xR=ComtradeInfo::GetSfromP(rst[i].real(),primary,secondary);
                    tmp.xJ=ComtradeInfo::GetSfromP(rst[i].imag(),primary,secondary);
                    tmp.val=ComtradeInfo::GetSfromP(valTmp,primary,secondary);
                }
                else
                {
                    tmp.xR = rst[i].real();
                    tmp.xJ = rst[i].imag();
                    tmp.val = valTmp;
                }
            }
            tmp.R = sqrt(tmp.xR*tmp.xR+tmp.xJ*tmp.xJ);
            tmp.col = col[i];
            tmp.strName = str[i];
            m_RstList.push_back(tmp);
        }
        if(pTdata)
            free(pTdata);
        return true;
    }
    if(pTdata)
        free(pTdata);
    return false;
}
void ImpedanceDlg::slotChooseObjectBtn()
{
//    qDebug()<<"slotChooseObject";
    m_pMenu->exec(QCursor::pos());
}
void ImpedanceDlg::slotHideBtn()//隐藏
{
//    qDebug()<<"slot Hide Unrelated";
}
void ImpedanceDlg::slotBoundaryBtn()//边界设置
{
//    qDebug()<<"Boundary Setup";
}
void ImpedanceDlg::slotZoomIn()
{
    emit signalZoomIn();
}
void ImpedanceDlg::slotZoomOut()
{
    emit signalZoomOut();
}
void ImpedanceDlg::slotZoomR()
{
    emit signalZoomR();
}
void ImpedanceDlg::slotRowCheck()
{

}
void ImpedanceDlg::slotAction1()
{
    ImpedanceSelChn1Dlg dlg(m_pInfo,m_strListV1,m_strListA11,m_strListA12,m_strListA13,m_Val,m_nChk);
    if(dlg.exec() == QDialog::Accepted)
    {
        m_CurShow = 1;
        m_strListV1 = dlg.m_ListV;
        m_strListA11 = dlg.m_ListA1;
        m_strListA12 = dlg.m_ListA2;
        m_strListA13 = dlg.m_ListA3;
        m_ChnList.clear();

        for(int i = 0;i<4;i++)
            m_Val[i] = dlg.m_Val[i];
        for(int i = 0;i<3;i++)
            m_nChk[i] = dlg.m_Chk[i];
        GetChnList(m_strListV1,m_strListA11,m_strListA12,m_strListA13);
        SetTable2(m_strListV1,m_strListA11,m_strListA12,m_strListA13);
        GetResult();
        RefreshTable1();
        m_pChart->SetData(m_RstList);
        slotBtnHide();
    }
}
void ImpedanceDlg::slotAction2()
{
    ImpedanceSelChn2Dlg dlg2(m_pInfo,m_strListV2,m_strListA21,m_strListA22,m_strListA23);
    if(dlg2.exec() == QDialog::Accepted)
    {
        m_CurShow = 2;
        m_strListV2 = dlg2.m_ListV;
        m_strListA21 = dlg2.m_ListA1;
        m_strListA22 = dlg2.m_ListA2;
        m_strListA23 = dlg2.m_ListA3;
        GetChnList(m_strListV2,m_strListA21,m_strListA22,m_strListA23);
        GetResult();
        SetTable2(m_strListV2,m_strListA21,m_strListA22,m_strListA23);
        RefreshTable1();
        m_pChart->SetData(m_RstList);
        slotBtnHide();
    }
}

void ImpedanceDlg::slotLT(int T)
{
    m_lT = T;
    GetResult();
    RefreshTable1();
    m_pChart->SetData(m_RstList);
}
void ImpedanceDlg::slotRT(int T)
{
    m_rT = T;
}
void ImpedanceDlg::slotPS(int ps)
{
    m_nPS = ps;
}
void ImpedanceDlg::slotPlay(bool show)
{
    if(show)
    {
        if(m_RstList.size() != 3)
        {
            m_pPlay->setChecked(false);
//            m_pPause->setEnabled(false);
//            m_pRePlay->setEnabled(false);
            m_pSpinBox1->setEnabled(true);
            m_pSpinBox2->setEnabled(true);
            QMessageBox::warning(this,tr("Play"),tr("No Result!"));
            return;
        }
        if(m_lT == m_rT)
        {
            m_pPlay->setChecked(false);
//            m_pPause->setEnabled(false);
//            m_pRePlay->setEnabled(false);
            m_pSpinBox1->setEnabled(true);
            m_pSpinBox2->setEnabled(true);
            QMessageBox::warning(this,tr("Play"),tr("The Start Point is equal to the End Point!"));
            return;
        }
        if(m_lT>m_rT)
        {
            swap(m_lT,m_rT);
            emit signalReLT(m_lT);
            emit signalReRT(m_rT);
        }
        if(m_startShow)
        {
            m_startShow = false;
            m_stT=m_lT;
            m_endT= m_rT;
        }

//        m_pPause->setEnabled(true);
//        m_pRePlay->setEnabled(true);
        m_pSpinBox1->setEnabled(false);
        m_pSpinBox2->setEnabled(false);
        int time = m_pSpinBox1->value();
        m_pTimer->start(time);
    }
    else
    {
//        m_pRePlay->setEnabled(false);
        m_pSpinBox1->setEnabled(true);
        m_pSpinBox2->setEnabled(true);
        if(m_pTimer->isActive())
            m_pTimer->stop();
    }

}
void ImpedanceDlg::slotPause()
{

}
void ImpedanceDlg::slotReplay()
{
    m_lT = m_stT;
    m_rT= m_endT;
    emit signalReLT(m_lT);
    emit signalReRT(m_rT);
    slotPlay(true);
}
void ImpedanceDlg::slotTimerOut()
{
    int interval = m_pSpinBox2->value()+1;
    m_lT +=interval;
    if(m_lT > m_endT)
    {
        m_lT = m_endT;
    }
    GetResult();
    RefreshTable1();
    m_pChart->SetData(m_RstList);
    emit signalReLT(m_lT);
    if(m_lT == m_endT)
    {
        m_startShow = true;
        m_pPlay->setChecked(false);
        slotPlay(false);
    }
}
void ImpedanceDlg::slotBtnHide()
{
    if(m_pHideBtn->isChecked())
    {
        if(m_ChnList.size() == 0)
        {
            m_pHideBtn->setChecked(false);
            emit hidelistSignal(0,m_ChnList);
            return;
        }
        emit hidelistSignal(3,m_ChnList);
    }
    else
        emit hidelistSignal(0,m_ChnList);
}
void ImpedanceDlg::slotDockCloseBtn()
{
    m_pHideBtn->setChecked(false);
}
