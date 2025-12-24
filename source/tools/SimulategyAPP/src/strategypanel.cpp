#include<E15_string.h>
#include "strategypanel.h"
#include"signals.h"
#include "md_client.h"
#include<QMessageBox>
#include<QJsonDocument>
#include<QJsonObject>
#include<QJsonArray>
#include<QDebug>
#include <E15_client.h>
#include<stock_msg.h>
#include <E15_debug.h>
extern Signals g_signals;
extern StockData g_stockData;
extern E15_Id g_infoSeverId;
extern MD_Client * g_client;
StrategyPanel::StrategyPanel(QWidget *parent) :
    QWidget(parent)
{
    m_v_layout = new QVBoxLayout(this);
    m_strategy_list = new MyTableWidget(this);
    QFrame*frame = new QFrame(this);
    m_v_layout_sp = new QVBoxLayout(frame);
    strategy_label = new QLabel(frame);
    m_position = new MYTreeWidget(this);
    search = new MySearchWidget(frame);
    m_v_layout_th = new QVBoxLayout();
    m_history = new QTableWidget(this);
    date = new QDateEdit(this);
    next = new QPushButton("下一天",this);
    m_h_layout_time = new QHBoxLayout();
    pre = new QPushButton("前一天",this);
    m_h_layout_time->addWidget(pre);
    m_h_layout_time->addWidget(date);
    m_h_layout_time->addWidget(next);
    m_v_layout_th->addLayout(m_h_layout_time);
    m_v_layout_th->addWidget(m_history);

    //    m_h_layout_hp = new QHBoxLayout();
    m_v_layout_sp->addWidget(search);
    m_v_layout_sp->addWidget(strategy_label);
    m_v_layout_sp->addWidget(m_position);
    //    m_h_layout_hp->addLayout(m_v_layout_sp);
    //    m_h_layout_hp->addLayout(m_v_layout_th);

    m_splitter = new QSplitter(Qt::Vertical,this);
    m_splitter->addWidget(m_strategy_list);
    m_splitter->addWidget(frame);
    m_v_layout->addWidget(m_splitter);


    QStringList header;
    header<<"id"<<"名称"<<"状态"<<"级别"<<"描述";
    initTable(m_strategy_list,header);
    header.clear();
    header<<"合约"<<"多头"<<"多仓浮盈"<<"空头"<<"空头浮盈";
    initTree(m_position,header);
    QAction*action_open = new QAction("补仓",this);
    QAction*action_close = new QAction("帐户平仓",this);
    QAction*action_close2 = new QAction("策略平仓",this);
    m_position->addAction(action_open);
    m_position->addAction(action_close);
    m_position->addAction(action_close2);

    QAction*action_close3 = new QAction("策略清仓",this);
    m_strategy_list->addAction(action_close3);
    m_position->header()->setSectionsClickable(true);

    header.clear();
    header<<"合约"<<"级别"<<"开仓价"<<"平仓价"<<"盈亏"<<"开仓时间"<<"平仓时间";
    initTable(m_history,header);


    date->setCalendarPopup(true);
    date->setDateTime(QDateTime::currentDateTime());

    connect(&g_signals,SIGNAL(insert_strategy_position(StrategyWidget*,PositionInfo&)),this,SLOT(insert_strategy_position(StrategyWidget*,PositionInfo&)));
    connect(&g_signals,SIGNAL(delete_strategy_position(QTreeWidgetItem*,QTreeWidgetItem*)),this,SLOT(delete_strategy_position(QTreeWidgetItem*,QTreeWidgetItem*)));

    connect(&g_signals,SIGNAL(show_all_strategy_info()),this,SLOT(show_strategy_info()));
    connect(&g_signals,SIGNAL(update_strategy_positions()),this,SLOT(show_strategy_position()));
    connect(&g_signals,SIGNAL(update_strategy_profit(QString)),this,SLOT(update_strategy_profit(QString)));
    connect(date,SIGNAL(dateChanged(QDate)),this,SLOT(date_change(QDate)));
    connect(pre,SIGNAL(clicked()),this,SLOT(on_pre()));
    connect(next,SIGNAL(clicked()),this,SLOT(on_next()));
    connect(action_open,SIGNAL(triggered()),this,SLOT(open()));
    connect(action_close,SIGNAL(triggered()),this,SLOT(close()));
    connect(action_close2,SIGNAL(triggered()),this,SLOT(close2()));
    connect(action_close3,SIGNAL(triggered()),this,SLOT(close_strategy_position()));

    connect(m_strategy_list,SIGNAL(cellClicked(int,int)),this,SLOT(change_strategy(int,int)));
    connect(search,SIGNAL(textChanged(QString)),this,SLOT(search_slot(QString)));

    connect(m_position->header(),SIGNAL(sectionClicked(int)),this,SLOT(expand_strategy_info(int)));

    m_history->hide();
    date->hide();
    pre->hide();
    next->hide();
    isExpanding = 1;
    //    player = new QMediaPlayer;
    //    player->setMedia(QUrl::fromLocalFile("E:\\CloudMusic\\林沁简介 - 太阳的后裔 MIX.mp3"));
    m_position->setRootIsDecorated(true);
}
void StrategyPanel::expand_strategy_info(int ){
    if(isExpanding){
        isExpanding = 0;
        m_position->collapseAll();
    }
    else{
        isExpanding = 1;
        m_position->expandAll();
    }
}
void StrategyPanel::initTree(QTreeWidget* tree,QStringList header){
    tree->setItemsExpandable(true);
    tree->setColumnCount(header.size());
    tree->setHeaderLabels(header); //设置头的标题
    //    tree->header()->setSectionResizeMode(QHeaderView::ResizeToContents );
    //    tree->header()->setStretchLastSection(true);
    //    tree->setItemsExpandable(true);
    tree->expandAll();
}

void StrategyPanel::close_strategy_position(){
    QString strategy_id = m_strategy_list->item(m_strategy_list->row,0)->text();
    QString ss;
    ss+="策略("+strategy_id+")清仓\n";
    ss+="        策略("+strategy_id+")清仓\n";
    ss+="\t策略("+strategy_id+")清仓\n";
    QMessageBox mess(QMessageBox::Warning,"策略("+strategy_id+")清仓\n",ss) ;
    QPushButton *cancel = new QPushButton("取消");
    QPushButton *ok = new QPushButton("确定");
    mess.addButton(cancel,QMessageBox::DestructiveRole);
    mess.addButton(ok,QMessageBox::HelpRole);
    mess.setDefaultButton(cancel);
    mess.setStyleSheet("color:#FF0000;");
    ok->setStyleSheet("color:#000000;");
    cancel->setStyleSheet("color:#000000;");
    mess.exec();
    if(mess.clickedButton()==ok){
        E15_ClientMsg cmd;
        cmd.cmd = Trade_Msg_ClearPosition;
        cmd.status = 2;
        QString role = g_stockData.all_strategys[strategy_id.toInt()].station;
        g_client->Request(&g_infoSeverId,&cmd,role.toStdString().c_str(),role.length());
    }
}
void StrategyPanel::change_strategy(int row,int){
    strategy_label->setText(m_strategy_list->item(row,1)->text()+"策略");
    cur_strategy_id = m_strategy_list->item(row,0)->text().toInt();
    g_stockData.current_strategy_id = cur_strategy_id;
    QString station = m_strategy_list->item(row,0)->toolTip();
    E15_ClientMsg cmd;
    cmd.cmd = Stock_Msg_StrategyChange;
    g_client->Request(&g_infoSeverId,&cmd,station.toStdString().c_str(),station.size());
}

void StrategyPanel::open(){
    if(m_position->id.isEmpty()){
        int row = m_position->row;
        E15_ClientMsg cmd;
        QString id = m_position->topLevelItem(row)->text(0);
        int child_row = m_position->child_row;
        E15_String ss;
        ss.Strcpy(id.toStdString().c_str());
        ss.Resize(32,0);
        QList<PositionInfo> list = g_stockData.all_strategy_position[cur_strategy_id].positions[id].pos_list;
        for(PositionInfo item:list){
            if(item.child_row==child_row){
                cmd.receiver.h = item.resid[0];
                cmd.receiver.l = item.resid[1];
                ss.Append("{\"uuid\":[%u,%u,%u,%u,%u,%u,%d,%u]}",
                          item.src,item.strategy_id,item.day,item.time,item.level,item.seq,item.dir,item.overtime );
                break;
            }
        }
        const char * reqstr = ss.c_str();
        QString s = reqstr+32;
        if(QMessageBox::warning(this,"策略补仓",id+":"+s,"取消","确定",nullptr )==1){
            cmd.cmd = Trade_Msg_StrategyPosReopen;
            g_client->Request(&g_infoSeverId,&cmd,ss.c_str(),ss.Length());
            qDebug()<<ss.c_str();
        }
    }

    else{
        E15_ClientMsg cmd;
        cmd.cmd = Trade_Msg_StrategyPosReopen;
        QList<PositionInfo> list =g_stockData.all_strategy_position[cur_strategy_id].positions[m_position->id].pos_list;
        if(QMessageBox::warning(this,"策略补仓",m_position->id+"所有仓位","取消","确定",nullptr )==1){
            for(PositionInfo item:list){
                E15_String ss;
                cmd.receiver.h = item.resid[0];
                cmd.receiver.l = item.resid[1];
                ss.Strcpy(m_position->id.toStdString().c_str());
                ss.Resize(32,0);
                ss.Append("{\"uuid\":[%u,%d,%u,%u,%u,%u,%d,%u]}",
                          item.src,item.strategy_id,item.day,item.time,item.level,item.seq,item.dir,item.overtime );
                g_client->Request(&g_infoSeverId,&cmd,ss.c_str(),ss.Length());
            }
        }
    }
}

void StrategyPanel::close(){
    if(m_position->id.isEmpty()){
        int row = m_position->row;
        int child_row = m_position->child_row;
        QString id = m_position->topLevelItem(row)->text(0);
        E15_String ss;
        QList<PositionInfo> list = g_stockData.all_strategy_position[cur_strategy_id].positions[id].pos_list;
        for(PositionInfo item:list){
            if(item.child_row==child_row){
                ss.Strcpy(id.toStdString().c_str());
                ss.Resize(32,0);
                ss.Append("{\"uuid\":[%u,%d,%u,%u,%u,%u,%d,%u]}",
                          item.src,item.strategy_id,item.day,item.time,item.level,item.seq,item.dir,item.overtime );
                break;
            }
        }
        const char * reqstr = ss.c_str();
        QString s = reqstr+32;
        if(QMessageBox::warning(this,"close",id+":"+s,"取消","确定",nullptr )==1){
            E15_ClientMsg cmd;
            cmd.cmd = Trade_Msg_StrategyPosClose;
            E15_Debug::Printf(0,"发出平仓 %s %s \n",reqstr,reqstr + 32 );
            g_client->Request(&g_infoSeverId,&cmd,reqstr,ss.Length());
        }
    }
    else{
        E15_ClientMsg cmd;
        cmd.cmd = Trade_Msg_StrategyPosClose;
        QList<PositionInfo> list =g_stockData.all_strategy_position[cur_strategy_id].positions[m_position->id].pos_list;
        if(QMessageBox::warning(this,"close",m_position->id+"所有仓位","取消","确定",nullptr )==1){
            for(PositionInfo item:list){
                E15_String ss;
                ss.Strcpy(m_position->id.toStdString().c_str());
                ss.Resize(32,0);
                ss.Append("{\"uuid\":[%u,%d,%u,%u,%u,%u,%d,%u]}",
                          item.src,item.strategy_id,item.day,item.time,item.level,item.seq,item.dir,item.overtime );
                g_client->Request(&g_infoSeverId,&cmd,ss.c_str(),ss.Length());
            }
        }
    }
}
void StrategyPanel::close2(){
    if(m_position->id.isEmpty()){
        int row = m_position->row;
        E15_String ss;
        E15_ClientMsg cmd;
        int child_row = m_position->child_row;
        QString id = m_position->topLevelItem(row)->text(0);
        QList<PositionInfo> list = g_stockData.all_strategy_position[cur_strategy_id].positions[id].pos_list;
        for(PositionInfo item:list){
            if(item.child_row==child_row){
                ss.Strcpy(id.toStdString().c_str());
                ss.Resize(32,0);
                ss.Append("{\"uuid\":[%u,%d,%u,%u,%u,%u,%d,%u]}",
                          item.src,item.strategy_id,item.day,item.time,item.level,item.seq,item.dir,item.overtime);
                cmd.receiver.h = item.resid[0];
                cmd.receiver.l = item.resid[1];
                break;
            }
        }
        const char * reqstr = ss.c_str();
        QString s = reqstr+32;
        if(QMessageBox::warning(this,"策略平仓",id+":"+s,"取消","确定",nullptr )==1){
            cmd.cmd = Trade_Msg_StrategyPosClose;
            E15_Debug::Printf(0,"发出策略平仓 %s %s \n",reqstr,reqstr + 32 );
            g_client->Request(&g_infoSeverId,&cmd,reqstr,ss.Length());
        }
    }

    else{
        E15_ClientMsg cmd;
        cmd.cmd = Trade_Msg_StrategyPosClose;
        QList<PositionInfo> list =g_stockData.all_strategy_position[cur_strategy_id].positions[m_position->id].pos_list;
        if(QMessageBox::warning(this,"策略平仓",m_position->id+"所有仓位","取消","确定",nullptr )==1){
            for(PositionInfo item:list){
                E15_String ss;
                cmd.receiver.h = item.resid[0];
                cmd.receiver.l = item.resid[1];
                ss.Strcpy(m_position->id.toStdString().c_str());
                ss.Resize(32,0);
                ss.Append("{\"uuid\":[%u,%d,%u,%u,%u,%u,%d,%u]}",
                          item.src,item.strategy_id,item.day,item.time,item.level,item.seq,item.dir,item.overtime );
                g_client->Request(&g_infoSeverId,&cmd,ss.c_str(),ss.Length());
            }
        }
    }





}

void StrategyPanel::initTable(QTableWidget*table,QStringList header){
    table->setEditTriggers(QAbstractItemView::NoEditTriggers); //不可编辑
    table->setSelectionMode ( QAbstractItemView::SingleSelection);//  设置选择模式，选择单行
    table->setSelectionBehavior ( QAbstractItemView::SelectRows);  //设置选择行为，以行为单位
    //    table->verticalHeader()->setVisible(false);// 隐藏列表头
    table->horizontalScrollBar()->setEnabled(true);
    table->setColumnCount(header.size());    //设置列数
    table->setHorizontalHeaderLabels(header);//设置表头
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionsClickable(false); //设置表头不可点击
}
void StrategyPanel::search_slot(QString ss){
    for(int index = 0;index<m_position->topLevelItemCount();index++){
        QString id = m_position->topLevelItem(index)->text(0);
        if(id.contains(ss,Qt::CaseInsensitive)){
            m_position->topLevelItem(index)->setHidden(false);
        }
        else{
            m_position->topLevelItem(index)->setHidden(true);
        }
    }
}
void StrategyPanel::show_strategy_info(){
    m_strategy_list->clearContents();
    m_strategy_list->setRowCount(0);
    int row = 0;
    QStringList cc;
    cc<<"关闭"<<"所有"<<"主"<<"主次"<<"主次连"<<"所有";
    foreach (int var, g_stockData.all_strategys.keys()) {
        StrategyUserInfo &user_info = g_stockData.all_strategys[var];
        m_strategy_list->insertRow(row);
        m_strategy_list->setItem(row,0,new QTableWidgetItem(QString::number(var)));
        m_strategy_list->item(row,0)->setToolTip((user_info.station));
        m_strategy_list->setItem(row,1,new QTableWidgetItem(user_info.name));
        m_strategy_list->setItem(row,3,new QTableWidgetItem(user_info.level_str));
        m_strategy_list->setItem(row,4,new QTableWidgetItem(user_info.desc));
        QComboBox *combox_1 = new QComboBox(); // 下拉选择框控件
        combox_1->addItems(cc);
        m_strategy_list->setCellWidget(row,2,combox_1);

        row++;
    }
    change_strategy(0,0);
}


void StrategyPanel::on_pre()
{
    QDate dd = date->date().addDays(-1);
    date->setDate(dd);
}

void StrategyPanel::on_next()
{
    QDate dd = date->date().addDays(1);
    date->setDate(dd);
}

void StrategyPanel::date_change(QDate date)
{
    //    E15_ClientMsg cmd;
    //    cmd.cmd = Trade_Msg_GetHistoryTrade;
    //    cmd.status = date.toString("yyyyMMdd").toInt();
    //    g_client->Request(&g_infoSeverId,&cmd,nullptr, 0);//申请历史交易
}


void StrategyPanel::show_strategy_position(){
    E15_AutoLock lock(&g_stockData.lock);
    m_position->clear();
    m_position->setColumnWidth(3, 220);  //设置列宽
    QStringList ll;
    QStringList child_str;
    int row = 0;
    int child_row = 0;
    int buy_count = 0,sell_count = 0,sell_profit = 0,buy_profit = 0;
    StrategyPosition &pos = g_stockData.all_strategy_position[cur_strategy_id];
    foreach(QString id,pos.positions.keys()){
        if(!g_stockData.id_info.contains(id))
            continue;
        ll.clear();
        buy_count = 0;
        sell_count = 0;
        sell_profit = 0;
        buy_profit = 0;
        ll<<id<<""<<""<<""<<""<<"";
        child_row = 0;
        QTreeWidgetItem *item = new QTreeWidgetItem(m_position,ll);
        StrategyWidget &strategyWidget = pos.positions[id];
        int len =  g_stockData.id_info[id].bit;
        strategyWidget.top = item;
        QList<PositionInfo> &pos_list = strategyWidget.pos_list;
        for(PositionInfo &pp:pos_list){
            child_str.clear();
            long ma = g_stockData.id_info[id].magnification;

            child_str<<pp.level_str<<QString::number((double)pp.open_price/ma,'f',len)<<QString::number(0)<<pp.day_time<<QString::number(pp.overtime);
            QTreeWidgetItem *child_item = new QTreeWidgetItem(item,child_str);
            pp.child = child_item;
            child_item->setToolTip(0,QString::number(row));
            child_item->setToolTip(1,QString::number(child_row));
            child_item->setTextAlignment(0,Qt::AlignRight);
            child_item->setTextAlignment(2,Qt::AlignRight);
            child_item->setTextAlignment(1,Qt::AlignRight);
            child_item->setTextAlignment(3,Qt::AlignRight);
            child_item->setTextAlignment(4,Qt::AlignRight);

            item->addChild(child_item);
            if(pp.dir>0){
                child_item->setForeground(0,QBrush(QColor(255,0,0)));
                buy_count++;
            }
            else{
                child_item->setForeground(0,QBrush(QColor(0,140,35)));
                sell_count++;
            }
            pp.row = row;
            pp.child_row = child_row++;
        }
        if(buy_count==0){
            item->setText(1,"--");
            item->setText(2,"--");
        }
        else{
            item->setText(1,QString::number(buy_count));
            item->setText(2,QString::number(buy_profit));
        }


        if(sell_count==0){
            item->setText(3,"--");
            item->setText(4,"--");
        }
        else{
            item->setText(3,QString::number(sell_count));
            item->setText(4,QString::number(sell_profit));
        }

        item->setTextAlignment(2,Qt::AlignRight);
        item->setTextAlignment(1,Qt::AlignRight);
        item->setTextAlignment(3,Qt::AlignRight);
        item->setTextAlignment(4,Qt::AlignRight);
        row++;
    }
    m_position->expandAll();
    set_top_background_color(0,0);

}
void StrategyPanel::update_strategy_profit(QString data){
    E15_AutoLock lock(&g_stockData.lock);
    QJsonParseError e;
    int sell_profit = 0,buy_profit = 0,buy_count = 0,sell_count = 0;

    QJsonDocument document = QJsonDocument::fromJson(data.toStdString().c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isObject()){
            QJsonObject object = document.object();
            int strategy_id = g_stockData.current_strategy_id;
            QJsonArray array = object.value("depth").toArray();
            for(int index = 0;index<array.size();index++){
                QJsonObject pos_item = array.at(index).toObject();
                QString id = pos_item.keys().at(0);
                if(!g_stockData.id_info.contains(id))
                    continue;
                long long price = pos_item.value(id).toVariant().toLongLong();
                g_stockData.id_info[id].price = price;
                StrategyPosition &positions = g_stockData.all_strategy_position[strategy_id];
                StrategyWidget &strategyWidget = positions.positions[id];
                auto &list = strategyWidget.pos_list;
                sell_profit = 0;buy_profit = 0;
                buy_count = 0;sell_count = 0;
                for(PositionInfo &position :list){
                    if(!position.child)
                        continue;
                    if(price==0){
                        position.child->setText(2,"--");
                        continue;
                    }
                    long ma = g_stockData.id_info[id].magnification;
                    position.profit = ((long)price - position.open_price )*position.dir*position.volume*position.mul/ma;
                    position.child->setText(2,QString::number(position.profit));
                    if(position.dir>0){
                        buy_profit+=position.profit;
                        buy_count+=position.volume;
                    }
                    else{
                        sell_profit+=position.profit;
                        sell_count+=position.volume;
                    }
                    if(position.profit>0){
                        position.child->setForeground(2,Qt::red);
                    }
                    else{
                        position.child->setForeground(2,QColor(0,140,35));
                    }
                }
                QTreeWidgetItem *top = strategyWidget.top;
                if(!top)
                    continue;
                if(buy_count==0){
                    top->setText(2,"--");
                }
                else{
                    top->setText(2,QString::number(buy_profit));
                }
                if(sell_count==0){
                    top->setText(4,"--");
                }
                else{
                    top->setText(4,QString::number(sell_profit));
                }

                if(buy_profit>0)
                    top->setForeground(2,Qt::red);
                else
                    top->setForeground(2,QColor(0,140,35));
                if(sell_profit>0)
                    top->setForeground(4,Qt::red);
                else
                    top->setForeground(4,QColor(0,140,35));
            }
        }
    }
}
void StrategyPanel::insert_strategy_position(StrategyWidget* strategyWidget,PositionInfo& position){
    E15_AutoLock lock(&g_stockData.lock);
    int buy_count = 0,sell_count = 0,sell_profit = 0,buy_profit = 0;
    long price = g_stockData.id_info[position.id].price;
    if(!strategyWidget->top){
        QStringList ll;
        ll<<position.id<<""<<""<<""<<""<<"";
        position.row = m_position->topLevelItemCount();
        QTreeWidgetItem *item = new QTreeWidgetItem(m_position,ll);
        strategyWidget->top = item;
        item->setTextAlignment(2,Qt::AlignRight);
        item->setTextAlignment(1,Qt::AlignRight);
        item->setTextAlignment(3,Qt::AlignRight);
        item->setTextAlignment(4,Qt::AlignRight);
        m_position->addTopLevelItem(item);
    }
   position.row = m_position->indexOfTopLevelItem(strategyWidget->top);

    QStringList child_str;
    int len =  g_stockData.id_info[position.id].bit;
    long ma = g_stockData.id_info[position.id].magnification;

    child_str<<position.level_str<<QString::number((double)position.open_price/ma,'f',len)<<QString::number(0)<<position.day_time<<QString::number(position.overtime);
    int child_row =strategyWidget->top->childCount();
    QTreeWidgetItem *child = new QTreeWidgetItem(strategyWidget->top,child_str);
    if(position.dir>0)
        child->setTextColor(0,Qt::red);
    else
        child->setTextColor(0,QColor(0,140,35));
    child->setTextAlignment(0,Qt::AlignRight);
    child->setTextAlignment(2,Qt::AlignRight);
    child->setTextAlignment(1,Qt::AlignRight);
    child->setTextAlignment(3,Qt::AlignRight);
    child->setTextAlignment(4,Qt::AlignRight);
    strategyWidget->top->addChild(child);
    child->setToolTip(0,QString::number(position.row));
    child->setToolTip(1,QString::number(child_row));
    position.child = child;
    position.child_row = child_row;
    position.profit = (price - position.open_price )*position.dir*position.volume*position.mul/ma;
    strategyWidget->pos_list.append(position);

    child->setText(2,QString::number( position.profit));
    if( position.profit>0)
    {
        child->setTextColor(2,Qt::red);
    }
    else{
        child->setTextColor(2,QColor(0,140,35));
    }
    if(position.dir>0){
        child->setForeground(0,QBrush(QColor(255,0,0)));
    }
    else{
        child->setForeground(0,QBrush(QColor(0,140,35)));
    }

    for(PositionInfo &pp:strategyWidget->pos_list){
        if( pp.profit>0){
            buy_profit+= pp.profit;
        }
        else{
            sell_profit+= pp.profit;
        }
        if(pp.dir>0){
            buy_count++;
        }
        else{
            sell_count++;
        }
    }
    if(buy_count==0){
        strategyWidget->top->setText(1,"--");
        strategyWidget->top->setText(2,"--");
    }
    else{
        strategyWidget->top->setText(1,QString::number(buy_count));
        strategyWidget->top->setText(2,QString::number(buy_profit));
    }


    if(sell_count==0){
        strategyWidget->top->setText(3,"--");
        strategyWidget->top->setText(4,"--");
    }
    else{
        strategyWidget->top->setText(3,QString::number(sell_count));
        strategyWidget->top->setText(4,QString::number(sell_profit));
    }
}

void StrategyPanel::delete_strategy_position(QTreeWidgetItem*top,QTreeWidgetItem*child){
    E15_AutoLock lock(&g_stockData.lock);
    StrategyPosition &pos = g_stockData.all_strategy_position[cur_strategy_id];
    int row = child->toolTip(0).toInt(),child_row = child->toolTip(0).toInt();
    top->removeChild(child);
    if(top->childCount()==0){
        m_position->takeTopLevelItem(row);
        foreach(QString id,pos.positions.keys()){
            QList<PositionInfo> &item = pos.positions[id].pos_list;
            for(PositionInfo &position:item){
                if(position.row>row){
                    position.row--;
                    position.child->setToolTip(0,QString::number(position.row));
                }
            }
        }
    }
    else{
        QString id = top->text(0);
        int buy_count = 0,sell_count = 0,sell_profit = 0,buy_profit = 0;
        QList<PositionInfo>& pos_list = pos.positions[id].pos_list;
        for(PositionInfo &position:pos_list){
            if(position.child_row>=child_row){
                position.child_row --;
                position.child->setToolTip(1,QString::number(position.child_row));
            }
            if(position.dir>0){
                buy_count += position.volume;
                buy_profit = position.profit;
            }
            else{
                sell_count +=position.volume;
                sell_profit+=position.profit;
            }
        }
        if(buy_count==0){
            top->setText(1,"--");
            top->setText(2,"--");
        }
        else{
            top->setText(1,QString::number(buy_count));
            top->setText(2,QString::number(buy_profit));
        }


        if(sell_count==0){
            top->setText(3,"--");
            top->setText(4,"--");
        }
        else{
            top->setText(3,QString::number(sell_count));
            top->setText(4,QString::number(sell_profit));
        }
        if(buy_profit>0)
            top->setForeground(2,Qt::red);
        else
            top->setForeground(2,QColor(0,140,35));
        if(sell_profit>0)
            top->setForeground(4,Qt::red);
        else
            top->setForeground(4,QColor(0,140,35));
    }
}

void StrategyPanel::set_top_background_color(QTreeWidgetItem* item,int row){
    QColor c2(192,211,235);
    QColor c1(130,211,235);
    int colume = m_position->columnCount();
    for(int index = 0;index<m_position->topLevelItemCount();index++){
        for(int c = 0;c<colume;c++){
            if(index%2==0)
                m_position->topLevelItem(index)->setBackground(c,c1);
            else
                m_position->topLevelItem(index)->setBackground(c,c2);
        }
    }
}
