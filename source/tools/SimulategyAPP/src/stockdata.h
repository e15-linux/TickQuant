#ifndef STOCKDATA_H
#define STOCKDATA_H
#include<QString>
#include<QMap>
#include<QStringList>
#include<QVector>
#include<E15_thread.h>
#include<QTreeWidgetItem>
class IdInfo{
public:
    QString id;
    QString product;
    QString name;
    long long price_tick,magnification = 0;
    int mul;
    long long price;
    int bit;

};
class OpenLimit{
    public:
    int add  =0;
    int mul = 0;
    int empty = 0;
    QString name;//10tick;
};

class ProductInfoItem{
public:
};
class InstrumentInfoItem{
public:
    InstrumentInfoItem(){}
    InstrumentInfoItem(QMap<int,QString> level){
        foreach(int key,level.keys()){
            OpenLimit op;
            op.name =level[key];
            open_limit.insert(key,op);
        }
    }
    QMap<int ,OpenLimit> open_limit;//key 级别
};
class StrategyUserInfo{
public:
    QString name;
    QString station;
    int strategy_id;
    int status;
    int buy = 0;
    int add = 0;
    int sell = 0;
    QString desc;
    QString level_str;
    QMap<int,QString>level;

    void clear(){
        level.clear();
        buy = 0;
        add = 0;
        sell = 0;
        desc = "";
    }
};

/**
 * @brief The StrategyItemInfo class
 * desc:帐户策略信息和开仓限制
 */
class StrategyItemInfo{
public:
    StrategyUserInfo userInfo;
    QMap<QString,InstrumentInfoItem> instrument;//key 合约配置
    QMap<QString,InstrumentInfoItem> product;//主力、次主力配置
    void clear(){
        product.clear();
        instrument.clear();
        userInfo.clear();
    }
};

/**
 * @brief The PositionInfo class
 * desc : 持仓信息
 */
class PositionInfo{
public:
    QString id,day_time ,level_str;
    unsigned int volume,day,time,seq,src;
    long long open_price;
    int dir,strategy_id,mul;
    unsigned short overtime;
    unsigned char level;
    int row = -1;
    int child_row = -1;
    int price_tick = 10000;
    int resid[2];
    int profit;
    QTreeWidgetItem *child=nullptr;

};

/**
 * @brief The AccountPosition class
 * desc: 帐户所有持仓统计(包含不在策略内的持仓)
 */
class AccountPosition{
public:
    long long 		buy_price = 0;//多仓平均价
    int  			volume_buy = 0;//多仓总量
    long long buy_profit = 0;
    int buy_row = -1;

    long long 		sell_price = 0;//空仓平均价
    int  			volume_sell = 0;//空仓总量
    long long sell_profit = 0;
    int sell_row = -1;

    int bit = 0;//保留小数点位数
    int mul;
};

/**
 * @brief The Account class
 * desc:帐户信息
 */
class Account{
public:
    QString name;
    QString role;
    StrategyUserInfo userInfo;
    int row = -1;
    int status;
    double m0,m1,m2,m3;
    QMap<int,StrategyItemInfo> strategys;//key 策略id
    QMap<QString,QList<PositionInfo>> positions;//key j1901,
    QMap<QString,AccountPosition> account_position;
    QMap<QString,AccountPosition> tmp;
    void clearProduct(){
        foreach (int var, strategys.keys()) {
            strategys[var].product.clear();
        }
    }
};
/**
 * @brief The AttributeInfo class
 * desc:合约分类
 */
class AttributeInfo{
public:
    QString id;
    QString name;
    QStringList list;
};

class AttributeID{
public:
     QMap<QString, AttributeInfo> id_attribute_info;//key product
     QString name;
};

class HistoryTradeItem{
public:
    HistoryTradeItem(QString i){
        id = i;
    }

    int strategy_id,dir;
    QString id,level,op,cp,v,od,cd,profit;
};

class StrategyWidget{
public:
    StrategyWidget(){
        top=0;
    }

    QTreeWidgetItem *top;
    QList<PositionInfo> pos_list;
};

/**
 * @brief The StrategyPosition class
 * desc:对应策略持仓信息(非trade持仓)
 */
class StrategyPosition{
   public:
    QMap<QString,StrategyWidget> positions;//key j1901,
};



class StockData
{
public:
    StockData();
    E15_Lock lock;
    int current_strategy_id;
    //trade下
    QMap<QString,IdInfo> id_info;//存储合约信息
    QMap<int,AttributeID> classify_id;//合约属性分类
    QMap<QString,Account> accounts;//存储合约信息
    Account*current_account;
    QMap<QString,QList<HistoryTradeItem>> history;//key 合约
    QMap<int,StrategyUserInfo> all_strategy_list;//key 策略id，value 策略信息,由trade组合而成


    //strategy
    QMap<int,StrategyPosition> all_strategy_position;//key 策略id，value 策略信息
    QMap<int,StrategyUserInfo> all_strategys;//key 策略id，value 策略信息,由策略组合而成

    //记录帐户行号
    QMap<QString,int >account_row;
};

#endif // STOCKDATA_H
