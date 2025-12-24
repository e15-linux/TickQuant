#include "addidsetdialog.h"
#include "ui_addidsetdialog.h"
#include"stockdata.h"
#include"md_client.h"
#include<QDebug>
#include<QIntValidator>
#include<QMessageBox>
extern E15_Id g_infoSeverId;
extern MD_Client * g_client;
extern StockData g_stockData;
AddIdSetDialog::AddIdSetDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AddIdSetDialog)
{
    ui->setupUi(this);
    cur_strategy_id = -1;
}

void AddIdSetDialog::init_dialog(QString id,int strategy)
{
    E15_AutoLock lock(&g_stockData.lock);
    ui->tableWidget->clearContents();
    ui->tableWidget->setRowCount(0);
    int row = 0;
    InstrumentInfoItem in;
    if(g_stockData.current_account->strategys[strategy].instrument.contains(id)){
        in = g_stockData.current_account->strategys[strategy].instrument[id];
    }
    else if(g_stockData.current_account->strategys[strategy].product.contains(id)){
        in = g_stockData.current_account->strategys[strategy].product[id];
    }
    QMap<int,QString> &level = g_stockData.current_account->strategys[strategy].userInfo.level;
    foreach (int var,level.keys()) {
        ui->tableWidget->insertRow(row);
        ui->tableWidget->setItem(row,0,new QTableWidgetItem(level[var]));

        QLineEdit *lineEdit1 = new QLineEdit(QString::number(in.open_limit[var].mul),this);
        lineEdit1->setValidator(new QIntValidator(0, 1000, this));
        QLineEdit *lineEdit2 = new QLineEdit(QString::number(in.open_limit[var].empty),this);
        lineEdit2->setValidator(new QIntValidator(0, 1000, this));
        QLineEdit *lineEdit3 = new QLineEdit(QString::number(in.open_limit[var].add),this);
        lineEdit3->setValidator(new QIntValidator(0, 1000, this));

        ui->tableWidget->setCellWidget(row,1,lineEdit1);
        ui->tableWidget->setCellWidget(row,2,lineEdit2);
        ui->tableWidget->setCellWidget(row++,3,lineEdit3);
    }
}

void AddIdSetDialog::show(QString id,int strategy)
{
    if(!g_stockData.current_account){
        QMessageBox::warning(this,"提示","帐户为选择，不可配置");
        return;
    }
    ui->id->setText(id);
    init_dialog(id,strategy);
    cur_strategy_id = strategy;
    exec();
}

AddIdSetDialog::~AddIdSetDialog()
{
    delete ui;
}

void AddIdSetDialog::on_ok_clicked()
{
    QJsonObject object;
    QJsonArray array;
    E15_AutoLock lock(&g_stockData.lock);

    QList<QString>level = g_stockData.current_account->strategys[cur_strategy_id].userInfo.level.values();
    QString id = ui->id->text();
    if(id.contains("主力"))
        object.insert("id",g_stockData.id_info[id].product);
    else
        object.insert("id",id);
       for(int row = 0;row<ui->tableWidget->rowCount();row++){
        QJsonObject item,item1;
        QString l = ui->tableWidget->item(row,0)->text();
        int ll = level.indexOf(l)+1;
        QString mul = ((QLineEdit*)ui->tableWidget->cellWidget(row,1))->text();
        QString empty = ((QLineEdit*)ui->tableWidget->cellWidget(row,2))->text();
        QString add = ((QLineEdit*)ui->tableWidget->cellWidget(row,3))->text();
        item1.insert("b",mul.toInt());
        item1.insert("s",empty.toInt());
        item1.insert("o",add.toInt());
        item.insert("l",ll);
        if(ui->id->text().contains("次主力"))
            item.insert("2",item1);
        else
            item.insert("1",item1);

        array.append(item);
    }
    object.insert("ls",array);
    QJsonArray ttt;
    ttt.append(object);
    QString ss = QJsonDocument(ttt).toJson();
    qDebug()<<"ssssssss " <<ss;

//    ss.remove(QRegExp("\\s"));
    E15_ClientMsg cmd;
    cmd.cmd = Trade_Msg_StrategeSetInstrument;
    if(ui->id->text().contains("主力"))
        cmd.cmd = Trade_Msg_StrategeSetProduct;

    cmd.status = cur_strategy_id;
    g_client->Request(&g_infoSeverId,&cmd,ss.toStdString().c_str(),ss.toStdString().size());
    qDebug()<<"sshhhhhhhhhhhhssssss " <<ss.toStdString().c_str();

}
