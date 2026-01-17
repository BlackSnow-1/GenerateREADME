#include "softsettingdlg.h"
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
SoftSettingDlg::SoftSettingDlg()
{
    m_DftWndModList<<tr("Preview")<<tr("Next");
    m_DftMethodList<<"Rect & Sin"<<"Rect & Cos";
    m_LanguageList<<tr("Simplified Chinese")<<"English";
    setWindowTitle(tr("Options"));
    m_pAutoShowDChk = new QCheckBox(tr("Auto Display Status Table"));
    if(g_SoftSetting.m_AutoShowD == 0)
        m_pAutoShowDChk->setChecked(false);
    else
        m_pAutoShowDChk->setChecked(true);
    m_pAutoHideDChk = new QCheckBox(tr("Auto Hide No-shift Status Channels"));
    if(g_SoftSetting.m_AutoHideD == 0)
        m_pAutoHideDChk->setChecked(false);
    else
        m_pAutoHideDChk->setChecked(true);

    QLabel *pLabel2 = new QLabel(tr("DFT Window Mode"));
    m_pDftWindowModeBox = new QComboBox;
    m_pDftWindowModeBox->addItems(m_DftWndModList);
    if(g_SoftSetting.m_DftWndMode >=m_DftWndModList.size())
        m_pDftWindowModeBox->setCurrentIndex(0);
    else
        m_pDftWindowModeBox->setCurrentIndex(g_SoftSetting.m_DftWndMode);
    QHBoxLayout *pH3 = new QHBoxLayout;
    pH3->addWidget(pLabel2);
    pH3->addWidget(m_pDftWindowModeBox);

    /*
    QSpinBox *m_pZeroPctSpn;
    QSpinBox *m_pZeroValSpn;

*/
    QLabel *pLabel5 = new QLabel(tr("Zero Drift Threshold(Secondary)[val]"));

    QRegExp reg("[0-9.0-9]+$");
    QRegExpValidator *vali = new QRegExpValidator(reg);
    m_pZeroValEdt = new QLineEdit;
    m_pZeroValEdt->setValidator(vali);
    m_pZeroValEdt->setFixedWidth(80);
    m_pZeroValEdt->setAlignment(Qt::AlignRight);

    if(g_SoftSetting.m_ZeroV<=0)
        m_pZeroValEdt->setText("0.015");
    else
        m_pZeroValEdt->setText(QString("%1").arg(g_SoftSetting.m_ZeroV));

    QHBoxLayout *pH6 = new QHBoxLayout;
    pH6->addWidget(pLabel5);
    pH6->addWidget(m_pZeroValEdt);
//    m_pZeroPctSpn->setSingleStep()
//    if()
//    m_pZeroPctSpn->setValue()
//    Zero drift threshold
    QLabel *pLabel3 = new QLabel(tr("DFT Method"));
    m_pDftMethodBox = new QComboBox;
    m_pDftMethodBox->addItems(m_DftMethodList);
    if(g_SoftSetting.m_DftMethod >=m_DftMethodList.size())
        m_pDftMethodBox->setCurrentIndex(0);
    else
        m_pDftMethodBox->setCurrentIndex(g_SoftSetting.m_DftMethod);

    QHBoxLayout *pH4 = new QHBoxLayout;
    pH4->addWidget(pLabel3);
    pH4->addWidget(m_pDftMethodBox);

    QLabel *pLabel = new QLabel(tr("Language(Need Restart)"));
    m_pLanguageBox = new QComboBox;
    m_pLanguageBox->addItems(m_LanguageList);
    if(g_SoftSetting.m_Language >=m_LanguageList.size())
        m_pLanguageBox->setCurrentIndex(0);
    else
        m_pLanguageBox->setCurrentIndex(g_SoftSetting.m_Language);


    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->addWidget(pLabel);
    pH1->addWidget(m_pLanguageBox);

    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    connect(pBtnOK,SIGNAL(clicked()),this,SLOT(slotBtnOK()));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    connect(pBtnCancel,SIGNAL(clicked()),this,SLOT(slotBtnCancel()));
    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addStretch();
    pH2->addWidget(pBtnOK);
    pH2->addWidget(pBtnCancel);
    QVBoxLayout *pV = new QVBoxLayout(this);
    pV->addWidget(m_pAutoShowDChk);
    pV->addWidget(m_pAutoHideDChk);
    pV->addLayout(pH3);
    pV->addLayout(pH4);
    pV->addLayout(pH1);
    pV->addLayout(pH6);

    pV->addLayout(pH2);
}

void SoftSettingDlg::slotBtnOK()
{
    if(m_pAutoShowDChk->isChecked())
        g_SoftSetting.m_AutoShowD = 1;
    else
        g_SoftSetting.m_AutoShowD = 0;
    if(m_pAutoHideDChk->isChecked())
        g_SoftSetting.m_AutoHideD = 1;
    else
        g_SoftSetting.m_AutoHideD = 0;

    g_SoftSetting.m_Language = m_pLanguageBox->currentIndex();

    double tmp = m_pZeroValEdt->text().toDouble();
    int tmp1 = tmp*1000;
    tmp = (double)tmp1/1000.0;
    if(tmp>0)
        g_SoftSetting.m_ZeroV = tmp;
    g_SoftSetting.SaveSetting();
    done(QDialog::Accepted);
}

void SoftSettingDlg::slotBtnCancel()
{
    done(QDialog::Rejected);
}
