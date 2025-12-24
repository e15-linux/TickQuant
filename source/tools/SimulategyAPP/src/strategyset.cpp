#include "strategyset.h"
#include"signals.h"
#include"md_client.h"
extern MD_Client * g_client;
extern StockData g_stockData;
extern Signals g_signals;
extern E15_Id g_infoSeverId;

StrategySet::StrategySet(QWidget *parent) : QWidget(parent)
{
    m_strategy_set = new QTreeWidget(this);
    m_all_id_tab = new QTabWidget(this);
    layout_title2 = new QHBoxLayout();
    m_v_layout2 = new QVBoxLayout(this);
    strategy_list = new QComboBox(this);

    mul = new QCheckBox("多",this);
    mul->setEnabled(false);
    empty = new QCheckBox("空",this);
    empty->setEnabled(false);
    add = new QCheckBox("加",this);
    add->setEnabled(false);

    layout_title2->addWidget(strategy_list);
    layout_title2->addWidget(mul);
    layout_title2->addWidget(empty);
    layout_title2->addWidget(add);

    layout_sace_cancel = new QHBoxLayout();
    save = new QPushButton("Save",this);
    cacel = new QPushButton("Cancel",this);
    layout_sace_cancel->addWidget(save);
    layout_sace_cancel->addWidget(cacel);

    m_v_layout2->addLayout(layout_title2);
    m_v_layout2->addWidget(m_strategy_set);
    m_v_layout2->addLayout(layout_sace_cancel);
    m_v_layout2->addWidget(m_all_id_tab);


    addSetDialog = new AddIdSetDialog(this);

    connect(empty,SIGNAL(clicked()),this,SLOT(set_strategy_switch()));
    connect(mul,SIGNAL(clicked()),this,SLOT(set_strategy_switch()));
    connect(add,SIGNAL(clicked()),this,SLOT(set_strategy_switch()));
    connect(&g_signals,SIGNAL(update_strategy_set(int)),this,SLOT(update_strategy_set_slot(int)));
    connect(&g_signals,SIGNAL(recv_att_id()),this,SLOT(init_id_att()));

    QStringList header;
    header<<"合约"<<"名称"<<"多"<<"空"<<"加仓";
    initTree(m_strategy_set,header);
    m_strategy_set->header()->setSectionsClickable(true);

    connect(strategy_list,SIGNAL(currentIndexChanged(QString)),this,SLOT(change_strategy(QString)));
    connect(save,SIGNAL(clicked()),this,SLOT(save_edit()));
    connect(cacel,SIGNAL(clicked()),this,SLOT(cancel_edit()));
    connect(m_strategy_set->header(),SIGNAL(sectionClicked(int)),this,SLOT(expand_strategy_info(int)));
    connect(&g_signals,SIGNAL(strategy_usr_set(int)),this,SLOT(update_strategy_user_set(int)));

    isExpanding = 1;
    cur_strategy_id = -1;
}
void StrategySet::init_id_att(){
    QStringList header;
    m_all_id_tab->clear();
    m_id_tree_list.clear();
    header<<"合约"<<"名称";
    for(int index = 0;index<g_stockData.classify_id.size();index++){
        QTreeWidget* tree = new QTreeWidget(this);
        connect(tree,SIGNAL(itemDoubleClicked(QTreeWidgetItem*,int)),this,SLOT(add_strategy_set(QTreeWidgetItem*,int)));
        initTree(tree,header);
        tree->setColumnWidth(0, 200);  //设置列宽
        m_id_tree_list.append(tree);
        m_all_id_tab->addTab(tree,g_stockData.classify_id[index].name);
    }
    init_id_tab();
}

void StrategySet::initTree(QTreeWidget* tree,QStringList header){
    tree->setItemsExpandable(true);
    tree->setColumnCount(header.size());
    tree->setHeaderLabels(header); //设置头的标题
    connect(tree,SIGNAL(itemDoubleClicked(QTreeWidgetItem*,int)),
            this,SLOT(openEditor(QTreeWidgetItem*,int)));
    //    tree->header()->setSectionResizeMode(QHeaderView::ResizeToContents );
    //    tree->header()->setStretchLastSection(true);
    //    tree->setItemsExpandable(true);
    tree->expandAll();
}

void StrategySet::init_id_tab(){
    E15_AutoLock lock(&g_stockData.lock);
    for(int index = 0;index <m_id_tree_list.size();index++){//widget
        QTreeWidget* tree  = m_id_tree_list[index];
        QStringList ll;
        AttributeID att = g_stockData.classify_id[index];
        foreach(QString product,att.id_attribute_info.keys()){//product
            AttributeInfo info = att.id_attribute_info[product];
            ll<<info.id<<info.name;
            QTreeWidgetItem *item = new QTreeWidgetItem(tree,ll);
            foreach (QString var, info.list) {
                QStringList aa;
                aa<<var;
                QTreeWidgetItem *child_item = new QTreeWidgetItem(item,aa);
            }
            tree->addTopLevelItem(item);
            ll.clear();
        }
    }
}
void StrategySet::expand_strategy_info(int ){
    if(isExpanding){
        isExpanding = 0;
        m_strategy_set->collapseAll();
    }
    else{
        isExpanding = 1;
        m_strategy_set->expandAll();
    }
}


void StrategySet::set_strategy_switch(){
    QJsonObject object;
    int sell = empty->isChecked()?1:0;
    int buy = mul->isChecked()?1:0;
    int overtime = add->isChecked()?1:0;
    object.insert("id",cur_strategy_id);
    object.insert("b",buy);
    object.insert("s",sell);
    object.insert("o",overtime);
    E15_ClientMsg cmd;
    QString ss = QJsonDocument(object).toJson();
    qDebug()<<"Trade_Msg_StrategeSetUser;"<<ss;
    cmd.cmd = Trade_Msg_StrategeSetUser;
    cmd.status = cur_strategy_id;
    g_client->Request(&g_infoSeverId,&cmd,ss.toStdString().c_str(),ss.length());
}


void StrategySet::save_edit()
{
    E15_AutoLock lock(&g_stockData.lock);
    E15_ClientMsg cmd;
    QJsonArray array;
    QJsonArray array2;
    StrategyItemInfo &strategy_item = g_stockData.current_account->strategys[cur_strategy_id];
    for(int row = 0;row<m_strategy_set->topLevelItemCount();row++){//取消可编辑状态
        QJsonObject object;
        QJsonArray ls_array;
        int b,s,o,l;
        QString tt = m_strategy_set->topLevelItem(row)->text(0);
        if(tt.contains("主力"))
            object.insert("id",g_stockData.id_info[tt].product);
        else
            object.insert("id",m_strategy_set->topLevelItem(row)->text(0));
        for(int index = 0;index<m_strategy_set->topLevelItem(row)->childCount();index++){
            m_strategy_set->closePersistentEditor(m_strategy_set->topLevelItem(row)->child(index),2);
            m_strategy_set->closePersistentEditor(m_strategy_set->topLevelItem(row)->child(index),3);
            m_strategy_set->closePersistentEditor(m_strategy_set->topLevelItem(row)->child(index),4);
            QString level = m_strategy_set->topLevelItem(row)->child(index)->text(0);
            QList<QString> list = strategy_item.userInfo.level.values();
            l = list.indexOf(level)+1;
            b = m_strategy_set->topLevelItem(row)->child(index)->text(2).toInt();
            s = m_strategy_set->topLevelItem(row)->child(index)->text(3).toInt();
            o = m_strategy_set->topLevelItem(row)->child(index)->text(4).toInt();
            QJsonObject ls_item,l1;
            l1.insert("b",b);
            l1.insert("s",s);
            l1.insert("o",o);
            ls_item.insert("l",l);

            if(tt.contains("次主力")){
                ls_item.insert("2",l1);
            }
            else{
                ls_item.insert("1",l1);
            }
            ls_array.append(ls_item);
        }
        object.insert("ls",ls_array);
        if(tt.contains("主力")){
            array2.append(object);
        }
        else{
            array.append(object);
        }
    }
    QString ss = QJsonDocument(array).toJson();
    cmd.cmd = Trade_Msg_StrategeSetInstrument;
    cmd.status = cur_strategy_id;
    g_client->Request(&g_infoSeverId,&cmd,ss.toStdString().c_str(),ss.length());
    ss = QJsonDocument(array2).toJson();
    cmd.cmd = Trade_Msg_StrategeSetProduct;
    g_client->Request(&g_infoSeverId,&cmd,ss.toStdString().c_str(),ss.length());
}


/**
 * @brief AccountPanel::update_strategy_set_slot
 */
void StrategySet::update_strategy_set_slot(int strategy_id)
{
    E15_AutoLock lock(&g_stockData.lock);
    m_strategy_set->clear();
    StrategyItemInfo &strategy_item = g_stockData.current_account->strategys[strategy_id];
    show_strategy_set(strategy_item.product);
    show_strategy_set(strategy_item.instrument);
    if(strategy_item.userInfo.add){
        add->setChecked(true);
    }else{
        add->setChecked(false);
    }
    if(strategy_item.userInfo.buy){
        mul->setChecked(true);
    }else{
        mul->setChecked(false);
    }
    if(strategy_item.userInfo.sell){
        empty->setChecked(true);
    }else{
        empty->setChecked(false);
    }
    m_strategy_set->expandAll();
}
void StrategySet::update_strategy_user_set(int strategy_id){
    E15_AutoLock lock(&g_stockData.lock);
    StrategyItemInfo &strategy_item = g_stockData.current_account->strategys[strategy_id];
    if(strategy_item.userInfo.add){
        add->setChecked(true);
    }else{
        add->setChecked(false);
    }
    if(strategy_item.userInfo.buy){
        mul->setChecked(true);
    }else{
        mul->setChecked(false);
    }
    if(strategy_item.userInfo.sell){
        empty->setChecked(true);
    }else{
        empty->setChecked(false);
    }
}

void StrategySet::show_strategy_set(QMap<QString,InstrumentInfoItem> &map){
    foreach(QString id,map.keys()){
        InstrumentInfoItem ins_item = map[id];
        QStringList ll;
        ll<<id<<g_stockData.id_info[id].name<<""<<""<<"";
        QTreeWidgetItem *item = new QTreeWidgetItem(m_strategy_set,ll);
        QString m,e,a;
        foreach(int key ,ins_item.open_limit.keys()){
            QStringList lll;
            OpenLimit limit = ins_item.open_limit[key];
            if(limit.mul)
                m = QString::number(limit.mul);
            else
                m = "x";
            if(limit.add)
                a = QString::number(limit.add);
            else
                a = "x";
            if(limit.empty)
                e = QString::number(limit.empty);
            else
                e = "x";
            lll<<limit.name<<""<<m<<e<<a;
            QTreeWidgetItem *child_item = new QTreeWidgetItem(item,lll);
            for (int index = 2;index <lll.size();index++) {
                if(lll.at(index)=="x"){
                    child_item->setForeground(index,QBrush(QColor(255,0,0)));
                }
                else{
                    child_item->setForeground(index,QBrush(QColor(0,140,35)));
                }
            }
            item->addChild(child_item);
        }
        m_strategy_set->addTopLevelItem(item);
    }
}


/**
 * 申请策略配置信息
 * @brief AccountPanel::change_strategy
 * @param temp
 */
void StrategySet::change_strategy(QString temp){

    E15_ClientMsg cmd;
    cmd.cmd = Trade_Msg_StrategeGetLimt;
    int strategy_id = temp.section(':',0,0).toInt();
    if(strategy_id==cur_strategy_id)
        return;
    cur_strategy_id = strategy_id;
    cmd.status = cur_strategy_id;
    g_client->Request(&g_infoSeverId,&cmd,0,0);
}


void StrategySet::cancel_edit(){
    update_strategy_set_slot(cur_strategy_id);
}

void StrategySet::add_strategy_set(QTreeWidgetItem* item,int ){
    if(item->childCount()==0){
        QString t = item->text(0);
        addSetDialog->show(t,cur_strategy_id);
    }
}
void StrategySet::openEditor(QTreeWidgetItem* item,int column)
{
    if(column >1&&item->childCount()==0)
    {
        item->treeWidget()->openPersistentEditor(item,column);// 设置某一item可以编辑
        item->setData(column,22,QVariant::Int);
    }
}
void StrategySet::init_strategy_list(QStringList list){
        strategy_list->clear();
        strategy_list->addItems(list);
        add->setEnabled(true);
        empty->setEnabled(true);
        mul->setEnabled(true);
//        int ii = strategy_list->currentText().section(':',0,0).toInt();
//        StrategyUserInfo user = g_stockData.current_account->strategys[ii].userInfo;
}
