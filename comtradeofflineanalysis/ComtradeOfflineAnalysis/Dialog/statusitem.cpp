#include "statusitem.h"
#include <QHBoxLayout>
#include <QPixmap>
StatusItem::StatusItem(QWidget *parent)
    : QWidget{parent}
{
    m_pPic = new QLabel;
    m_pData = new QLabel;
    m_pData->setAlignment(Qt::AlignCenter);
    QHBoxLayout *pMain= new QHBoxLayout(this);
    pMain->addWidget(m_pPic);
    pMain->addWidget(m_pData);
    pMain->setMargin(0);
    pMain->setSpacing(0);
    m_pPic->setFixedSize(QSize(24,24));
}
void StatusItem::SetStatus(int stat)//1 uper -1 lower
{
    if(stat==1)
    {
        QPixmap mp(":res/Icon/Uper.ico");
        QPixmap fitpixmap = mp.scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        m_pPic->setPixmap(fitpixmap);
    }
    else if(stat == -1)
    {
        QPixmap mp(":res/Icon/Lower.ico");
        QPixmap fitpixmap = mp.scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        m_pPic->setPixmap(fitpixmap);
    }
    else
    {
        m_pPic->clear();
    }
}
void StatusItem::SetData(QString& str)
{
    m_pData->setText(str);
}
