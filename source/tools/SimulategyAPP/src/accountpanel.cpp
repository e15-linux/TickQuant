#include "accountpanel.h"
#include"signals.h"
#include"stockdata.h"
#include"md_client.h"
#include<E15_thread.h>
#include <QSettings>
extern MD_Client * g_client;
extern StockData g_stockData;
extern Signals g_signals;
extern E15_Id g_infoSeverId;
AccountPanel::AccountPanel(MainWindow*main,QWidget *parent) :
    QWidget(parent)
{
    m_splitter = new QSplitter(Qt::Horizontal,this);
    m_h_layout = new QHBoxLayout(this);
    m_accout_info = new MyTableWidget(this);
    m_main = main;
    QAction*action_close3 = new QAction("帐户清仓",this);

    m_accout_info->addAction(action_close3);
    connect(action_close3,SIGNAL(triggered()),this,SLOT(close_account_position()));

    statistics_back = new QFrame(this);
    label_layout = new QHBoxLayout(statistics_back);
    statistics_label = new QLabel("统计",statistics_back);
    init_label = new QLabel("初始",statistics_back);
    legal_label = new QLabel("权益",statistics_back);
    profit_label = new QLabel("持盈",statistics_back);
    label_layout->addWidget(statistics_label);
    label_layout->addWidget(init_label);
    label_layout->addWidget(legal_label);
    label_layout->addWidget(profit_label);
    QFrame *m_frame = new QFrame(this);
    m_account_layout = new QVBoxLayout(m_frame);
    m_account_layout->addWidget(m_accout_info,9);
    m_account_layout->addWidget(statistics_back,1);


    m_position_history = new QTabWidget(this);
    historypanel = new HistoryPanel(this);
    positionWidget = new PositionWidget(this);
    m_strategy_set = new StrategySet(this);
    m_position_history->addTab(positionWidget,"持仓");
    m_position_history->addTab(m_strategy_set,"配置");
    m_position_history->addTab(historypanel,"历史记录");


//    m_h_layout->addLayout(m_account_layout,3);
//    m_h_layout->addWidget(m_position_history,7);

    m_splitter->addWidget(m_frame);
    m_splitter->addWidget(m_position_history);
    m_splitter->setStretchFactor(0,2);
    m_splitter->setStretchFactor(1,3);
    m_h_layout->addWidget(m_splitter);
    QStringList header;
    header<<"帐户"<<"初始(万)"<<"权益(万)"<<"持盈";
    initTable(m_accout_info,header);

    connect(&g_signals,SIGNAL(accounts_update(QStringList)),this,SLOT(update_account_slot(QStringList)));
    connect(&g_signals,SIGNAL(update_strategy_list(QStringList)),this,SLOT(update_strategy_list_slot(QStringList)));
    connect(m_accout_info,SIGNAL(cellClicked(int,int)),this,SLOT(changeAccount(int,int)));

    m_accout_info->viewport()->installEventFilter(this);
    ////拖放使能
    m_accout_info->setDragDropMode(QAbstractItemView::DragDrop);
    m_accout_info->setDragEnabled(true);
    m_accout_info->setAcceptDrops(true);
    m_accout_info->setSelectionBehavior(QAbstractItemView::SelectRows); //
    read_account();
}

void AccountPanel::close_account_position(){
    QString account = m_accout_info->item(m_accout_info->row,0)->text();
    QString role = m_accout_info->item(m_accout_info->row,0)->toolTip();
    QString ss;
    ss+="帐户("+account+")清仓\n";
    ss+="        帐户("+account+")清仓\n";
    ss+="\t帐户("+account+")清仓";
    QMessageBox mess(QMessageBox::Warning,"帐户("+account+")清仓",ss) ;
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
        cmd.status = 1;
        g_client->Request(&g_infoSeverId,&cmd,role.toStdString().c_str(),role.length());
    }
}

bool AccountPanel::eventFilter(QObject *obj, QEvent *eve){
    if(obj == m_accout_info->viewport())
    {
        if(eve->type() == QEvent::Drop) {
            const QMimeData *mime = ((QDropEvent*)eve)->mimeData();
            QByteArray encodedata = mime->data("application/x-qabstractitemmodeldatalist");
            if (encodedata.isEmpty()) {
                return false;
            }
            QDataStream stream(&encodedata, QIODevice::ReadOnly);
            while (!stream.atEnd()) {
                int row, col;
                QMap<int, QVariant> roleDataMap; ///拖的row和col
                stream >> row >> col >> roleDataMap;
                QTableWidgetItem* pDropItem = m_accout_info->itemAt(((QDropEvent*)eve)->pos());
                if(!pDropItem) {
                    return true;
                }
                int rr = pDropItem->row() ;//放的row
                if(pDropItem->row() == row)
                {
                    return true;//同一行不做处理
                } ///自己的实现TODO:
                swap(rr,row);
                return true; //不要交给系统处理，否则他会给你新增一行
            }
        }
        else {
            return QWidget::eventFilter(obj,eve);
        }
    }
    return QWidget::eventFilter(obj,eve);
}

void AccountPanel::update_strategy_list_slot(QStringList list)
{
    positionWidget->update_strategy_list_slot(list);
    m_strategy_set->init_strategy_list(list);
}


void AccountPanel::initTable(QTableWidget*table,QStringList header){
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


void AccountPanel::changeAccount(int row, int){
    E15_AutoLock lock(&g_stockData.lock);
    QString role = m_accout_info->item(row,0)->toolTip();
    E15_ClientMsg cmd;
    g_stockData.current_account = &g_stockData.accounts[role];
    cmd.cmd = Stock_Msg_AccountChange;
    g_client->Request(&g_infoSeverId,&cmd,role.toStdString().c_str(), role.toStdString().length());//进入帐户

    cmd.cmd = Trade_Msg_StrategeGetTradeInfo;
    g_client->Request(&g_infoSeverId,&cmd,nullptr, 0);//申请帐户持仓信息

    cmd.cmd = Trade_Msg_GetHistoryTrade;
    cmd.status = QDateTime::currentDateTime().toString("yyyyMMdd").toInt();
    g_client->Request(&g_infoSeverId,&cmd,nullptr, 0);//申请历史交易

    m_main->setWindowTitle(m_accout_info->item(row,0)->text());
}

void AccountPanel::swap(int row1,int row2){
    //获取要交换的数据
    E15_AutoLock lock(&g_stockData.lock);
    Account *account1 = nullptr;
    Account *account2 = nullptr;
    for(QString name:g_stockData.accounts.keys()){
        Account *account = &g_stockData.accounts[name];
        if(account->row==row1&&!account1){
            account1 = account;
            g_stockData.account_row[name] = row2;
            account1->row = row2;
            continue;
        }
        if(account->row==row2&&!account2){
            account2 = account;
            account2->row = row1;
            g_stockData.account_row[name] = row1;
            continue;
        }
    }
    update_item(account1);
    update_item(account2);
    write_account();
}
void AccountPanel::update_item(Account *account2){
    m_accout_info->item(account2->row,0)->setText(account2->name);
    m_accout_info->item(account2->row,0)->setToolTip(account2->role);
    m_accout_info->item(account2->row,1)->setText(QString::number(account2->m0/10000,'f',2));
    m_accout_info->item(account2->row,2)->setText(QString::number(account2->m1/10000,'f',2));
    m_accout_info->item(account2->row,3)->setText(QString::number(account2->m2));
    m_accout_info->item(account2->row,1)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
    m_accout_info->item(account2->row,2)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
    m_accout_info->item(account2->row,3)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
    if(account2->m2>0)
        m_accout_info->item(account2->row,3)->setTextColor(Qt::red);
    else
        m_accout_info->item(account2->row,3)->setTextColor(QColor(0,140,35));
    if(account2->m1>account2->m0)
        m_accout_info->item(account2->row,2)->setTextColor(Qt::red);
    else
        m_accout_info->item(account2->row,2)->setTextColor(QColor(0,140,35));
}

void AccountPanel::update_account_slot(QStringList list){
    E15_AutoLock lock(&g_stockData.lock);
    if(m_accout_info->rowCount()==0)
        m_accout_info->setRowCount(g_stockData.accounts.size());
    for(QString name:list){
        Account *account = &g_stockData.accounts[name];
        if(account->row !=-1){//更新
            if(!account->status){
                QFont font;
                font.setStrikeOut(true);
                m_accout_info->item(account->row,0)->setFont(font);
            }
            else{
                QFont font;
                m_accout_info->item(account->row,0)->setFont(font);
            }
            m_accout_info->item(account->row,2)->setText(QString::number(account->m1/10000,'f',2));
            m_accout_info->item(account->row,3)->setText(QString::number(account->m2,'f',0));
        }
        else{//添加
            account->row = g_stockData.account_row[name];
            m_accout_info->setItem(account->row,0,new QTableWidgetItem(account->name));
            if(!account->status){
                QFont font;
                font.setStrikeOut(true);
                m_accout_info->item(account->row,0)->setFont(font);
            }
            else{
//                m_accout_info->item(account->row,0)->font().setStrikeOut(true);
            }
            m_accout_info->item(account->row,0)->setToolTip(name);
            m_accout_info->setItem(account->row,1,new QTableWidgetItem(QString::number(account->m0/10000,'f',2)));
            m_accout_info->setItem(account->row,2,new QTableWidgetItem(QString::number(account->m1/10000,'f',2)));
            m_accout_info->setItem(account->row,3,new QTableWidgetItem(QString::number(account->m2)));
            m_accout_info->item(account->row,1)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
            m_accout_info->item(account->row,2)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
            m_accout_info->item(account->row,3)->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
        }
        if(account->m2>0)
            m_accout_info->item(account->row,3)->setTextColor(Qt::red);
        else
            m_accout_info->item(account->row,3)->setTextColor(QColor(0,140,35));
        if(account->m1>account->m0)
            m_accout_info->item(account->row,2)->setTextColor(Qt::red);
        else
            m_accout_info->item(account->row,2)->setTextColor(QColor(0,140,35));
    }
    update_label();
}

void AccountPanel::write_account(){
    QSettings settings("seat.ini",QSettings::IniFormat);
    settings.beginWriteArray("seat");
    for (QString name: g_stockData.account_row.keys()) {
        settings.setArrayIndex(g_stockData.account_row[name]);
        settings.setValue("row", g_stockData.account_row[name]);
        settings.setValue("name",name);
    }
    settings.endArray();
    settings.sync();

}

void AccountPanel::update_label(){
    QString tt= windowTitle();
    if(m_main->windowTitle()=="MainWindow")
        changeAccount(0,0);
    double m0 = 0,m2 = 0;
    double m1  = 0;
    E15_AutoLock lock(&g_stockData.lock);
    foreach (QString name, g_stockData.accounts.keys()) {
        Account *account = &g_stockData.accounts[name];
        m0+=account->m0;
        m1+=account->m1;
        m2+=account->m2;
    }
    init_label->setText("初始(万)\n"+QString::number(m0/10000));

    if(m1>m0){
        QString ss = QString("权益(万)<br><font color=#ff0000>%1</font>").arg(QString::number(m1/10000,'f',2));
        legal_label->setText(ss);
    }
    else{
        QString ss = QString("权益(万)<br><font color=#007f23>%1</font>").arg(QString::number(m1/10000,'f',2));
        legal_label->setText(ss);
    }
    if(m2>0){
        QString ss = QString("浮盈<br><font color=#ff0000>%1</font>").arg(QString::number(m2,'f',0));
        profit_label->setText(ss);
    }
    else{
        QString ss = QString("浮盈<br><font color=#007f23>%1</font>").arg(QString::number(m2,'f',0));
        profit_label->setText(ss);
    }
}
void AccountPanel::read_account(){
    QSettings settings("seat.ini",QSettings::IniFormat);
    int c = settings.beginReadArray("seat");
    for(int i = 0;i<c;i++){
        settings.setArrayIndex(i);
        QString name = settings.value("name").toString();
        int row = settings.value("row").toInt();
        g_stockData.account_row.insert(name,row);
    }
    settings.endArray();
}
