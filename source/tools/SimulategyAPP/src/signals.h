#ifndef SIGNALS_H
#define SIGNALS_H

#include <QObject>
#include<QStringList>
#include<QTreeWidgetItem>
#include"stockdata.h"

#include "E15_string.h"

class Signals : public QObject
{
    Q_OBJECT
public:
    explicit Signals(QWidget *QObject = 0){

    }

signals:
    void send_id_list();
    void accounts_update(QStringList);//更新所有帐户
    void update_account_position(int);//更新帐户
    void update_positions(QString tt="");//更新持仓
    void update_strategy_set(int tt);//更新策略配置

    void update_profit(QString);//更新持仓盈亏
    void update_strategy_list(QStringList);//更新策略列表
    void update_history_trade();//更新历史交易

    void notify_change(int r = 0,QString = "配置成功\n");

    void update_strategy_switch_state();
    void show_all_strategy_info();
    void update_strategy_profit(QString);//更新策略持仓最新价


    void update_strategy_positions();//更新策略持仓

    void strategy_usr_set(int);//策略user——set

    void insert_strategy_position(StrategyWidget*,PositionInfo&);//策略开仓
    void delete_strategy_position(QTreeWidgetItem*top,QTreeWidgetItem*child);//策略平仓

    void recv_att_id();
    void HttpResponse(E15_String * data);

public slots:

};

#endif // SIGNALS_H
