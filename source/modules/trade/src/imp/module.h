#ifndef __Module_H
#define __Module_H

#include "E15_trade.h"
class TradeModuleHandler;
class E15_Dispatch;

class E15_TradeModuleHelper : public E15_TradeModule
{
public:
	E15_TradeModuleHelper();
	virtual ~E15_TradeModuleHelper();

	virtual void Init(E15_TradeTriger * notify,int quote_only,const char * arbitrage_file = 0,const char * def_quote_engine = 0 );
	virtual void Start(const char * start_user,const char * group);
	virtual void Stop();

	virtual void StartUser(const char * username) ;//开启已经配置好的用户
	// api = "ctp" /* ctp|simnow|rhzg|YS|IB|ess */
	//const char * addr_type = "auth_work"/*主席？次席？auth_work
	virtual E15_TradeUser * Login(const char * username,const char * broker,const char * id,const char * pwd,const char * addr_type ,const char * api) ;


	virtual void AddUser(const char * broker,const char * username,const char * id,const char * pwd,long money,
			const char * type = "主席"/*主席？次席？*/,const char * api = "ctp" /* ctp?simnow?bitmex... */,const char * sub_api = "auth_work",const char * auth_key = "CFFT");

	virtual E15_TradeUser * FindUser(const char * name);
	virtual E15_TradeUser * FindUser(const E15_Id * user_id);

	virtual void EachUser( int (*on_user)(E15_TradeUser * user,void * p),void * param ,const char * user_filter,const char * broker = 0);

	//外接其他行情服务器时
	virtual void doTick(E15_String *& depth,int history_flag); //depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData)
	virtual void doRequest(long msgid,long submsg,const E15_Id *user,E15_String *& req);
	virtual void doUpdateDomain();

	//支持自定义套利合约的模式
	virtual void ReLogin(const char * name);
	virtual void SyncInstrument( E15_Value *& vt);
private:
	TradeModuleHandler * m_handler;
	E15_Dispatch * m_dispatch;
};


#endif
