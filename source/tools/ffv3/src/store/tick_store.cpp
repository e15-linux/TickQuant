#include "tick_store.h"

#include "E15_debug.h"
#include "E15_file.h"
#include "E15_stream.h"

#include "depth_load.h"
//#include "depth_loader_msg.h"
#include "broker_ctrl.h"


int is_letter(char ch)
{
	if( ch >= 'a' && ch <= 'z' )
		return 1;
	if( ch >= 'A' && ch <= 'Z' )
		return 1;

	return 0;
}

const char *  get_product_name(const char * id,char * product)
{
	E15_StringArray sa;
	sa.Split(id, ' ', 1);
	if( sa.Size() > 2 )
	{
		strcpy( product,sa.At(1)->c_str() );
		return product;
	}

	int pos = 0;

	while( *id )
	{
		if( !is_letter(*id ) )
			break;

		product[pos] = *id;
		pos++;

		if( pos > 30)
			return 0;

		id++;

	}

	while( *id )
	{
		//后面还有非数字字符，则不需要(导入数据出现问题)
		if( is_letter(*id ) )
			return 0;

		id++;
	}

	product[pos] = 0;
	return product;
}

int depth_OnInstrument(E15_InstrumentCache * stock,const InstrumentBaseInfo * ins,const ProductBaseInfo * pro,unsigned int  mangle_id)
{
	char product_buffer[32];
	const char * product_id = 0;
	if( pro && pro->id )
		product_id = pro->id;
	else
		product_id = get_product_name(ins->id,product_buffer);

	if( !product_id )
		return 0;

	E15_QIF_Product * product = stock->PeekProduct(product_id);
	if( !product )
	{
		E15_Debug::PrintfNT(0,"合约 %s 对应的产品(%s)配置未找到\n",ins->id,product_id);
		return 0;
	}

	stock->CheckInstrument(ins,&product->base);

	return 0;
}

struct Product_CallbackInfo
{
	E15_InstrumentCache * stock;
	E15_BrokerCtrl * time_ctrl;
	ProductBaseInfo p;
};

int do_OnProduct(Product_CallbackInfo * cb,const ProductBaseInfo * p)
{
	//p->trade_time.
	cb->p = *p;
	cb->p.minutes_map = cb->time_ctrl->GetMinuteMap(p->exchange,p->id)->MapData();
	cb->p.trade_time.open_time = cb->time_ctrl->get_open_time(p->nick_exchange, p->id);
	cb->p.trade_time.close_time = cb->time_ctrl->get_close_time(p->nick_exchange, p->id);
	cb->p.trade_time.night_close = cb->time_ctrl->get_night_time(p->nick_exchange, p->id);
	cb->p.trade_time.moning_open = cb->time_ctrl->get_moning_time(p->nick_exchange, p->id);

	cb->stock->InitProduct(&cb->p);

	return 0;
}

int Max_Load_Threads = 8;
int Load_Threads_Mask = 0x7;

void DepthLoaderReport(DepthLoaderParam *loader,E15_Dispatch * dp)
{
	//loader->report_msg_id = 0x10001;
	dp->Push(0,0,loader->report_msg_id,0,(E15_Object *)loader->owner,0);
}

TickStore::TickStore(E15_Dispatch * h)
{
	time_ctrl = CreateBrokerControl();
	time_ctrl->Init( "../ini/control.ini", "../ini/product.ini" );
	depth_handler = h;
    m_cache = Create_E15_InstrumentCache();

	m_dispatch = new E15_Dispatch*[Max_Load_Threads];
	m_loader = new DepthLoader*[Max_Load_Threads];

	int i;
	for(  i=0; i< Max_Load_Threads ; i++ )
	{
		m_dispatch[i] = new E15_Dispatch;
		m_loader[i] = new DepthLoader(m_dispatch[i],(fDepthLoaderReport)DepthLoaderReport,depth_handler);
	}


	zip_method = m_zip.Method(m_loader[0]->m_engine.zip_method);
	E15_Debug::Printf(0,"行情压缩格式:%d:%s\n",zip_method,m_loader[0]->m_engine.zip_method);

	for(  i=0; i< Max_Load_Threads ; i++ )
	{
		m_dispatch[i]->Start(m_loader[i],"tick行情加载");
	}

	m_cache->ReSort(0);

}

TickStore::~TickStore()
{
	int i;
	for(  i=0; i< Max_Load_Threads ; i++ )
	{
		m_dispatch[i]->Stop();
	}
	for(  i=0; i< Max_Load_Threads ; i++ )
	{
		delete m_dispatch[i];
		delete m_loader[i];
	}

	delete [] m_dispatch;
	delete [] m_loader;

	delete m_task;
	delete m_cache;
	delete time_ctrl;
}

int TickStore::ReloadDB(const char * db_path)
{
	int i;
    int flag = 0;
	for(  i=0; i< Max_Load_Threads ; i++ )
	{
		flag |= m_loader[i]->InitDB(db_path,1);
	}
    if( !flag )
        return 0;

    m_cache->RemoveAll();

	if( m_loader[0]->m_store )
	{
		Product_CallbackInfo cb;
		cb.p.minutes_map = 0;
		cb.stock = m_cache;
		cb.time_ctrl = time_ctrl;
		m_loader[0]->m_store->QueryProduct( (History_OnProduct)do_OnProduct, &cb);
		m_loader[0]->m_store->QueryInstrument( (History_OnInstrument)depth_OnInstrument, m_cache);
	}
    m_cache->ReSort(0);
	return 1;
}

int TickStore::LoadDepth(InstrumentTask * task )
{
	if( task->loader.is_loading )
		return 0;

	int index = task->ins->info->hash & Load_Threads_Mask;
	do
	{
		if( task->current_sub )
			break;
		task->current_sub = (InstrumentTaskReal *)task->sub_list->Head(0);
		if( !task->current_sub )
		{
			//DepthLoaderReport(&task->loader,depth_handler);
			return -1;
		}
		task->loader.ins = task->current_sub->ins;
		task->loader.uuid.day = task->current_sub->day_current;
		task->loader.uuid.time = 0;
		task->loader.day_finish = task->current_sub->day_finish;

	} while (0);
	

	task->loader.current = (DepthLoaderCache*)task->loader.cache_free->Head(0);
	if( !task->loader.current )
		return 1;//缓冲区用完了

	task->loader.current->ret = 0;
	E15_Id sender;
	E15_Id receiver;
	sender.h = task->owner->seq;
	sender.l = task->map_id;
	receiver.h = task->loader.uuid.day;
	receiver.l = task->loader.uuid.time;
	task->loader.is_loading = 1;
	
	m_dispatch[index]->Push(&sender,&receiver,1,0,&task->loader,0);
	return 1;
}

int TickStore::QueryDominant(DominantQueryParams * params)
{
	if( !m_loader[0]->m_store )
		return 0;
	return m_loader[0]->m_store->QueryDominant(params);
}

