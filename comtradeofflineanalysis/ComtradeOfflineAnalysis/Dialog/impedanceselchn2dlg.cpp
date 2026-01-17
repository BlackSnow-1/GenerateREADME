#include "impedanceselchn2dlg.h"
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
ImpedanceSelChn2Dlg::ImpedanceSelChn2Dlg(ComtradeInfo *pInfo,QStringList &listV,QStringList &listA1,QStringList &listA2,QStringList &listA3)
{
    setWindowTitle(tr("Impedance Settings"));
//    m_ListV = listV;
//    m_ListA1 = listA1;
//    m_ListA2 = listA2;
//    m_ListA3 = listA3;
    m_pInfo = pInfo;
//    for(int i = 0;i<4;i++)
//    {
//        m_Val[i] = pVal[i];
//    }
//    for(int i = 0;i<3;i++)
//    {
//        m_Chk[i] = chk[i];
//    }
    QString strV[3]={"Ua","Ub","Uc"};
    QString strA[3]={"Ia","Ib","Ic"};

    m_pInfo = pInfo;
    //电压 第一组
    QLabel *pLabelV[3];
    QVBoxLayout *pGrpV1 = new QVBoxLayout;
    QVBoxLayout *pGrpV2 = new QVBoxLayout;
    QHBoxLayout *pGrpV = new QHBoxLayout;

    for(int i = 0;i<3;i++)
    {
        pLabelV[i] = new QLabel(strV[i]);
        pLabelV[i]->setFixedWidth(20);
        pGrpV1->addWidget(pLabelV[i]);
        m_pBoxV[i] = new QComboBox;
        pGrpV2->addWidget(m_pBoxV[i]);
    }
    pGrpV->addLayout(pGrpV1);
    pGrpV->addLayout(pGrpV2);
    AddItems(m_pBoxV,0);
    if(listV.size() == 3)
    {
        for(int i =0;i<3;i++)
        {
            m_pBoxV[i]->setCurrentText(listV[i]);
        }
    }
    connect(m_pBoxV[0],SIGNAL(currentIndexChanged(int)),this,SLOT(slotComBoxV(int)));
    QGroupBox *pV = new QGroupBox(tr("Choose Ph. A,B and C AVC Channels"));
    pV->setLayout(pGrpV);
    //电流 第一组
    QLabel *pLabelA1[3];
    QVBoxLayout *pGrpAV11 = new QVBoxLayout;
    QVBoxLayout *pGrpAV12 = new QVBoxLayout;
    QHBoxLayout *pGrpA1 = new QHBoxLayout;
    for(int i = 0;i<3;i++)
    {
        pLabelA1[i] = new QLabel(strA[i]);
        pLabelA1[i]->setFixedWidth(20);
        pGrpAV11->addWidget(pLabelA1[i]);
        m_pBoxA1[i] = new QComboBox;
        pGrpAV12->addWidget(m_pBoxA1[i]);
    }
    pGrpA1->addLayout(pGrpAV11);
    pGrpA1->addLayout(pGrpAV12);
    AddItems(m_pBoxA1,1);
    if(listA1.size() == 3)
    {
        for(int i =0;i<3;i++)
        {
            m_pBoxA1[i]->setCurrentText(listA1[i]);
        }
    }
    connect(m_pBoxA1[0],SIGNAL(currentIndexChanged(int)),this,SLOT(slotComBoxA1(int)));
    QGroupBox *pA1 = new QGroupBox(tr("Choose Group 1 Ph. A,B and C ACC Channels"));
    pA1->setLayout(pGrpA1);

    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->addWidget(pV);
    pH1->addWidget(pA1);

    //电流 第二组
    QLabel *pLabelA2[3];
    QVBoxLayout *pGrpAV21 = new QVBoxLayout;
    QVBoxLayout *pGrpAV22 = new QVBoxLayout;
    QHBoxLayout *pGrpA2 = new QHBoxLayout;

    for(int i = 0;i<3;i++)
    {
        pLabelA2[i] = new QLabel(strA[i]);
        pLabelA2[i]->setFixedWidth(20);
        pGrpAV21->addWidget(pLabelA2[i]);
        m_pBoxA2[i] = new QComboBox;
        pGrpAV22->addWidget(m_pBoxA2[i]);
    }
    pGrpA2->addLayout(pGrpAV21);
    pGrpA2->addLayout(pGrpAV22);
    AddItems(m_pBoxA2,1);
    if(listA2.size() == 3)
    {
        for(int i =0;i<3;i++)
        {
            m_pBoxA2[i]->setCurrentText(listA2[i]);
        }
    }
    connect(m_pBoxA2[0],SIGNAL(currentIndexChanged(int)),this,SLOT(slotComBoxA2(int)));
    QGroupBox *pA2 = new QGroupBox(tr("Choose Group 2 Ph. A,B and C ACC Channels"));
    pA2->setLayout(pGrpA2);
    //电流 第三组
    QLabel *pLabelA3[3];
    QVBoxLayout *pGrpAV31 = new QVBoxLayout;
    QVBoxLayout *pGrpAV32 = new QVBoxLayout;
    QHBoxLayout *pGrpA3 = new QHBoxLayout;
    for(int i = 0;i<3;i++)
    {
        pLabelA3[i] = new QLabel(strA[i]);
        pLabelA3[i]->setFixedWidth(20);
        pGrpAV31->addWidget(pLabelA3[i]);
        m_pBoxA3[i] = new QComboBox;
        pGrpAV32->addWidget(m_pBoxA3[i]);
    }
    pGrpA3->addLayout(pGrpAV31);
    pGrpA3->addLayout(pGrpAV32);
    AddItems(m_pBoxA3,1);
    if(listA3.size() == 3)
    {
        for(int i =0;i<3;i++)
        {
            m_pBoxA3[i]->setCurrentText(listA3[i]);
        }
    }
    connect(m_pBoxA3[0],SIGNAL(currentIndexChanged(int)),this,SLOT(slotComBoxA3(int)));
    QGroupBox *pA3 = new QGroupBox(tr("Choose Group 2 Ph. A,B and C ACC Channels"));
    pA3->setLayout(pGrpA3);

    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addWidget(pA2);
    pH2->addWidget(pA3);
    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    connect(pBtnOK,SIGNAL(clicked()),this,SLOT(slotBtnOK()));
    connect(pBtnCancel,SIGNAL(clicked()),this,SLOT(slotBtnCancel()));
    QHBoxLayout *pH3 = new QHBoxLayout;
    pH3->addStretch();
    pH3->addWidget(pBtnOK);
    pH3->addWidget(pBtnCancel);
    QVBoxLayout *pVMain = new QVBoxLayout(this);
    pVMain->addLayout(pH1);
//    pVMain->addLayout(pH2);
    pVMain->addLayout(pH2);
    pVMain->addStretch();
    pVMain->addLayout(pH3);
}
void ImpedanceSelChn2Dlg::AddItems(QComboBox **pBox,int index)//0 V 1 A
{
    for(int i = 0;i<3;i++)
        pBox[i]->addItem(tr("[choose noting]"));
    for(int i = 0;i < m_pInfo->m_Data.m_nChnA;i++)
    {
        int t = CheckType(m_pInfo->m_Data.ChannelA[i].m_strUu);
        int p = CheckPhase(m_pInfo->m_Data.ChannelA[i].m_strChnPhase);
        if( t == index)
        {
            switch(p)
            {
            case 0:
                pBox[0]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            case 1:
                pBox[1]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            case 2:
                pBox[2]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            case 3:
                break;
            default:
                pBox[0]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                pBox[1]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                pBox[2]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            }
        }
    }
}
void ImpedanceSelChn2Dlg::slotComBoxV(int index)
{
    if(m_pBoxV[1]->count() >index)
        m_pBoxV[1]->setCurrentIndex(index);
    if(m_pBoxV[2]->count() >index)
        m_pBoxV[2]->setCurrentIndex(index);
}
void ImpedanceSelChn2Dlg::slotComBoxA1(int index)
{
    if(m_pBoxA1[1]->count() >index)
        m_pBoxA1[1]->setCurrentIndex(index);
    if(m_pBoxA1[2]->count() >index)
        m_pBoxA1[2]->setCurrentIndex(index);
}
void ImpedanceSelChn2Dlg::slotComBoxA2(int index)
{
    if(m_pBoxA2[1]->count() >index)
        m_pBoxA2[1]->setCurrentIndex(index);
    if(m_pBoxA2[2]->count() >index)
        m_pBoxA2[2]->setCurrentIndex(index);
}
void ImpedanceSelChn2Dlg::slotComBoxA3(int index)
{
    if(m_pBoxA3[1]->count() >index)
        m_pBoxA3[1]->setCurrentIndex(index);
    if(m_pBoxA3[2]->count() >index)
        m_pBoxA3[2]->setCurrentIndex(index);
}

void ImpedanceSelChn2Dlg::CheckList(QComboBox **pBox,QStringList &list)
{
    list.clear();
    for(int i = 0;i<3;i++)
    {
        if(pBox[i]->currentIndex() == 0)
        {
            list.clear();
            return;
        }
        else
        {
            list.push_back(pBox[i]->currentText());
        }
    }
}
void ImpedanceSelChn2Dlg::slotBtnOK()
{
    CheckList(m_pBoxV,m_ListV);
    CheckList(m_pBoxA1,m_ListA1);
    CheckList(m_pBoxA2,m_ListA2);
    CheckList(m_pBoxA3,m_ListA3);
    done(QDialog::Accepted);
}
void ImpedanceSelChn2Dlg::slotBtnCancel()
{
    done(QDialog::Rejected);
}
