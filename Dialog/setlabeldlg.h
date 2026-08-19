#ifndef SETLABELDLG_H
#define SETLABELDLG_H

#include <QDialog>
#include "DrawDefinition.h"
#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
class SetLabelDlg : public QDialog
{
    Q_OBJECT
public:
    explicit SetLabelDlg(ComtradeInfo *pInfo,const LabelInfo &labelInfo);
    LabelInfo m_rtlabelInfo;
private:
    int GetAorD(int index);
    QComboBox *m_pBox;
    QLineEdit *m_pEdtMark;
    QLineEdit *m_pEdtPoint;
    QLineEdit *m_pEdtPosX;
    QLineEdit *m_pEdtPosY;
    QList<int> m_ChnList;
    int m_A0st;
    int m_A0end;
    int m_Dst;
    int m_Dend;
    int m_A2st;
    int m_A2end;

public slots:
    void slotBtnOK();
    void slotBtnCancel();
signals:

};

#endif // SETLABELDLG_H
