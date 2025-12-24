#ifndef LOGINHTTP_H
#define LOGINHTTP_H

#include "E15_string.h"
#include "E15_http_client.h"

#include <QDialog>
#include <QNetworkAccessManager>
#include<QNetworkReply>
#include<QJsonDocument>
#include<QJsonArray>
#include<QJsonObject>
#include<QHeaderView>


namespace Ui {
class LoginHttp;
}

class LoginHttp : public QDialog
{
    Q_OBJECT

public:
    explicit LoginHttp(QWidget *parent = 0);
    ~LoginHttp();

    void insert_tab(const char * desc,const char * ip,int port);
    void setHtml();
public slots:
    void showText();
    void entery_set(int,int);
    void recv_id_list_slot();
    void showAddrFromHttp(E15_String * addr_list);
private:
    Ui::LoginHttp *ui;
    QSslConfiguration config;

    E15_HttpClient * http;

};

#endif // LOGINHTTP_H
