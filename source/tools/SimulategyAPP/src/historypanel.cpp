#include "historypanel.h"
#include"signals.h"
#include"stockdata.h"
#include"md_client.h"
extern MD_Client * g_client;
extern StockData g_stockData;
extern Signals g_signals;
extern E15_Id g_infoSeverId;
HistoryPanel::HistoryPanel(QWidget *parent) :
    QWidget(parent)
{
    layout = new QVBoxLayout(this);
    history = new QTableWidget(this);
    date = new QDateEdit(this);
    next = new QPushButton("下一天",this);
    h_layout = new QHBoxLayout();
    pre = new QPushButton("前一天",this);
    h_layout->addWidget(pre);
    h_layout->addWidget(date);
    layout->addLayout(h_layout);
    h_layout->addWidget(next);
    layout->addWidget(history);
    QStringList header;
    header<<"合约"<<"策略"<<"级别"<<"手数"<<"开仓价"<<"平仓价"<<"盈亏"<<"开仓时间"<<"平仓时间";
    init_table(history,header);

    connect(&g_signals,SIGNAL(update_history_trade()),this,SLOT(update_history_trade_slot()));
    date->setCalendarPopup(true);
    date->setDateTime(QDateTime::currentDateTime());
    connect(date,SIGNAL(dateChanged(QDate)),this,SLOT(date_change(QDate)));
    connect(pre,SIGNAL(clicked()),this,SLOT(on_pre()));
    connect(next,SIGNAL(clicked()),this,SLOT(on_next()));

    title = new Statistics("",this);
    all = new Statistics("所有",this);
    mul = new Statistics("多",this);
    empty = new Statistics("空",this);
    layout->addWidget(title);
    layout->addWidget(all);
    layout->addWidget(mul);
    layout->addWidget(empty);
}

void HistoryPanel::init_table(QTableWidget*table,QStringList header)
{
    table->setEditTriggers(QAbstractItemView::NoEditTriggers); //不可编辑
    table->setSelectionMode ( QAbstractItemView::SingleSelection);//  设置选择模式，选择单行
    table->setSelectionBehavior ( QAbstractItemView::SelectRows);  //设置选择行为，以行为单位
    table->verticalHeader()->setVisible(false);// 隐藏列表头
    table->horizontalScrollBar()->setEnabled(true);
    table->setColumnCount(header.size());    //设置列数
    table->setHorizontalHeaderLabels(header);//设置表头
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionsClickable(false); //设置表头不可点击
}

void HistoryPanel::date_change(QDate date)
{
    E15_ClientMsg cmd;
    cmd.cmd = Trade_Msg_GetHistoryTrade;
    cmd.status = date.toString("yyyyMMdd").toInt();
    g_client->Request(&g_infoSeverId,&cmd,nullptr, 0);//申请历史交易
}
void HistoryPanel::on_pre()
{
    QDate dd = date->date().addDays(-1);
    date->setDate(dd);
}

void HistoryPanel::on_next()
{
    QDate dd = date->date().addDays(1);
    date->setDate(dd);
}

void HistoryPanel::update_history_trade_slot(){
    E15_AutoLock lock(&g_stockData.lock);
    history->clearContents();
    int row = 0;
    int v = 0,v1 = 0,v2 = 0;
    int profit = 0,profit1 = 0,profit2 = 0;
    history->setRowCount(row);
    foreach (QString id, g_stockData.history.keys()) {
        for(HistoryTradeItem item:g_stockData.history[id])
        {
            history->insertRow(row);
            history->setItem(row,0,new QTableWidgetItem(item.id));
            history->setItem(row,1,new QTableWidgetItem(QString::number(item.strategy_id)));
            history->setItem(row,2,new QTableWidgetItem(item.level));
            history->setItem(row,3,new QTableWidgetItem(item.v));
            history->setItem(row,4,new QTableWidgetItem(item.op));
            history->setItem(row,5,new QTableWidgetItem(item.cp));
            history->setItem(row,6,new QTableWidgetItem(item.profit));
            history->setItem(row,7,new QTableWidgetItem(item.od));
            history->setItem(row,8,new QTableWidgetItem(item.cd));
            v += item.v.toInt();
            profit+= item.profit.toInt();
            if(item.dir==1){
                history->item(row,0)->setTextColor(Qt::red);
                v1 += item.v.toInt();
                profit1+= item.profit.toInt();
            }
            else{
                history->item(row,0)->setTextColor(QColor(0,140,35));
                v2 += item.v.toInt();
                profit2+= item.profit.toInt();
            }
            if(item.dir>0)
                history->item(row,0)->setTextColor(Qt::red);
            else
                history->item(row,0)->setTextColor(QColor(0,140,35));
            if(item.profit.toInt()>0)
                history->item(row,6)->setTextColor(Qt::red);
            else
                history->item(row,6)->setTextColor(QColor(0,140,35));
        }
        all->volume->setText(QString::number(v));
        all->profit->setText(QString::number(profit));
        mul->volume->setText(QString::number(v1));
        mul->profit->setText(QString::number(profit1));
        empty->volume->setText(QString::number(v2));
        empty->profit->setText(QString::number(profit2));
        if(profit>0)
            all->profit->setStyleSheet("color:red;");
        else
            all->profit->setStyleSheet("color:007f00");
        if(profit1>0)
            mul->profit->setStyleSheet("color:red;");
        else
            mul->profit->setStyleSheet("color:007f00");
        if(profit2>0)
            empty->profit->setStyleSheet("color:red;");
        else
            empty->profit->setStyleSheet("color:007f00");

    }
}
