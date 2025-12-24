#ifndef __Module_Msg_H
#define __Module_Msg_H

#include "E15_object.h"
#include "E15_string_array.h"
#include "E15_value.h"

enum TradeModuleMsg
{
	TradeModuleMsg_Init = 0,
	TradeModuleMsg_Start,
	TradeModuleMsg_Stop,
	TradeModuleMsg_Exit,
	TradeModuleMsg_AddUser,
	TradeModuleMsg_LoadUser,//从配置文件中加载
	TradeModuleMsg_UserStart,
	TradeModuleMsg_CheckTimer,

	TradeModuleMsg_ListUser,
	TradeModuleMsg_SelectUser,
	TradeModuleMsg_ReLogin,
	TradeModuleMsg_SyncInstrument,

	TradeModuleMsg_Broker = 1000,
	TradeModuleMsg_Depth,
	TradeModuleMsg_UpdateDominant,

};

class E15_TradeTriger;
class TradeModuleEventInit : public E15_Object
{
public:
	E15_TradeTriger * notify;
	E15_String user;
	E15_String group;

	E15_String arbitrage;//自定义套利配置

public:
	TradeModuleEventInit();
	virtual ~TradeModuleEventInit();
};

class E15_TradeUser;
class TradeModuleEventUserCall : public E15_Object
{
public:
	E15_TradeUser * user;
	int (*on_user)(E15_TradeUser * user,void * p);
	void * param;
	const char * user_filter;
	const char * broker;
	union
	{
		E15_Object * obj;
		E15_String * s;
		E15_StringArray * sa;
		E15_Value *vt;
	};

public:
	TradeModuleEventUserCall();
	virtual ~TradeModuleEventUserCall();
};


#endif
