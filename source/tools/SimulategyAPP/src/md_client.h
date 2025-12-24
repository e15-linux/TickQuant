#ifndef __MD_Client_H
#define __MD_Client_H

#include "E15_client.h"
#include "E15_value.h"
#include "E15_map.h"
#include "E15_thread.h"
#include "E15_zip.h"
#include<E15_log.h>
#include"stock_msg.h"

#include <E15_queue.h>
#include "E15_value.h"
#include<QJsonArray>

class E15_Timer;

class MD_Client : public E15_Client
{
public:
	MD_Client();
	virtual ~MD_Client();

	virtual void OnLoginOk(E15_ClientInfo * user,E15_String *& json) ;
	virtual int OnLogout(E15_ClientInfo * user);
	virtual int OnLoginFailed(E15_ClientInfo * user,int status,const char * errmsg);

	virtual void OnRequest(E15_ClientInfo * user,E15_ClientMsg * cmd,E15_String *& json);
	virtual void OnResponse(E15_ClientInfo * user,E15_ClientMsg * cmd,E15_String *& json);
	virtual void OnNotify(E15_ClientInfo * user,E15_ClientMsg * cmd,E15_String *& json);

    void unZip(E15_String*);
    //trade操作
    void resolve_user_position();//帐户所有持仓，包含非策略
    void resolve_id_list(E15_String* );
    void resolveIdAttributeList();//解析合约分类
    void resolve_id_attribute(QJsonArray,int,QString);
    void resolve_strategy_item();
    void reslove_list_user();
    void resolve_position(QString);
    void resolve_account_strategy_list();
    void resolve_trade_history();
    void resolve_set_instrument(int);
    void resolve_open_trade(E15_String* json);
    void resolve_close_trade(E15_String* json,QString);
    void resolve_product(int);
    void resolve_set_user(E15_String* json);

    //帐户操作
    void resolve_all_strategys();//登陆解析收到的策略服务器列表
    void resolve_strategy_position(int ,QString);//解析策略持仓
    void resolve_strategy_open(E15_String* json);
    void resolve_strategy_close(E15_String* json,QString close_time);

public:
	void Lock();
	void Unlock();
    E15_Lock  			m_lock;
    void write_account();
    void read_account();
private:
	E15_ValueTable   	m_vt;


	E15_Zip 				m_unzip;
	E15_String			m_unzip_buffer;
    E15_Log m_log;
};

extern MD_Client * g_client;
//extern E15_Id   * g_history_srv;

#endif
