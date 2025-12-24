#include "allopendialog.h"
#include "md_client.h"
#include "ui_allopendialog.h"
#include<QDebug>
extern E15_Id g_infoSeverId;
extern MD_Client * g_client;
AllOpenDialog::AllOpenDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AllOpenDialog)
{
    ui->setupUi(this);
}

AllOpenDialog::~AllOpenDialog()
{
    delete ui;
}

void AllOpenDialog::on_ok_clicked()
{
    QString id_list = ui->id->text();
    E15_ClientMsg cmd;
    cmd.cmd = Trade_Msg_BatchReOrder;
    cmd.status = 3;
    if(!id_list.isEmpty()){
        cmd.receiver.l = 0;
        qDebug()<<"策略全部补仓"<<id_list;
        g_client->Request(&g_infoSeverId,&cmd,id_list.toStdString().c_str(),id_list.toStdString().size());
    }
    close();
}


