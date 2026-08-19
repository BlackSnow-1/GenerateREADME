#include "deltavirtualwavedlg.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
DeltaVirtualWaveDlg::DeltaVirtualWaveDlg(const QString &strName)
{
//    QCheckBox *m_pChk;
//    QLineEdit *m_pLineEdt;
//    QComboBox *m_pBox;
    setWindowTitle(tr("[Delta]Virtual Channel Setup"));
    m_strName = strName;
    m_Index = 0;
    m_pChk = new QCheckBox(tr("Rename Channel"));
    m_pChk->setCheckState(Qt::Unchecked);
    connect(m_pChk, SIGNAL(stateChanged(int)), this, SLOT(slotChk(int)));
    m_pLineEdt = new QLineEdit;
    QString str = QString("%1 %2").arg(m_strName).arg(tr("Delta (MN)"));
    m_pLineEdt->setText(str);
    m_pLineEdt->setEnabled(false);
    QLabel *pLabel = new QLabel(tr("Delta Method"));
    m_pBox = new QComboBox;
    m_pBox->addItem(tr("Next Cycle subtract Current Cycle"));
    m_pBox->addItem(tr("All Cycles subtract First Cycle"));
    m_pBox->addItem(tr("First-half Cycle and Second-half Cycle Sum"));
    connect(m_pBox,SIGNAL(currentIndexChanged(int)),this,SLOT(slotBox(int)));
    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    connect(pBtnOK,SIGNAL(clicked()),this,SLOT(slotBtnOK()));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    connect(pBtnCancel,SIGNAL(clicked()),this,SLOT(slotBtnCancel()));

    QVBoxLayout *pV1 = new QVBoxLayout;
    pV1->addWidget(m_pChk);
    pV1->addWidget(pLabel);

    QVBoxLayout *pV2 = new QVBoxLayout;
    pV2->addWidget(m_pLineEdt);
    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->addWidget(m_pBox);
    pH1->addStretch();
    pV2->addLayout(pH1);
    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addLayout(pV1);
    pH2->addLayout(pV2);
    QHBoxLayout *pH3 = new QHBoxLayout;
    pH3->addStretch();
    pH3->addWidget(pBtnOK);
    pH3->addWidget(pBtnCancel);
    QVBoxLayout *pV3 = new QVBoxLayout(this);
    pV3->addLayout(pH2);
    pV3->addLayout(pH3);
}
void DeltaVirtualWaveDlg::slotChk(int chk)
{
    if(chk == Qt::Unchecked)
    {
        int index = m_pBox->currentIndex();
        QString str;
        switch(index)
        {
        case 0:
            str = QString("%1 %2").arg(m_strName).arg(tr("Delta (MN)"));
            break;
        case 1:
            str = QString("%1 %2").arg(m_strName).arg(tr("Delta (ON)"));
            break;
        case 2:
            str = QString("%1 %2").arg(m_strName).arg(tr("Delta (NN)"));
            break;
        }
        m_pLineEdt->setText(str);
        m_pLineEdt->setEnabled(false);
    }
    else
        m_pLineEdt->setEnabled(true);
}
void DeltaVirtualWaveDlg::slotBox(int index)
{
    if(m_pChk->checkState()== Qt::Checked)
        return;
    QString str;
    switch(index)
    {
    case 0:
        str = QString("%1 %2").arg(m_strName).arg(tr("Delta (MN)"));
        break;
    case 1:
        str = QString("%1 %2").arg(m_strName).arg(tr("Delta (ON)"));
        break;
    case 2:
        str = QString("%1 %2").arg(m_strName).arg(tr("Delta (NN)"));
        break;
    }
    m_pLineEdt->setText(str);
}

void DeltaVirtualWaveDlg::slotBtnOK()
{
    m_Index = m_pBox->currentIndex();
    m_rtStrName = m_pLineEdt->text();
    done(QDialog::Accepted);
}

void DeltaVirtualWaveDlg::slotBtnCancel()
{
    done(QDialog::Rejected);
}
