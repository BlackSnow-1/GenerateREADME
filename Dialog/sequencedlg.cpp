#include "sequencedlg.h"
#include<QDebug>
#include<QHBoxLayout>
#include<QVBoxLayout>
#include<QHeaderView>
#include"Dialog/sequenceselchndlg.h"
////////////////////////////////////////////////////////////////////////////////////
SequenceTableRow::SequenceTableRow()
{
//    for(int i = 0;i< 4;i++)
//        m_Item[i] = new QTableWidgetItem;
//    m_Item[0].setCheckState(Qt::Checked);
//    m_Box.setChecked(true);
    m_pBox = nullptr;
}

void SequenceTableRow::SetItem(int index,const QString& str)
{
//    QCheckBox *m_pChk;
//    QTableWidgetItem *m_pItem[4];
    if(index <0 || index >5)
        return;
    m_Item[index].setData(Qt::DisplayRole,str);
}
void SequenceTableRow::SetItem(const QStringList &strList)
{
    int sz = strList.size();
    if(sz>5)sz = 5;
    for(int i = 0;i<sz;i++)
    {
        m_Item[i].setData(Qt::DisplayRole,strList[i]);
    }
}


////////////////////////////////////////////////////////////////////////////////////
SequenceDlg::SequenceDlg(ComtradeInfo *pInfo,bool ps,QWidget *parent)
    : QWidget{parent}
{
    m_pInfo = pInfo;
    m_lT=0;
    m_rT=0;
    if(ps)
        m_nPS = 0;
    else
        m_nPS = 1;

    m_SeqRstL[0].grp[0].strSeq = m_SeqRstR[0].grp[0].strSeq = "U1";
    m_SeqRstL[0].grp[1].strSeq = m_SeqRstR[0].grp[1].strSeq = "U2";
    m_SeqRstL[0].grp[2].strSeq = m_SeqRstR[0].grp[2].strSeq = "U0";

    m_SeqRstL[1].grp[0].strSeq = m_SeqRstR[1].grp[0].strSeq = "I1";
    m_SeqRstL[1].grp[1].strSeq = m_SeqRstR[1].grp[1].strSeq = "I2";
    m_SeqRstL[1].grp[2].strSeq = m_SeqRstR[1].grp[2].strSeq = "I0";
//上端
    m_pChooseChn = new QPushButton(tr("Choose Object"));
    connect(m_pChooseChn,SIGNAL(clicked()),this,SLOT(slotBtnSelectChn()));
    m_pHideBtn = new QPushButton(tr("Hide Unrelated"));
    m_pHideBtn->setCheckable(true);
    connect(m_pHideBtn,SIGNAL(clicked()),this,SLOT(slotBtnHide()));
//    m_pBox = new QComboBox;
//    m_pBox->addItem(tr("Reference Vector"));
//    m_pBox->addItem(tr("Revolving Vector"));
//    connect(m_pBox,SIGNAL(currentIndexChanged(int)),this,SLOT(slotBoxChanged(int)));
    m_pT2Chk = new QCheckBox(tr("Show T2"));
    m_pT2Chk->setCheckState(Qt::Checked);
    connect(m_pT2Chk,SIGNAL(stateChanged(int)),this,SLOT(slotT2ChkBox(int)));
    QHBoxLayout *pTop = new QHBoxLayout;
    pTop->addWidget(m_pChooseChn);
    pTop->addWidget(m_pHideBtn);
//    pTop->addWidget(m_pBox);
    pTop->addWidget(m_pT2Chk);
    pTop->addStretch();
    QPixmap mp[3];
    mp[0].load(":/res/Icon/ZoomP.ico");
    mp[1].load(":/res/Icon/ZoomS.ico");
    mp[2].load(":/res/Icon/ZoomR.ico");
//左侧
    m_pL = new VectorChart;
    for(int i = 0;i<6;i++)
    {
        m_pBtnL[i] = new QToolButton;
        m_pBtnL[i]->setIcon(mp[i%3]);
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
    m_pTableL->setColumnCount(6);
    // connect(m_pTableL,SIGNAL(cellChanged(int, int)),this,SLOT(slotCheckBox_L(int,int)));

    QVBoxLayout *pLMain = new QVBoxLayout;
    pLMain->addLayout(pL2);
    pLMain->addWidget(m_pTableL);
    pLMain->setStretch(0,2);
    pLMain->setStretch(1,1);
    m_pLGrp = new QGroupBox("T1");
    m_pLGrp->setLayout(pLMain);
//    m_pGrpVA[1].grp[i].m_Box.setObjectName(QString("%1:%2").arg(LorR).arg(m_ChnListV[i]));
//    connect(&pGrpVA[1].grp[i].m_Box,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
//右侧
    m_pR = new VectorChart;
    for(int i = 0;i<6;i++)
    {
        m_pBtnR[i] = new QToolButton;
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
    m_pTableR->setColumnCount(6);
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
//    disconnect((*plist)[i].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
//    delete (*plist)[i].m_pBox;
//    for(int i = 0;i<2;i++)
//    {
//        for(int j = 0;j<3;j++)
//        {
//            m_TableGrpL[i].grp[j].m_pBox = new QCheckBox;
//            connect(m_TableGrpL[i].grp[j].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
//            m_TableGrpR[i].grp[j].m_pBox = new QCheckBox;
//            connect(m_TableGrpR[i].grp[j].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
//        }
//    }
    SetTable(0);
    SetTable(1);
    GetValue(0);
    GetValue(1);
    RefreshTable(m_SeqRstL,m_TableGrpL);
    RefreshTable(m_SeqRstR,m_TableGrpR);
    ShowChart(m_SeqRstL,m_L1,m_L2,m_pL,true);
    ShowChart(m_SeqRstR,m_R1,m_R2,m_pR,true);
//    qDebug()<<m_L1.size()<<m_L2.size()<<m_R1.size()<<m_R2.size();
}
void SequenceDlg::SetMaxVal()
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
int SequenceDlg::SetList(QStringList &listV,QStringList &listA)
{
    int sznV = listV.size();
    int sznA = listA.size();
    m_ChnList.clear();
    if(sznV != 3)
    {
        m_ChnListV.clear();
        m_strChnListV.clear();
    }
    else
    {
        QList<int>  chnListV;
        for(int i = 0;i<sznV;i++)
        {
            QStringList tmplist = listV[i].split(':');
            if(tmplist.size() < 2)
                continue;
            chnListV.push_back(tmplist[0].toInt());
            m_ChnList.push_back(tmplist[0].toInt());
        }
        if(chnListV != m_ChnListV)
        {
            m_ChnListV.clear();
            m_ChnListV = chnListV;
            m_strChnListV = listV;
        }
    }
    if(sznA != 3)
    {
        m_ChnListA.clear();
        m_strChnListA.clear();
    }
    else
    {
        QList<int>  chnListA;
        for(int i = 0;i<sznA;i++)
        {
            QStringList tmplist = listA[i].split(':');
            if(tmplist.size() < 2)
                continue;
            chnListA.push_back(tmplist[0].toInt());
            m_ChnList.push_back(tmplist[0].toInt());
        }
        if(chnListA != m_ChnListA)
        {
            m_ChnListA.clear();
            m_ChnListA = chnListA;
            m_strChnListA = listA;
        }
    }
    SetMaxVal();
    return 1;
}
void SequenceDlg::GetValueVA(int num,int T,QList<int>& chnListVA,SequenceGrp &grpVA)
{
    double *pTdataA = (double*)calloc(num,sizeof(double));
    if(pTdataA == nullptr)
        return;
    memset(pTdataA,0,sizeof(double)*num);
    double *pTdataB = (double*)calloc(num,sizeof(double));
    if(pTdataB == nullptr)
    {
        if(pTdataA) free(pTdataA);
        return;
    }
    memset(pTdataB,0,sizeof(double)*num);
    double *pTdataC = (double*)calloc(num,sizeof(double));
    if(pTdataC == nullptr)
    {
        if(pTdataA) free(pTdataA);
        if(pTdataB) free(pTdataB);
        return;
    }
    memset(pTdataC,0,sizeof(double)*num);

    grpVA.clear();
    if(chnListVA.size() == 3)
    {
        bool b[3]={true,true,true};
        int t = 0;
        int ps[3];
        float primary[3];
        float secondary[3];
        for(vector<ChnDataA>::iterator iter = m_pInfo->m_Data.ChannelA.begin();iter != m_pInfo->m_Data.ChannelA.end();++iter)
        {
            if(iter->m_nAn == chnListVA[0])//A
            {
                t = GetCalPoint(m_pInfo,T,iter->m_pFData,num,pTdataA);
                if(t == -1)
                    b[0]=false;
                ps[0] = iter->m_nPS;
                primary[0] = iter->m_fPrimary;
                secondary[0] = iter->m_fSecondary;
                if(iter->m_nPS == 0)
                    grpVA.grp[SequenceGrp::L1].strUU = "k"+iter->m_strUu;
                else
                    grpVA.grp[SequenceGrp::L1].strUU = iter->m_strUu;
                grpVA.grp[SequenceGrp::L1].chn = iter->m_nAn;
            }
            if(iter->m_nAn == chnListVA[1])//B
            {
                t = GetCalPoint(m_pInfo,T,iter->m_pFData,num,pTdataB);
                if(t == -1)
                    b[1]=false;
                ps[1] = iter->m_nPS;
                primary[1] = iter->m_fPrimary;
                secondary[1] = iter->m_fSecondary;
                if(iter->m_nPS == 0)
                    grpVA.grp[SequenceGrp::L2].strUU = "k"+iter->m_strUu;
                else
                    grpVA.grp[SequenceGrp::L2].strUU = iter->m_strUu;
                grpVA.grp[SequenceGrp::L2].chn = iter->m_nAn;
            }
            if(iter->m_nAn == chnListVA[2])//C
            {
                t = GetCalPoint(m_pInfo,T,iter->m_pFData,num,pTdataC);
                if(t == -1)
                    b[2]=false;
                ps[2] = iter->m_nPS;
                primary[2] = iter->m_fPrimary;
                secondary[2] = iter->m_fSecondary;
                if(iter->m_nPS == 0)
                    grpVA.grp[SequenceGrp::L0].strUU = "k"+iter->m_strUu;
                else
                    grpVA.grp[SequenceGrp::L0].strUU = iter->m_strUu;
                grpVA.grp[SequenceGrp::L0].chn = iter->m_nAn;
            }
        }
        if(b[0]&&b[1]&&b[2])
        {
            std::complex<double> tmp[3];
            std::complex<double> L[3];
            double xrA,xiA,xrB,xiB,xrC,xiC;
            double f1 = tmp[0].real(),f2 = tmp[0].imag();
            get_wave_base_value(num,pTdataA,f1,f2);
            f1 = tmp[1].real();f2 = tmp[1].imag();
            get_wave_base_value(num,pTdataB,f1,f2);
            f1 = tmp[2].real();f2 = tmp[2].imag();
            get_wave_base_value(num,pTdataC,f1,f2);
            if(t != T)
            {
                int redusePt = T-t;
                for(int i = 0;i<3;i++)
                    GetCompensate(tmp[i],redusePt,num,tmp[i]);
            }
            calc_seq_with_complex(tmp,L[0],L[1],L[2]);
//            calc_seq_with_complex(
//                                    xrA,
//                                    xiA,
//                                    xrB,
//                                    xiB,
//                                    xrC,
//                                    xiC,
//                                    L[0],
//                                    L[1],
//                                    L[2]
//                                );

            for(int complexI = 0;complexI <3 ;complexI++)
            {
                grpVA.grp[complexI].xr = L[complexI].real();
                grpVA.grp[complexI].xi = L[complexI].imag();
                get_complex_amp_ang(L[complexI],grpVA.grp[complexI].val,grpVA.grp[complexI].ang);
                if(t != T)//边界问题
                {
                    double unit = 360.0/num;
                    grpVA.grp[complexI].ang = getAngle(grpVA.grp[complexI].ang + (T-t)*unit);
                }
                if(m_nPS == 0)
                {
                    if(ps[complexI] == 0)
                    {}
                    else
                    {
                        grpVA.grp[complexI].val = ComtradeInfo::GetPfromS(grpVA.grp[complexI].val,primary[complexI],secondary[complexI]);
                        grpVA.grp[complexI].xi = ComtradeInfo::GetPfromS(grpVA.grp[complexI].xi,primary[complexI],secondary[complexI]);
                        grpVA.grp[complexI].xr = ComtradeInfo::GetPfromS(grpVA.grp[complexI].xr,primary[complexI],secondary[complexI]);
                    }
                    grpVA.grp[complexI].val = grpVA.grp[complexI].val/1000.0;
                    grpVA.grp[complexI].xi = grpVA.grp[complexI].xi/1000.0;
                    grpVA.grp[complexI].xr = grpVA.grp[complexI].xr/1000.0;
                }
                else
                {
                    if(ps[complexI] == 0)
                    {
                        grpVA.grp[complexI].val = ComtradeInfo::GetSfromP(grpVA.grp[complexI].val,primary[complexI],secondary[complexI]);
                        grpVA.grp[complexI].xi = ComtradeInfo::GetSfromP(grpVA.grp[complexI].xi,primary[complexI],secondary[complexI]);
                        grpVA.grp[complexI].xr = ComtradeInfo::GetSfromP(grpVA.grp[complexI].xr,primary[complexI],secondary[complexI]);
                    }
                }
                grpVA.grp[complexI].r = sqrt(grpVA.grp[complexI].xr*grpVA.grp[complexI].xr + grpVA.grp[complexI].xi*grpVA.grp[complexI].xi);
            }
            grpVA.bcal = true;
        }
    }
    if(pTdataA) free(pTdataA);
    if(pTdataB) free(pTdataB);
    if(pTdataC) free(pTdataC);
}
void SequenceDlg::GetValue(int LorR)//0 L 1 R
{
    int T=0;
    SequenceGrp *pSeqGrp;
    if(LorR==0)
    {
        T = m_lT;
        pSeqGrp = m_SeqRstL;
    }
    else
    {
        T = m_rT;
        pSeqGrp = m_SeqRstR;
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
    GetValueVA(num,T,m_ChnListV,pSeqGrp[0]);
    GetValueVA(num,T,m_ChnListA,pSeqGrp[1]);
}
void SequenceDlg::RefreshTable(SequenceGrp *pRstGrp,SequenceTableGrp *pTableGrp)
{
    QString strAng = tr("ang");
    QString strDeg = tr("deg");
    for(int i = 0;i<2;i++)
    {
        for(int j = 0;j<3;j++)
        {
            pTableGrp[i].grp[j].SetItem(1,pRstGrp[i].grp[j].strSeq);
            QString str = QString("%1%2").arg(QString::number(pRstGrp[i].grp[j].xr,'f',3)).arg(pRstGrp[i].grp[j].strUU);
            pTableGrp[i].grp[j].SetItem(2,str);
            str = QString("%1%2").arg(QString::number(pRstGrp[i].grp[j].xi,'f',3)).arg(pRstGrp[i].grp[j].strUU);
            pTableGrp[i].grp[j].SetItem(3,str);

            str = QString("%1%2%3%4%5").arg(QString::number(pRstGrp[i].grp[j].val,'f',3)).arg(pRstGrp[i].grp[j].strUU)
                                       .arg(strAng).arg(QString::number(pRstGrp[i].grp[j].ang,'f',3)).arg(strDeg);
            pTableGrp[i].grp[j].SetItem(4,str);
        }
    }
}
void SequenceDlg::SetTable(int LorR)//QTableWidget * table,QList<VectorTable>& list)
{
    QTableWidget * ptable;
    SequenceTableGrp *pGrpVA;
    if(LorR==0)
    {
        ptable = m_pTableL;
        pGrpVA = m_TableGrpL;
    }
    else
    {
        ptable = m_pTableR;
        pGrpVA = m_TableGrpR;
    }
    int maxrow = ptable->rowCount();
    for(int i = maxrow-1;i>=0;i--)
    {
        for(int j = 0;j<6;j++)
            ptable->takeItem(i,j);
        ptable->removeRow(i);
    }
    for(int i = 0;i<2;i++)
    {
        for(int j = 0;j<3;j++)
        {
            if(pGrpVA[i].grp[j].m_pBox)
            {
                disconnect(pGrpVA[i].grp[j].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
                delete pGrpVA[i].grp[j].m_pBox;
                pGrpVA[i].grp[j].m_pBox = nullptr;
            }
        }
    }
    QStringList headerDriveList;
    headerDriveList<<""<<tr("Channel")<<tr("Sequence")<<tr("R-Part")<<tr("X-Part")<<tr("Vector");
    ptable->setHorizontalHeaderLabels(headerDriveList);
    ptable->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    ptable->setEditTriggers(QAbstractItemView::NoEditTriggers);
//    m_pTableL->setSelectionBehavior(QAbstractItemView::SelectRows);
    ptable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ptable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ptable->setSelectionMode(QAbstractItemView::SingleSelection);
    int index = 0;
//    for(int i = 0;i<2;i++)
//    {
//        for(int j = 0;j<3;j++)
//        {
//            m_TableGrpL[i].grp[j].m_pBox = new QCheckBox;
//            connect(m_TableGrpL[i].grp[j].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
//            m_TableGrpR[i].grp[j].m_pBox = new QCheckBox;
//            connect(m_TableGrpR[i].grp[j].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
//        }
//    }
    if(m_ChnListV.size() == 3  &&m_ChnListV.size() == m_strChnListV.size())
    {
        for(int i = 0;i<m_strChnListV.size();i++)
        {
            pGrpVA[0].grp[i].m_pBox = new QCheckBox;
            connect(pGrpVA[0].grp[i].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
            pGrpVA[0].grp[i].m_pBox->setChecked(true);
            pGrpVA[0].grp[i].m_pBox->setObjectName(QString("%1:%2").arg(LorR).arg(m_ChnListV[i]));
            pGrpVA[0].grp[i].SetItem(0,m_strChnListV[i]);
            ptable->insertRow(index);
            ptable->setCellWidget(index,0,pGrpVA[0].grp[i].m_pBox);
            for(int j = 0;j<5;j++)
                ptable->setItem(index,j+1,&pGrpVA[0].grp[i].m_Item[j]);
            index++;
        }
    }
    if(m_ChnListA.size() == 3  && m_ChnListA.size() == m_strChnListA.size())
    {
        for(int i = 0;i<m_strChnListA.size();i++)
        {
            pGrpVA[1].grp[i].m_pBox = new QCheckBox;
            connect(pGrpVA[1].grp[i].m_pBox,SIGNAL(stateChanged(int)),this,SLOT(slotCheckBox(int)));
            pGrpVA[1].grp[i].m_pBox->setChecked(true);
            pGrpVA[1].grp[i].m_pBox->setObjectName(QString("%1:%2").arg(LorR).arg(m_ChnListA[i]));
            pGrpVA[1].grp[i].SetItem(0,m_strChnListA[i]);
            ptable->insertRow(index);
            ptable->setCellWidget(index,0,pGrpVA[1].grp[i].m_pBox);
            for(int j = 0;j<5;j++)
                ptable->setItem(index,j+1,&pGrpVA[1].grp[i].m_Item[j]);
            index++;
        }
    }
}
void SequenceDlg::ShowChart(SequenceGrp *pRstGrp,QList<VectorUnit> &l1,QList<VectorUnit> &l2,VectorChart *pChart,bool newList)
{
    if(newList)
    {
        l1.clear();
        if(pRstGrp[0].bcal)
        {
            for(int i = 0;i<3;i++)
            {
                VectorUnit tmp;
                for(int j = 0;j <m_pInfo->m_WaveList.size();j++)
                {
                    if(pRstGrp[0].grp[i].chn == m_pInfo->m_WaveList[j].m_Chn &&m_pInfo->m_WaveList[j].m_AorD == 0)
                    {
                        tmp.col = m_pInfo->m_WaveList[j].m_LineCol;
                    }
                }
                tmp.show = true;
                tmp.p = pRstGrp[0].grp[i].xr;
                tmp.i = pRstGrp[0].grp[i].xi;
                tmp.r = pRstGrp[0].grp[i].r;
                tmp.nChn = pRstGrp[0].grp[i].chn;
                tmp.strChnName = pRstGrp[0].grp[i].strSeq;
                l1.push_back(tmp);
            }
        }
        l2.clear();
        if(pRstGrp[1].bcal)
        {
            for(int i = 0;i<3;i++)
            {
                VectorUnit tmp;
                for(int j = 0;j <m_pInfo->m_WaveList.size();j++)
                {
                    if(pRstGrp[1].grp[i].chn == m_pInfo->m_WaveList[j].m_Chn &&m_pInfo->m_WaveList[j].m_AorD == 0)
                    {
                        tmp.col = m_pInfo->m_WaveList[j].m_LineCol;
                    }
                }
                tmp.show = true;
                tmp.p = pRstGrp[1].grp[i].xr;
                tmp.i = pRstGrp[1].grp[i].xi;
                tmp.r = pRstGrp[1].grp[i].r;
                tmp.nChn = pRstGrp[1].grp[i].chn;
                tmp.strChnName = pRstGrp[1].grp[i].strSeq;
                l2.push_back(tmp);
            }
        }
        pChart->SetList(l1,l2,m_MaxVal,m_MaxVal,true,Qt::DashLine);
    }
    else
    {
        if(pRstGrp[0].bcal && l1.size() == 3)
        {
            for(int i = 0;i<3;i++)
            {
                for(int j = 0;j<l1.size();j++)
                {
                    if(pRstGrp[0].grp[i].chn == l1[j].nChn)
                    {
                        l1[j].p = pRstGrp[0].grp[i].xr;
                        l1[j].i = pRstGrp[0].grp[i].xi;
                        l1[j].r = pRstGrp[0].grp[i].r;
                    }
                }
            }
        }
        if(pRstGrp[1].bcal && l2.size() == 3)
        {
            for(int i = 0;i<3;i++)
            {
                for(int j = 0;j<l2.size();j++)
                {
                    if(pRstGrp[1].grp[i].chn == l2[j].nChn)
                    {
                        l2[j].p = pRstGrp[1].grp[i].xr;
                        l2[j].i = pRstGrp[1].grp[i].xi;
                        l2[j].r = pRstGrp[1].grp[i].r;
                    }
                }
            }
        }
        pChart->SetList(l1,l2,m_MaxVal,m_MaxVal,false,Qt::DashLine);
    }
}
void SequenceDlg::slotCheckBox(int c)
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
//        qDebug()<<m_L1.size();
        for(int i = 0;i<m_L1.size();i++)
        {
            if(m_L1[i].nChn == chn)
            {
                m_L1[i].show = c;
                break;
            }
        }
//        qDebug()<<m_L2.size();
        for(int i = 0;i<m_L2.size();i++)
        {
            if(m_L2[i].nChn == chn)
            {
                m_L2[i].show = c;
                break;
            }
        }
        m_pL->SetList(m_L1,m_L2,m_MaxVal,m_MaxVal,false,Qt::DashLine);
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
        m_pR->SetList(m_R1,m_R2,m_MaxVal,m_MaxVal,false,Qt::DashLine);
    }
}
void SequenceDlg::SetAll(QStringList &listV,QStringList &listA)
{
    int n = SetList(listV,listA);
    SetTable(0);
    SetTable(1);
    GetValue(0);
    GetValue(1);
    RefreshTable(m_SeqRstL,m_TableGrpL);
    RefreshTable(m_SeqRstR,m_TableGrpR);
    ShowChart(m_SeqRstL,m_L1,m_L2,m_pL,true);
    ShowChart(m_SeqRstR,m_R1,m_R2,m_pR,true);
 //   qDebug()<<m_L1.size()<<m_L2.size()<<m_R1.size()<<m_R2.size();
}
void SequenceDlg::slotBtnSelectChn()
{
    SequenceSelChnDlg dlg(m_pInfo,m_strChnListV,m_strChnListA);
    if(dlg.exec()==QDialog::Accepted && !(m_strChnListV == dlg.m_strListV && m_strChnListA == dlg.m_strListA ))
    {
        SetAll(dlg.m_strListV,dlg.m_strListA);
        slotBtnHide();
    }
}
void SequenceDlg::slotT2ChkBox(int c)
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

void SequenceDlg::slotLT(int T)
{
    m_lT = T;
    GetValue(0);
    RefreshTable(m_SeqRstL,m_TableGrpL);
    ShowChart(m_SeqRstL,m_L1,m_L2,m_pL,false);
}
void SequenceDlg::slotRT(int T)
{
    m_rT = T;
    GetValue(1);
    RefreshTable(m_SeqRstR,m_TableGrpR);
    ShowChart(m_SeqRstR,m_R1,m_R2,m_pR,false);
}
void SequenceDlg::slotPS(bool ps)
{
    if(ps)
        m_nPS = 0;
    else
        m_nPS = 1;
    GetValue(0);
    GetValue(1);
    RefreshTable(m_SeqRstL,m_TableGrpL);
    RefreshTable(m_SeqRstR,m_TableGrpR);
}
void SequenceDlg::slotBtnHide()
{
    if(m_pHideBtn->isChecked())
    {
        if(m_ChnList.size() == 0)
        {
            m_pHideBtn->setChecked(false);
            emit hidelistSignal(0,m_ChnList);
            return;
        }
        emit hidelistSignal(2,m_ChnList);
    }
    else
        emit hidelistSignal(0,m_ChnList);
}
void SequenceDlg::slotDockCloseBtn()
{
    m_pHideBtn->setChecked(false);
}
