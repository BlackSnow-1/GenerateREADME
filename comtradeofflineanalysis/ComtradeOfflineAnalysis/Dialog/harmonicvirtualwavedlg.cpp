#include "harmonicvirtualwavedlg.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
HarmonicVirtualWaveDlg::HarmonicVirtualWaveDlg(const QString &strName,int max)
{
//    QCheckBox *m_pChk;
//    QLineEdit *m_pLineEdt;
//    QComboBox *m_pBox;
    m_strItem[0] = tr("Eff-Value Curve");
    m_strItem[1] = tr("R-Part Curve");
    m_strItem[2] = tr("X-Part Curve");
    setWindowTitle(tr("[Harmonic Component] Setup"));
    m_strName = strName;
    m_Index = 0;
    m_pChk = new QCheckBox(tr("Rename Channel"));
    m_pChk->setCheckState(Qt::Unchecked);
    connect(m_pChk, SIGNAL(stateChanged(int)), this, SLOT(slotChk(int)));
    m_pLineEdt = new QLineEdit;
    m_pLineEdt->setMinimumWidth(250);
    QString str = QString("%1 %2").arg(m_strName).arg(m_strItem[0]);
    m_pLineEdt->setText(str);
    m_pLineEdt->setEnabled(false);
    QLabel *pLabel = new QLabel(tr("Harmonic Times"));
    m_pSpinBox = new QSpinBox;
    m_pSpinBox->setRange(2,max);
    QLabel *pLabel2 = new QLabel(tr("Type of Curve"));
    m_pComboBox = new QComboBox;
    for(int i = 0;i<3;i++)
        m_pComboBox->addItem(m_strItem[i]);
    connect(m_pComboBox,SIGNAL(currentIndexChanged(int)),this,SLOT(slotBox(int)));
    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    connect(pBtnOK,SIGNAL(clicked()),this,SLOT(slotBtnOK()));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    connect(pBtnCancel,SIGNAL(clicked()),this,SLOT(slotBtnCancel()));

    QVBoxLayout *pV1 = new QVBoxLayout;
    pV1->addWidget(m_pChk);
    pV1->addWidget(pLabel);
//    pV1->addWidget(pLabel2);

    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->addWidget(m_pSpinBox);
    pH1->addStretch();
    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addWidget(m_pComboBox);
    pH2->addStretch();

    QVBoxLayout *pV2 = new QVBoxLayout;
    pV2->addWidget(m_pLineEdt);
    pV2->addLayout(pH1);
//    pV2->addLayout(pH2);

    QHBoxLayout *pH3 = new QHBoxLayout;
    pH3->addStretch();
    pH3->addWidget(pBtnOK);
    pH3->addWidget(pBtnCancel);

    QHBoxLayout *pH4 = new QHBoxLayout;
    pH4->addLayout(pV1);
    pH4->addLayout(pV2);

    QVBoxLayout *pV3 = new QVBoxLayout(this);
    pV3->addLayout(pH4);
    pV3->addLayout(pH3);
}
void HarmonicVirtualWaveDlg::slotChk(int chk)
{
    if(chk == Qt::Unchecked)
    {
        int index = m_pComboBox->currentIndex();
        QString str = QString("%1 %2").arg(m_strName).arg(m_strItem[index]);
        m_pLineEdt->setText(str);
        m_pLineEdt->setEnabled(false);
    }
    else
        m_pLineEdt->setEnabled(true);
}
void HarmonicVirtualWaveDlg::slotBox(int index)
{
    if(m_pChk->checkState()== Qt::Checked)
        return;
    QString str = QString("%1 %2").arg(m_strName).arg(m_strItem[index]);
    m_pLineEdt->setText(str);
}

void HarmonicVirtualWaveDlg::slotBtnOK()
{
    m_Index = m_pComboBox->currentIndex();
    m_Harm = m_pSpinBox->value();
    m_rtStrName = m_pLineEdt->text();
    done(QDialog::Accepted);
}

void HarmonicVirtualWaveDlg::slotBtnCancel()
{
    done(QDialog::Rejected);
}
