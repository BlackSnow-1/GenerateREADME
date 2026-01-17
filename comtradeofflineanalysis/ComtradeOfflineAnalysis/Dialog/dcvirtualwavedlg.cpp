#include "dcvirtualwavedlg.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
DCVirtualWaveDlg::DCVirtualWaveDlg(const QString &strName)
{
    setWindowTitle(tr("[DC Part]Virtual Channel Setup"));
    m_strName = strName;
    m_pChk = new QCheckBox(tr("Rename Channel"));
    m_pChk->setCheckState(Qt::Unchecked);
    connect(m_pChk, SIGNAL(stateChanged(int)), this, SLOT(slotChk(int)));
    m_pLineEdt = new QLineEdit;
    QString str = QString("%1 %2").arg(m_strName).arg(tr("DC-Part"));
    m_pLineEdt->setText(str);
    m_pLineEdt->setEnabled(false);

    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    connect(pBtnOK,SIGNAL(clicked()),this,SLOT(slotBtnOK()));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    connect(pBtnCancel,SIGNAL(clicked()),this,SLOT(slotBtnCancel()));

    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->addWidget(m_pChk);
    pH1->addWidget(m_pLineEdt);
    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addStretch();
    pH2->addWidget(pBtnOK);
    pH2->addWidget(pBtnCancel);
    QVBoxLayout *pV = new QVBoxLayout(this);
    pV->addLayout(pH1);
    pV->addLayout(pH2);
}
void DCVirtualWaveDlg::slotChk(int chk)
{
    if(chk == Qt::Unchecked)
    {
        m_pLineEdt->setEnabled(false);
    }
    else
        m_pLineEdt->setEnabled(true);
}

void DCVirtualWaveDlg::slotBtnOK()
{
    m_rtStrName = m_pLineEdt->text();
    done(QDialog::Accepted);
}

void DCVirtualWaveDlg::slotBtnCancel()
{
    done(QDialog::Rejected);
}
