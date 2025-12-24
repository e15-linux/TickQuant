#include <stdio.h>
#include<QJsonDocument>
#include<QStringList>
#include<QDebug>
#include<QJsonObject>
#include<QJsonParseError>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <E15_debug.h>
#include<QDateTime>
#include<E15_system.h>
#include <QSettings>
#include "md_client.h"
#include"signals.h"
#include"stockdata.h"

extern StockData g_stockData;
extern Signals g_signals;
bool uuid_(PositionInfo pos,QJsonArray uuid){
    if(uuid.at(0).toInt()==pos.src
            &&uuid.at(1).toInt()==pos.strategy_id
            &&uuid.at(2).toInt()==pos.day
            &&uuid.at(3).toInt()==pos.time
            &&uuid.at(4).toInt()==pos.level
            &&uuid.at(5).toInt()==pos.seq
            &&uuid.at(6).toInt()==pos.dir
            &&uuid.at(7).toInt()==pos.overtime)
        return true;
    return  false;
}
bool caseInsensitiveLessThan(const QString &s1, const QString &s2)
{
    int ss1 =  s1.section(':',0,0).toInt();
    int ss2 =  s2.section(':',0,0).toInt();
    return ss1 < ss2;
}


MD_Client::MD_Client()
{
    m_log.Init("buy.log",100);
    E15_Debug::Log(0," 下线\n");
}

MD_Client::~MD_Client()
{
}
void MD_Client::OnLoginOk(E15_ClientInfo * info,E15_String *& json)
{
    E15_Debug::Printf(0,"[%x:%x] (name=%s:role=%s) 上线\n",info->id.h,info->id.l,info->name,info->role);
    E15_Debug::Log(0,"[%x:%x] (name=%s:role=%s) 上线\n",info->id.h,info->id.l,info->name,info->role);
}

int MD_Client::OnLogout(E15_ClientInfo * info)
{
    E15_Debug::Printf(0,"[%x:%x] (name=%s:role=%s) 下线\n",info->id.h,info->id.l,info->name,info->role);
    E15_Debug::Log(0,"[%x:%x] (name=%s:role=%s) 下线\n",info->id.h,info->id.l,info->name,info->role);
    return 1000;//自动重联
}

int MD_Client::OnLoginFailed(E15_ClientInfo * info,int status,const char * errmsg)
{
    E15_Debug::Printf(0,"连接 (name=%s:role=%s) 失败 %s\n",info->name,info->role,errmsg);
    E15_Debug::Log(0,"连接 (name=%s:role=%s) 失败 %s\n",info->name,info->role,errmsg);
    return 2000;
}


void MD_Client::OnRequest(E15_ClientInfo * info,E15_ClientMsg * cmd,E15_String *&  json)
{
    E15_Debug::Printf(0,"[%x:%x] (name=%s:role=%s) OnRequest\n",info->id.h,info->id.l,info->name,info->role);
    E15_Debug::Log(0,"[%x:%x] (name=%s:role=%s) OnRequest\n",info->id.h,info->id.l,info->name,info->role);
}
void MD_Client::resolve_set_user(E15_String* json)
{
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isObject()){
            QJsonObject o = document.object();
            int strategy_id = o.value("id").toInt();
            StrategyUserInfo &userInfo = g_stockData.current_account->strategys[strategy_id].userInfo;
            userInfo.add = o.value("o").toInt();
            userInfo.sell = o.value("s").toInt();
            userInfo.buy = o.value("b").toInt();
            g_signals.strategy_usr_set(strategy_id);
        }
    }
    g_signals.notify_change(0,"策略开关设置成功\n");
}

void MD_Client::OnResponse(E15_ClientInfo * info,E15_ClientMsg * cmd,E15_String *&  json)
{
    E15_AutoLock lock(&g_stockData.lock);
    switch (cmd->cmd){
    case Trade_Msg_StrategeSetProduct:
    {
        m_unzip.Method(cmd->zipType);
        unZip(json);
        resolve_product(cmd->status);
        E15_Debug::Printf(0,"Trade_Msg_StrategeSetProduct;k %d %s\n",cmd->cmd,m_unzip_buffer.c_str());
        g_signals.update_strategy_set(cmd->status);
        break;
    }
    case Trade_Msg_StrategeSetUser://设置用户总开仓限制
    {
        m_unzip.Method(cmd->zipType);
        unZip(json);
        E15_Debug::Printf(0,"Trade_Msg_StrategeSetUser   %d %s\n",cmd->cmd,m_unzip_buffer.c_str());
        resolve_set_user(json);
        break;
    }
    case Trade_Msg_StrategeSetInstrument:
    {
        m_unzip.Method(cmd->zipType);
        unZip(json);
        resolve_set_instrument(cmd->status);
        g_signals.notify_change();
        g_signals.update_strategy_set(cmd->status);
        E15_Debug::Printf(0,"vnxdlkvsmn;k %d %s\n",cmd->cmd,m_unzip_buffer.c_str());
        return;
    }
    case Trade_Msg_GetHistoryTrade:{
        m_unzip.Method(cmd->zipType);
        unZip(json);
        resolve_trade_history();
        E15_Debug::Printf(0,"%s   ,%s \n","Trade_Msg_GetHistoryTrade",m_unzip_buffer.c_str());
        break;
    }
    case Trade_Msg_StrategeGetLimt:{
        m_unzip.Method(cmd->zipType);
        unZip(json);
        resolve_strategy_item();
        E15_Debug::Printf(0,"OnResponse %s   ,%s \n","Trade_Msg_StrategeGetLimt",m_unzip_buffer.c_str());
        break;
    }
    case Trade_Msg_StrategeGetTradeInfo://持仓信息
    {
        m_unzip.Method(cmd->zipType);
        unZip(json);
        resolve_position(json->c_str());
        qDebug()<<"Trade_Msg_StrategeGetTradeInfo "<<m_unzip_buffer.c_str();

        //订阅持仓行情
        E15_ClientMsg cmd;
        cmd.cmd = Stock_Msg_SubscribeDepthByTradePos;
        g_client->Request(&info->id,&cmd,nullptr,0);//进入帐户
        break;
    }
    case Trade_Msg_StrategeClose2://策略平仓
    {
        QString day_time = QString::number(cmd->receiver.h);
        day_time+=QString("%1").arg(cmd->receiver.l,9,10,QLatin1Char('0'));
        day_time = QDateTime::fromString(day_time,"yyyyMMddhhmmsszzz").toString("yyyy-MM-dd hh:mm:ss zzz");
        resolve_close_trade(json,day_time);
        E15_Debug::Printf(0,"OnResponse Trade_Msg_StrategeClose2 %d   ,%s \n",cmd->cmd,json->c_str());
        break;
    }
    default:
        break;
    }
}

void MD_Client::resolve_product(int strategy_id)
{
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isArray()){
            QJsonArray p = document.array();
            StrategyItemInfo &strategy_item = g_stockData.current_account->strategys[strategy_id];
            strategy_item.product.clear();
            for(int index = 0;index<p.size();index++){
                QJsonObject object = p.at(index).toObject();
                QString id = object.value("id").toString();
                InstrumentInfoItem ins_item(strategy_item.userInfo.level);
                QJsonArray array = object.value("ls").toArray();
                for(int index = 0;index<array.size();index++){
                    QJsonObject object = array.at(index).toObject();
                    int l = object.value("l").toInt();
                    OpenLimit &open_limit = ins_item.open_limit[l];
                    if(object.contains("1")){
                        QJsonObject json_1 = object.value("1").toObject();
                        open_limit.mul = json_1.value("b").toInt();
                        open_limit.empty = json_1.value("s").toInt();
                        open_limit.add = json_1.value("o").toInt();
                        strategy_item.product.insert(id+"主力",ins_item);
                    }
                    if(object.contains("2")){
                        QJsonObject json_2 = object.value("2").toObject();
                        open_limit.mul = json_2.value("b").toInt();
                        open_limit.empty = json_2.value("s").toInt();
                        open_limit.add = json_2.value("o").toInt();
                        strategy_item.product.insert(id+"次主力",ins_item);

                    }
                }
            }
        }
    }
}

void MD_Client::resolve_id_list(E15_String* list)
{
    QJsonParseError e;
    QJsonDocument jsonDocument = QJsonDocument::fromJson(list->c_str(),&e);

    if(!jsonDocument.isNull()){
        QJsonObject::iterator iter;
        QJsonObject o    = jsonDocument.object();
        for(iter = o.begin();iter!=o.end();iter++){
            QString id = iter.key();
            QJsonObject object = o.value(id).toObject();
            IdInfo idInfo;
            idInfo.id = id;
            idInfo.name =object.value("name") .toString();
            idInfo.product = object.value("product").toString();
            idInfo.price_tick = object.value("tick").toInt();
            idInfo.mul = object.value("Multiple").toInt();
            idInfo.magnification = object.value("magnification").toInt();//1 外盘
            if(idInfo.magnification==0){
                idInfo.name =object.value("n") .toString();
                idInfo.product = object.value("p").toString();
                idInfo.price_tick = object.value("t").toInt();
                idInfo.mul = object.value("M").toInt();
                idInfo.magnification = object.value("m").toInt();//1 外盘

            }

//            idInfo.bit = E15_SystemApi::CalcPriceRound(idInfo.price_tick,idInfo.magnification);
            idInfo.bit = 2;
            if(!g_stockData.id_info.contains(id)){
                g_stockData.id_info.insert(id,idInfo);
                foreach (int var, g_stockData.classify_id.keys()) {
                    AttributeID &att = g_stockData.classify_id[var];
                    if(att.id_attribute_info.contains(idInfo.product)){
                        att.id_attribute_info[idInfo.product].list.append(idInfo.id);
                    }
                }
            }
        }
    }
}

void MD_Client::OnNotify(E15_ClientInfo * info,E15_ClientMsg * cmd,E15_String *&  json)
{
    long len = 0;
    if( json )
        len = json->Length();

    E15_Debug::Printf(0,"MD_Client::OnNotify cmd=%d json len=%d \n",cmd->cmd,len);

    E15_AutoLock lock(&g_stockData.lock);
    //cmd->status 此版本代表策略id
    switch(cmd->cmd) {
    case Stock_Msg_InstrumentList: {//合约列表
        m_unzip.Method(cmd->zipType);
        m_unzip_buffer.Reset();
        m_unzip.unzip_start(&m_unzip_buffer);
        m_unzip.unzip(json->c_str(), json->Length());
        m_unzip.unzip_end();
        E15_Value vt;
        vt.Init(E15_Value::Value_Table);
        E15_String ss;
        vt.GetValueTable()->Import(m_unzip_buffer.c_str(),m_unzip_buffer.Length() );
        vt.Json_encode(&ss);
        vt.Print();
        resolve_id_list(&ss);
        g_signals.send_id_list();
        m_unzip_buffer.Reset();
    }
        break;
    case Trade_Msg_StrategeSetProduct:
    {
        unZip(json);
        resolve_product(cmd->status);
        E15_Debug::Printf(0,"Trade_Msg_StrategeSetProduct;k %d %s\n",cmd->cmd,m_unzip_buffer.c_str());
        g_signals.update_strategy_set(cmd->status);
        g_signals.notify_change(0,"配置更改\n");
        break;
    }
    case Trade_Msg_StrategeSetInstrument:
    {
        unZip(json);
        resolve_set_instrument(cmd->status);
        g_signals.notify_change();
        g_signals.update_strategy_set(cmd->status);
        E15_Debug::Printf(0,"vnxdlkvsmn;k %d %s\n",cmd->cmd,m_unzip_buffer.c_str());
        return;
    }
    case Trade_Msg_StrategeSetUser://设置用户总开仓限制
    {
        unZip(json);
        E15_Debug::Printf(0,"Trade_Msg_StrategeSetUser   %d %s\n",cmd->cmd,m_unzip_buffer.c_str());
        resolve_set_user(json);
        break;
    }
    case Stock_Msg_AttributeInstrumentList:{//合约分类
        unZip(json);
        resolveIdAttributeList();
        //        E15_Debug::Printf(0,"%d   ,%s \n",cmd->cmd,m_unzip_buffer.c_str());
        break;
    }
    case Trade_Msg_StrategeGetLimt://策略配置信息
    {
        unZip(json);
        resolve_strategy_item();
        E15_Debug::Printf(0,"OnNotify %s   ,%s \n","Trade_Msg_StrategeGetLimt",m_unzip_buffer.c_str());
        break;
    }
    case Trade_Msg_StrategeListStrategy://策略列表
    {
        unZip(json);
        E15_Debug::Printf(0,"Trade_Msg_StrategeListStrategy %d   ,%s \n",cmd->cmd,m_unzip_buffer.c_str());
        resolve_account_strategy_list();
        break;
    }
    case Stock_Msg_Account_Login://账户登陆
    {
        unZip(json);
        E15_Debug::Printf(0,"%d   ,%s \n",cmd->cmd,m_unzip_buffer.c_str());
        break;
    }
    case Trade_Msg_StrategeGetTradeInfo://持仓信息
    {
//        unZip(json);
//        E15_Debug::Printf(0,"Trade_Msg_StrategeGetTradeInfo %d   ,%s \n",cmd->cmd,m_unzip_buffer.c_str());
        //        resolve_position();
        break;
    }
    case Stock_Msg_LatestPrice://最新价格
    {
        unZip(json);
        g_signals.update_profit(m_unzip_buffer.c_str());
        g_signals.update_strategy_profit(m_unzip_buffer.c_str());
//        qDebug()<<"Stock_Msg_StrategyLatestPrice "<<m_unzip_buffer.c_str();

        break;
    }
    case Trade_Msg_ListUser://帐户
    {
        //unZip(json);
        E15_Value v;
        v.Import(json->c_str(),json->Length());
        m_unzip_buffer.Reset();
        v.Json_encode(&m_unzip_buffer);
        if(cmd->status==1){//订阅
            E15_ClientMsg cmd;
            cmd.cmd = Trade_Msg_SubscribAccount;
            Request(&info->id,&cmd,nullptr,0);
        }
        reslove_list_user();
        break;
    }
        //    case Stock_Msg_AccountGroupAdd:
        //    {
        //        unZip(json);
        //        E15_Debug::Printf(0,"%d   ,%s \n",cmd->cmd,m_unzip_buffer.c_str());
        //        break;
        //    }
        //    case Stock_Msg_AccountGroupChange:
        //    {
        //        unZip(json);
        //        E15_Debug::Printf(0,"%d   ,%s \n",cmd->cmd,m_unzip_buffer.c_str());
        //        break;
        //    }
    case Trade_Msg_StrategeOpen2://策略开仓
    {
        resolve_open_trade(json);
        E15_Debug::Printf(0,"Trade_Msg_StrategeOpen2 %d   ,%s \n",cmd->cmd,json->c_str());
        break;
    }
    case Trade_Msg_StrategeClose2://策略平仓
    {
        QString day_time = QString::number(cmd->receiver.h);
        day_time+=QString("%1").arg(cmd->receiver.l,9,10,QLatin1Char('0'));
        day_time = QDateTime::fromString(day_time,"yyyyMMddhhmmsszzz").toString("yyyy-MM-dd hh:mm:ss zzz");
        resolve_close_trade(json,day_time);
        E15_Debug::Printf(0,"Trade_Msg_StrategeClose2 %d   ,%s \n",cmd->cmd,json->c_str());
        break;
    }

        //策略信息
    case Stock_Msg_StrategyList://所有的策略描述信息
    {
        unZip(json);
        E15_Debug::Printf(0,"Stock_Msg_StrategyList = %s",m_unzip_buffer.c_str());
        resolve_all_strategys();
        break;
    }

    case Trade_Msg_StrategePosInfo://所有的策略持仓信息
    {
//        E15_Debug::Printf(0,"OnNotify Trade_Msg_StrategePosInfo %d   ,%s \n",cmd->cmd,json->c_str());
                unZip(json);
        resolve_strategy_position(g_stockData.current_strategy_id,json->c_str());
        E15_Debug::Printf(0,"OnNotify Trade_Msg_StrategePosInfo %d   ,%s \n",cmd->cmd,m_unzip_buffer.c_str());

        //订阅持仓行情
        E15_ClientMsg cmd;
        cmd.cmd = Stock_Msg_SubscribeDepthByStrategyPos;
        g_client->Request(&info->id,&cmd,nullptr,0);//订阅策略行情
        break;
    }
    case Trade_Msg_StrategeOpenSignal://策略开仓
    {
        qDebug()<<"Trade_Msg_StrategeOpenSignal "<<json->c_str();
        resolve_strategy_open(json);
        break;
    }
    case Trade_Msg_StrategeCloseSignal:{//策略平仓
        E15_Debug::Printf(0,"Trade_Msg_StrategeCloseSignal %s %d  %d\n",json->c_str(),cmd->receiver.h,cmd->receiver.l);
        QString day_time = QString::number(cmd->receiver.h);
        day_time+=QString("%1").arg(cmd->receiver.l,9,10,QLatin1Char('0'));
        day_time = QDateTime::fromString(day_time,"yyyyMMddhhmmsszzz").toString("yyyy-MM-dd hh:mm:ss zzz");
        resolve_strategy_close(json,day_time);
        break;
    }
    case Trade_Msg_UserPostion:{
        unZip(json);
        resolve_user_position();
        break;
    }
    default:{
    }
        break;
    }
}
void MD_Client::resolve_close_trade(E15_String* json,QString day_close){
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(json-> c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isObject()){
            QJsonObject object = document.object();
            QString id = object.value("ins").toString();
            int dir = object.value("dir").toInt();
            int v = object.value("v").toInt();
            int o = object.value("o").toInt();
            int c = object.value("c").toInt();
            QJsonArray jsonArray = object.value("uuid").toArray();
            int strategy_id;
            int level;
            int num;
            if (jsonArray.size() == 8){
                strategy_id = jsonArray.at(1).toInt();
                level = jsonArray.at(4).toInt();
                num = jsonArray.at(5).toInt();
                if(g_stockData.current_account->positions.contains(id)){
                    QList<PositionInfo> &list = g_stockData.current_account->positions[id];
                    long ma = g_stockData.id_info[id].magnification;

                    for(int index = 0;index<list.size();index++){
                        PositionInfo pos_item = list.at(index);
                        if(uuid_(pos_item,jsonArray)){
                            int p = (c-o)*v*dir*pos_item.mul/ma;
                            QString data="["+QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")+"] \"";
                            data+=g_stockData.current_account->name+"\"策略:";
                            data+=QString::number(pos_item.strategy_id)+" "+pos_item.id+" 平"+(pos_item.dir==1?"多仓":"空仓")+" 级别:";
                            data+=QString::number(pos_item.level)+";量:";
                            data+=QString::number(pos_item.volume)+"open:";
                            data+=QString::number(o)+";close:";
                            data+=QString::number(c)+";profit:";
                            data+=QString::number(p)+";平仓时间[";
                            data+=day_close+"]\n";

                            list.removeAt(index);
                            g_signals.update_positions();
                            g_signals.notify_change(2,data);
                            break;
                        }
                    }
                }
            }
        }
    }
}

void MD_Client::unZip(E15_String* json)
{
    m_unzip.Method(2);
    m_unzip_buffer.Reset();
    m_unzip.unzip_start(&m_unzip_buffer);
    m_unzip.unzip(json->c_str(), json->Length());
    m_unzip.unzip_end();
}

void MD_Client::resolve_open_trade(E15_String* json)
{
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(json->c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isObject()){
            QJsonObject object = document.object();
            Account* accout = g_stockData.current_account;
            PositionInfo position;
            position.id = object.value("ins").toString();
            auto & list = accout->positions[position.id];
            position.volume = object.value("v").toInt();
            position.open_price = object.value("p").toVariant().toLongLong();
            QJsonArray uuid = object.value("uuid").toArray();
            IdInfo idInfo = g_stockData.id_info[position.id];
            position.mul = idInfo.mul;
            position.price_tick = idInfo.price_tick;
            position.src = uuid.at(0).toInt();
            position.strategy_id = uuid.at(1).toInt();
            position.day = uuid.at(2).toInt();
            position.time = uuid.at(3).toInt();
            position.level = uuid.at(4).toInt();
            position.seq = uuid.at(5).toInt();
            position.dir = uuid.at(6).toInt();
            position.overtime = uuid.at(7).toInt();
            position.day_time = QString::number(position.day);
            position.day_time+=QString("%1").arg(position.time,9,10,QLatin1Char('0'));
            position.day_time = QDateTime::fromString(position.day_time,"yyyyMMddhhmmsszzz").toString("yyyy-MM-dd hh:mm:ss zzz");
            list.append(position);

            QString data ="["+QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")+"]\"";

            data+=accout->name+"\"策略";
            data+=QString::number(position.strategy_id)+" "+position.id+" 开"+(position.dir==1?"多仓":"空仓")+" 级别:";
            data+=QString::number(position.level)+";开仓价:";
            data+=QString::number(position.open_price)+";开仓量:";
            data+=QString::number(position.volume)+";开仓时间[";
            data+=position.day_time+"]\n";

            g_signals.notify_change(1,data);
        }
        g_signals.update_positions();

    }
}

void MD_Client::resolve_position(QString data){
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    Account* accout = g_stockData.current_account;
    if(accout->positions.size()>0)
        accout->positions.clear();
    if(e.error == QJsonParseError::NoError && !document.isNull()){
        if(document.isArray()){
            QJsonArray array = document.array();
            for(int index = 0;index<array.size();index++){
                PositionInfo position;
                QJsonObject object = array.at(index).toObject();
                position.id = object.value("ins").toString();
                auto & list = accout->positions[position.id];
                position.volume = object.value("v").toInt();
                position.open_price = object.value("p").toVariant().toLongLong();
                QJsonArray uuid = object.value("uuid").toArray();
                IdInfo idInfo = g_stockData.id_info[position.id];
                position.mul = idInfo.mul;
                position.price_tick = idInfo.price_tick;
                position.src = uuid.at(0).toInt();
                position.strategy_id = uuid.at(1).toInt();
                position.day = uuid.at(2).toInt();
                position.time = uuid.at(3).toInt();
                position.level = uuid.at(4).toInt();
                position.seq = uuid.at(5).toInt();
                position.dir = uuid.at(6).toInt();
                position.overtime = uuid.at(7).toInt();
                position.day_time = QString::number(position.day);
                position.day_time+=QString("%1").arg(position.time,9,10,QLatin1Char('0'));
                position.day_time = QDateTime::fromString(position.day_time,"yyyyMMddhhmmsszzz").toString("yyyy-MM-dd hh:mm:ss zzz");
                list.append(position);
            }
            g_signals.update_positions();
        }
    }
}


void MD_Client::resolveIdAttributeList(){
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isObject()){
            g_stockData.classify_id.clear();
            QJsonObject object = document.object();
            int index = 0;
            for(QString tt:object.keys()){
                QJsonArray black = object.value(tt).toArray();
                resolve_id_attribute(black,index++,tt);
//                black = object.value("有色").toArray();
//                resolve_id_attribute(black,2);
//                black = object.value("化工").toArray();
//                resolve_id_attribute(black,3);
//                black = object.value("农产品").toArray();
//                resolve_id_attribute(black,4);
//                black = object.value("金融").toArray();
//                resolve_id_attribute(black,0);
            }

        }
        g_signals.recv_att_id();
    }
}
void MD_Client::resolve_id_attribute(QJsonArray array ,int type,QString name){
    int size = array.size();
    AttributeID attributeID;
    attributeID.name = name;
    for(int index = 0;index<size;index++){
        QJsonObject value = array.at(index).toObject();
        QStringList list = value.keys();
        foreach (QString id, list) {
            AttributeInfo att;
            att.id = id;
            att.name = value.value(id).toString();
            attributeID.id_attribute_info.insert(id,att);
            IdInfo idInfo;
            idInfo.name  =id+"主力";
            idInfo.product = id;
            idInfo.id = id+"主力";
            attributeID.id_attribute_info[idInfo.product].list.append(idInfo.id);
            g_stockData.id_info.insert(id+"主力",idInfo);

            idInfo.name  =id+"次主力";
            idInfo.id = id+"次主力";
            attributeID.id_attribute_info[idInfo.product].list.append(idInfo.id);
            g_stockData.id_info.insert(id+"次主力",idInfo);
        }
    }
    g_stockData.classify_id.insert(type,attributeID);
}

void MD_Client::reslove_list_user(){
//    qDebug()<< "reslove_list_user  ----------------- "<<m_unzip_buffer.c_str();
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    QString id;
    int change_row = 0;
    if(e.error == QJsonParseError::NoError && !document.isNull()){
        if(document.isArray()){
            QJsonArray array = document.array();
            Account* accout;
            QStringList list;
            if(g_stockData.account_row.size()!=array.size())
                change_row = 1;
            for(int index = 0;index<array.size();index++){
                QJsonObject object = array.at(index).toObject();
                id = object.value("id").toString();
                list.append(id);
                accout = &g_stockData.accounts[id];
                accout->role = id;
                if(!g_stockData.account_row.contains(id)){//没有行号标记
                    change_row = 1;
                }
                accout->name = object.value("name").toString();
                accout->status = object.value("status").toInt();//1 在线

                accout->m0 = object.value("m0").toDouble();
                accout->m1 = object.value("m1").toDouble();
                accout->m2 = object.value("m2").toDouble();
                accout->m3 = object.value("m3").toDouble();
            }
            if(change_row){
                int index = 0;
                g_stockData.account_row.clear();
                for(QString name:list){
                    if(!g_stockData.account_row.contains(name))
                        g_stockData.account_row.insert(name,index++);
                }
            }
            g_signals.accounts_update(list);
        }
//        g_signals.update_account_position(has_change);
    }
}
void MD_Client::resolve_account_strategy_list()
{
    QJsonParseError e;
    Account* accout;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    QList<QString> list;
    if(e.error == QJsonParseError::NoError && !document.isNull()){
        if(document.isArray()){
            QJsonArray array = document.array();
            accout = g_stockData.current_account;
            if(accout->strategys.size()>0)
                accout->strategys.clear();//清理
            for(int index = 0;index<array.size();index++){
                QJsonObject value = array.at(index).toObject().value("s").toObject();
                StrategyItemInfo strategy_item;
                strategy_item.userInfo.strategy_id = value.value("id").toInt();
                if(strategy_item.userInfo.strategy_id<1)
                    continue;
                strategy_item.userInfo.buy = value.value("b").toInt();
                strategy_item.userInfo.sell = value.value("s").toInt();
                strategy_item.userInfo.name = value.value("name").toString();
                strategy_item.userInfo.desc = QString(QByteArray::fromBase64(value.value("desc").toString().toLatin1()));//base64解码
                list.append(QString::number(strategy_item.userInfo.strategy_id)+":"+ strategy_item.userInfo.name);
                QJsonObject level = value.value("level").toObject();
                QStringList keys = level.keys();
                for(QString l:keys){
                    strategy_item.userInfo.level.insert(l.toInt(),level.value(l).toString());
                    strategy_item.userInfo.level_str+=l+":"+level.value(l).toString()+";";
                }
                accout->strategys.insert(strategy_item.userInfo.strategy_id,strategy_item);
            }
        }
    }
    qSort(list.begin(),list.end(),caseInsensitiveLessThan);
    g_signals.update_strategy_list(list);
}

void MD_Client::resolve_strategy_item(){
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    int id;
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isObject()){
            QJsonObject item = document.object();
            QJsonObject so = item.value("s").toObject();
            id = so.value("id").toInt();
            StrategyItemInfo &strategy_item = g_stockData.current_account->strategys[id];
            strategy_item.clear();
            strategy_item.userInfo.sell = so.value("s").toInt();
            strategy_item.userInfo.buy = so.value("b").toInt();
            strategy_item.userInfo.add = so.value("o").toInt();
            strategy_item.userInfo.name = so.value("name").toString();
            strategy_item.userInfo.desc = so.value("desc").toString();

            QJsonObject level = so.value("level").toObject();
            QStringList keys = level.keys();
            for(QString l:keys){
                qDebug()<<l<<level.value(l).toString();
                strategy_item.userInfo.level.insert(l.toInt(),level.value(l).toString());
            }
            QJsonArray p = item.value("p").toArray();
            for(int index = 0;index<p.size();index++){
                QJsonObject object = p.at(index).toObject();
                QString id = object.value("id").toString();
                InstrumentInfoItem ins_item(strategy_item.userInfo.level);
                QJsonArray array = object.value("ls").toArray();
                for(int index = 0;index<array.size();index++){
                    QJsonObject object = array.at(index).toObject();
                    int l = object.value("l").toInt();
                    OpenLimit &open_limit = ins_item.open_limit[l];
                    if(object.contains("1")){
                        QJsonObject json_1 = object.value("1").toObject();
                        open_limit.mul = json_1.value("b").toInt();
                        open_limit.empty = json_1.value("s").toInt();
                        open_limit.add = json_1.value("o").toInt();
                        strategy_item.product.insert(id+"主力",ins_item);
                    }
                    if(object.contains("2")){
                        QJsonObject json_2 = object.value("2").toObject();
                        open_limit.mul = json_2.value("b").toInt();
                        open_limit.empty = json_2.value("s").toInt();
                        open_limit.add = json_2.value("o").toInt();
                        strategy_item.product.insert(id+"次主力",ins_item);
                    }
                }
            }

            QJsonArray i = item.value("i").toArray();
            for(int index = 0;index<i.size();index++){
                QJsonObject object = i.at(index).toObject();
                QString id = object.value("id").toString();
                if(!g_stockData.id_info.contains(id))
                    continue;
                InstrumentInfoItem ins_item(strategy_item.userInfo.level);
                QJsonArray array = object.value("ls").toArray();
                for(int index = 0;index<array.size();index++){
                    QJsonObject object = array.at(index).toObject();
                    int l = object.value("l").toInt();
                    OpenLimit &open_limit = ins_item.open_limit[l];
                    QJsonObject limit = object.value("1").toObject();
                    open_limit.mul = limit.value("b").toInt();
                    open_limit.empty = limit.value("s").toInt();
                    open_limit.add = limit.value("o").toInt();
                }
                strategy_item.instrument.insert(id,ins_item);
            }
            g_signals.update_strategy_set(id);
        }
    }
}

void MD_Client::resolve_trade_history()
{
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    g_stockData.history.clear();
    long long open_price,close_price,v;
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isArray()){
            QJsonArray array = document.array();
            for(int index = 0;index<array.size();index++){
                QJsonObject item = array.at(index).toObject();
                QString id = item.value("id").toString();
                int bit = g_stockData.id_info[id].bit;
                long ma = g_stockData.id_info[id].magnification;
                auto &list = g_stockData.history[id];
                HistoryTradeItem tarde_item(id);
                tarde_item.strategy_id = item.value("s").toInt() ;
                tarde_item.level = g_stockData.current_account->strategys[tarde_item.strategy_id].userInfo.level[item.value("level").toInt()];
                tarde_item.dir = item.value("dir").toInt();
                open_price = item.value("op").toVariant().toLongLong();
                tarde_item.op = QString::number((double)open_price/ma,'f',bit);
                close_price = item.value("cp").toVariant().toLongLong();
                tarde_item.cp = QString::number((double)close_price/ma,'f',bit);
                v = item.value("v").toInt();
                tarde_item.v = QString::number(v);
                tarde_item.od = QString::number(item.value("od").toInt());
                tarde_item.od += QString("%1").arg(item.value("ot").toInt()/1000,6,10,QLatin1Char('0'));
                tarde_item.od = QDateTime::fromString(tarde_item.od,"yyyyMMddhhmmss").toString("yyyy-MM-dd hh:mm:ss");

                tarde_item.cd = QString::number(item.value("cd").toInt());
                tarde_item.cd += QString("%1").arg(item.value("ct").toInt()/1000,6,10,QLatin1Char('0'));
                tarde_item.cd = QDateTime::fromString(tarde_item.cd,"yyyyMMddhhmmss").toString("yyyy-MM-dd hh:mm:ss");

                tarde_item.profit = QString::number((close_price - open_price)*tarde_item.dir*v*g_stockData.id_info[id].mul/ma);

                list.append(tarde_item);
            }
        }
        g_signals.update_history_trade();
    }
}
void MD_Client::resolve_set_instrument(int id)
{
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isArray()){
            QJsonArray i = document.array();
            StrategyItemInfo &strategy_item = g_stockData.current_account->strategys[id];
            strategy_item.instrument.clear();
            for(int index = 0;index<i.size();index++){
                QJsonObject object = i.at(index).toObject();
                QString id = object.value("id").toString();
                InstrumentInfoItem ins_item(strategy_item.userInfo.level);
                QJsonArray array = object.value("ls").toArray();
                for(int index = 0;index<array.size();index++){
                    QJsonObject object = array.at(index).toObject();
                    int l = object.value("l").toInt();
                    OpenLimit &open_limit = ins_item.open_limit[l];
                    QJsonObject limit = object.value("1").toObject();
                    open_limit.mul = limit.value("b").toInt();
                    open_limit.empty = limit.value("s").toInt();
                    open_limit.add = limit.value("o").toInt();
                }
                strategy_item.instrument.insert(id,ins_item);
            }
            g_signals.update_strategy_set(id);
        }
    }
}




void MD_Client::resolve_all_strategys()
{
    qDebug()<<m_unzip_buffer.c_str();
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isArray()){
            g_stockData.all_strategys.clear();
            QJsonArray array = document.array();
            for(int index = 0;index<array.size();index++){
                StrategyUserInfo user_info;
                QJsonObject value = array.at(index).toObject();
                user_info.station = value.value("station").toString();
                user_info.strategy_id = value.value("id").toInt();
                user_info.status = value.value("status").toInt();

                QJsonObject object = value.value("detail").toObject();
                user_info.name = object.value("name").toString();
                user_info.desc = QString(QByteArray::fromBase64(object.value("desc").toString().toLatin1()));//base64解码
                QJsonObject level = object.value("level").toObject();
                QStringList keys = level.keys();
                for(QString l:keys){
                    user_info.level.insert(l.toInt(),level.value(l).toString());
                    user_info.level_str+=l+":"+level.value(l).toString()+";";
                }
                g_stockData.all_strategys.insert(user_info.strategy_id,user_info);
            }
            g_signals.show_all_strategy_info();
        }
    }
}

void MD_Client::resolve_strategy_position(int strategy_id,QString data)
{
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isArray()){
            StrategyPosition &positions = g_stockData.all_strategy_position[strategy_id];
            StrategyUserInfo &userInfo = g_stockData.all_strategys[g_stockData.current_strategy_id];
            positions.positions.clear();
            QJsonArray array = document.array();
            for(int index = 0;index<array.size();index++){
                QJsonObject object = array.at(index).toObject();
                PositionInfo position;
                position.id = object.value("ins").toString();
                if(!g_stockData.id_info.contains(position.id))
                    continue;
                auto & list = positions.positions[position.id];
                position.volume = object.value("v").toInt();
                position.open_price = object.value("p").toVariant().toLongLong();
                QJsonArray uuid = object.value("uuid").toArray();
                IdInfo idInfo = g_stockData.id_info[position.id];
                position.mul = idInfo.mul;
                position.price_tick = idInfo.price_tick;
                position.src = uuid.at(0).toInt();
                position.strategy_id = uuid.at(1).toInt();
                position.day = uuid.at(2).toInt();
                position.time = uuid.at(3).toInt();
                position.level = uuid.at(4).toInt();
                position.level_str = userInfo.level[position.level];
                position.seq = uuid.at(5).toInt();
                position.dir = uuid.at(6).toInt();
                position.overtime = uuid.at(7).toInt();
                position.day_time = QString::number(position.day);
                position.day_time+=QString("%1").arg(position.time,9,10,QLatin1Char('0'));
                position.day_time = QDateTime::fromString(position.day_time,"yyyyMMddhhmmsszzz").toString("yyyy-MM-dd hh:mm:ss zzz");
                QJsonArray resid = object.value("resid").toArray();
                position.resid[0] = resid.at(0).toInt();
                position.resid[1] = resid.at(1).toInt();
                list.pos_list.append(position);
            }
            g_signals.update_strategy_positions();
        }
    }
}


void MD_Client::resolve_strategy_open(E15_String* json)
{
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(json->c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isObject()){
            PositionInfo position;
            QJsonObject object = document.object();
            QJsonArray uuid = object.value("uuid").toArray();
            int strategy = uuid.at(1).toInt();
            StrategyPosition &positions = g_stockData.all_strategy_position[strategy];
            StrategyUserInfo &userInfo = g_stockData.all_strategys[strategy];
            position.id = object.value("ins").toString();
            StrategyWidget * list = &positions.positions[position.id];
            position.volume = object.value("v").toInt();
            position.open_price = object.value("p").toVariant().toLongLong();
            IdInfo idInfo = g_stockData.id_info[position.id];
            position.mul = idInfo.mul;
            position.price_tick = idInfo.price_tick;
            position.src = uuid.at(0).toInt();
            position.strategy_id = strategy;
            position.day = uuid.at(2).toInt();
            position.time = uuid.at(3).toInt();
            position.level = uuid.at(4).toInt();
            position.level_str = userInfo.level[position.level ];
            position.seq = uuid.at(5).toInt();
            position.dir = uuid.at(6).toInt();
            position.overtime = uuid.at(7).toInt();
            position.day_time = QString::number(position.day);
            position.day_time+=QString("%1").arg(position.time,9,10,QLatin1Char('0'));
            position.day_time = QDateTime::fromString(position.day_time,"yyyyMMddhhmmsszzz").toString("yyyy-MM-dd hh:mm:ss zzz");
            QJsonArray resid = object.value("resid").toArray();
            position.resid[0] = resid.at(0).toInt();
            position.resid[1] = resid.at(1).toInt();
            QString data="["+QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")+"]";
            data+="策略";
            data+=QString::number(position.strategy_id)+" ";
            data+=position.id+"开"+(position.dir==1?"多仓":"空仓")+" 级别:";

            data+=QString::number(position.level)+";价:";
            data+=QString::number(position.open_price);
            data+="开仓时间[";
            data+=position.day_time+"]\n";
            g_signals.notify_change(3,data);
            if(position.strategy_id==g_stockData.current_strategy_id)
                g_signals.insert_strategy_position(list,position);
        }
    }
}



void MD_Client::resolve_strategy_close(E15_String* json,QString close_time){
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(json->c_str(), &e);
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isObject()){
            QJsonObject object = document.object();
            QString id = object.value("ins").toString();
            int dir = object.value("dir").toInt();
            int v = object.value("v").toInt();
            long long  o = object.value("o").toVariant().toLongLong();
            long long c = object.value("c").toVariant().toLongLong();
            QJsonArray jsonArray = object.value("uuid").toArray();
            int strategy_id;
            int level;
            int num;
            if (jsonArray.size() == 8){
                strategy_id = jsonArray.at(1).toInt();
                level = jsonArray.at(4).toInt();
                num = jsonArray.at(5).toInt();
                StrategyPosition &positions = g_stockData.all_strategy_position[g_stockData.current_strategy_id];
                if(positions.positions.contains(id))
                {
                     StrategyWidget& strategyWidget = positions.positions[id];
                    QList<PositionInfo> &list = strategyWidget.pos_list;
                    for(int index = 0;index<list.size();index++){
                        PositionInfo pos_item = list.at(index);
                        if(uuid_(pos_item,jsonArray)){
                            list.removeAt(index);
                            if(list.size()==0)
                                positions.positions.remove(id);
                            g_signals.delete_strategy_position(strategyWidget.top,pos_item.child);
                                        qDebug()<<"resolve_strategy_close size =  "<<list.size();
                            break;
                        }
                    }
                }
                long ma = g_stockData.id_info[id].magnification;
                int p = (c-o)*v*dir*g_stockData.id_info[id].mul/ma;
                QString data="["+QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")+"]";
                data+="策略";
                data+=QString::number(strategy_id)+" ";
                data+=id+"平"+(dir==1?"多仓":"空仓")+" 级别:";
                data+=QString::number(level)+";open:";
                data+=QString::number(o)+";close:";
                data+=QString::number(c)+";profit:";
                data+=QString::number(p)+";平仓时间[";
                data+=close_time+"]\n";
                qDebug()<<"close_time = "<<close_time<<"    "<<data;
                g_signals.notify_change(4,data);
            }
        }
    }
}
void MD_Client::resolve_user_position(){
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(m_unzip_buffer.c_str(), &e);
    qDebug()<<"resolve_user_position  "<<m_unzip_buffer.c_str();
    Account*accout = g_stockData.current_account;
    accout->account_position.clear();
    if(e.error == QJsonParseError::NoError && !document.isNull())
    {
        if(document.isArray()){
            QJsonArray array = document.array();
            for (int n = 0;n<array.size();n++) {
                QJsonObject o = array.at(n).toObject();
                QString id = o.value("id").toString();
                int price = g_stockData.id_info[id].price;
                QJsonObject m = o.value("b").toObject();
                QJsonObject e = o.value("s").toObject();
                AccountPosition &a_position =  accout->account_position[id];
                IdInfo idInfo = g_stockData.id_info[id];
                a_position.mul = idInfo.mul;
                a_position.bit = g_stockData.id_info[id].bit;
                long ma = g_stockData.id_info[id].magnification;
                if(ma==0)
                    return;

                a_position.buy_price = m.value("p").toVariant().toLongLong()                    ;
                a_position.volume_buy = m.value("v").toInt();
                a_position.sell_price = e.value("p").toVariant().toLongLong()                    ;
                a_position.volume_sell = e.value("v").toInt();
                if(a_position.volume_buy){
                    a_position.buy_profit = (price - a_position.buy_price )*a_position.volume_buy*a_position.mul/ma;
                }
                if(a_position.volume_sell){
                    a_position.sell_profit = ( a_position.sell_price -price)*a_position.volume_sell*a_position.mul/ma;

                }
            }
        }
    }
    g_signals.update_account_position(1);
}


MD_Client * g_client = 0;
