#include "E15_system.h"
#include "E15_debug.h"

#include "stock_history.h"
#include "dia_base.h"
#include "kline_load.h"

KlineLoader::KlineLoader(E15_Dispatch * disp,fKlineLoaderReport f,void * obj,const char * db_conf)
{
	m_dispatch = disp;
	callback.f = f;
	callback.obj = obj;

	m_store = 0;
	InitDB(db_conf);
}

KlineLoader::~KlineLoader()
{
	delete m_store;
}

void KlineLoader::InitDB(const char * db_conf)
{
	m_engine.InitStore(db_conf);
	m_store = m_engine.CreateKline(1);
}

struct LoadKlineParam
{
	KlineLoaderCache * cache;
	E15_Zip	  * zip;
	E15_KlineMinCache * min_cache;
	MarketKlineFull   Kline_full;
	MarketKlineFix	  Kline_fix;
	MarketKlineDyn	  Kline_dyn;
	
	E15_StockDataUUID last_uuid;
};


//(E15_Queue * q,E15_QIF_Instrument * ins,MarketKlineData * Kline)
int KlineLoader_OnKline(LoadKlineParam * p,E15_QIF_Instrument * ins,const StockHistoryData * data)
{
	if( data->zip_flag )
	{
		p->min_cache = E15_StockCacheMgr::CreateKlineMinuteCache();
		p->min_cache->OnZipData(data->uid.day,data->uid.time,data->data,data->len,data->info);
		p->last_uuid.uuid = data->uid.uuid;
		p->cache->data->PutTail(p->min_cache);
		p->min_cache = 0;
		return 0;
	}
	//非压缩格式的数据,老的版本
	if( data->len < sizeof(MarketKlineData))
		return 0;
	MarketKlineData * Kline = (MarketKlineData*)data->data;
	do
	{
		//无效数据过滤
		if( Kline->base.nTime <=  23000999 )
			break; //夜盘2点半前有效数据
		if( Kline->base.nTime <  85500000 )
			return 0; //开盘前无数据
		if( Kline->base.nTime <= 113000999 )
			break; //开盘前无数据
		if( Kline->base.nTime <  130000000 )
			return 0; //11:30 ~13:00无数据
		if( Kline->base.nTime <= 150000999 )
			break;
		if( ins->nick_id[0] == 'T')
		{
			if( Kline->base.nTime <= 151500999 )
				break;
		}
		if( Kline->base.nTime < 205900000 )
			return 0;
	}while(0);

	do
	{
		if( !p->min_cache )
			break;
		if( (p->min_cache->cache->minute->day == data->uid.day)
			&& (p->min_cache->cache->minute->time == (data->uid.time - data->uid.time % 100000)) )
			break;
		p->min_cache->doZip(p->zip,ins->nick_id);
		p->cache->data->PutTail(p->min_cache);
		p->min_cache = 0;
	} while (0);
	
	if( !p->min_cache )
	{
		p->min_cache = E15_StockCacheMgr::CreateKlineMinuteCache();
//		p->q->PutTail(p->min_cache);
	}

	p->Kline_full.base = (MarketKlineBase2*)Kline;
	p->Kline_fix.OpenPrice = Kline->ext.OpenPrice;
	p->Kline_fix.PreClose = Kline->ext.PreClose;
	p->Kline_fix.PreOpenInterest = Kline->ext.PreOpenInterest;
	p->Kline_fix.PreSettlementPrice = Kline->ext.PreSettlementPrice;
	p->Kline_fix.SettlementPrice = Kline->ext.SettlementPrice;

	p->Kline_dyn.AveragePrice = Kline->ext.AveragePrice;
	p->Kline_dyn.HighestPrice =  Kline->ext.HighestPrice;
	p->Kline_dyn.LowerLimitPrice = Kline->ext.LowerLimitPrice ;
	p->Kline_dyn.LowestPrice =  Kline->ext.LowestPrice;
	p->Kline_dyn.UpperLimitPrice =  Kline->ext.UpperLimitPrice;
	p->Kline_full.base->dyn = p->Kline_dyn;
	p->Kline_full.bid_ask_cnt = 0; //原来都没有存放该数据
	p->Kline_full.bid_ask = Kline->bid_ask;

	p->last_uuid.uuid = p->Kline_full.base->uuid;
	p->min_cache->OnTick(&p->Kline_full);

	return 0;
}


#define Once_Load_Limit 4096

long KlineLoader::OnMessage(E15_Msg * msg)
{
	if( !m_store )
		return 0;

	if( msg->msg == 2 )
	{
		m_store->Flush(); //等同于Ping功能，保持数据库连接
		return 0;
	}

	if( !msg->params )
		return 0;

	KlineLoaderParam * p = (KlineLoaderParam *)msg->params;
	if( p->uuid.day > p->day_finish )
	{
		p->current->ret = 0;
		callback.f(p,callback.obj);
		return 0;
	}

	E15_StockDataUUID  range;
	range.day = p->day_finish;
	range.time = -1;

	LoadKlineParam load_param;
	load_param.cache = p->current;
	load_param.zip = &m_zip;
	load_param.Kline_full.fix = &load_param.Kline_fix;
	load_param.min_cache = p->min_cache;
	load_param.last_uuid.uuid = 0;

	p->current->ret = m_store->LoadKline((History_OnKline)KlineLoader_OnKline,&load_param,p->ins,p->uuid, range ,Once_Load_Limit);
	p->min_cache = load_param.min_cache;

	if( p->current->ret == -999  )
	{ //mysql 数据库 gone away
		//1秒后重新加载
		m_dispatch->SetTimer(this,0,0,1,0,1000,0,0,p,0);
		return 0;//继续等待加载
	}

	if( p->current->ret <  Once_Load_Limit )
	{ //没有更多数据了
		p->uuid.day =  E15_SystemApi::NextDate(p->day_finish);
	}
	else
	{
		if( load_param.last_uuid.uuid == 0 )
			p->uuid.day = E15_SystemApi::NextDate(p->day_finish);
		else
			p->uuid.uuid = load_param.last_uuid.uuid + 1;
	}

	if( p->uuid.day > p->day_finish )
	{
		if( p->min_cache )
		{
			p->min_cache->doZip(&m_zip,p->ins->nick_id);
			p->current->data->PutTail(p->min_cache);
			p->min_cache = 0;
		}
	}

	callback.f(p,callback.obj);
	return 0;
}
