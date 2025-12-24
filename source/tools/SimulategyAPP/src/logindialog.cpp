#include "logindialog.h"
#include "ui_logindialog.h"
#include"md_client.h"
#include<E15_ini.h>
extern E15_Socket * g_socket ;
LoginDialog::LoginDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::LoginDialog)
{
    ui->setupUi(this);
    read_file();
}

LoginDialog::~LoginDialog()
{
    delete ui;
}

void LoginDialog::read_file()
{
    E15_Ini ini; //
    E15_ClientInfo client ;
    memset(&client,0,sizeof(E15_ClientInfo));
    ini.Read("../ini/server.ini");
    ini.SetSection("history");
    QString addr = ini.ReadString("addr", "127.0.0.1");
    int port;
    ini.Read("port", port);
    client.name = ini.ReadString("user", "test");
    client.pwd = ini.ReadString("passwd", "123456");
    client.role = "history";

    ui->ip->setText(addr);
    ui->account->setText(client.name);
    ui->port->setText(QString::number(port));
    ui->pwd->setText(client.pwd);

}
void LoginDialog::login_ok()
{
    accept();
}

void LoginDialog::on_login_clicked()
{
    if(g_client)
    {
        delete g_client;
        delete g_socket;
    }
    g_client = new MD_Client;
    g_socket = new E15_Socket;
    g_socket->Start();
    g_client->Start(g_socket);
    E15_ClientInfo client ;
    memset(&client,0,sizeof(E15_ClientInfo));

    E15_Ini ini; //
    ini.Read("../ini/server.ini");
    ini.SetSection("history");

    E15_String name(ui->account->text().toStdString().c_str());
    E15_String pwd(ui->pwd->text().toStdString().c_str());
    client.name = name.c_str();
    client.pwd = pwd.c_str();
    client.role = "history";
    int port = ui->port->text().toInt();
     g_client->Login(&client, "", ui->ip->text().toStdString().c_str(), port);
//     *g_history_srv = client.id;
     write_file();
}

void LoginDialog::write_file()
{
    E15_Ini ini; //
    ini.AddSection("history");
    ini.ToChildSection("history");
    ini.Write("addr", ui->ip->text().toStdString().c_str());
    ini.Write("port", ui->port->text().toStdString().c_str());
    ini.Write("user", ui->account->text().toStdString().c_str());
    ini.Write("passwd",ui->pwd->text().toStdString().c_str());
    ini.Dump("../ini/server.ini");
}
