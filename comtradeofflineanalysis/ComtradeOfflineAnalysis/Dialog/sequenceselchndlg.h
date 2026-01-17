#ifndef SEQUENCESELCHNDLG_H
#define SEQUENCESELCHNDLG_H
#include"DrawDefinition.h"
#include <QDialog>
#include<QComboBox>
#include<QLabel>
class SequenceSelChnDlg : public QDialog
{
    Q_OBJECT
public:
    explicit SequenceSelChnDlg(ComtradeInfo *pInfo,const QStringList &strListV,const QStringList &strListA);
    QStringList m_strListV;
    QStringList m_strListA;
private:
    ComtradeInfo *m_pInfo;
    QComboBox *m_pBoxV[3];
    QComboBox *m_pBoxA[3];
    bool GetVStr();
    bool GetAStr();
public slots:
    void slotBtnClickedOK();
    void slotBtnClickedCancel();
    void slotComboxV(int index);
    void slotComboxA(int index);
signals:

};

#endif // SEQUENCESELCHNDLG_H
