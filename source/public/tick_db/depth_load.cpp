#include <string.h>
#include "E15_system.h"
#include "E15_debug.h"

#include "stock_history.h"
#include "dia_base.h"
#include "depth_load.h"
#include "zip_store_api.h"
#include "E15_file.h"

DepthLoader::DepthLoader(E15_Dispatch * disp,fDepthLoaderReport f,void * obj)
{
	m_dispatch = disp;
	callback.f = f;
	callback.obj = obj;
	m_store = 0;
	m_zip = 0;
}

DepthLoader::~DepthLoader()
{
	delete m_store;
	delete m_zip;
}

int DepthLoader::InitDB(const char * db_conf_ini,int unzip_flag)
{
	if( db_conf.Equal(db_conf_ini) )
		return 0;
	db_conf = db_conf_ini;

	delete m_store;
	m_store = 0;

	if( E15_FileApi::Type(db_conf_ini) == 0 )
	{
		m_engine.InitSqliteDepth(db_conf_ini);
	}
	else
	{
		m_engine.InitStore(db_conf_ini);
	}
	if( unzip_flag )
	{
		if( !m_zip )
			m_zip = new E15_Zip;
		m_zip->Method(m_engine.zip_method);
	}
	else
	{
		delete m_zip;
		m_zip = 0;
	}
	
	m_store = m_engine.CreateDepth(1);
	return 1;
}

struct LoadDepthParam
{
	DepthLoaderCache * cache;

	MarketDepthFull   depth_full;
	MarketDepthFix	  depth_fix;
	MarketDepthDyn	  depth_dyn;
	
	E15_StockDataUUID last_uuid;
	E15_Zip * zip;
	E15_String * buffer;
	unsigned int minute;
	E15_DepthMinBlock * zip_block;
	int kinfo_index;
	long long iVolume;
	DepthLoaderParam * p;
};

int load_on_unzip_depth(const char *ins_id,MarketDepthFull * depth,LoadDepthParam * p)
{
	//按分钟拆解数据
	depth->minute->minute = p->p->ins->product->Minute(depth->base->nTime);
	if( !p->zip_block || p->minute != depth->minute->minute )
	{
		p->minute = depth->minute->minute;
		p->zip_block = new E15_DepthMinBlock;
		p->zip_block->buffer = new E15_String;
		p->cache->data->PutTail(p->zip_block);
		p->zip_block->buffer->Resize(sizeof(DepthMinBlockInfo),0);
		p->zip_block->info = (DepthMinBlockInfo*)p->zip_block->buffer->c_str();
		p->zip_block->info->fix = *depth->fix;
		p->zip_block->info->minute.day = depth->base->nActionDay;
		p->zip_block->info->minute.time = p->minute*1000;
		p->zip_block->items.item_cnt = 0;
	}
	do
	{
		/* code */
		if( depth->base->tick_volume != 0 )
			break;
		if( depth->base->nTradeDay != p->p->tradingDay )
			break;
		depth->base->tick_volume = depth->base->iVolume - p->p->iVolume;
	} while (0);
	
	p->p->iVolume = depth->base->iVolume;
	p->p->tradingDay = depth->base->nTradeDay;

	p->zip_block->buffer->Memcat((const char *)depth->base,sizeof(MarketDepthBase2));
	p->zip_block->items.item_cnt++;

	return 0;
}

int load_on_unzip_kinfo(const char *ins_id,const DiaKlineInfo * kinfo,LoadDepthParam * p)
{
	E15_DepthMinBlock * block = (E15_DepthMinBlock*)p->cache->data->At(p->kinfo_index,0);
	const char * ptr = block->buffer->c_str();
	block->info = (DepthMinBlockInfo*)ptr;
	block->info->kinfo = *kinfo;

	return 0;
}

int update_depth_block(E15_DepthMinBlock * block,int * k_info_cnt)
{
	const char * ptr = block->buffer->c_str();
	block->info = (DepthMinBlockInfo*)ptr;
	block->items.depth = (MarketDepthBase2 *)(ptr + sizeof(DepthMinBlockInfo));

	if( *k_info_cnt )
		return 0;

	if( block->items.item_cnt < 1 )
		return 0;
	//需要更新kInfo
	MarketDepthBase2 * depth = block->items.depth;
	block->info->kinfo.day_time = depth->suid;
	block->info->kinfo.uuid = depth->suid;

	block->info->kinfo.data.open_item.price = depth->nPrice;
    block->info->kinfo.data.open_item.date = depth->nActionDay;
    block->info->kinfo.data.open_item.time = depth->nTime;
    block->info->kinfo.data.open_item.seq = depth->nTime;

	block->info->kinfo.data.max_item = block->info->kinfo.data.open_item;
	block->info->kinfo.data.min_item = block->info->kinfo.data.open_item;

	for( int i=1; i< block->items.item_cnt; i++ )
	{
		depth = block->items.depth + i;
		if( depth->nPrice > block->info->kinfo.data.max_item.price )
		{
			block->info->kinfo.data.max_item.price = depth->nPrice;
			block->info->kinfo.data.max_item.time = depth->nTime;
			block->info->kinfo.data.max_item.seq = depth->nTime;
		}
		else if( depth->nPrice < block->info->kinfo.data.min_item.price )
		{
			block->info->kinfo.data.min_item.price = depth->nPrice;
			block->info->kinfo.data.min_item.time = depth->nTime;
			block->info->kinfo.data.min_item.seq = depth->nTime;
		}
	}

	depth = block->items.depth + (block->items.item_cnt -1);

	block->info->kinfo.data.close_item.price = depth->nPrice;
    block->info->kinfo.data.close_item.date = depth->nActionDay;
    block->info->kinfo.data.close_item.time = depth->nTime;
    block->info->kinfo.data.close_item.seq = depth->nTime;

    block->info->kinfo.data.nVolume = depth->iVolume;		//总成交量
    block->info->kinfo.data.nTurnover = depth->iTurnover;		//总成交额
    block->info->kinfo.data.OpenInterest = depth->OpenInterest;	//持仓量
	return 0;
}

//(E15_Queue * q,E15_QIF_Instrument * ins,MarketDepthData * depth)
int DepthLoader_OnDepth(LoadDepthParam * p,E15_QIF_Instrument * ins,const StockHistoryData * data)
{
	if( p->zip )
	{
		//UnzipDepth(E15_Zip * zip,void * cbdata,on_unzip_depth call_func,const char * data,int len,E15_String * buffer = 0);
		E15_StockZipHelper::UnzipDepth(p->zip,p,(on_unzip_depth)load_on_unzip_depth,data->data,data->len,p->buffer);
		int k_info_cnt = E15_StockZipHelper::UnzipKinfo(p->zip,p,(on_unzip_kinfo)load_on_unzip_kinfo,data->kinfo,data->kinfo_len);
		p->cache->data->each((int (*)(E15_Object *,void *))update_depth_block,&k_info_cnt);//更新数据
		p->last_uuid.uuid = data->uid.uuid;
		return 0;
	}

	E15_DepthZipBlock * zip_block = new E15_DepthZipBlock;
	zip_block->min_cnt = data->minute_cnt;
	zip_block->item_cnt = data->item_cnt;
	zip_block->uid.uuid = data->uid.uuid;
	
	zip_block->depth.Memcpy(data->data,data->len);
	zip_block->kinfo.Memcpy(data->kinfo,data->kinfo_len);

	p->last_uuid.uuid = data->uid.uuid;
	p->cache->data->PutTail(zip_block);

	return 0;
}

#define Once_Load_Limit 4096

long DepthLoader::OnMessage(E15_Msg * msg)
{
	if( !m_store )
		return 0;

	if( msg->msg == 2 )
	{
		m_store->Flush(); //等同于Ping功能，保持数据库连接
		return 0;
	}
	if( msg->msg == 3 )
	{
		//取消加载，一般是需要停止某个任务
		DepthLoaderParam * p = (DepthLoaderParam *)msg->params;
		p->uuid.day =  E15_SystemApi::NextDate(p->day_finish);
		callback.f(p,callback.obj);
		return 0;
	}

	if( !msg->params )
		return 0;

	DepthLoaderParam * p = (DepthLoaderParam *)msg->params;
	if( p->uuid.day > p->day_finish )
	{
		p->current->ret = 0;
		callback.f(p,callback.obj);
		return 0;
	}

	E15_StockDataUUID  range;
	range.day = p->day_finish;
	range.time = -1;

	E15_String unzip_buffer;
	LoadDepthParam load_param;
	load_param.cache = p->current;
	load_param.depth_full.fix = &load_param.depth_fix;
	load_param.last_uuid.uuid = 0;
	load_param.zip = m_zip;
	load_param.minute = 0;
	load_param.zip_block = 0;
	load_param.kinfo_index = 0;
	load_param.buffer = &unzip_buffer;
	load_param.p = p;

	p->current->ret = m_store->LoadDepth((History_OnDepth)DepthLoader_OnDepth,&load_param,p->ins,p->uuid, range ,Once_Load_Limit);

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

	callback.f(p,callback.obj);
	return 0;
}
