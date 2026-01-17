#include "channeldsetdlg.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
ChannelDSetDlg::ChannelDSetDlg(int chn,int AorD,ComtradeInfo *pInfo)
{
    setWindowTitle(tr("Set D Channel Para"));
    m_Chn = chn;
    m_AorD = AorD;
    m_pInfo = pInfo;
    QLabel *pLabel0 = new QLabel(tr("Channel ID:"));
    QLabel *pLabel1 = new QLabel(tr("Channel Name:"));
    m_pChnEdt = new QLineEdit;
    m_pChnEdt->setFixedWidth(60);
    m_pChnEdt->setAlignment(Qt::AlignCenter);
    m_pChnEdt->setText(QString("%1").arg(m_Chn));
    m_pChnEdt->setReadOnly(true);

    m_pNameEdt = new QLineEdit;
    m_Iter = m_pInfo->m_Data.GetChnD(m_Chn);
    m_pNameEdt->setText(m_Iter->m_strChnName);
    m_pNameEdt->setAlignment(Qt::AlignCenter);

    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->setAlignment(Qt::AlignLeft);
    pH1->addWidget(pLabel0);
    pH1->addWidget(m_pChnEdt);
    pH1->addStretch();

    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addWidget(pLabel1);
    pH2->addWidget(m_pNameEdt);

    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    connect(pBtnOK,SIGNAL(clicked()),this,SLOT(slotBtnOK()));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    connect(pBtnCancel,SIGNAL(clicked()),this,SLOT(slotBtnCancel()));
    QHBoxLayout *pH5 = new QHBoxLayout;
    pH5->addStretch();
    pH5->addWidget(pBtnOK);
    pH5->addWidget(pBtnCancel);
    QVBoxLayout *pV = new QVBoxLayout(this);
    pV->addLayout(pH1);
    pV->addLayout(pH2);
    pV->addLayout(pH5);
}

void ChannelDSetDlg::slotBtnOK()
{
    m_Iter->m_strChnName = m_pNameEdt->text();
    done(QDialog::Accepted);
}

void ChannelDSetDlg::slotBtnCancel()
{
    done(QDialog::Rejected);
}

