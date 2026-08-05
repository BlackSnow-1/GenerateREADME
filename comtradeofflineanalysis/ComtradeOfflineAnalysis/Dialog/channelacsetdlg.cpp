#include "channelacsetdlg.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
ChannelACSetDlg::ChannelACSetDlg(int chn,int AorD,ComtradeInfo *pInfo)
{
    setWindowTitle(tr("Set AC Channel Para"));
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
    if(m_AorD == 0)
        m_Iter = m_pInfo->m_Data.GetChnA(m_Chn);
    else if(m_AorD == 2)
        m_Iter = m_pInfo->GetAddList(m_Chn);
    m_pNameEdt->setText(m_Iter->m_strChnName);
    m_pNameEdt->setAlignment(Qt::AlignCenter);
    QLabel *pLabel2 = new QLabel(tr("Signal Class:"));
    m_pSignalTypeBox =new QComboBox;
    m_pSignalTypeBox->addItem(tr("[Other]"));
    m_pSignalTypeBox->addItem(tr("ACV"));
    m_pSignalTypeBox->addItem(tr("ACC"));
    connect(m_pSignalTypeBox,SIGNAL(currentIndexChanged(int)),this,SLOT(slotBoxSingal(int)));
    QLabel *pLabel3 = new QLabel(tr("Channel Ph."));
    m_pChnTypeBox = new QComboBox;
    m_pChnTypeBox->addItem(tr(" "));
    m_pChnTypeBox->addItem(tr("A"));
    m_pChnTypeBox->addItem(tr("B"));
    m_pChnTypeBox->addItem(tr("C"));
    m_pChnTypeBox->addItem(tr("N"));
    QLabel *pLabel6 = new QLabel(tr("Unit:"));
    m_pUnitEdt = new QLineEdit;
    m_pUnitEdt->setReadOnly(true);
    m_pUnitEdt->setAlignment(Qt::AlignCenter);
    m_pUnitEdt->setFixedWidth(60);
    if(m_Iter->m_strUu.contains("A",Qt::CaseInsensitive))
    {
        m_pSignalTypeBox->setCurrentIndex(2);
        m_pUnitEdt->setText(m_Iter->m_strUu);
    }
    else if(m_Iter->m_strUu.contains("V",Qt::CaseInsensitive))
    {
        m_pSignalTypeBox->setCurrentIndex(1);
        m_pUnitEdt->setText(m_Iter->m_strUu);
    }
    else
    {
        m_pSignalTypeBox->setCurrentIndex(0);
    }

    if(m_Iter->m_strChnPhase.contains("A",Qt::CaseInsensitive))
    {
        m_pChnTypeBox->setCurrentIndex(1);
    }
    else if(m_Iter->m_strChnPhase.contains("B",Qt::CaseInsensitive))
    {
        m_pChnTypeBox->setCurrentIndex(2);
    }
    else if(m_Iter->m_strChnPhase.contains("C",Qt::CaseInsensitive))
    {
        m_pChnTypeBox->setCurrentIndex(3);
    }
    else if(m_Iter->m_strChnPhase.contains("N",Qt::CaseInsensitive))
    {
        m_pChnTypeBox->setCurrentIndex(4);
    }
    else
    {
        m_pChnTypeBox->setCurrentIndex(0);
    }

    QLabel *pLabel4 = new QLabel(tr("Primary:"));
    QLabel *pLabel5 = new QLabel(tr("Secondary:"));
    m_pFirstEdt = new QLineEdit;
    QRegularExpression exp("[0-9.0-9]*");
    m_pFirstEdt->setValidator(new QRegularExpressionValidator(exp,this));
    m_pFirstEdt->setText(QString("%1").arg(m_Iter->m_fPrimary));
    m_pFirstEdt->setAlignment(Qt::AlignCenter);
    m_pSecEdt = new QLineEdit;
    m_pSecEdt->setValidator(new QRegularExpressionValidator(exp,this));
    m_pSecEdt->setText(QString("%1").arg(m_Iter->m_fSecondary));
    m_pSecEdt->setAlignment(Qt::AlignCenter);
    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->setAlignment(Qt::AlignLeft);
    pH1->addWidget(pLabel0);
    pH1->addWidget(m_pChnEdt);
    pH1->addStretch();

    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addWidget(pLabel1);
    pH2->addWidget(m_pNameEdt);

    QHBoxLayout *pH3 = new QHBoxLayout;
    pH3->addWidget(pLabel2);
    pH3->addWidget(m_pSignalTypeBox);
    pH3->addStretch();
    pH3->addWidget(pLabel3);
    pH3->addWidget(m_pChnTypeBox);
    pH3->addStretch();
    pH3->addWidget(pLabel6);
    pH3->addWidget(m_pUnitEdt);
    QHBoxLayout *pH4 = new QHBoxLayout;
    pH4->addWidget(pLabel4);
    pH4->addWidget(m_pFirstEdt);
    pH4->addWidget(pLabel5);
    pH4->addWidget(m_pSecEdt);
    pH4->addStretch();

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
    pV->addLayout(pH3);
    pV->addLayout(pH4);
    pV->addLayout(pH5);

//    QLineEdit *m_pChnEdt;)
//    QLineEdit *m_pNameEdt;
//    QComboBox *m_pSignalTypeBox;
//    QComboBox *m_pChnTypeBox;
//    QLineEdit *m_pFirstEdt;
//    QLineEdit *m_pSecEdt;
}
void ChannelACSetDlg::slotBoxSingal(int index)
{
    switch(index)
    {
        case 0:
                m_pUnitEdt->clear();
                break;
        case 1:
                m_pUnitEdt->setText("V");
                break;
        case 2:
                m_pUnitEdt->setText("A");
                break;
        default:
                m_pUnitEdt->clear();
                break;
    }
}
void ChannelACSetDlg::slotBtnOK()
{
    m_Iter->m_strChnName = m_pNameEdt->text();
    m_Iter->m_strChnPhase = m_pChnTypeBox->currentText();
    m_Iter->m_strUu = m_pUnitEdt->text();
    m_Iter->m_fPrimary = m_pFirstEdt->text().toFloat();
    m_Iter->m_fSecondary = m_pSecEdt->text().toFloat();
    done(QDialog::Accepted);
}

void ChannelACSetDlg::slotBtnCancel()
{
    done(QDialog::Rejected);
}
