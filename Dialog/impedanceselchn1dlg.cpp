#include "impedanceselchn1dlg.h"
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>

ImpedanceSelChn1Dlg::ImpedanceSelChn1Dlg(ComtradeInfo *pInfo, QStringList &listV, QStringList &listA1,
                                         QStringList &listA2, QStringList &listA3, double *pVal, int *pChk) {
    setWindowTitle(tr("Impedance Settings"));

    m_pInfo = pInfo;

    auto *pLabel0 = new QLabel(tr("Line Positive Impedance(OM/km): "), this); // NOLINT
    auto *pLabel1 = new QLabel(tr("Z1 = R1"), this); // NOLINT
    auto *pLabel2 = new QLabel("+jX1", this); // NOLINT
    auto *pLabel3 = new QLabel(tr("Line Zero Impedance(OM/km): "), this); // NOLINT
    auto *pLabel4 = new QLabel("Z0 = R0", this); // NOLINT
    auto *pLabel5 = new QLabel("+jX0", this); // NOLINT
    QRegularExpression exp("[0-9.0-9]*");
    for (int i = 0; i < 4; i++) {
        m_pEdit[i] = new QLineEdit;
        m_pEdit[i]->setText(QString("%1").arg(pVal[i]));
        m_pEdit[i]->setValidator(new QRegularExpressionValidator(exp, this));
    }
    QVBoxLayout *pLV[5];
    for (auto &i: pLV)
        i = new QVBoxLayout;
    pLV[0]->addWidget(pLabel0);
    pLV[0]->addWidget(pLabel3);
    pLV[1]->addWidget(pLabel1);
    pLV[1]->addWidget(pLabel4);
    pLV[2]->addWidget(m_pEdit[0]);
    pLV[2]->addWidget(m_pEdit[2]);
    pLV[3]->addWidget(pLabel2);
    pLV[3]->addWidget(pLabel5);
    pLV[4]->addWidget(m_pEdit[1]);
    pLV[4]->addWidget(m_pEdit[3]);

    auto *pH1 = new QHBoxLayout;
    for (auto &i: pLV)
        pH1->addLayout(i);

    QString strV[3] = {"Ua", "Ub", "Uc"};
    QString strA[3] = {"Ia", "Ib", "Ic"};

    m_pInfo = pInfo;
    //电压 第一组
    QLabel *pLabelV[3];
    auto *pGrpV1 = new QVBoxLayout;
    auto *pGrpV2 = new QVBoxLayout;
    QHBoxLayout *pGrpVH1 = new QHBoxLayout;
    QHBoxLayout *pGrpVH2 = new QHBoxLayout;
    QVBoxLayout *pGrpVV = new QVBoxLayout;

    for (int i = 0; i < 3; i++) {
        pLabelV[i] = new QLabel(strV[i]);
        pLabelV[i]->setFixedWidth(20);
        pGrpV1->addWidget(pLabelV[i]);
        m_pBoxV[i] = new QComboBox;
        pGrpV2->addWidget(m_pBoxV[i]);
    }
    pGrpVH1->addLayout(pGrpV1);
    pGrpVH1->addLayout(pGrpV2);
    QLabel *pNull = new QLabel("  ");

    pGrpVH2->setAlignment(Qt::AlignLeft);
    pGrpVH2->addWidget(pNull);
    pGrpVV->addLayout(pGrpVH1);
    pGrpVV->addLayout(pGrpVH2);
    AddItems(m_pBoxV, 0);
    if (listV.size() == 3) {
        for (int i = 0; i < 3; i++) {
            m_pBoxV[i]->setCurrentText(listV[i]);
        }
    }
    connect(m_pBoxV[0],SIGNAL(currentIndexChanged(int)), this,SLOT(slotComBoxV(int)));
    QGroupBox *pV = new QGroupBox(tr("Choose Ph. A,B and C AVC Channels"));
    pV->setLayout(pGrpVV);
    //电流 第一组
    QLabel *pLabelA1[3];
    QVBoxLayout *pGrpAV11 = new QVBoxLayout;
    QVBoxLayout *pGrpAV12 = new QVBoxLayout;
    QHBoxLayout *pGrpAH11 = new QHBoxLayout;
    QHBoxLayout *pGrpAH12 = new QHBoxLayout;
    QVBoxLayout *pGrpAV1 = new QVBoxLayout;
    for (int i = 0; i < 3; i++) {
        pLabelA1[i] = new QLabel(strA[i]);
        pLabelA1[i]->setFixedWidth(20);
        pGrpAV11->addWidget(pLabelA1[i]);
        m_pBoxA1[i] = new QComboBox;
        pGrpAV12->addWidget(m_pBoxA1[i]);
    }
    pGrpAH11->addLayout(pGrpAV11);
    pGrpAH11->addLayout(pGrpAV12);
    m_pChkA[0] = new QCheckBox(tr("Countercurrent"));
    if (pChk[0] == 0)
        m_pChkA[0]->setCheckState(Qt::Unchecked);
    else
        m_pChkA[0]->setCheckState(Qt::Checked);
    pGrpAH12->setAlignment(Qt::AlignLeft);
    pGrpAH12->addWidget(m_pChkA[0]);
    //    pGrpAH12->addStretch();
    pGrpAV1->addLayout(pGrpAH11);
    pGrpAV1->addLayout(pGrpAH12);
    AddItems(m_pBoxA1, 1);
    if (listA1.size() == 3) {
        for (int i = 0; i < 3; i++) {
            m_pBoxA1[i]->setCurrentText(listA1[i]);
        }
    }
    connect(m_pBoxA1[0],SIGNAL(currentIndexChanged(int)), this,SLOT(slotComBoxA1(int)));
    QGroupBox *pA1 = new QGroupBox(tr("Choose Group 1 Ph. A,B and C ACC Channels"));
    pA1->setLayout(pGrpAV1);

    QHBoxLayout *pH3 = new QHBoxLayout;
    pH3->addWidget(pV);
    pH3->addWidget(pA1);

    //电流 第二组
    QLabel *pLabelA2[3];
    QVBoxLayout *pGrpAV21 = new QVBoxLayout;
    QVBoxLayout *pGrpAV22 = new QVBoxLayout;
    QHBoxLayout *pGrpAH21 = new QHBoxLayout;
    QHBoxLayout *pGrpAH22 = new QHBoxLayout;
    QVBoxLayout *pGrpAV2 = new QVBoxLayout;
    for (int i = 0; i < 3; i++) {
        pLabelA2[i] = new QLabel(strA[i]);
        pLabelA2[i]->setFixedWidth(20);
        pGrpAV21->addWidget(pLabelA2[i]);
        m_pBoxA2[i] = new QComboBox;
        pGrpAV22->addWidget(m_pBoxA2[i]);
    }
    pGrpAH21->addLayout(pGrpAV21);
    pGrpAH21->addLayout(pGrpAV22);
    m_pChkA[1] = new QCheckBox(tr("Countercurrent"));
    if (pChk[1] == 0)
        m_pChkA[1]->setCheckState(Qt::Unchecked);
    else
        m_pChkA[1]->setCheckState(Qt::Checked);
    pGrpAH22->setAlignment(Qt::AlignLeft);
    pGrpAH22->addWidget(m_pChkA[1]);
    //    pGrpAH22->addStretch();
    pGrpAV2->addLayout(pGrpAH21);
    pGrpAV2->addLayout(pGrpAH22);
    AddItems(m_pBoxA2, 1);
    if (listA2.size() == 3) {
        for (int i = 0; i < 3; i++) {
            m_pBoxA2[i]->setCurrentText(listA2[i]);
        }
    }
    connect(m_pBoxA2[0],SIGNAL(currentIndexChanged(int)), this,SLOT(slotComBoxA2(int)));
    QGroupBox *pA2 = new QGroupBox(tr("Choose Group 2 Ph. A,B and C ACC Channels"));
    pA2->setLayout(pGrpAV2);
    //电流 第三组
    QLabel *pLabelA3[3];
    QVBoxLayout *pGrpAV31 = new QVBoxLayout;
    QVBoxLayout *pGrpAV32 = new QVBoxLayout;
    QHBoxLayout *pGrpAH31 = new QHBoxLayout;
    QHBoxLayout *pGrpAH32 = new QHBoxLayout;
    QVBoxLayout *pGrpAV3 = new QVBoxLayout;
    for (int i = 0; i < 3; i++) {
        pLabelA3[i] = new QLabel(strA[i]);
        pLabelA3[i]->setFixedWidth(20);
        pGrpAV31->addWidget(pLabelA3[i]);
        m_pBoxA3[i] = new QComboBox;
        pGrpAV32->addWidget(m_pBoxA3[i]);
    }
    pGrpAH31->addLayout(pGrpAV31);
    pGrpAH31->addLayout(pGrpAV32);
    m_pChkA[2] = new QCheckBox(tr("Countercurrent"));
    if (pChk[2] == 0)
        m_pChkA[2]->setCheckState(Qt::Unchecked);
    else
        m_pChkA[2]->setCheckState(Qt::Checked);
    pGrpAH32->setAlignment(Qt::AlignLeft);
    pGrpAH32->addWidget(m_pChkA[2]);
    //    pGrpAH32->addStretch();
    pGrpAV3->addLayout(pGrpAH31);
    pGrpAV3->addLayout(pGrpAH32);
    AddItems(m_pBoxA3, 1);
    if (listA3.size() == 3) {
        for (int i = 0; i < 3; i++) {
            m_pBoxA3[i]->setCurrentText(listA3[i]);
        }
    }
    connect(m_pBoxA3[0],SIGNAL(currentIndexChanged(int)), this,SLOT(slotComBoxA3(int)));
    QGroupBox *pA3 = new QGroupBox(tr("Choose Group 2 Ph. A,B and C ACC Channels"));
    pA3->setLayout(pGrpAV3);

    QHBoxLayout *pH4 = new QHBoxLayout;
    pH4->addWidget(pA2);
    pH4->addWidget(pA3);
    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    connect(pBtnOK,SIGNAL(clicked()), this,SLOT(slotBtnOK()));
    connect(pBtnCancel,SIGNAL(clicked()), this,SLOT(slotBtnCancel()));
    QHBoxLayout *pH5 = new QHBoxLayout;
    pH5->addStretch();
    pH5->addWidget(pBtnOK);
    pH5->addWidget(pBtnCancel);
    QVBoxLayout *pVMain = new QVBoxLayout(this);
    pVMain->addLayout(pH1);
    //    pVMain->addLayout(pH2);
    pVMain->addLayout(pH3);
    pVMain->addLayout(pH4);
    pVMain->addStretch();
    pVMain->addLayout(pH5);
}

void ImpedanceSelChn1Dlg::AddItems(QComboBox **pBox, int index) //0 V 1 A
{
    for (int i = 0; i < 3; i++)
        pBox[i]->addItem(tr("[choose noting]"));
    for (int i = 0; i < m_pInfo->m_Data.m_nChnA; i++) {
        int t = CheckType(m_pInfo->m_Data.ChannelA[i].m_strUu);
        int p = CheckPhase(m_pInfo->m_Data.ChannelA[i].m_strChnPhase);
        if (t == index) {
            switch (p) {
                case 0:
                    pBox[0]->addItem(
                        QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(
                            m_pInfo->m_Data.ChannelA[i].m_strChnName));
                    break;
                case 1:
                    pBox[1]->addItem(
                        QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(
                            m_pInfo->m_Data.ChannelA[i].m_strChnName));
                    break;
                case 2:
                    pBox[2]->addItem(
                        QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(
                            m_pInfo->m_Data.ChannelA[i].m_strChnName));
                    break;
                case 3:
                    break;
                default:
                    pBox[0]->addItem(
                        QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(
                            m_pInfo->m_Data.ChannelA[i].m_strChnName));
                    pBox[1]->addItem(
                        QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(
                            m_pInfo->m_Data.ChannelA[i].m_strChnName));
                    pBox[2]->addItem(
                        QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(
                            m_pInfo->m_Data.ChannelA[i].m_strChnName));
                    break;
            }
        }
    }
}

void ImpedanceSelChn1Dlg::slotComBoxV(int index) {
    if (m_pBoxV[1]->count() > index)
        m_pBoxV[1]->setCurrentIndex(index);
    if (m_pBoxV[2]->count() > index)
        m_pBoxV[2]->setCurrentIndex(index);
}

void ImpedanceSelChn1Dlg::slotComBoxA1(int index) {
    if (m_pBoxA1[1]->count() > index)
        m_pBoxA1[1]->setCurrentIndex(index);
    if (m_pBoxA1[2]->count() > index)
        m_pBoxA1[2]->setCurrentIndex(index);
}

void ImpedanceSelChn1Dlg::slotComBoxA2(int index) {
    if (m_pBoxA2[1]->count() > index)
        m_pBoxA2[1]->setCurrentIndex(index);
    if (m_pBoxA2[2]->count() > index)
        m_pBoxA2[2]->setCurrentIndex(index);
}

void ImpedanceSelChn1Dlg::slotComBoxA3(int index) {
    if (m_pBoxA3[1]->count() > index)
        m_pBoxA3[1]->setCurrentIndex(index);
    if (m_pBoxA3[2]->count() > index)
        m_pBoxA3[2]->setCurrentIndex(index);
}

void ImpedanceSelChn1Dlg::slotChkA1(int) {
}

void ImpedanceSelChn1Dlg::slotChkA2(int) {
}

void ImpedanceSelChn1Dlg::slotChkA3(int) {
}

void ImpedanceSelChn1Dlg::CheckList(QComboBox **pBox, QStringList &list) {
    list.clear();
    for (int i = 0; i < 3; i++) {
        if (pBox[i]->currentIndex() == 0) {
            list.clear();
            return;
        } else {
            list.push_back(pBox[i]->currentText());
        }
    }
}

void ImpedanceSelChn1Dlg::slotBtnOK() {
    double tmpVal = m_pEdit[0]->text().toDouble();
    if (tmpVal <= 0) {
        QMessageBox::warning(this, tr("R1"), tr("[R1] must be greater than 0!"));
        return;
    }
    m_Val[0] = tmpVal;
    tmpVal = m_pEdit[1]->text().toDouble();
    if (tmpVal <= 0) {
        QMessageBox::warning(this, tr("jX1"), tr("[jX1] must be greater than 0!"));
        return;
    }
    m_Val[1] = tmpVal;
    tmpVal = m_pEdit[2]->text().toDouble();
    if (tmpVal <= 0) {
        QMessageBox::warning(this, tr("R0"), tr("[R0] must be greater than 0!"));
        return;
    }
    m_Val[2] = tmpVal;
    tmpVal = m_pEdit[3]->text().toDouble();
    if (tmpVal <= 0) {
        QMessageBox::warning(this, tr("R0"), tr("[jX2] must be greater than 0!"));
        return;
    }
    m_Val[3] = tmpVal;
    for (int i = 0; i < 3; i++) {
        if (m_pChkA[i]->checkState() == Qt::Unchecked)
            m_Chk[i] = 0;
        else
            m_Chk[i] = 1;
    }
    CheckList(m_pBoxV, m_ListV);
    CheckList(m_pBoxA1, m_ListA1);
    CheckList(m_pBoxA2, m_ListA2);
    CheckList(m_pBoxA3, m_ListA3);
    done(QDialog::Accepted);
}

void ImpedanceSelChn1Dlg::slotBtnCancel() {
    done(QDialog::Rejected);
}
