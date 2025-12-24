#include "positionwidget.h"
#include"signals.h"
#include"stockdata.h"
#include<stock_data.h>
#include<QDebug>
#include <E15_debug.h>
#include"md_client.h"
extern MD_Client * g_client;
extern StockData g_stockData;
extern Signals g_signals;
extern E15_Id g_infoSeverId;
PositionWidget::PositionWidget(QWidget *parent) :
    QWidget(parent)
{
    combo = new QComboBox(this);
    m_h_layout = new QHBoxLayout();
    statistics_back = new QFrame(this);
    label_layout = new QHBoxLayout(statistics_back);
    position_label = new QLabel(statistics_back);
    profit_label = new QLabel(statistics_back);
    id_count_label = new QLabel(statistics_back);
    label_layout->addWidget(id_count_label);
    label_layout->addWidget(position_label);
    label_layout->addWidget(profit_label);
    account_name = new QLabel("当前帐户名",this);
    m_h_layout->addWidget(account_name);
    m_h_layout->addWidget(combo);
    splitter = new QSplitter(Qt::Vertical);
    m_v_layout = new QVBoxLayout(this);
    m_position_info = new MyTableWidget(this);
    m_all_position_info = new MyTableWidget(this);
    splitter->addWidget(m_position_info);
    splitter->setHandleWidth(0);
    splitter->addWidget(m_all_position_info);
    m_v_layout->addLayout(m_h_layout,10);
    m_v_layout->addWidget(splitter,8);
    m_v_layout->addWidget(statistics_back,1);
    close_trade_dialog = new CloseTradeDialog(this);
    open_trade_dialog  = new OpenTRadeDialog(this);
    QStringList header;
    header<<"id"<<"策略"<<"级别"<<"开仓价"<<"持仓量"<<"浮盈"<<"开仓时间";
    initTable(m_position_info,header);
    QAction* remove = new QAction("移除无效仓位",this);
    m_position_info->addAction(remove);
    header.clear();
    header<<"id"<<"持仓均价"<<"持仓量"<<"浮盈";
    initTable(m_all_position_info,header);

    QFont font;
    font.setBold(true);
    account_name->setFont(font);
    connect(remove,SIGNAL(triggered()),this,SLOT(remove_invalid_position()));
    connect(m_position_info,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(close_position(int,int)));
    connect(combo,SIGNAL(currentIndexChanged(QString)),this,SLOT(change_position(QString)));
    connect(&g_signals,SIGNAL(update_positions()),this,SLOT(update_position_slot()));
    connect(&g_signals,SIGNAL(update_profit(QString)),this,SLOT(update_position_profit(QString)));
    connect(&g_signals,SIGNAL(update_account_position(int)),this,SLOT(update_all_position(int)));
    connect(m_all_position_info,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(close_trade(int,int)));

    statistics_back->installEventFilter(this);

}
bool PositionWidget::eventFilter(QObject *obj, QEvent *event){
    QMouseEvent *mouseEvent = (QMouseEvent*)event;
    if(event->type()==QEvent::MouseButtonPress)
    {
        if(obj==statistics_back&&mouseEvent->button()==Qt::RightButton){
            open_trade();
            return true;
        }
    }
    return QWidget::eventFilter(obj,event);
}
/**
 * @brief remove_invalid_position
 * 移除无效仓位
 */
void PositionWidget::remove_invalid_position(){
    QString id = m_position_info->item(m_position_info->row,0)->text();
    int id_index = m_position_info->item(m_position_info->row,0)->toolTip().toInt();
    Account *account = g_stockData.current_account;
    PositionInfo item = account->positions[id].at(id_index);
    if(QMessageBox::warning(this,"移除无效仓位",id+" "+item.day_time,"取消","设置",nullptr )==1){
        E15_ClientMsg cmd;
        cmd.cmd = Trade_Msg_StrategyPosRemove;
        E15_String ss;
        ss.Strcpy(id.toStdString().c_str());
        ss.Resize(32);
        ss.Append("{\"uuid\":[%u,%u,%u,%u,%u,%u,%d,%u]}",
                  item.src,item.strategy_id,item.day,item.time,item.level,item.seq,item.dir,item.overtime );
        g_client->Request(&g_infoSeverId,&cmd,ss.c_str(),ss.Length());

    }
}

void PositionWidget::close_trade(int row,int){
    QString id = m_all_position_info->item(row,0)->text();
    QString dir = m_all_position_info->item(row,0)->toolTip();
    QString volume = m_all_position_info->item(row,2)->text();
    close_trade_dialog->show(id,dir,volume);
}

void PositionWidget::initTable(QTableWidget*table,QStringList header){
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
void PositionWidget::update_position_profit(QString market)
{
    E15_AutoLock lock(&g_stockData.lock);
    if(!g_stockData.current_account)
        return;
    QJsonParseError e;
    //    qDebug()<<market;
    //    E15_Debug::Printf(0,"%s\n",market.toStdString().c_str());
    QJsonDocument document = QJsonDocument::fromJson(market.toStdString().c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isObject()){
            QJsonObject item = document.object();
            QString id = item.value("id").toString();
            QJsonArray array = item.value("depth").toArray();
            for(int index = 0;index<array.size();index++){
                QJsonObject object = array.at(index).toObject();
                QStringList id_list = object.keys();
                for(QString id:id_list){
                    if(!g_stockData.id_info.contains(id))
                        continue;
                    long long price = object.value(id).toVariant().toLongLong();
                    g_stockData.id_info[id].price = price;
                    //更新浮盈
                    if(g_stockData.current_account->account_position.contains(id)){
                        AccountPosition &acp = g_stockData.current_account->account_position[id];
                        long ma = g_stockData.id_info[id].magnification;

                        if(acp.volume_buy){
                            acp.buy_profit = (price - acp.buy_price )*acp.volume_buy*acp.mul/ma;
                        }
                        if(acp.volume_sell){
                            acp.sell_profit = ( acp.sell_price -price)*acp.volume_sell*acp.mul/ma;

                        }
                    }
                    auto list = g_stockData.current_account->positions[id];
                    for(PositionInfo position :list){
                        if(position.row==-1||m_position_info->rowCount()<=position.row)
                            continue;
                        long ma = g_stockData.id_info[id].magnification;
                        long pp = (price - position.open_price )*position.dir*position.volume*position.mul/ma;
                        m_position_info->item(position.row,5)->setText(QString::number(pp));
                        if(pp>0){
                            m_position_info->item(position.row,5)->setTextColor(Qt::red);
                        }
                        else{
                            m_position_info->item(position.row,5)->setTextColor(QColor(0,140,35));
                        }
                    }
                }
            }
        }
    }
    update_all_position(0);
}
void PositionWidget::change_position(QString tmp)
{
    QString tt = tmp.section(":",0,0);
    if(tt=="所有"){
        update_position_slot();
    }
    else{
        update_position_slot(tt);
    }
}

void PositionWidget::update_position_slot(QString id)
{
    E15_AutoLock lock(&g_stockData.lock);
    m_position_info->clearContents();
    m_position_info->setRowCount(0);
    account_name->setText(g_stockData.current_account->name);
    int index = 0;
    int id_index = 0;
    int ff = 0;
    int iiid = id.toInt();
    for(QList<PositionInfo>& list:g_stockData.current_account->positions){
        id_index = 0;
        for(PositionInfo &position:list){
            if(position.strategy_id!=iiid&&id!=""){
                position.row = -1;
                continue;
            }
            m_position_info->insertRow(index);
            int len =  g_stockData.id_info[position.id].bit;
            QString v = QString::number(position.volume);
            if(position.overtime)
                v+="+";
            m_position_info->setItem(index,0,new QTableWidgetItem(position.id));
            m_position_info->item(index,0)->setToolTip(QString::number(id_index++));
            m_position_info->setItem(index,1,new QTableWidgetItem(QString::number(position.strategy_id)));

            m_position_info->setItem(index,2,new QTableWidgetItem(g_stockData.current_account->strategys[position.strategy_id].userInfo.level[position.level]));
            long ma = g_stockData.id_info[position.id].magnification;
            m_position_info->setItem(index,3,new QTableWidgetItem(QString::number((double)position.open_price/ma,'f',len)));
            m_position_info->setItem(index,4,new QTableWidgetItem(v));
            m_position_info->setItem(index,5,new QTableWidgetItem("0"));
            m_position_info->setItem(index,6,new QTableWidgetItem(position.day_time));

            m_position_info->item(index,3)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
            m_position_info->item(index,5)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);

            if(position.dir==1){
                m_position_info->item(index,0)->setTextColor(Qt::red);
            }
            else{
                m_position_info->item(index,0)->setTextColor(QColor(0,140,35));
            }
            position.row = index++;
        }
        if(ff)
            break;
    }
}


void PositionWidget::close_position(int row, int){
    E15_AutoLock lock(&g_stockData.lock);
    QString id = m_position_info->item(row,0)->text();
    int index = m_position_info->item(row,0)->toolTip().toInt();
    Account *account = g_stockData.current_account;
    PositionInfo position = account->positions[id].at(index);

    QString tt = "策略:"+QString::number(position.strategy_id)+"平仓,合约:"+position.id+"开仓价:"+QString::number(position.open_price);
    if(QMessageBox::question(this,"平仓提示",tt,QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Cancel)==QMessageBox::Ok){
        E15_ClientMsg cmd;
        cmd.cmd = Trade_Msg_StrategeForceClose2;
        TradeTaskRequest2 tt;
        E15_String ss;
        memset(&tt,0, sizeof(tt));
        ss.Append("%s",position.id.toStdString().c_str());
        ss.Resize(32,0);
        tt.uuid.strategy = position.strategy_id;
        tt.uuid.src = position.src;
        tt.uuid.Direct =position.dir;
        tt.uuid.level = position.level;
        tt.uuid.date = position.day;
        tt.uuid.time = position.time;
        tt.uuid.seq = position.seq;
        tt.uuid.overweight = position.overtime;
        ss.Memcat((const char*)&tt,sizeof(tt));
        g_client->Request(&g_infoSeverId,&cmd,ss.c_str(), ss.Length());
    }
    else{

    }
}
void PositionWidget::update_position(int &id_count ,int &volume, long long & profit){
    int row = m_all_position_info->rowCount();
    foreach(QString id,g_stockData.current_account->account_position.keys())
    {
        AccountPosition &ap = g_stockData.current_account->account_position[id];
        id_count++;
        long ma = g_stockData.id_info[id].magnification;

        if(ap.volume_buy&&ap.buy_row>=0&&row>ap.buy_row){
            m_all_position_info->item(ap.buy_row,1)->setText(QString::number((double)ap.buy_price/ma,'f',ap.bit));
            m_all_position_info->item(ap.buy_row,2)->setText(QString::number(ap.volume_buy));
            m_all_position_info->item(ap.buy_row,3)->setText(QString::number(ap.buy_profit));
            volume+=ap.volume_buy;
            profit+=ap.buy_profit;
            if(ap.buy_profit>0)
                m_all_position_info->item(ap.buy_row,3)->setTextColor(Qt::red);
            else
                m_all_position_info->item(ap.buy_row,3)->setTextColor(QColor(0,140,35));
        }
        if(ap.volume_sell&&ap.sell_row>=0&&ap.sell_row<row){
            m_all_position_info->item(ap.sell_row,1)->setText(QString::number((double)ap.sell_price/ma,'f',ap.bit));
            m_all_position_info->item(ap.sell_row,2)->setText(QString::number(ap.volume_sell));
            m_all_position_info->item(ap.sell_row,3)->setText(QString::number(ap.sell_profit));
            if(ap.sell_profit>0)
                m_all_position_info->item(ap.sell_row,3)->setTextColor(Qt::red);
            else
                m_all_position_info->item(ap.sell_row,3)->setTextColor(QColor(0,140,35));
            volume+=ap.volume_sell;
            profit+=ap.sell_profit;

        }
    }
}

void PositionWidget::insert_position(int &id_count ,int &volume, long long & profit){
    int row = 0;
    foreach(QString id,g_stockData.current_account->account_position.keys())
    {
        if(!g_stockData.id_info.contains(id))
            continue;
        long ma = g_stockData.id_info[id].magnification;
        AccountPosition &ap = g_stockData.current_account->account_position[id];
        id_count++;
        if(ap.volume_buy){
            m_all_position_info->insertRow(row);
            m_all_position_info->setItem(row,0,new QTableWidgetItem(id));
            m_all_position_info->item(row,0)->setTextColor(Qt::red);
            m_all_position_info->item(row,0)->setToolTip("多");


            m_all_position_info->setItem(row,1,new QTableWidgetItem(QString::number((double)ap.buy_price/ma,'f',ap.bit)));
            m_all_position_info->setItem(row,2,new QTableWidgetItem(QString::number(ap.volume_buy)));
            m_all_position_info->setItem(row,3,new QTableWidgetItem(QString::number(ap.buy_profit/ma)));
            if(ap.buy_profit>0)
                m_all_position_info->item(row,3)->setTextColor(Qt::red);
            else
                m_all_position_info->item(row,3)->setTextColor(QColor(0,140,35));
            ap.buy_row = row;
            m_all_position_info->item(row,1)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
            m_all_position_info->item(row,2)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
            m_all_position_info->item(row,3)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
            row++;
            volume+=ap.volume_buy;
            profit+=ap.buy_profit/ma;
        }
        if(ap.volume_sell){
            m_all_position_info->insertRow(row);
            m_all_position_info->setItem(row,0,new QTableWidgetItem(id));
            m_all_position_info->item(row,0)->setTextColor(QColor(0,140,35));
            m_all_position_info->item(row,0)->setToolTip("空");

            m_all_position_info->setItem(row,1,new QTableWidgetItem(QString::number((double)ap.sell_price/ma,'f',ap.bit)));
            m_all_position_info->setItem(row,2,new QTableWidgetItem(QString::number(ap.volume_sell)));
            m_all_position_info->setItem(row,3,new QTableWidgetItem(QString::number(ap.sell_profit/ma)));
            if(ap.sell_profit>0)
                m_all_position_info->item(row,3)->setTextColor(Qt::red);
            else
                m_all_position_info->item(row,3)->setTextColor(QColor(0,140,35));
            ap.sell_row = row;
            m_all_position_info->item(row,1)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
            m_all_position_info->item(row,2)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
            m_all_position_info->item(row,3)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
            row++;
            volume+=ap.volume_sell;
            profit+=ap.sell_profit/ma;
        }
    }
}

void PositionWidget::update_all_position(int has_change){

    E15_AutoLock lock(&g_stockData.lock);
    if(!g_stockData.current_account)
        return;
    int volume = 0;
    int id_count = 0;
    long long profit = 0;
    int r = m_all_position_info->rowCount();
    if(has_change){//insert
        m_all_position_info->clearContents();
        m_all_position_info->setRowCount(0);
        insert_position(id_count,volume,profit);
    }
    else{
        update_position(id_count,volume,profit);
    }
    id_count_label->setText("合约个数\n"+QString::number(id_count));
    position_label->setText("持仓量\n"+QString::number(volume));
    QString ss = QString("持盈<br><font color=#ff0000>%1</font>").arg(profit);
    if(profit<0)
        ss = QString("持盈<br><font color=#007f00>%1</font>").arg(profit);
    profit_label->setText(ss);

}

void PositionWidget::update_strategy_list_slot(QStringList list)
{
    combo->clear();
    combo->addItem("所有");
    combo->addItems(list);
}
void PositionWidget::open_trade(){
    open_trade_dialog->exec();
}
