#include "loginhttp.h"
#include "md_client.h"
#include "ui_loginhttp.h"
#include"stockdata.h"
#include"signals.h"

extern Signals g_signals;
extern StockData g_stockData;
extern E15_Socket * g_socket ;
E15_Id g_infoSeverId;

class MyHttp : public E15_HttpClient
{
public:
    MyHttp(LoginHttp * p)
    {
        ui = p;
    }
public:
    virtual void OnResponed(const char * url,int status,E15_Value *& header,E15_String *& data,E15_Id * session_id)
    {
        E15_String * ref = data;
        data = 0;
        g_signals.HttpResponse(ref);
        
    }
private:
    LoginHttp * ui;
};


LoginHttp::LoginHttp(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::LoginHttp)
{
    http = new MyHttp(this);
    http->Init(g_socket);
    ui->setupUi(this);
    setWindowTitle("HTTP导航");

    connect(&g_signals,SIGNAL(HttpResponse(E15_String *)),this,SLOT(showAddrFromHttp(E15_String * )));

    this->connect(ui->refresh, SIGNAL(clicked()), this, SLOT(showText()));  //用于动态的确认需要响应的网址
    ui->url_edit->setText("http://127.0.0.1:8080/bear/list");

    ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers); //不可编辑
    connect(ui->tableWidget,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(entery_set(int,int)));
    connect(&g_signals,SIGNAL(send_id_list()),this,SLOT(recv_id_list_slot()));

    showText();
    setHtml();
}

void LoginHttp::setHtml(){
//    ui->textEdit->setHtml("<font color='red' size='3'><red>Hello PyQt5!\n单击按钮。</font>");
        ui->textEdit->setHtml("<p style=\"background-color:green\">This is a paragraph.</p>");
        ui->textEdit->hide();
}

LoginHttp::~LoginHttp()
{
    delete ui;
    delete http;
}

int http_strncasecmp(const char *s1, const char *s2, size_t len)
{
    int i;
    for( i=0; i<len; i++ )
    {
        if( tolower(s1[i]) != tolower(s2[i]) )
            return 0;
    }
    return 1;
}

void LoginHttp::showText()
{
    ui->tableWidget->clearContents();
    ui->tableWidget->setRowCount(0);
    QString qstr = ui->url_edit->text().trimmed();
    const char * url = qstr.toUtf8().constData();
    const char * url_ptr = strstr(url,"://");
    int is_ssl = 0;
    int port = 80;
    if( !url_ptr )
    {
        url_ptr = url;
    }
    else
    {
        if( !http_strncasecmp(url,"http",4) )
            return ;
        url_ptr = url+4;
        switch( url[4] )
        {
        case 's':
        case 'S':
            is_ssl = 1;
            url_ptr++;
            port = 443;
            break;
        default:
            break;
        }
        if( !http_strncasecmp(url_ptr,"://",3) )
            return ;
        url_ptr += 3;
    }    

    E15_String addr;

    while( *url_ptr )
    {
        if( *url_ptr == ':')
            break;
        if( *url_ptr == '/')
            break;
       addr.Addch(*url_ptr);
        url_ptr++;
    }

    if( *url_ptr == ':')
    {
        port = 0;
        url_ptr++;
        while( *url_ptr)
        {
            if( *url_ptr < '0')
                break;
            if( *url_ptr > '9')
                break;
            port *= 10;
            port += *url_ptr - '0';
            url_ptr++;
        }
    }
    const char * req = url_ptr;
    if( *url_ptr == 0)
    {
        req = "/";
    }
    else if( *url_ptr != '/')
    {
        return ;
    }

    http->SetHost(addr.c_str());
    http->Connect(addr.c_str(),port);
    http->Request("GET",req,0,0);
}

//void each( int (*f)(E15_Key *,E15_Value *,void *),void * params ) const;

int handle_on_addr(E15_Key *,E15_Value *v,LoginHttp * ui)
{
    const char * desc = v->BytesS("desc",0);
    const char * ip = v->BytesS("ip",0);
    int port = v->BaseS("port");

    if( !desc )
        return 0;
    if( !ip )
        return 0;

    ui->insert_tab(desc,ip,port);
    return 0;
}

void LoginHttp::showAddrFromHttp(E15_String * addr_list)
{
    E15_Value v;
    v.Json_decode(addr_list->c_str(),addr_list->Length());
    
    v.each((int (*)(E15_Key *,E15_Value *,void *))handle_on_addr,this);

    delete addr_list;
}

void LoginHttp::insert_tab(const char * desc,const char * ip,int port)
{
    int row = ui->tableWidget->rowCount();
    ui->tableWidget->insertRow(row);
    ui->tableWidget->setItem(row,0,new QTableWidgetItem(desc));
    ui->tableWidget->setItem(row,1,new QTableWidgetItem(ip));
    ui->tableWidget->setItem(row,2,new QTableWidgetItem(QString::number(port)));
}

void LoginHttp::entery_set(int row, int colume){
    QString ip = ui->tableWidget->item(row,1)->text();
    int port = ui->tableWidget->item(row,2)->text().toInt();
    if(g_client)
    {
        g_client->Stop();
        delete g_client;

    }
    g_client = new MD_Client;

    g_client->Start(g_socket);
    E15_ClientInfo client ;
    memset(&client,0,sizeof(E15_ClientInfo));
    client.role = "tttttt";
    client.name = "test";
    client.pwd = "123456";
    g_client->Login(&client, "",ip.toStdString().c_str(), port);
    g_infoSeverId = client.id;
}

void LoginHttp::recv_id_list_slot(){
    accept();
    close();
}















