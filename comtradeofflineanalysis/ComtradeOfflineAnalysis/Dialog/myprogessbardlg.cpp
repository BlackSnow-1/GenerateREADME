#include "myprogessbardlg.h"
#include "DrawDefinition.h"
#include <QVBoxLayout>
#include <QMessageBox>
#include <QKeyEvent>
MyProgessBarDlg::MyProgessBarDlg(QString & strTitle)
{
    m_bAsking=false;
    m_finished = false;
    QString str = tr("Opening File: ") + strTitle;
//    Qt::WindowFlags flags = Qt::Dialog;
//    flags |= Qt::WindowCloseButtonHint;
//    flags |= Qt::WindowSystemMenuHint;
//    setWindowFlags(flags);
    setWindowTitle(str);
    setMinimumWidth(400);
    m_pProgBar = new QProgressBar;
    QVBoxLayout *p = new QVBoxLayout(this);
    p->addWidget(m_pProgBar);
    m_pProgBar->setRange(0,100);
    m_pProgBar->setValue(0);
}

void MyProgessBarDlg::closeEvent(QCloseEvent *e)
{
    m_bAsking =true;
    if(Messagebox(tr("comtrade analysis"),tr("Stop Reading Comtrade File?")))
    {
        emit stopRead();
        done(QDialog::Rejected);//读取失败
        e->ignore();
    }
    else
    {
        if(m_finished)
            done(QDialog::Accepted);
        e->ignore();
    }
    m_bAsking =false;
}
void MyProgessBarDlg::keyPressEvent(QKeyEvent *e)
{
    if(e->key() == Qt::Key_Escape)
    {
        m_bAsking = true;
        if(Messagebox(tr("comtrade analysis"),tr("Stop Reading Comtrade File?")))
        {
           emit stopRead();
           done(QDialog::Rejected);//读取失败
        }
        else
        {
            if(m_finished)
                done(QDialog::Accepted);
        }
        m_bAsking =false;
    }
}
void MyProgessBarDlg::slotBarVal(int val)
{
    if(val ==-2)
    {
    }
    else if(val == -1)
    {
         done(QDialog::Rejected);//读取失败
    }
    else if(val >=0 &&val <=100)
    {
        m_pProgBar->setValue(val);
    }
    else if(val ==101)
    {
        if(m_bAsking)
        {
            m_finished = true;
        }
        else
            done(QDialog::Accepted);
    }
}

