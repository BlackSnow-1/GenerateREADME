#include "vectordlg.h"
#include "DrawDefinition.h"
#include "Dialog/vectorselchndlg.h"
#include<QDebug>
#include<QHBoxLayout>
#include<QVBoxLayout>
#include<QHeaderView>
////////////////////////////////////////////////////////////////////////////////////
VectorTable::VectorTable()
{
//    for(int i = 0;i< 4;i++)
//        m_Item[i] = new QTableWidgetItem;
//    m_Item[0].setCheckState(Qt::Checked);
//    m_Box.setChecked(true);
}

void VectorTable::SetItem(int index,const QString& str)
{
//    QCheckBox *m_pChk;
//    QTableWidgetItem *m_pItem[4];
    if(index <0 || index >4)
        return;
    m_Item[index].setData(Qt::DisplayRole,str);
}
void VectorTable::SetItem(const QStringList &strList)
{
    int sz = strList.size();
    if(sz>4)sz = 4;
    for(int i = 0;i<4;i++)
    {
        m_Item[i].setData(Qt::DisplayRole,strList[i]);
    }
}


////////////////////////////////////////////////////////////////////////////////////
VectorDlg::VectorDlg(ComtradeInfo *pInfo,bool ps,QWidget *parent)
    : QWidget{parent}
{
    m_pInfo = pInfo;
    m_lT=0;
    m_rT=0;
    if(ps)
        m_nPS = 0;
    else
        m_nPS = 1;
    setWindowTitle(tr("Vector"));
//上端
    m_pChooseChn = new QPushButton(tr("Choose Object"));
    connect(m_pChooseChn,SIGNAL(clicked()),this,SLOT(slotBtnSelectChn()));
    m_pHideBtn = new QPushButton(tr("Hide Unrelated"));
    m_pHideBtn->setCheckable(true);
    connect(m_pHideBtn,SIGNAL(clicked()),this,SLOT(slotBtnHide()));
    m_pBox = new QComboBox;
    m_pBox->addItem(tr("Reference Vector"));
    m_pBox->addItem(tr("Revolving Vector"));
    connect(m_pBox,SIGNAL(currentIndexChanged(int)),this,SLOT(slotBoxChanged(int)));
    m_pT2Chk = new QCheckBox(tr("Show T2"));
    m_pT2Chk->setCheckState(Qt::Checked);
    connect(m_pT2Chk,SIGNAL(stateChanged(int)),this,SLOT(slotT2ChkBox(int)));
    QHBoxLayout *pTop = new QHBoxLayout;
    pTop->addWidget(m_pChooseChn);
    pTop->addWidget(m_pHideBtn);
    pTop->addWidget(m_pBox);
    pTop->addWidget(m_pT2Chk);
    pTop->addStretch();
//左侧
    QPixmap mp[3];
    mp[0].load(":/res/Icon/ZoomP.ico");
    mp[1].load(":/res/Icon/ZoomS.ico");
    mp[2].load(":/res/Icon/ZoomR.ico");
    m_pL = new VectorChart;
    for(int i = 0;i<6;i++)
    {
        m_pBtnL[i] = new QToolButton;//(QIcon(mp[i%3]));
        m_pBtnL[i]->setIcon(QIcon(mp[i%3]));
        m_pBtnL[i]->setIconSize(QSize(40,40));
        m_pBtnL[i]->setFixedSize(40,40);
    }
    connect(m_pBtnL[0],SIGNAL(clicked()),m_pL,SLOT(slotZoomIn_1()));
    connect(m_pBtnL[1],SIGNAL(clicked()),m_pL,SLOT(slotZoomOut_1()));
    connect(m_pBtnL[2],SIGNAL(clicked()),m_pL,SLOT(slotZoomR_1()));
    connect(m_pBtnL[3],SIGNAL(clicked()),m_pL,SLOT(slotZoomIn_2()));
    connect(m_pBtnL[4],SIGNAL(clicked()),m_pL,SLOT(slotZoomOut_2()));
    connect(m_pBtnL[5],SIGNAL(clicked()),m_pL,SLOT(slotZoomR_2()));
    QVBoxLayout *pL1 = new QVBoxLayout;
    for(int i = 0;i<3;i++)
        pL1->addWidget(m_pBtnL[i]);
    pL1->addStretch();
    for(int i = 3;i<6;i++)
        pL1->addWidget(m_pBtnL[i]);
    QHBoxLayout *pL2 = new QHBoxLayout;
    pL2->addWidget(m_pL);
    pL2->addLayout(pL1);

    m_pTableL = new QTableWidget;
    m_pTableL->setColumnCount(5);
    // connect(m_pTableL,SIGNAL(cellChanged(int, int)),this,SLOT(slotCheckBox_L(int,int)));

    QVBoxLayout *pLMain = new QVBoxLayout;
    pLMain->addLayout(pL2);
    pLMain->addWidget(m_pTableL);
    pLMain->setStretch(0,2);
    pLMain->setStretch(1,1);
    m_pLGrp = new QGroupBox("T1");
    m_pLGrp->setLayout(pLMain);

//右侧
    m_pR = new VectorChart;
    for(int i = 0;i<6;i++)
    {
        m_pBtnR[i] = new QToolButton;//QPushButton(QIcon(mp[i%3]),"");
        m_pBtnR[i]->setIcon(mp[i%3]);
        m_pBtnR[i]->setIconSize(QSize(40,40));
        m_pBtnR[i]->setFixedSize(40,40);
    }
    connect(m_pBtnR[0],SIGNAL(clicked()),m_pR,SLOT(slotZoomIn_1()));
    connect(m_pBtnR[1],SIGNAL(clicked()),m_pR,SLOT(slotZoomOut_1()));
    connect(m_pBtnR[2],SIGNAL(clicked()),m_pR,SLOT(slotZoomR_1()));
    connect(m_pBtnR[3],SIGNAL(clicked()),m_pR,SLOT(slotZoomIn_2()));
    connect(m_pBtnR[4],SIGNAL(clicked()),m_pR,SLOT(slotZoomOut_2()));
    connect(m_pBtnR[5],SIGNAL(clicked()),m_pR,SLOT(slotZoomR_2()));
    QVBoxLayout *pR1 = new QVBoxLayout;
    for(int i = 0;i<3;i++)
    pR1->addWidget(m_pBtnR[i]);
    pR1->addStretch();
    for(int i = 3;i<6;i++)
    pR1->addWidget(m_pBtnR[i]);
    QHBoxLayout *pR2 = new QHBoxLayout;
    pR2->addWidget(m_pR);
    pR2->addLayout(pR1);

    m_pTableR = new QTableWidget;
    m_pTableR->setColumnCount(5);
    // connect(m_pTableR,SIGNAL(cellChanged(int, int)),this,SLOT(slotCheckBox_R(int,int)));
    QVBoxLayout *pRMain = new QVBoxLayout;
    pRMain->addLayout(pR2);
    pRMain->addWidget(m_pTableR);
    pRMain->setStretch(0,2);
    pRMain->setStretch(1,1);
    m_pRGrp = new QGroupBox("T2");
    m_pRGrp->setLayout(pRMain);

    QHBoxLayout *pBot = new QHBoxLayout;

    pBot->addWidget(m_pLGrp);
    pBot->addWidget(m_pRGrp);

    QVBoxLayout *pMain = new QVBoxLayout(this);
    pMain->addLayout(pTop);
    pMain->addLayout(pBot);
    SetTable(0);
    SetTable(1);
    GetValue(0);
    GetValue(1);
    CorrectVal(m_pBox->currentIndex(),m_ChnRstListL);
    CorrectVal(m_pBox->currentIndex(),m_ChnRstListR);
    RefreshTable(m_ChnRstListL,m_TableListL);
    RefreshTable(m_ChnRstListR,m_TableListR);
    ShowChart(m_ChnRstListL,m_L1,m_L2,m_pL,true);
    ShowChart(m_ChnRstListR,m_R1,m_R2,m_pR,true);
}
void VectorDlg::SetMaxVal()
{
    m_MaxVal = -10000;
    for(int i = 0;i<m_ChnList.size();i++)
    {
        int chn = m_ChnList[i];
        vector<ChnDataA>::iterator iter = m_pInfo->m_Data.GetChnA(chn);
        if(m_MaxVal<iter->m_max)
            m_MaxVal = iter->m_max;
    }
}
int VectorDlg::SetList(QStringList &list)
{
    int szn = list.size();
    if(szn==0)
    {
        m_ChnList.clear();
        m_strChnList.clear();
        return 0;
    }
    QList<int>  chnList;
    for(int i = 0;i<szn;i++)
    {
        QStringList tmplist = list[i].split(':');
        if(tmplist.size() < 2)
            continue;
        chnList.push_back(tmplist[0].toInt());
    }
    if(chnList == m_ChnList)
    {
        return false;
    }
    m_ChnList.clear();
    m_ChnList = chnList;
    m_strChnList = list;
//    qDebug()<<m_ChnList;
//    qDebug()<<m_strChnList;
    SetMaxVal();
    return szn;
}
void VectorDlg::GetValue(int LorR )//0 L 1 R
{
    int T=0;
    if(LorR==0)
    {
        T = m_lT;
    }
    else
    {
        T = m_rT;
    }
    int num=0;
    for(int i = 0;i<m_pInfo->m_Data.m_nFreqNum;i++)
    {
        if(T<m_pInfo->m_Data.m_FreqInfo[i].m_nSideNum)
        {
            num = m_pInfo->m_Data.m_FreqInfo[i].m_nFreq/m_pInfo->m_Data.m_nLineFreq;
            break;
        }
    }
    double *pTdata = (double*)calloc(num,sizeof(double));
    if(pTdata == nullptr)
        return;
    if(LorR == 0) m_ChnRstListL.clear();
    else    m_ChnRstListR.clear();
    for(int i = 0;i<m_ChnList.size();i++)
    {
        for(vector<ChnDataA>::iterator iter = m_pInfo->m_Data.ChannelA.begin();iter != m_pInfo->m_Data.ChannelA.end();++iter)
        {
            if(iter->m_nAn == m_ChnList[i])
            {
                VectorResultUnit tmp;
                int t = GetCalPoint(m_pInfo,T,iter->m_pFData,num,pTdata);
                if(t ==-1)
                    break;
                std::complex<double> cd;
                double f1 = cd.real(),f2 = cd.imag();
                get_wave_base_value(num,pTdata,f1,f2);
//                get_wave_base_value(num,pTdata,tmp.xr,tmp.xi);
                if(t != T)//边界问题
                {
                    int reduseT = abs(T-t);
//                    double unit = 360.0/num;
                    GetCompensate(cd,reduseT,num,cd);
//                    tmp.ang = getAngle(tmp.ang + (T-t)*unit);
                }
                get_complex_amp_ang(cd,tmp.val,tmp.ang);
                tmp.xr = cd.real();
                tmp.xi = cd.imag();
                tmp.chn = iter->m_nAn;

                tmp.r = sqrt(tmp.xi*tmp.xi +tmp.xr*tmp.xr);
                if(m_nPS == 0)
                {
                    if(iter->m_nPS == 0)
                    {}
                    else
                    {
                        tmp.val = ComtradeInfo::GetPfromS(tmp.val,iter->m_fPrimary,iter->m_fSecondary);
                        tmp.r = ComtradeInfo::GetPfromS(tmp.r,iter->m_fPrimary,iter->m_fSecondary);
                        tmp.xi = ComtradeInfo::GetPfromS(tmp.xi,iter->m_fPrimary,iter->m_fSecondary);
                        tmp.xr = ComtradeInfo::GetPfromS(tmp.xr,iter->m_fPrimary,iter->m_fSecondary);
                    }

                    tmp.val = tmp.val/1000.0;
                    tmp.r = tmp.r/1000.0;
                    tmp.xi = tmp.xi/1000.0;
                    tmp.xr = tmp.xr/1000.0;
                    tmp.strUU = "k"+iter->m_strUu;
                }
                else
                {
                    if(iter->m_nPS == 0)
                    {
                        tmp.val = ComtradeInfo::GetSfromP(tmp.val,iter->m_fPrimary,iter->m_fSecondary);
                        tmp.r = ComtradeInfo::GetSfromP(tmp.r,iter->m_fPrimary,iter->m_fSecondary);
                        tmp.xi = ComtradeInfo::GetSfromP(tmp.xi,iter->m_fPrimary,iter->m_fSecondary);
                        tmp.xr = ComtradeInfo::GetSfromP(tmp.xr,iter->m_fPrimary,iter->m_fSecondary);
                    }
                    tmp.strUU = iter->m_strUu;
                }
                if(LorR == 0) m_ChnRstListL.push_back(tmp);
                else    m_ChnRstListR.push_back(tmp);
            }
        }
    }
    if(pTdata)
        free(pTdata);
}
void VectorDlg::CorrectVal(int index,QList<VectorResultUnit> &list)//修正数据
{
    if(list.size() ==0)
        return;
    if(index == 0)//参考
    {
        double angle = list[0].ang;
        list[0].ang = 0;
        list[0].xi = 0;
        list[0].xr = list[0].r;
        for(int i = 1;i<list.size();i++)
        {
            list[i].ang -= angle;
            list[i].ang = getAngle(list[i].ang);
            list[i].xi = sin(list[i].ang*PI/180.0)*list[i].r;
            list[i].xr = cos(list[i].ang*PI/180.0)*list[i].r;
        }
    }
    else
    {
        for(int i = 0;i<list.size();i++)
        {
            list[i].xi = sin(list[i].ang*PI/180.0)*list[i].r;
            list[i].xr = cos(list[i].ang*PI/180.0)*list[i].r;
        }
    }
}
void VectorDlg::RefreshTable(QList<VectorResultUnit>& rst,QList<VectorTable>& table)
{
//    qDebug()<<rst.size()<<table.size();
    if(rst.size() != table.size())
        return;
    QString strAng = tr("ang");
    QString strDeg = tr("deg");
    for(int i = 0;i<rst.size();i++)
    {
        QString str = QString("%1%2").arg(QString::number(rst[i].xr,'f',3)).arg(rst[i].strUU);
        table[i].SetItem(1,str);
        str = QString("%1%2").arg(QString::number(rst[i].xi,'f',3)).arg(rst[i].strUU);
        table[i].SetItem(2,str);
        str = QString("%1%2%3%4%5").arg(QString::number(rst[i].val,'f',3)).arg(rst[i].strUU)
                                   .arg(strAng).arg(QString::number(rst[i].ang,'f',3)).arg(strDeg);
        table[i].SetItem(3,str);
    }
}
void VectorDlg::SetTable(int LorR)//QTableWidget * table,QList<VectorTable>& list)
{
    QTableWidget * ptable;
    QList<VectorTable> *plist;
    if(LorR==0)
    {
        ptable=m_pTableL;
        plist =&m_TableListL;
    }
    else
    {
        ptable=m_pTableR;
        plist =&m_TableListR;
    }
    int maxrow = ptable->rowCount();
    for(int i = maxrow-1;i>=0;i--)
    {
        disconnect((*plist)[i].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
        delete (*plist)[i].m_pBox;
        for(int j = 0;j<5;j++)
            ptable->takeItem(i,j);
        ptable->removeRow(i);
    }

    QStringList headerDriveList;
    headerDriveList<<""<<tr("Channel")<<tr("R-Part")<<tr("X-Part")<<tr("Vector");
    ptable->setHorizontalHeaderLabels(headerDriveList);
    ptable->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    ptable->setEditTriggers(QAbstractItemView::NoEditTriggers);
//    m_pTableL->setSelectionBehavior(QAbstractItemView::SelectRows);
    ptable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ptable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ptable->setSelectionMode(QAbstractItemView::SingleSelection);
    plist->clear();

    for(int i = 0;i<m_strChnList.size();i++)
    {
        VectorTable tmp;
        plist->push_back(tmp);
    }
    for(int i = 0;i<m_strChnList.size();i++)
    {
        (*plist)[i].m_pBox = new QCheckBox;
        (*plist)[i].m_pBox->setChecked(true);
        (*plist)[i].m_pBox->setObjectName(QString("%1:%2").arg(LorR).arg(m_ChnList[i]));
        connect((*plist)[i].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
        (*plist)[i].SetItem(0,m_strChnList[i]);
        ptable->insertRow(i);
        ptable->setCellWidget(i,0,(*plist)[i].m_pBox);
        for(int j = 0;j<4;j++)
            ptable->setItem(i,j+1,&(*plist)[i].m_Item[j]);

    }
}
void VectorDlg::ShowChart(QList<VectorResultUnit> &rstList,QList<VectorUnit> &l1,QList<VectorUnit> &l2,VectorChart *pChart,bool newList)
{
    int sz = rstList.size();
    int sz1 = 0;
    int sz2 = 0;
    if(sz >4)
    {
        sz1 = 4;
        sz2 = rstList.size() - 4;
        if(sz2>4) sz2 = 4;
    }
    else
    {
        sz1 = rstList.size();
        sz2 = 0;
    }
    if(newList)
    {
        l1.clear();
        for(int i = 0;i<sz1;i++)
        {
            VectorUnit tmp;
            for(int j = 0;j <m_pInfo->m_WaveList.size();j++)
            {
                if(rstList[i].chn == m_pInfo->m_WaveList[j].m_Chn &&m_pInfo->m_WaveList[j].m_AorD == 0)
                {
                    tmp.col = m_pInfo->m_WaveList[j].m_LineCol;
                }
            }
            tmp.show = true;
            tmp.p = rstList[i].xr;
            tmp.i = rstList[i].xi;
            tmp.r = rstList[i].r;
            tmp.nChn = rstList[i].chn;
            tmp.strChnName = QString("(%1)").arg(tmp.nChn);
            l1.push_back(tmp);
        }
        l2.clear();
        for(int i = 0;i<sz2;i++)
        {
            VectorUnit tmp;
            for(int j = 0;j <m_pInfo->m_WaveList.size();j++)
            {
                if(rstList[i+sz1].chn == m_pInfo->m_WaveList[j].m_Chn &&m_pInfo->m_WaveList[j].m_AorD == 0)
                {
                    tmp.col = m_pInfo->m_WaveList[j].m_LineCol;
                }
            }
            tmp.show = true;
            tmp.p = rstList[i+sz1].xr;
            tmp.i = rstList[i+sz1].xi;
            tmp.r = rstList[i+sz1].r;
            tmp.nChn = rstList[i+sz1].chn;
            tmp.strChnName = QString("(%1)").arg(tmp.nChn);
            l2.push_back(tmp);
        }
        pChart->SetList(l1,l2,m_MaxVal,m_MaxVal,true);
    }
    else
    {
        for(int i = 0;i<rstList.size();i++)
        {
            for(int j = 0;j<l1.size();j++)
            {
                if(rstList[i].chn == l1[j].nChn)
                {
                    l1[j].p = rstList[i].xr;
                    l1[j].i = rstList[i].xi;
                    l1[j].r = rstList[i].r;
                }
            }
            for(int j = 0;j<l2.size();j++)
            {
                if(rstList[i].chn == l2[j].nChn)
                {
                    l2[j].p = rstList[i].xr;
                    l2[j].i = rstList[i].xi;
                    l2[j].r = rstList[i].r;
                }
            }
        }
        pChart->SetList(l1,l2,m_MaxVal,m_MaxVal,false);
    }

}
void VectorDlg::slotCheckBox(int c)
{
//    qDebug()<<"L";
    QCheckBox *pBox = qobject_cast<QCheckBox*>(sender());
    if(pBox == nullptr)
        return;
    QString str = pBox->objectName();
    QStringList strList = str.split(':',Qt::SkipEmptyParts);
    if(strList.size() != 2)
        return;
    int lr = strList[0].toInt();
    int chn = strList[1].toInt();
//    qDebug()<<lr<<chn<<c;
    if(lr==0)
    {
        for(int i = 0;i<m_L1.size();i++)
        {
            if(m_L1[i].nChn == chn)
            {
                m_L1[i].show = c;
                break;
            }
        }
        for(int i = 0;i<m_L2.size();i++)
        {
            if(m_L2[i].nChn == chn)
            {
                m_L2[i].show = c;
                break;
            }
        }
        m_pL->SetList(m_L1,m_L2,m_MaxVal,m_MaxVal,false);
    }
    else
    {
        for(int i = 0;i<m_R1.size();i++)
        {
            if(m_R1[i].nChn == chn)
            {
                m_R1[i].show = c;
                break;
            }
        }
        for(int i = 0;i<m_R2.size();i++)
        {
            if(m_R2[i].nChn == chn)
            {
                m_R2[i].show = c;
                break;
            }
        }
        m_pR->SetList(m_R1,m_R2,m_MaxVal,m_MaxVal,false);
    }
}
void VectorDlg::SetAll(QStringList &list)
{
    int n = SetList(list);
    SetTable(0);
    SetTable(1);
//        qDebug()<<m_ChnRstListL.size();
    GetValue(0);
    GetValue(1);
    CorrectVal(m_pBox->currentIndex(),m_ChnRstListL);
    CorrectVal(m_pBox->currentIndex(),m_ChnRstListR);
//        qDebug()<<m_ChnRstListL.size();
    RefreshTable(m_ChnRstListL,m_TableListL);
    RefreshTable(m_ChnRstListR,m_TableListR);
    ShowChart(m_ChnRstListL,m_L1,m_L2,m_pL,true);
    ShowChart(m_ChnRstListR,m_R1,m_R2,m_pR,true);
}
void VectorDlg::slotBtnSelectChn()
{
    VectorSelChnDlg dlg(m_pInfo,m_strChnList);
    if(dlg.exec()==QDialog::Accepted && m_strChnList != dlg.m_selList)
    {
        SetAll(dlg.m_selList);
        slotBtnHide();
    }
}
void VectorDlg::slotT2ChkBox(int c)
{
    if(c == Qt::Checked)
    {
        m_pRGrp->show();
    }
    else
    {
        m_pRGrp->hide();
    }
}
void VectorDlg::slotBoxChanged(int index)
{
    GetValue(0);
    GetValue(1);
    CorrectVal(index,m_ChnRstListL);
    CorrectVal(index,m_ChnRstListR);
    RefreshTable(m_ChnRstListL,m_TableListL);
    RefreshTable(m_ChnRstListR,m_TableListR);
    ShowChart(m_ChnRstListL,m_L1,m_L2,m_pL,false);
    ShowChart(m_ChnRstListR,m_R1,m_R2,m_pR,false);
}
void VectorDlg::slotLT(int T)
{
    m_lT = T;
    GetValue(0);
    CorrectVal(m_pBox->currentIndex(),m_ChnRstListL);
    RefreshTable(m_ChnRstListL,m_TableListL);
    ShowChart(m_ChnRstListL,m_L1,m_L2,m_pL,false);
}
void VectorDlg::slotRT(int T)
{
    m_rT = T;
    GetValue(1);
    CorrectVal(m_pBox->currentIndex(),m_ChnRstListR);
    RefreshTable(m_ChnRstListR,m_TableListR);
    ShowChart(m_ChnRstListR,m_R1,m_R2,m_pR,false);
}
void VectorDlg::slotPS(bool ps)
{
    if(ps)
        m_nPS = 0;
    else
        m_nPS = 1;
    GetValue(0);
    GetValue(1);
    CorrectVal(m_pBox->currentIndex(),m_ChnRstListL);
    CorrectVal(m_pBox->currentIndex(),m_ChnRstListR);
    RefreshTable(m_ChnRstListL,m_TableListL);
    RefreshTable(m_ChnRstListR,m_TableListR);
}
void VectorDlg::slotBtnHide()
{
    if(m_pHideBtn->isChecked())
    {
        if(m_ChnList.size() == 0)
        {
            m_pHideBtn->setChecked(false);
            emit hidelistSignal(0,m_ChnList);
            return;
        }
        emit hidelistSignal(1,m_ChnList);
    }
    else
        emit hidelistSignal(0,m_ChnList);
}
void VectorDlg::slotDockCloseBtn()
{
    m_pHideBtn->setChecked(false);
}
