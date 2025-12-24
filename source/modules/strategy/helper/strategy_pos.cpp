#include "strategy_pos.h"

#include <string.h>

#include "E15_debug.h"
#include "strategy_ins.h"

extern int g_backtest_mode;

E15_StrategyPos::E15_StrategyPos()
{
	ins_id = 0;
	req2 = 0;
	dt = 0;//
	req_str = &req_buffer;
	ins = 0;
	info = 0;

}

E15_StrategyPos::~E15_StrategyPos()
{

}


E15_StrategyPosRef::E15_StrategyPosRef()
{
	pos = 0;
	is_close = 0;
}

E15_StrategyPosRef:: ~E15_StrategyPosRef()
{
	pos = 0;
}

void  E15_StrategyPosRef::Reset()
{
	pos = 0;
	is_close = 0;
}


E15_Object * E15_StrategyPosRef_create(void * p)
{
	E15_StrategyPosRef * ref = new E15_StrategyPosRef;
	ref->pos = (E15_StrategyPos*)p;
	return ref;
}


E15_StrategyPosMgr::E15_StrategyPosMgr(long _id)
{
	m_record = Create_E15_TradeRecord(); //交易记录
	strategy_id = _id;

	res = new E15_Pool( E15_StrategyPosRef_create );

	total_profit = 0;

	limit = Create_E15_TradeLimit();
	memset(&vol_params,0,sizeof(vol_params));
	vol_params.errmsg = &errmsg;
}

E15_StrategyPosMgr::~E15_StrategyPosMgr()
{
	delete res;
	delete m_record;
	delete limit;
}


void E15_StrategyPosMgr::Init(E15_StrategyPlugin * p)
{
	plugin = p;
}

int E15_StrategyPosMgr::GetTradeLimit(E15_StrategyBundle * bundle,const TradeUUID2 * uuid)
{
	if (g_backtest_mode  )
		return 1;
	if( !bundle->cbdata->si->depth_ins->depth )
	{
		uuid_fmt.Reset();
		if( uuid )
			FormatTradeUUID2(uuid,&uuid_fmt);
		E15_Debug::Log(0,"开仓请求错误 id=[%s:%s] 主力标志(%d) 错误信息:%s\n",
				bundle->ins->nick_id,uuid_fmt.c_str(),
				bundle->ins->info->base->master_flag,
				"无有效行情" );
		return -1;
	}
	bundle->cbdata->si->check_day = bundle->ins->depth->base.nTradeDay;
	if( bundle->ins->info->base->ExpireDate != 0 )
	{
		if( bundle->cbdata->si->depth_ins->depth->base.nTradeDay >= bundle->ins->info->base->ExpireDate )
		{
			uuid_fmt.Reset();
			if( uuid )
				FormatTradeUUID2(uuid,&uuid_fmt);
			E15_Debug::Log(0,"开仓请求错误 id=[%s:%s] 主力标志(%d) 错误信息:%s\n",
					bundle->ins->nick_id,uuid_fmt.c_str(),
					bundle->ins->info->base->master_flag,
					"合约过期，停止交易" );
			return -1;
		}
	}

	vol_params.instrument = bundle->ins->nick_id;
	vol_params.product = bundle->ins->info->product->id;
	vol_params.master_flag = bundle->ins->info->base->master_flag;

	vol_params.direct = uuid->Direct;
	vol_params.overweight = uuid->overweight;
	vol_params.vol_ref = 0;

	int trade_volume = limit->GetTradeVolume(strategy_id,&vol_params);

	return trade_volume;
}

int E15_StrategyPosMgr::GetTradeLimit(E15_StrategyBundle * bundle,int Direct, unsigned int overweight,const TradeUUID2 * uuid)
{
	if (g_backtest_mode  )
		return 1;
	if( !bundle->cbdata->si->depth_ins->depth )
	{
		uuid_fmt.Reset();
		if( uuid )
			FormatTradeUUID2(uuid,&uuid_fmt);
		E15_Debug::Log(0,"开仓请求错误 id=[%s:%s] 当前合约主力标志(%d) 错误信息:%s\n",
				bundle->ins->nick_id,uuid_fmt.c_str(),
				bundle->ins->info->base->master_flag,
				"无有效行情" );
		return -1;
	}
	bundle->cbdata->si->check_day = bundle->ins->depth->base.nTradeDay;
	if( bundle->ins->info->base->ExpireDate != 0 )
	{
		if( bundle->cbdata->si->depth_ins->depth->base.nTradeDay >= bundle->ins->info->base->ExpireDate )
		{
			uuid_fmt.Reset();
			if( uuid )
				FormatTradeUUID2(uuid,&uuid_fmt);
			E15_Debug::Log(0,"开仓请求错误 id=[%s:%s] 当前合约主力标志(%d) 错误信息:%s\n",
					bundle->ins->nick_id,uuid_fmt.c_str(),
					bundle->ins->info->base->master_flag,
					"合约过期，停止交易" );
			return -1;
		}
	}

	vol_params.instrument = bundle->ins->nick_id;
	vol_params.product = bundle->ins->info->product->id;
	vol_params.master_flag = bundle->ins->info->base->master_flag;

	vol_params.direct = uuid->Direct;
	vol_params.overweight = uuid->overweight;
	vol_params.vol_ref = 0;

	int trade_volume = limit->GetTradeVolume(strategy_id,&vol_params);

	return trade_volume;
}

E15_Id E15_StrategyPosMgr::OpenTask(E15_StrategyBundle * bundle,const TradeUUID2 *uuid,const E15_StrategySignal * info,DiaType * dt ,E15_StrategyTradeItem * pos_xxx)
{
	E15_Id ret;
	const char * pos_type = "多仓";
	if( info->Direct < 0 )
		pos_type = "空仓";

	int trade_volume = info->volume;

	do
	{
		if(trade_volume > 0 )
			break;
		if( g_backtest_mode )
		{
			trade_volume = 1;
			break;
		}
		trade_volume = GetTradeLimit(bundle,uuid);
		if( trade_volume >= 0 )
			break;
		if( bundle->cbdata->si->app_bundle->triger )
		{
			if( bundle->cbdata->si->app_bundle->triger->IsBackTest() )
			{
				trade_volume = 1;
				break;
			}
		}
		if( uuid )
			FormatTradeUUID2(uuid,&uuid_fmt);
		E15_Debug::Log(0,"开仓请求错误 id=[%s:%s] 当前合约主力标志(%d) 错误信息:%s\n",
				bundle->ins->nick_id,uuid_fmt.c_str(),
				bundle->ins->info->base->master_flag,
				errmsg.c_str() );

		return ret;
	}while(0);

	price_str.FormatPrice(info->strategy_price, bundle->ins->info->product->magnification, bundle->ins->info->product->rounded);

	E15_StrategyPos * pos = new E15_StrategyPos;
	pos->info = bundle->cbdata->si;
	pos->ins = bundle->ins;
	pos->raw_uuid = *uuid;

	pos->hash = bundle->group->info->hash;

	//新版本接口
	SerializeWithInstrumentID(pos->req_str,bundle->ins->nick_id,sizeof(TradeTaskRequest2));
	int len = pos->req_str->Length();
	const char * ptr = pos->req_str->c_str();
	pos->ins_id = GetInstrumentAndData(ptr,len,(const char **)&pos->req2);


	pos->req2->version = 2;
	pos->req2->uuid = *uuid;

	pos->req2->uuid.src = 0;
	pos->req2->uuid.strategy = strategy_id;

	pos->req2->order_price = info->order_price;
	pos->req2->strategy_price = info->strategy_price;
	pos->req2->stop_price = info->stop_price;
	pos->req2->magnification = bundle->ins->info->product->magnification;
	if( info->volume > 0) //策略指定头寸优先
		pos->req2->volume = info->volume;
	else //配置指定头寸
		pos->req2->volume = trade_volume;

	pos->req2->Direct = info->Direct;
	pos->req2->multi = 0;
	pos->req2->trade_mode = info->trade_mode;
	pos->req2->reason = info->reason;
	pos->req2->close_index = 0;
	pos->req2->day = info->tick_seq.day;//ins->depth->base.nTradeDay;
	pos->req2->time = info->tick_seq.time;//ins->depth->base.nTime;
	pos->req2->price_tick = bundle->ins->info->product->price_tick;
	pos->req2->Multiple = bundle->ins->info->product->Multiple;
	
	pos->req2->userid.h = -1;
	pos->req2->userid.l = 0;

	pos->req2->dia_seq.uuid = info->dia_seq.uuid;


	unsigned int trading_day = uuid->date;
	do
	{
		if( !bundle->cbdata->si->depth_ins->depth )
			break;
		trading_day = bundle->cbdata->si->depth_ins->depth->base.nTradeDay;
		//开仓价格
		if( pos->req2->strategy_price != 0 )
			break;

		pos->req2->strategy_price = bundle->cbdata->si->depth_ins->depth->base.nPrice;
	} while (0);
	
	if( bundle->ins->info->product->exchange_type < FUTURE_HK_ )
	{
		pos->msg.Sprintf("%s|%7s[%u:%u/%d/%03d/%d]@[%u:%09u] 开仓价=%10s ",
			pos_type,pos->ins_id,pos->req2->uuid.strategy,pos->req2->uuid.subpolicy,pos->req2->uuid.level,pos->req2->uuid.seq,pos->req2->uuid.overweight,
			pos->req2->uuid.date,pos->req2->uuid.time,price_str.c_str() );
	}
	else
	{ //外盘
		pos->msg.Sprintf("%s|%15s[%u:%u/%d/%03d/%d]@[%u:%09u] 开仓价=%10s ",
			pos_type,pos->ins_id,pos->req2->uuid.strategy,pos->req2->uuid.subpolicy,pos->req2->uuid.level,pos->req2->uuid.seq,pos->req2->uuid.overweight,
			pos->req2->uuid.date,pos->req2->uuid.time,price_str.c_str() );

	}
	FormatTradeUUID2( &pos->req2->uuid,&pos->uuid_fmt);

	bundle->cbdata->si->pos_list->PutTail( pos );

	E15_StrategyPosRef * ref = 0;

	lock.Lock();

	do
	{
		ref = (E15_StrategyPosRef *) res->Alloc(0, &ret);
		if( !ref )
		{
			delete pos;
			pos = 0;
			break;
		}
		ref->pos = pos;
		pos->id.id = ret.id;
		pos->signal_id.id = info->signal_id.id;
	}while(0);

	lock.Unlock();

	if( !ref )
	{
		//资源不足，开仓失败
		//告警
		return ret;
	}

	pos->req2->req_task_id.id = ret.id;
	pos->dt = dt;

	E15_Debug::PrintfNT(0, "[策略]开%s\n",ref->pos->msg.c_str() );
	E15_Debug::Log(0, "[策略]开%s\n",ref->pos->msg.c_str() );

	m_record->RecordTask(bundle->ins->nick_id,bundle->ins->info->product->Multiple, bundle->ins->info->product->price_tick, ref->pos->req2, ref->pos->req2->strategy_price,trading_day);
	//提交给上层应用
	if( bundle->cbdata->si->app_bundle->triger )
		pos->reqid = bundle->cbdata->si->app_bundle->triger->OpenTask(bundle->cbdata->si->app_bundle, &pos->req2->uuid, info, dt,ref->pos);
	//避免该id被triger更改
	return ret;
}

E15_StrategyPosRef  * E15_StrategyPosMgr::PeekRef(E15_Id * id)
{
	E15_StrategyPosRef * ref = 0;
	lock.Lock();
	ref = (E15_StrategyPosRef *) res->Peek(id);
	lock.Unlock();
	return ref;
}

int E15_StrategyPosMgr::CloseTask(E15_StrategyBundle * bundle,E15_Id * id,const TradeUUID2	*req_id,const E15_StrategySignal * info,DiaType * dt,E15_StrategyTradeItem * pos)
{
	E15_StrategyPosRef * ref = 0;

	lock.Lock();
	ref = (E15_StrategyPosRef *) res->Peek(id);
	lock.Unlock();

	long long price = info->strategy_price;

	do
	{
		//开仓价格
		if( info->strategy_price != 0 )
			break;
		if( !bundle->cbdata->si->depth_ins->depth )
			break;
		price = bundle->cbdata->si->depth_ins->depth->base.nPrice;
	} while (0);

	if( !ref )
	{
		price_str.FormatPrice(price, bundle->ins->info->product->magnification, bundle->ins->info->product->rounded);

		const char * pos_type = "多仓";
		if( req_id->Direct < 0 )
			pos_type = "空仓";

		E15_Debug::Log(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] 平%s，price=%s， 非匹配的平仓请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,strategy_id,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type,price_str.c_str());
		return 1;
	}

	if( !dt )
		dt = ref->pos->dt;

	//更改平仓价格
	if( !ref->is_close )
		m_record->UpdateClose(ref->pos->ins_id,&ref->pos->req2->uuid,price,1,info->tick_seq.day,info->tick_seq.time,info->reason);


	int ret = 1;
	if( bundle->cbdata->si->app_bundle->triger )
		ret = bundle->cbdata->si->app_bundle->triger->CloseTask(bundle->cbdata->si->app_bundle, &ref->pos->reqid, &ref->pos->req2->uuid, info, dt,ref->pos);

	if( !ref->is_close )
	{
		long long profit = 0;
		if( ref->pos->req2->Direct > 0 )
		{
			profit = ( price - ref->pos->req2->strategy_price ) * bundle->ins->info->product->Multiple ;
			profit /= bundle->ins->info->product->magnification;
		}
		else
		{
			profit = ( ref->pos->req2->strategy_price - price ) * bundle->ins->info->product->Multiple ;
			profit /= bundle->ins->info->product->magnification;
		}

		if( ref->pos->req2->volume > 1 )
			profit *= ref->pos->req2->volume;

		close_price.FormatPrice(price, bundle->ins->info->product->magnification, bundle->ins->info->product->rounded);

		if( info->tick_seq.uuid != 0 )
			m_record->UpdateProfit(bundle->ins->nick_id, &ref->pos->req2->uuid,info->tick_seq.day,info->tick_seq.time, profit);
		else if( bundle->cbdata->si->depth_ins->depth )
			m_record->UpdateProfit(bundle->ins->nick_id, &ref->pos->req2->uuid,
					bundle->cbdata->si->depth_ins->depth->base.nActionDay,
					bundle->cbdata->si->depth_ins->depth->base.nTime,
					profit);

		bundle->total_profit += profit;
		total_profit += profit; //策略总平仓盈亏

		E15_Debug::PrintfNT(0,"[策略]平%s,平仓价=%10s @[%u:%09u] profit=%lld/%lld \n",ref->pos->msg.c_str(),close_price.c_str(),info->tick_seq.day,info->tick_seq.time,profit,bundle->total_profit);
		E15_Debug::Log     (0,"[策略]平%s,平仓价=%10s @[%u:%09u] profit=%lld/%lld \n",ref->pos->msg.c_str(),close_price.c_str(),info->tick_seq.day,info->tick_seq.time,profit,bundle->total_profit);
	}
	
	ref->is_close = 1;
	if( !ret )
		return 0;

	E15_StrategyPos * pos_del = ref->pos;

	lock.Lock();
	ref->pos = 0;
	pos_del->Remove();
	res->Recycle(id);
	lock.Unlock();

	delete pos_del;
	return 1;
}

void  E15_StrategyPosMgr::CancelOpen(E15_StrategyBundle * bundle,E15_Id * id,const TradeUUID2*req_id,E15_StrategyTradeItem * pos)
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;

	E15_StrategyPosRef * ref = 0;
	lock.Lock();
	ref = (E15_StrategyPosRef *) res->Peek(id);
	lock.Unlock();

	if( !ref )
	{
		const char * pos_type = "多仓";
		if( req_id->Direct < 0 )
			pos_type = "空仓";
		E15_Debug::Printf(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] %s 非匹配的撤单请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,req_id->strategy,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type);
		E15_Debug::Log(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] %s  非匹配的撤单请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,req_id->strategy,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type);
		return ;
	}

	bundle->cbdata->si->app_bundle->triger->CancelOpen(bundle->cbdata->si->app_bundle, &ref->pos->reqid, &ref->pos->req2->uuid,ref->pos);
}

unsigned int E15_StrategyPosMgr::Close(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * req_id,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos)
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return 0;
	E15_StrategyPosRef * ref = 0;

	lock.Lock();
	ref = (E15_StrategyPosRef *) res->Peek(open_id);
	lock.Unlock();

	if( !ref )
	{
		price_str.FormatPrice(order_price, bundle->ins->info->product->magnification, bundle->ins->info->product->rounded);

		const char * pos_type = "多仓";
		if( req_id->Direct < 0 )
			pos_type = "空仓";
		E15_Debug::Printf(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] 平%s，price=%s， 非匹配的部分平仓请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,strategy_id,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type,price_str.c_str());
		E15_Debug::Log(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] 平%s，price=%s， 非匹配的部分平仓请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,strategy_id,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type,price_str.c_str());
		return 0;
	}
	//更改平仓价格
	return bundle->cbdata->si->app_bundle->triger->Close(bundle->cbdata->si->app_bundle, &ref->pos->reqid, &ref->pos->req2->uuid,order_price,volume,mode,ref->pos);
}
//撤销所有平仓挂单
void E15_StrategyPosMgr::CancelClose(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * req_id,E15_StrategyTradeItem * pos)
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;
	E15_StrategyPosRef * ref = 0;
	lock.Lock();
	ref = (E15_StrategyPosRef *) res->Peek(open_id);
	lock.Unlock();

	if( !ref )
	{
		const char * pos_type = "多仓";
		if( req_id->Direct < 0 )
			pos_type = "空仓";
		E15_Debug::Printf(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] CancelClose%s， 非匹配的CancelClose请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,strategy_id,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type);
		E15_Debug::Log(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] CancelClose%s，非匹配的CancelClose请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,strategy_id,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type);
		return ;
	}
	bundle->cbdata->si->app_bundle->triger->CancelClose(bundle->cbdata->si->app_bundle,  &ref->pos->reqid,&ref->pos->req2->uuid,ref->pos);
}
//更改挂单价格(撤单，重挂)
void E15_StrategyPosMgr::ChangeOpenPrice(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * req_id,long long order_price,E15_StrategyTradeItem * pos)
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;
	E15_StrategyPosRef * ref = 0;
	lock.Lock();
	ref = (E15_StrategyPosRef *) res->Peek(open_id);
	lock.Unlock();

	if( !ref )
	{
		price_str.FormatPrice(order_price, bundle->ins->info->product->magnification, bundle->ins->info->product->rounded);

		const char * pos_type = "多仓";
		if( req_id->Direct < 0 )
			pos_type = "空仓";
		E15_Debug::Printf(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] CancelClose%s，price=%s， 非匹配的ChangeOpenPrice请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,strategy_id,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type,price_str.c_str());
		E15_Debug::Log(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] CancelClose%s，price=%s， 非匹配的ChangeOpenPrice请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,strategy_id,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type,price_str.c_str());
		return ;
	}
	ref->pos->req2->order_price = order_price;
	ref->pos->req2->strategy_price = order_price;
	bundle->cbdata->si->app_bundle->triger->ChangeOpenPrice(bundle->cbdata->si->app_bundle,  &ref->pos->reqid,&ref->pos->req2->uuid,order_price,ref->pos);
}

//所有未平仓的部分都需要重新挂单(先撤，再挂)
void E15_StrategyPosMgr::ChangeClosePrice(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * req_id,long long order_price,E15_StrategyTradeItem * pos)
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;
	E15_StrategyPosRef * ref = 0;
	lock.Lock();
	ref = (E15_StrategyPosRef *) res->Peek(open_id);
	lock.Unlock();

	if( !ref )
	{
		price_str.FormatPrice(order_price, bundle->ins->info->product->magnification, bundle->ins->info->product->rounded);

		const char * pos_type = "多仓";
		if( req_id->Direct < 0 )
			pos_type = "空仓";
		E15_Debug::Printf(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] CancelClose%s，price=%s， 非匹配的ChangeClosePrice请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,strategy_id,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type,price_str.c_str());
		E15_Debug::Log(0,"[策略][%u:%09u] %s [%u:%u/%d/%d/%d] CancelClose%s，price=%s， 非匹配的 ChangeClosePrice 请求(开仓请求可能被过滤)\n",
				req_id->date,req_id->time,
				bundle->ins->nick_id,strategy_id,req_id->subpolicy,req_id->level,req_id->seq,req_id->overweight,
				pos_type,price_str.c_str());
		return ;
	}
	bundle->cbdata->si->app_bundle->triger->ChangeClosePrice(bundle->cbdata->si->app_bundle,  &ref->pos->reqid,&ref->pos->req2->uuid,order_price,ref->pos);
}

void E15_StrategyPosMgr::ReOrder(E15_StrategyBundle * bundle,E15_Id * id,const TradeUUID2	*uuid,const E15_StrategySignal * info)
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;

	E15_StrategyPosRef * ref = 0;
	lock.Lock();
	ref = (E15_StrategyPosRef *) res->Peek(id);
	lock.Unlock();

	if( !ref )
		return ;

	if( bundle->cbdata->si->app_bundle->triger )
		ref->pos->reqid = bundle->cbdata->si->app_bundle->triger->OpenTask(bundle->cbdata->si->app_bundle, &ref->pos->req2->uuid, info, 0,ref->pos);
}

int E15_StrategyPosMgr::IsDisableOpen(E15_StrategyBundle * bundle,int Direct, unsigned int overweight)
{
	int trade_volume = GetTradeLimit(bundle,Direct,overweight,0);
	if( trade_volume >= 0 )
		return 0;

	return 1;
}

int E15_StrategyPosMgr::IsDisableOpen(E15_StrategyBundle * bundle,const TradeUUID2 * uuid) //当前配置是否允许开仓
{
	int trade_volume = GetTradeLimit(bundle,uuid);
	if( trade_volume >= 0 )
		return 0;

	return 1;
}

struct ListPostCallback
{
	void * cbdata;
	const char * filter;
	int (*OnPos)(E15_StrategyTradeItem * pos,void * cbdata);
	int cnt;
};

static int do_list_pos(E15_StrategyPosRef * ref,ListPostCallback * cb)
{
	if( cb->filter )
	{
		if( !strstr(ref->pos->ins_id,cb->filter) )
			return 0;
	}

	cb->cnt++;
	return cb->OnPos(ref->pos,cb->cbdata);
}

class PosToClear : public E15_QueueItem
{
public:
	E15_Id id;
};

struct PosClearParams
{
	E15_Queue * list;
	const char * filter;
	long long *total_profit;
};

static int do_clear_pos(E15_StrategyPosRef * ref,PosClearParams  * cb)
{
	if( cb->filter )
	{
		if( !strstr(ref->pos->ins_id,cb->filter) )
			return 0;
	}

	PosToClear * pos = new PosToClear;
	pos->id.id = ref->pos->id.id;
	cb->list->PutTail(pos);
	return 0;
}

long long E15_StrategyPosMgr::ResetPosById(const char * id_filter)
{
	PosClearParams cb;
	cb.filter = id_filter;
	cb.total_profit = &total_profit;
	cb.list = new E15_Queue(0,0);
	lock.Lock();
	res->each((int (*)(E15_Object *,void * ))do_clear_pos, &cb);

	PosToClear * pos = (PosToClear *)cb.list->RemoveHead(0);
	while( pos )
	{
		E15_StrategyPosRef * ref = (E15_StrategyPosRef *)res->Peek(&pos->id);
		if( ref )
		{
			E15_StrategyPos * pos_del = ref->pos;
			ref->pos = 0;
			pos_del->Remove();
			res->Recycle(&pos->id);
			delete pos_del;
		}
		delete pos;
		pos = (PosToClear *)cb.list->RemoveHead(0);
	}

	total_profit = 0;
	lock.Unlock();

	delete cb.list;
	return 0;
}

long long E15_StrategyPosMgr::ListPosById( int (*OnPos)(E15_StrategyTradeItem * pos,void * cbdata),void * cbdata, const char * id_filter)
{
	ListPostCallback cb;
	cb.cbdata = cbdata;
	cb.filter = id_filter;
	cb.OnPos = OnPos;
	cb.cnt = 0;

	lock.Lock();
	res->each((int (*)(E15_Object *,void * ))do_list_pos, &cb);
	lock.Unlock();

	return total_profit;
}

static int do_list_pos_p(E15_StrategyPosRef * ref,ListPostCallback * cb)
{
	if( cb->filter )
	{
		if( !strstr(ref->pos->ins->product->id,cb->filter) )
			return 0;
	}

	cb->cnt++;
	return cb->OnPos(ref->pos,cb->cbdata);
}

long long E15_StrategyPosMgr::ListPosByProduct( int (*OnPos)(E15_StrategyTradeItem * pos,void * cbdata),void * cbdata, const char * id_filter)
{
	ListPostCallback cb;
	cb.cbdata = cbdata;
	cb.filter = id_filter;
	cb.OnPos = OnPos;
	cb.cnt = 0;

	int ret = 0;
	lock.Lock();
	res->each((int (*)(E15_Object *,void * ))do_list_pos_p, &cb);
	lock.Unlock();

	return total_profit;
}

void E15_StrategyPosMgr::Open(E15_StrategyBundle * bundle,long long order_price,int direct,int volume)	//对价开仓，不关心任务，无关联平仓，
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;
	bundle->cbdata->si->app_bundle->triger->Open(bundle->cbdata->si->app_bundle, order_price,direct,volume);

}

void E15_StrategyPosMgr::Close(E15_StrategyBundle * bundle,long long order_price,int direct,int volume)	//对价平仓，不关心任务
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;
	bundle->cbdata->si->app_bundle->triger->Close(bundle->cbdata->si->app_bundle, order_price,direct,volume);
}

void E15_StrategyPosMgr::Notify(E15_StrategyBundle * bundle,const char  * json,long json_len)	//插件向admin发送一些配置信息
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;
	bundle->cbdata->si->app_bundle->triger->Notify(bundle->cbdata->si->app_bundle, json,json_len);
}

void E15_StrategyPosMgr::MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,const char  * json,long json_len)	//显示标记，可以是文字或者线、园、组合图形等
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;
	return bundle->cbdata->si->app_bundle->triger->MarkInfo(bundle->cbdata->si->app_bundle,info,json,json_len);
}

void E15_StrategyPosMgr::MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_String * json)
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;
	return bundle->cbdata->si->app_bundle->triger->MarkInfo(bundle->cbdata->si->app_bundle,info,json);
}

void E15_StrategyPosMgr::MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_Value * json) //mode:0删除，1新增，2：修改,record，是否需要记录
{
	if( !bundle->cbdata->si->app_bundle->triger )
		return ;
	return bundle->cbdata->si->app_bundle->triger->MarkInfo(bundle->cbdata->si->app_bundle,info,json);
}