#include <string.h>
#include <stdlib.h>

#include "E15_debug.h"
#include "E15_string.h"
#include "E15_string_array.h"
#include "E15_value.h"
#include "E15_server.h"

#include "console_cmd.h"
#include "E15_trade.h"
#include "stock_modules.h"

#include "trade_server_msg.h"
#include "trade_record.h"
#include "trade_limit.h"

#include "callback_obj.h"

void PluginCmd(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_PluginCmd;
	E15_String  * req = new E15_String;
	req->Strcpy(cmd);

	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, req, 1);
}

void plugin_EnableOpen(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_PluginEnableOpen;
	E15_String  * req = new E15_String;
	req->Strcpy(cmd);
	msg.status = 1;

	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, req, 1);
}

void plugin_DisableOpen(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_PluginDisableOpen;
	E15_String  * req = new E15_String;
	req->Strcpy(cmd);
	msg.status = 0;
	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, req, 1);
}

void plugin_EnableUserOpen(const char * cmd,void * p)
{
	if( !((E15_StockModuleBundle*)p)->current )
		return ;

	((E15_StockModuleBundle*)p)->current->data->cb->plugin->DisableOpen(0);
}

void plugin_DisableUserOpen(const char * cmd,void * p)
{
	if( !((E15_StockModuleBundle*)p)->current )
		return ;

	((E15_StockModuleBundle*)p)->current->data->cb->plugin->DisableOpen(1);
}

void PrintOrder(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_PrintOrder;
	E15_String * filter = 0;
	if( cmd[0] != 0 )
	{
		filter = new E15_String ;
		filter->Strcpy(cmd);
	}
	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, filter, 1);
}

void CancelOrder(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_CancelOrder;

	E15_StringArray sa;
	sa.Split(cmd,',',1);
	if( sa.Size() == 0 )
		return ;
	msg.receiver.l = sa.At(0)->ToInt();

	msg.receiver.h = msg.receiver.l;
	if( sa.Size() > 1 )
		msg.receiver.h = sa.At(1)->ToInt();

	if( msg.receiver.h < msg.receiver.l )
		return ;

	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, (E15_Object *)0, 0);
}

void ListTask(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_PrintTask;
	E15_String * filter = 0;
	if( cmd[0] != 0 )
	{
		filter = new E15_String ;
		filter->Strcpy(cmd);
	}
	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, filter, 1);
}

void CloseTask(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_CloseTask;

	E15_StringArray sa;
	sa.Split(cmd,',',1);
	if( sa.Size() == 0 )
		return ;
	msg.receiver.l = sa.At(0)->ToInt();

	msg.receiver.h = msg.receiver.l;
	if( sa.Size() > 1 )
		msg.receiver.h = sa.At(1)->ToInt();

	if( msg.receiver.h < msg.receiver.l )
		return ;

	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, (E15_Object *)0, 0);
}

void RemoveTask(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_RemoveTask;

	E15_StringArray sa;
	sa.Split(cmd,',',1);
	if( sa.Size() == 0 )
		return ;
	msg.receiver.l = sa.At(0)->ToInt();

	msg.receiver.h = msg.receiver.l;
	if( sa.Size() > 1 )
		msg.receiver.h = sa.At(1)->ToInt();

	if( msg.receiver.h < msg.receiver.l )
		return ;

	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, (E15_Object *)0, 0);
}

void OpenTask(const char * cmd,void * p)
{
	int i;
	int len;
	E15_String  key ;
	E15_String  val ;
	const char * pstr =0 ;
	TradeUUID2 uuid;
	TradeUUID2 * puuid = 0;
	E15_QIF_Instrument * ins = 0;

	for( i=0 ; i< 2;i++)
	{
		len = ((E15_StockModuleBundle*)p)->app->ArgK(&cmd,&pstr);
		if( len <= 0 )
			break;
		key.Memcpy(pstr,len);
		len = ((E15_StockModuleBundle*)p)->app->ArgV(&cmd,&pstr);
		if( len <= 0 )
		{
			E15_Debug::Printf(0,"参数错误，没有指定对应%s的值\n",key.c_str() );
			break;
		}

		val.Memcpy(pstr, len);
		if( key.Equal("ins") )
		{
			ins = ((E15_StockModuleBundle*)p)->cache->PeekInstrument(val.c_str() );
		}
		else if( key.Equal("uuid" ) )
		{
			E15_StringArray sa;
			sa.Split(&val, ',',0);
			int cnt = sa.Size();
			if ( cnt < 8 )
			{
				E15_Debug::Printf(0,"参数错误，uuid应该是8个字段,cnt=%d\n",sa.Size() );
				return ;
			}
			uuid.src = sa.At(0)->ToInt(); //一定是测试来的id
			uuid.strategy = sa.At(1)->ToInt();
			uuid.date = sa.At(2)->ToInt();
			uuid.time = sa.At(3)->ToInt();
			uuid.level = sa.At(4)->ToInt();
			uuid.seq = sa.At(5)->ToInt();
			uuid.Direct = sa.At(6)->ToInt();
			uuid.overweight = sa.At(7)->ToInt();
			uuid.subpolicy = 0;
			if( cnt == 9 )
				uuid.subpolicy = sa.At(8)->ToInt();
			puuid = &uuid;
		}
	}

	if( !ins )
		return ;

	if( !puuid )
		return ;

	if( !ins->ar_info )
	{
		((E15_StockModuleBundle*)p)->current->OpenTask(ins,puuid,0,uuid.Direct,0,0,0);
		return ;
	}

	//套利合约的交易，需要单独处理
}

const char * s_open_close[2] =
{
	"平",
	"开"
};

void pf_trade_history(TradeCallbackData * cb)
{
/*	E15_StockModuleBundle * b = (E15_StockModuleBundle*)cb->obj;
	E15_QIF_Instrument * ins = b->cache->PeekInstrument(cb->instrument);
	if( !ins )
		return ;*/
	const char * pos = "空仓";
	if( cb->open_close ) //开仓
	{
		if( cb->dir > 0 )
			pos = "多仓";
	}
	else //平仓
	{
		if( cb->dir < 0 )
			pos = "多仓";
	}


	E15_Debug::PrintfNT(0, "[%u:%u] %s %s%s %lld/%d \n",
			cb->daytime.day,cb->daytime.time,cb->instrument,
			s_open_close[cb->open_close & 0x1],pos,
			cb->price,cb->volume );
}

void TradeHistory(const char * cmd,void * p)
{
	if( !((E15_StockModuleBundle*)p)->current )
		return ;

	((E15_StockModuleBundle*)p)->current->data->history->LoadTrade(p, ((E15_StockModuleBundle*)p)->trading_day, pf_trade_history);
}

void doOpenCmd(E15_StockModuleBundle * bundle,const char * cmd ,int dir)
{
	if( !bundle->current )
		return ;
	E15_StringArray sa;
	sa.Split(cmd, ',', 1);
	if( sa.Size() == 0 )
		return ;
	const char * ins = sa.At(0)->c_str();
	E15_QIF_Instrument * ins_obj = bundle->cache->PeekInstrument(ins);
	if( !ins_obj )
		return ;
	int vol = 1;

	if( sa.Size() > 1 )
		vol = sa.At(1)->ToInt();

	if( vol < 1 )
		return ;
	long long price = 0;
	int mode = 2;
	if( sa.Size() > 2 )
	{
		double x = sa.At(2)->ToFloat();
		if( x > 0 )
			price = (x + 0.000000001) * ins_obj->info->product->magnification;
		else
			price = (x - 0.000000001) * ins_obj->info->product->magnification;

		mode = 1; //挂单模式
	}
	bundle->current->Open(ins, price, dir, vol, mode);
}

void OpenSell(const char * cmd,void * p)
{
	doOpenCmd((E15_StockModuleBundle*)p,cmd,-1);
}

void OpenBuy(const char * cmd,void * p)
{
	doOpenCmd((E15_StockModuleBundle*)p,cmd,1);
}

void doCloseCmd(E15_StockModuleBundle * bundle,const char * cmd,int dir)
{
	if( !bundle->current )
		return ;
	E15_StringArray sa;
	sa.Split(cmd, ',', 1);
	if( sa.Size() == 0 )
		return ;

	const char * ins = sa.At(0)->c_str();
	E15_QIF_Instrument * ins_obj = bundle->cache->PeekInstrument(ins);
	if( !ins_obj )
		return ;
	long long price = 0;
	int mode = 2;
	int vol = 0;
	if( sa.Size() > 1 )
		vol = sa.At(1)->ToInt();

	if( vol <= 0 )
		return ;

	if( sa.Size() > 2 )
	{
		price = (sa.At(2)->ToFloat() + 0.000000001) * ins_obj->info->product->magnification;
		mode = 1; //挂单模式
	}

	bundle->current->Close(ins, price, dir, vol, mode);
}

void CloseBuy(const char * cmd,void * p)
{
	doCloseCmd((E15_StockModuleBundle*)p,cmd,1);
}

void CloseSell( const char * cmd,void *p)
{
	doCloseCmd((E15_StockModuleBundle*)p,cmd,-1);
}

void CloseAll( const char * cmd,void *p)
{
	E15_StringArray sa;
	sa.Split(cmd, ':',1);
	if( sa.Size() != 2 )
		return ;
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_CloseAllPosition;

	msg.receiver.h = sa.At(0)->ToInt();
	msg.receiver.l = sa.At(1)->ToInt();

	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, (E15_Object*)0, 0);
}

void PrintSwitch(const char * cmd,void * p)
{
	((E15_StockModuleBundle*)p)->print_flag = !((E15_StockModuleBundle*)p)->print_flag;

	if( ((E15_StockModuleBundle*)p)->print_flag )
		E15_Debug::Printf(0, "!!! 行情打印总开关   开启\n");
	else
		E15_Debug::Printf(0, "!!! 行情打印总开关   关闭\n");

}
void PrintDepth(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_PrintDepth;
	E15_String * s = new E15_String;
	s->Strcpy(cmd);
	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, s, 1);
}

void PrintInstrument(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_PrintInstrument;
	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, (E15_Object*)0, 0);
}

void PrintRate(const char * cmd,void * p)
{
	if( !((E15_StockModuleBundle*)p)->current)
		return ;
	((E15_StockModuleBundle*)p)->current->PrintRate(cmd);//未完成 to be finish...
}

int do_list_user(E15_TradeUserCallback * cb,const char * param)
{
	const char * status = "离线";
	if( cb->user->data->info->status )
		status = "在线";
	char curr = ' ';
	if( cb->selected )
		curr = '*';
	E15_Debug::PrintfNT(0,"%c %16s | %10.2f | %12.4f |%s| %20s | %12s |%s(%s)\n",
			curr,cb->user->data->info->username ,
			cb->user->data->info->capital/10000.0,
			cb->user->data->info->money/10000 ,status,
			cb->user->data->info->apiname,
			cb->user->data->info->account,
			cb->user->data->info->broker_name,
			cb->user->data->info->trade_addr);

	return 0;
}

void ListUser(const char * cmd,void * p)
{
	E15_Debug::PrintfNT(0,"  %16s | %6s(万) | %8s(万) |状态| %20s | %12s |  柜台\n","用户名","本金","权益","接口类型","账号");

	((E15_StockModuleBundle*)p)->users->each((int (*)(E15_Object *,void *))do_list_user, (void *)cmd);

}

void SelectUser(const char * cmd,void * p)
{
	E15_TradeUser * u = ((E15_StockModuleBundle*)p)->trade->FindUser(cmd);
	if( !u )
	{
		E15_Debug::Printf(0, "未找到用户%s \n",cmd);
		return ;
	}
	if( ((E15_StockModuleBundle*)p)->current == u)
		return ;

	if( ((E15_StockModuleBundle*)p)->current )
		((E15_StockModuleBundle*)p)->current->data->cb->selected = 0;
	u->data->cb->selected = 1;
	((E15_StockModuleBundle*)p)->current = u;
	((E15_StockModuleBundle*)p)->app->SetPrompt(u->data->info->username);
	E15_Debug::Printf(0, "当前操作用户 %s \n",cmd);
}

void AddUser(const char * cmd,void * p)
{
	((E15_StockModuleBundle*)p)->trade->StartUser(cmd);
}

void Login(const char * cmd,void * p)
{
	//-name=显示名称 -broker=BrokerID -id=账号 -pwd=密码 -api=ctp|ess|bitmex -addr=柜台类型
	E15_String  key ;
	int len;
	const char * pstr =0 ;
	int i;

	E15_Value vt;

	for( i=0 ; i< 6;i++)
	{
		len = ((E15_StockModuleBundle*)p)->app->ArgK(&cmd,&pstr);
		if( len <= 0 )
		{
			break;
		}
		key.Memcpy(pstr,len);
		len = ((E15_StockModuleBundle*)p)->app->ArgV(&cmd,&pstr);
		if( len <= 0 )
		{
			E15_Debug::Printf(0,"参数错误，没有指定对应%s的值\n",key.c_str() );
			break;
		}

		vt.InsertS(key.c_str())->SetString(pstr, len);
	}

	const char * name = vt.BytesS("name",0);
	if( !name )
	{
		E15_Debug::Printf(0,"未指定用户名\n");
		return ;
	}
	const char * broker = vt.BytesS("broker",0);
	if( !broker )
	{
		E15_Debug::Printf(0,"未指定BrokerID\n");
		return ;
	}
	const char * id = vt.BytesS("id",0);
	if( !id )
	{
		E15_Debug::Printf(0,"未指定期货公司账户id\n");
		return ;
	}
	const char * pwd = vt.BytesS("pwd",0);
	if( !pwd )
	{
		E15_Debug::Printf(0,"未指定期货公司账户id的密码\n");
		return ;
	}
	const char * api = vt.BytesS("api",0);
	if( !api )
	{
		api = "ctp";
		E15_Debug::Printf(0,"！！！！未指定接口类型，默认使用ctp\n");
	}
	const char * addr = vt.BytesS("addr",0);
	if( !addr )
	{
		addr = "auth_work";
		E15_Debug::Printf(0,"！！！！未指定前置接口地址类型，默认使用 auth_work\n");
	}
	((E15_StockModuleBundle*)p)->trade->Login(name, broker, id, pwd, addr, api);
}

void Restart(const char * cmd,void * p)
{
	((E15_StockModuleBundle*)p)->trade->ReLogin(cmd);
}

void SetInitMoney(const char * cmd,void * p)
{
	if( !((E15_StockModuleBundle*)p)->current)
		return ;
	((E15_StockModuleBundle*)p)->current->SetInitMoney(atof(cmd) );
}

void PositionInfo(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_PrintPosition;
	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, (E15_Object*)0, 0);

/*	if( !((E15_StockModuleBundle*)p)->current)
		return ;
	((E15_StockModuleBundle*)p)->current->QryPositionInfo();*/

}

void PrintDominant(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_PrintProduct;
	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, (E15_Object*)0, 0);
}


void PrintfStrategy(const char * cmd,void * p)
{
	unsigned int strategy_id = atoi(cmd);
	((E15_StockModuleBundle*)p)->current->data->limit->PrintfStrategy(strategy_id,((E15_StockModuleBundle*)p)->cache,0);
}

void PrintfVolume(const char * cmd,void * p)
{
	unsigned int strategy_id = atoi(cmd);
	((E15_StockModuleBundle*)p)->current->data->limit->Printf(strategy_id,((E15_StockModuleBundle*)p)->cache,0);
}

void PrintfProduct(const char * cmd,void * p)
{
	unsigned int strategy_id = atoi(cmd);
	((E15_StockModuleBundle*)p)->current->data->limit->PrintfProduct(strategy_id,((E15_StockModuleBundle*)p)->cache,0);
}

void PrintfInstrument(const char * cmd,void * p)
{
	unsigned int strategy_id = atoi(cmd);
	((E15_StockModuleBundle*)p)->current->data->limit->PrintfInstrument(strategy_id,((E15_StockModuleBundle*)p)->cache,0);
}

long parse_strategy_json(const char * cmd,E15_String * cmd_json)
{
	const char * json = cmd;
	long ret = 0;
	while( *json )
	{
		if( *json == '=' )
			break;
		ret *= 10;
		ret += *json - '0';
		json++;
	}
	if( !*json )
		return 0;
	json++;
	cmd_json->Strcpy(json);
	return ret;
}

void SetStrategy(const char * cmd,void * p)
{
	E15_String * cmd_json = new E15_String;
	int strategy_id = parse_strategy_json(cmd,cmd_json);
	if( strategy_id > 0)
		((E15_StockModuleBundle*)p)->current->data->limit->SetStrategy(strategy_id,cmd_json);
	delete cmd_json;
}

void SetVolume(const char * cmd,void * p)
{
	E15_String * cmd_json = new E15_String;
	int strategy_id = parse_strategy_json(cmd,cmd_json);
	if( strategy_id > 0)
		((E15_StockModuleBundle*)p)->current->data->limit->SetItem(strategy_id,cmd_json);
	delete cmd_json;
}

void UpdateDominant(const char * cmd,void * p)
{
	E15_ServiceCmd msg;
	msg.cmd = TradeServerMsg_UpdateDominant;
	((E15_StockModuleBundle*)p)->server->SelfCall(0, &msg, (E15_Object*)0, 0);
}



