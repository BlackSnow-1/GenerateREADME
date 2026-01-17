#ifndef SOFTSETTINGDLG_H
#define SOFTSETTINGDLG_H

#include <QDialog>
#include <QObject>
#include "DrawDefinition.h"
#include <QLabel>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QLineEdit>
class SoftSettingDlg : public QDialog
{
    Q_OBJECT
public:
    SoftSettingDlg();
    /*
    int m_AutoShowD;//打开文件后自动显示开关量事件表
    int m_AutoHideD;//打开文件后自动隐藏没有变位的开关量
    int m_Language;//多语言
    QStringList m_LanguageList;
*/
private:
    QStringList m_DftWndModList;
    QStringList m_DftMethodList;
    QStringList m_LanguageList;
    QCheckBox *m_pAutoShowDChk;
    QCheckBox *m_pAutoHideDChk;
    QComboBox *m_pDftWindowModeBox;
    QComboBox *m_pDftMethodBox;
    QComboBox *m_pLanguageBox;
    QLineEdit *m_pZeroValEdt;
public slots:
    void slotBtnOK();
    void slotBtnCancel();
};

#endif // SOFTSETTINGDLG_H
