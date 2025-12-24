#include "md_client.h"
#include "opentradedialog.h"
#include "ui_opentradedialog.h"

#include <E15_client.h>
#include <QMessageBox>
#include<stock_msg.h>
#include<stock_msg.h>
extern E15_Id g_infoSeverId;
extern MD_Client * g_client;
OpenTRadeDialog::OpenTRadeDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::OpenTRadeDialog)
{
    ui->setupUi(this);
}

OpenTRadeDialog::~OpenTRadeDialog()
{
    delete ui;
}

void OpenTRadeDialog::on_open_clicked()
{
    int volume = ui->volume->text().toInt();
    if(volume<1){
        QMessageBox::warning(this,"警告","开仓量错误");
        return;
    }
    E15_ClientMsg cmd;
    cmd.cmd = Trade_Msg_UserOpen;
    cmd.receiver.l = volume;
    if(ui->buy->isChecked())
    cmd.status = 1;
    else if(ui->sell->isChecked())
        cmd.status = -1;
    E15_String ss;
    ss.Strcpy(ui->id->text().toStdString().c_str());
    ss.Resize(32);
    g_client->Request(&g_infoSeverId,&cmd,ss.c_str(),ss.Length());
}
