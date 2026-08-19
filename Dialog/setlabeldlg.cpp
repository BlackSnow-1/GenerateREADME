#include "setlabeldlg.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
SetLabelDlg::SetLabelDlg(ComtradeInfo *pInfo,const LabelInfo &labelInfo)
{
    m_rtlabelInfo = labelInfo;
//    QComboBox *m_pBox;
//    QLineEdit *m_pEdtMark;
//    QLineEdit *m_pEdtPoint;
//    QLineEdit *m_pEdtPosX;
//    QLineEdit *m_pEdtPosY;
    setWindowTitle(tr("Label Set"));
    QLabel *pLabel0 = new QLabel(tr("Choose Channel"));
    m_pBox = new QComboBox;
    int end = 0;
    QIcon A(QPixmap(":res/Icon/A.ico"));
    QIcon D(QPixmap(":res/Icon/D.ico"));
    if(pInfo->m_Data.m_nChnA > 0)
    {
        m_A0st = 0;
        end = m_A0end = pInfo->m_Data.m_nChnA;
        for(int i = 0;i<pInfo->m_Data.m_nChnA;i++)
        {
            QString str = QString("%1:%2").arg(pInfo->m_Data.ChannelA[i].m_nAn).arg(pInfo->m_Data.ChannelA[i].m_strChnName);
            m_pBox->addItem(A,str);
            m_ChnList.push_back(pInfo->m_Data.ChannelA[i].m_nAn);
        }
    }
    else
    {
        m_A0st = m_A0end = -1;
    }

    if(pInfo->m_Data.m_nChnD > 0)
    {
        m_Dst = end;
        m_Dend = end +pInfo->m_Data.m_nChnD;
        end = m_Dend;
        for(int i = 0;i<pInfo->m_Data.m_nChnD;i++)
        {
            QString str = QString("%1:%2").arg(pInfo->m_Data.ChannelD[i].m_nDn).arg(pInfo->m_Data.ChannelD[i].m_strChnName);
            m_pBox->addItem(D,str);
            m_ChnList.push_back(pInfo->m_Data.ChannelD[i].m_nDn);
        }
    }
    else
    {
        m_Dst = m_Dend = -1;
    }

    if(pInfo->m_addList.size() > 0)
    {
        m_A2st = end;
        m_A2end = end + pInfo->m_addList.size();
        for(int i = 0;i<pInfo->m_addList.size();i++)
        {
            QString str = QString("%1:%2").arg(pInfo->m_addList[i].m_nAn).arg(pInfo->m_addList[i].m_strChnName);
            m_pBox->addItem(A,str);
            m_ChnList.push_back(pInfo->m_addList[i].m_nAn);
        }
    }
    else
    {
        m_A2st = m_A2end = -1;
    }
    if(labelInfo.m_Chn >0)
    {
        for(int i = 0;i<m_ChnList.size();i++)
        {
            if(labelInfo.m_Chn == m_ChnList[i])
            {
                if(labelInfo.m_AorD == GetAorD(i))
                {
                   m_pBox->setCurrentIndex(i);
                   break;
                }
            }
        }
    }

    QLabel *pLabel1 = new QLabel(tr("Mark Information"));
    m_pEdtMark = new QLineEdit;
    m_pEdtMark->setText(labelInfo.m_strInfo);

    QLabel *pLabel2 = new QLabel(tr("Sampling Index"));
    m_pEdtPoint = new QLineEdit;
    QRegularExpression exp("[0-9]*");
    m_pEdtPoint->setValidator(new QRegularExpressionValidator(exp));
    m_pEdtPoint->setAlignment(Qt::AlignCenter);
    if(labelInfo.m_T >=0)
        m_pEdtPoint->setText(QString("%1").arg(labelInfo.m_T+1));

    QLabel *pLabel3 = new QLabel(tr("X Opp Pos."));
    m_pEdtPosX = new QLineEdit;
    m_pEdtPosX->setValidator(new QRegularExpressionValidator(exp));
    m_pEdtPosX->setAlignment(Qt::AlignCenter);
    m_pEdtPosX->setText(QString("%1").arg(labelInfo.m_xAdd));

    QLabel *pLabel4 = new QLabel(tr("Y Opp Pos."));
    m_pEdtPosY = new QLineEdit;
    m_pEdtPosY->setValidator(new QRegularExpressionValidator(exp));
    m_pEdtPosY->setAlignment(Qt::AlignCenter);
    m_pEdtPosY->setText(QString("%1").arg(labelInfo.m_yAdd));

    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    connect(pBtnOK,SIGNAL(clicked()),this,SLOT(slotBtnOK()));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    connect(pBtnCancel,SIGNAL(clicked()),this,SLOT(slotBtnCancel()));
    //    QLineEdit *m_pEdtPosX;
    //    QLineEdit *m_pEdtPosY;
    QVBoxLayout *pV1 = new QVBoxLayout;
    pV1->addWidget(pLabel0);
    pV1->addWidget(pLabel1);
    pV1->addWidget(pLabel2);

    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->addWidget(m_pEdtPoint);
    pH1->addStretch();
    pH1->addWidget(pLabel3);
    pH1->addWidget(m_pEdtPosX);
    pH1->addStretch();
    pH1->addWidget(pLabel4);
    pH1->addWidget(m_pEdtPosY);

    QVBoxLayout *pV2 = new QVBoxLayout;
    pV2->addWidget(m_pBox);
    pV2->addWidget(m_pEdtMark);
    pV2->addLayout(pH1);

    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addLayout(pV1);
    pH2->addLayout(pV2);

    QHBoxLayout *pH3 = new QHBoxLayout;
    pH3->addStretch();
    pH3->addWidget(pBtnOK);
    pH3->addWidget(pBtnCancel);
    QVBoxLayout *pVMain  = new QVBoxLayout(this);
    pVMain->addLayout(pH2);
    pVMain->addLayout(pH3);
}
int SetLabelDlg::GetAorD(int index)
{
    if(index>=m_A0st && index <m_A0end)
        return 0;
    else if(index >=m_Dst && index <m_Dend)
        return 1;
    else if(index >=m_A2st && index <m_A2end)
        return 2;
    else
        return -1;
    return -1;
}
void SetLabelDlg::slotBtnOK()
{
    QString str = m_pEdtMark->text();
    QString str1 = str;
    str1.remove(" ");
    if(str1.isEmpty())
    {
        QMessageBox::warning(this,tr("Mark Information Set"),tr("The Mark Information can't be null!"));
        return;
    }
    int index = m_pBox->currentIndex();
    m_rtlabelInfo.m_Chn = m_ChnList[index];
    m_rtlabelInfo.m_AorD = GetAorD(index);
    m_rtlabelInfo.m_strInfo = str;
    int t = m_pEdtPoint->text().toInt();
    if(t <= 0)
    {
        QMessageBox::warning(this,tr("Mark Information Set"),tr("Sampling Index can't be zero or less than zero!"));
        return;
    }
    m_rtlabelInfo.m_T = t-1;
    m_rtlabelInfo.m_xAdd = m_pEdtPosX->text().toInt();
    m_rtlabelInfo.m_yAdd = m_pEdtPosY->text().toInt();
    done(QDialog::Accepted);
}
void SetLabelDlg::slotBtnCancel()
{
    done(QDialog::Rejected);
}
