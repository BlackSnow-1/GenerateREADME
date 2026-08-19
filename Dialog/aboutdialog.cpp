#include "aboutdialog.h"
#include "ui_aboutdialog.h"

// 引入 CMake 自动生成的头文件
#include "version.h"

AboutDialog::AboutDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AboutDialog)
{
    ui->setupUi(this);
    ui->label_version_value->setText(APP_VERSION_STRING);
}

AboutDialog::~AboutDialog()
{
    delete ui;
}

void AboutDialog::on_pushButton_3_clicked()
{
    done(QDialog::Accepted);
}

