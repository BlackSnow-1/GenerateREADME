#include "sequenceselchndlg.h"
#include<QGroupBox>
#include<QVBoxLayout>
#include<QHBoxLayout>
#include<QPushButton>

SequenceSelChnDlg::SequenceSelChnDlg(ComtradeInfo *pInfo,const QStringList &strListV,const QStringList &strListA)
{
    m_pInfo = pInfo;
    setWindowTitle(tr("Choose channels for Sequence Analysis"));
    for(int i = 0;i<3;i++)
    {
        m_pBoxV[i] = new QComboBox;
        m_pBoxV[i]->addItem(tr("[choose noting]"));
        m_pBoxA[i] = new QComboBox;
        m_pBoxA[i]->addItem(tr("[choose noting]"));
    }
    for(int i = 0;i < m_pInfo->m_Data.m_nChnA;i++)
    {
        int t = CheckType(m_pInfo->m_Data.ChannelA[i].m_strUu);
        int p = CheckPhase(m_pInfo->m_Data.ChannelA[i].m_strChnPhase);
        if( t == 0 )
        {
            switch(p)
            {
            case 0:
                m_pBoxV[0]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            case 1:
                m_pBoxV[1]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            case 2:
                m_pBoxV[2]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            case 3:
                break;
            default:
                m_pBoxV[0]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                m_pBoxV[1]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                m_pBoxV[2]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            }
        }
        if( t == 1 )
        {
            switch(p)
            {
            case 0:
                m_pBoxA[0]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            case 1:
                m_pBoxA[1]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            case 2:
                m_pBoxA[2]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            case 3:
                break;
            default:
                m_pBoxA[0]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                m_pBoxA[1]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                m_pBoxA[2]->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName));
                break;
            }
        }
    }

    if(strListV.size() != 3)
        m_strListV.clear();
    else
    {
        m_strListV = strListV;
        for(int i = 0;i<3;i++)
            m_pBoxV[i]->setCurrentText(m_strListV[i]);
     }
    if(strListA.size() != 3)
        m_strListA.clear();
    else
    {
        m_strListA = strListA;
        for(int i = 0;i<3;i++)
            m_pBoxA[i]->setCurrentText(m_strListA[i]);
    }
    QLabel *pLabelV[3],*pLabelA[3];
    pLabelV[0] = new QLabel("Ua");
    pLabelV[1] = new QLabel("Ub");
    pLabelV[2] = new QLabel("Uc");

    pLabelA[0] = new QLabel("Ia");
    pLabelA[1] = new QLabel("Ib");
    pLabelA[2] = new QLabel("Ic");
    QVBoxLayout *pVV1 = new QVBoxLayout;
    QVBoxLayout *pVV2 = new QVBoxLayout;
    for(int i = 0;i<3;i++)
    {
        pLabelV[i]->setFixedWidth(20);
        pVV1->addWidget(pLabelV[i]);
        pVV2->addWidget(m_pBoxV[i]);
    }
    QHBoxLayout *pHV = new QHBoxLayout;
    pHV->addLayout(pVV1);
    pHV->addLayout(pVV2);
    QGroupBox *pGrpV = new QGroupBox(tr("Choose Ph. A,B and C AVC Channels"));
    pGrpV->setLayout(pHV);

    QVBoxLayout *pVA1 = new QVBoxLayout;
    QVBoxLayout *pVA2 = new QVBoxLayout;
    for(int i = 0;i<3;i++)
    {
        pLabelA[i]->setFixedWidth(20);
        pVA1->addWidget(pLabelA[i]);
        pVA2->addWidget(m_pBoxA[i]);
    }
    QHBoxLayout *pHA = new QHBoxLayout;
    pHA->addLayout(pVA1);
    pHA->addLayout(pVA2);
    QGroupBox *pGrpA = new QGroupBox(tr("Choose Ph. A,B and C ACC Channels"));
    pGrpA->setLayout(pHA);

    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    QHBoxLayout *pHB = new QHBoxLayout;
    pHB->addStretch();
    pHB->addWidget(pBtnOK);
    pHB->addWidget(pBtnCancel);

    QVBoxLayout *pMain = new QVBoxLayout(this);
    pMain->addWidget(pGrpV);
    pMain->addWidget(pGrpA);
    pMain->addLayout(pHB);

    connect(m_pBoxV[0],SIGNAL(currentIndexChanged(int)),this,SLOT(slotComboxV(int)));
    connect(m_pBoxA[0],SIGNAL(currentIndexChanged(int)),this,SLOT(slotComboxA(int)));
    connect(pBtnOK,SIGNAL(clicked()),this,SLOT(slotBtnClickedOK()));
    connect(pBtnCancel,SIGNAL(clicked()),this,SLOT(slotBtnClickedCancel()));
}
bool SequenceSelChnDlg::GetVStr()
{
    QStringList list;
    for(int i = 0;i<3;i++)
    {
        if(m_pBoxV[i]->currentIndex() == 0)
        {
            m_strListV.clear();
            return false;
        }
        list.push_back(m_pBoxV[i]->currentText());
    }
    m_strListV = list;
    return true;
}
bool SequenceSelChnDlg::GetAStr()
{
    QStringList list;
    for(int i = 0;i<3;i++)
    {
        if(m_pBoxA[i]->currentIndex() == 0)
        {
            m_strListA.clear();
            return false;
        }
        list.push_back(m_pBoxA[i]->currentText());
    }
    m_strListA = list;
    return true;
}
void SequenceSelChnDlg::slotBtnClickedOK()
{
    GetVStr();
    GetAStr();
    done(QDialog::Accepted);
}
void SequenceSelChnDlg::slotBtnClickedCancel()
{
    done(QDialog::Rejected);
}
void SequenceSelChnDlg::slotComboxV(int index)
{
    if(m_pBoxV[1]->count() >index)
        m_pBoxV[1]->setCurrentIndex(index);
    if(m_pBoxV[2]->count() >index)
        m_pBoxV[2]->setCurrentIndex(index);
}
void SequenceSelChnDlg::slotComboxA(int index)
{
    if(m_pBoxA[1]->count() >index)
        m_pBoxA[1]->setCurrentIndex(index);
    if(m_pBoxA[2]->count() >index)
        m_pBoxA[2]->setCurrentIndex(index);
}

