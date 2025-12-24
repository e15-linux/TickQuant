#include "closetradedialog.h"
#include "md_client.h"
#include "ui_closetradedialog.h"
#include <E15_client.h>
#include<QMessageBox>
#include<stock_msg.h>
extern E15_Id g_infoSeverId;
extern MD_Client * g_client;

CloseTradeDialog::CloseTradeDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::CloseTradeDialog)
{
    ui->setupUi(this);
}

CloseTradeDialog::~CloseTradeDialog()
{
    delete ui;
}

void CloseTradeDialog::show(QString id,QString dir,QString volume){
    setWindowTitle(id+"平"+dir);
    this->id = id;
    this->dir = dir=="多"?1:-1;
    max_volume = volume.toInt();
    ui->volume->setText(volume);
    exec();
}

void CloseTradeDialog::on_close_clicked()
{
    int volume = ui->volume->text().toInt();
    if(volume>max_volume||volume<1){
        QMessageBox::warning(this,"警告","平仓量错误");
        return;
    }
    E15_ClientMsg cmd;
    cmd.cmd = Trade_Msg_UserClose;
    cmd.receiver.l = volume;
    cmd.status = this->dir;
    E15_String ss;
    ss.Strcpy(id.toStdString().c_str());
    ss.Resize(32);
    g_client->Request(&g_infoSeverId,&cmd,ss.c_str(),ss.Length());
}
