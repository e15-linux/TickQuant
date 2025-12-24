#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_file.h"

#include "trade_server.h"

#include "instrument_mgr.h"
#include "stock_msg.h"

#include "E15_system.h"

#include "E15_ini.h"

#include "stock_modules.h"
#include "callback_obj.h"

int sc_json_position(TS_PositionItem * pos,E15_Value * json)
{
	E15_Value * v = json->InsertAt(-1);
	v->InsertS("id")->SetData(pos->ins->nick_id);
	v->InsertS("multi")->SetData(pos->ins->info->product->Multiple);
	v->InsertS("LM")->SetData(pos->info->rate->margin->LongMarginRatio);
	v->InsertS("SM")->SetData(pos->info->rate->margin->ShortMarginRatio);
	v->InsertS("P")->SetData(pos->ins->depth->base.nPrice);
	v->InsertS("S")->SetData(pos->ins->depth->fix.PreSettlementPrice);
	E15_Value * pre = v->InsertS("pre");
	pre->InsertAt(-1)->SetData(pos->pre.volume_sell);
	pre->InsertAt(-1)->SetData(pos->pre.sell_price);
	pre->InsertAt(-1)->SetData(pos->pre.volume_buy);
	pre->InsertAt(-1)->SetData(pos->pre.buy_price);
	
	
	E15_Value * today = v->InsertS("today");
	today->InsertAt(-1)->SetData(pos->today.volume_sell);
	today->InsertAt(-1)->SetData(pos->today.sell_price);
	today->InsertAt(-1)->SetData(pos->today.volume_buy);
	today->InsertAt(-1)->SetData(pos->today.buy_price);
	return 0;
}

void build_json_position(E15_TradeUser * user,E15_Value * json)
{
	//E15_Value * v = json->InsertAt(-1);
	json->InsertS("base")->SetData(user->data->info->Equity);
	json->InsertS("Frozen")->SetData(user->data->info->FrozenMoney);
	json->InsertS("profit")->SetData(user->data->info->profit);
	json->InsertS("charge")->SetData(user->data->info->charge);

	E15_Value * pos = json->InsertS("pos");

	if( user->data->cb->position->Count() == 0 )
		return;
	user->data->cb->position->each( (int (*)(E15_Object *,void *))sc_json_position,pos);
}

int sc_json_task(TS_TaskItem * task,E15_Value * v);
void build_json_task(E15_TradeUser * user,E15_Value * v)
{
	if( user->data->cb->tasks->Count() == 0 )
		return;
	user->data->cb->tasks->each((int (*)(E15_Object * ,void * ))sc_json_task,v);
}

int do_json_user(E15_TradeUser * user,E15_Value * json)
{
	E15_Value * v = json->InsertAt(-1);
	v->InsertS("n")->SetData(user->data->info->username);
	v->InsertS("m")->SetData(user->data->info->capital);
	v->InsertS("mag")->SetData(user->data->info->magnification);
	v->InsertS("h")->SetData(user->data->info->uuid->h);
	v->InsertS("l")->SetData(user->data->info->uuid->l);
	v->InsertS("ok")->SetData(user->data->info->login_ok);

	return 0;
}

int do_json_user_cb(E15_TradeUserCallback * cb,E15_Value * json)
{
	return do_json_user(cb->user,json);
}
