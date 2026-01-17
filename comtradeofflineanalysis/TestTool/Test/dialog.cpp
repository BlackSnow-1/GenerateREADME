#include "dialog.h"
#include "ui_dialog.h"
#include <QFileDialog>
#include <QProcess>
#include <QMessageBox>
Dialog::Dialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Dialog)
{
    ui->setupUi(this);
}

Dialog::~Dialog()
{
    delete ui;
}


void Dialog::on_pushButton_clicked()
{
    QString path=QFileDialog::getOpenFileName(this,tr("Select exe"),".","*.exe");
    if(path.isEmpty())
        return;
    ui->lineEdit->setText(path);
}


void Dialog::on_pushButton_2_clicked()
{
    QString path=QFileDialog::getOpenFileName(this,tr("Select exe"),".","*.cfg");
    if(path.isEmpty())
        return;
    ui->lineEdit_2->setText(path);
}


void Dialog::on_pushButton_3_clicked()
{
    QProcess *process = new QProcess;
    QString strExe = ui->lineEdit->text();
    strExe.replace('\\','/');
    QString strCfg = ui->lineEdit_2->text();
    int n = strExe.lastIndexOf('/');
    if(n != -1)
    {
        QString strExePath = strExe.left(n);
        process->setWorkingDirectory(strExePath);
    }

    process->setProcessChannelMode(QProcess::SeparateChannels);
    process->setReadChannel(QProcess::StandardOutput);
    QStringList strList;
    strList<<strCfg;
    process->start(strExe,strList);
    if(process->waitForStarted(5000))
    {
//        QMessageBox::information(this,tr("Call File"),tr("Run Successed!"));
    }
    else
    {
        QMessageBox::warning(this,tr("Call File"),tr("Run Failed!"));
    }
}

