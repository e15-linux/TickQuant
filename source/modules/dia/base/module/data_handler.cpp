#include <string.h>

#include "data_handler.h"
#include "stock_msg.h"

#include "dia_base.h"
#include "dia_pri.h"

#include "dia_factory.h"
#include "zip_store_api.h"

DiaDepthHandlerParam::DiaDepthHandlerParam()
{
	bundle = 0;

	master_month = 0;
	zip_flag = 0;

	first_flag = 0;
	obj = 0;
}

DiaDepthHandlerParam::~DiaDepthHandlerParam()
{
	delete obj;
}

DiaDepthHandler::DiaDepthHandler(int idx,DiaTypeMap * dia,DiaPluginMgr * plugins)
{
	m_factory = new DiaFactoryHelper(plugins);
	m_factory->InitHandler(dia);
	m_zip.Method("zstd");
	zip_method = 2;
}

DiaDepthHandler::~DiaDepthHandler()
{
	delete m_factory;
}

void do_ResetDiaBundle(E15_DiaBundle * bundle);

long DiaDepthHandler::OnInit(E15_Msg * msg)
{
	E15_DiaBundle * p = (E15_DiaBundle*)msg->params;
	if( !p->info )
	{
		InstrumentDiaInfo * ii = new InstrumentDiaInfo;
		p->SetData(ii, del_InstrumentDiaInfo);
		ii->dd.bundle = p;
	}

	if ( p->info->cnt < (unsigned int)(m_factory->m_dia.CountAll()+1 ) )
		m_factory->Init4Instrument(p);

	do_ResetDiaBundle(p);
	return 0;
}

long DiaDepthHandler::OnDepth(E15_Msg * msg)
{
	DiaDepthHandlerParam * p = (DiaDepthHandlerParam*)msg->params;

	if( !p->bundle->info )
	{
		//先初始化处理器
		InstrumentDiaInfo * ii = new InstrumentDiaInfo;
		p->bundle->SetData(ii, del_InstrumentDiaInfo);
		ii->dd.bundle = p->bundle;
	}

	if ( p->bundle->info->cnt < (unsigned int)(((DiaFactoryHelper*)m_factory)->m_dia.CountAll()+1 ) )
		m_factory->Init4Instrument(p->bundle);


	delete p->bundle->info->depth_buffer;
	p->bundle->info->depth_buffer = p->depth;
	p->depth = 0;

    const char * id = 0;
    MarketDepthData2 * depth = 0;
    int data_len = Decode_InstrumentPreData(p->bundle->info->depth_buffer->c_str(),p->bundle->info->depth_buffer->Length(),&id,(const char **)&depth);

	p->bundle->info->dd.history_flag = msg->submsg;

	p->bundle->info->full_depth_buffer.bid_ask_cnt = 0;
	p->bundle->info->full_depth_buffer.bid_ask = 0;
	p->bundle->info->full_depth = &p->bundle->info->full_depth_buffer;

	while( data_len >= (long)sizeof(MarketDepthData2) )
	{
		p->bundle->info->full_depth_buffer.base = &depth->base;
		p->bundle->info->full_depth_buffer.fix  = &depth->fix;
		p->bundle->info->minute.minute = depth->minute.minute;

		m_factory->OnTick(p->bundle,p->bundle->info->full_depth,msg->submsg);
		data_len -= sizeof(MarketDepthData2);
		depth++;
	}

	return 0;
}

struct DiaDepthHandlerCallback
{
	DiaFactoryHelper * m_factory;
	DiaDepthHandlerParam * p;
	int history_flag;
};

int DiaDepthHandler_on_unzip_depth(const char *ins_id, MarketDepthFull * depth,DiaDepthHandlerCallback * cb)
{
	if( depth->base->AveragePrice == 0 )
		return 0;//期货里面，当该值为0,仅仅挂单量变化，并没有新成交，历史行情回测可以不处理。

	depth->minute->minute = cb->p->bundle->ins->product->Minute(depth->base->nTime);
	cb->p->bundle->info->full_depth = depth;
	cb->m_factory->OnTick(cb->p->bundle,depth,cb->history_flag);
	return 0;
}

void DiaDepthHandler::doZipDepth(DiaDepthHandlerParam * p,int history_flag)
{
	if( !p->bundle->info )
	{
		//先初始化处理器
		InstrumentDiaInfo * ii = new InstrumentDiaInfo;
		p->bundle->SetData(ii, del_InstrumentDiaInfo);
		ii->dd.bundle = p->bundle;
	}

	if ( p->bundle->info->cnt < (unsigned int)(((DiaFactoryHelper*)m_factory)->m_dia.CountAll()+1 ) )
		m_factory->Init4Instrument(p->bundle);

	//需要解压缩
	if( !p->bundle->info->depth_buffer )
		p->bundle->info->depth_buffer = new E15_String;

	p->bundle->info->dd.history_flag = history_flag;

	DiaDepthHandlerCallback cb;
	cb.history_flag = history_flag;
	cb.m_factory = m_factory;
	cb.p = p;

	E15_StockZipHelper::UnzipDepth(&cb,(on_unzip_depth)DiaDepthHandler_on_unzip_depth,p->depth->c_str(),p->depth->Length(),p->bundle->info->depth_buffer);
}

long DiaDepthHandler::OnDepthZip(E15_Msg * msg)
{
	DiaDepthHandlerParam * p = (DiaDepthHandlerParam*)msg->params;
	if( zip_method != p->zip_flag )
	{
		zip_method = p->zip_flag;
		m_zip.Method(zip_method);
	}	

	doZipDepth(p,msg->submsg);

	return 0;
}

long DiaDepthHandler::OnDepthMinCache(E15_Msg * msg)
{
	DiaDepthHandlerParam * p = (DiaDepthHandlerParam*)msg->params;
	if( !p->bundle->info )
	{
		//先初始化处理器
		InstrumentDiaInfo * ii = new InstrumentDiaInfo;
		p->bundle->SetData(ii, del_InstrumentDiaInfo);
		ii->dd.bundle = p->bundle;
	}

	if ( p->bundle->info->cnt < (unsigned int)(((DiaFactoryHelper*)m_factory)->m_dia.CountAll()+1 ) )
		m_factory->Init4Instrument(p->bundle);

	p->bundle->info->dd.history_flag = msg->submsg;
	m_factory->OnTick(p->bundle,p->block,msg->submsg);
	return 0;
}

struct DiaDepthHandler_DiaCallback
{
	DiaDepthHandlerParam * p;
	DiaFactoryHelper * factory;
	E15_StockDataUUID xx;
	int first;
	DiaType * dt;
	DiaKlineData * kline;
};


int DiaDepthHandler_on_unzip_dia(const char *ins_id,const DiaDataBase * kbase,const DiaKline * kinfo,DiaDepthHandler_DiaCallback * cb)
{
	cb->kline->base = *kbase;
	cb->kline->kdata = *kinfo;
	do
	{
		if( !cb->p->first_flag )
			break;//非从头加载，则可能是数据异常，直接丢弃处理即可
		if( !cb->first)
			break;
		cb->first = 0;

		cb->xx.day = kinfo->open_item.date;
		cb->xx.time = kinfo->open_item.time;

		//比较旧的数据出现，需要重置处理器，从头开始计算数据
		for( unsigned int i=0; i< cb->p->bundle->info->cnt; i++)
		{
			if(!cb->p->bundle->info->handlers[i] )
				continue;
			if( cb->p->bundle->info->handlers[i]->m_pri->dt_self->bar_type > BarType_DayK )
				continue;
			if( cb->p->bundle->info->handlers[i]->m_pri->dt_self->bar_type < BarType_Tick )
				continue;

			if( cb->xx.uuid > cb->p->bundle->info->first[cb->p->bundle->info->handlers[i]->m_pri->dt_self->bar_type - cb->factory->bar_type[0]->bar_type].uuid )
				continue ;

			cb->p->bundle->info->first[cb->p->bundle->info->handlers[i]->m_pri->dt_self->bar_type - cb->factory->bar_type[0]->bar_type].uuid = cb->xx.uuid;

			cb->p->bundle->info->latest.uuid = 0;
			cb->p->bundle->info->handlers[i]->Reset();
			cb->p->bundle->info->handlers[i]->DiaHandler::Reset();
		}
	}while(0);

	cb->xx.day = kinfo->close_item.date;
	cb->xx.time = kinfo->close_item.time;
	if( cb->xx.uuid > cb->p->bundle->info->latest.uuid )
		cb->factory->OnHistory(cb->p->bundle,cb->kline,cb->dt);//只有时间顺序递增的才处理

	return 0;
}


long DiaDepthHandler::OnBar(E15_Msg * msg)
{
	DiaDepthHandlerParam * p = (DiaDepthHandlerParam*)msg->params;
	if( p->bar_type < m_factory->bar_type[0]->bar_type )
		return 0;
	if( p->bar_type > m_factory->bar_type[4]->bar_type )
		return 0;

	DiaType * dt = m_factory->bar_type[p->bar_type - m_factory->bar_type[0]->bar_type];
	if( dt->param != p->bar_param )
		return 0;
	//只接受指定的5种基本数据

	if( !p->bundle->info )
	{
		//先初始化处理器
		InstrumentDiaInfo * ii = new InstrumentDiaInfo;
		p->bundle->SetData(ii, del_InstrumentDiaInfo);
		ii->dd.bundle = p->bundle;
	}

	if ( p->bundle->info->cnt < (unsigned int)(((DiaFactoryHelper*)m_factory)->m_dia.CountAll()+1 ) )
		m_factory->Init4Instrument(p->bundle);

	const char * id = 0;
	DiaDepthHandler_DiaCallback cb;
	cb.p = p;
	cb.factory = m_factory;
	cb.first = 1;
	cb.dt = dt;
	cb.kline = &m_Kline;
	p->bundle->info->dd.history_flag = msg->submsg;

	if( p->zip_flag )
	{

		//需要解压缩
		if( !p->bundle->info->depth_buffer )
			p->bundle->info->depth_buffer = new E15_String;

		if( zip_method != p->zip_flag )
		{
			zip_method = p->zip_flag;
			m_zip.Method(zip_method);
		}

		E15_StockZipHelper::UnzipDia(&m_zip,&cb,(on_unzip_dia )DiaDepthHandler_on_unzip_dia,p->bar->c_str(),p->bar->Length());	
	}
	else
	{
		DiaKlineData * kline = 0;
		Decode_InstrumentPreData(p->bar->c_str(),p->bar->Length(),(const char ** )&id,(const char **)&kline);
		DiaDepthHandler_on_unzip_dia(id,&kline->base,&kline->kdata,&cb);
	}

	return 0;
}

long DiaDepthHandler::OnTradeStatus(E15_Msg * msg)
{
	DiaDepthHandlerParam * p = (DiaDepthHandlerParam*)msg->params;

	if( !p->bundle->info )
	{
		//先初始化处理器
		InstrumentDiaInfo * ii = new InstrumentDiaInfo;
		p->bundle->SetData(ii, del_InstrumentDiaInfo);
		ii->dd.bundle = p->bundle;
	}

	if ( p->bundle->info->cnt < (unsigned int)(((DiaFactoryHelper*)m_factory)->m_dia.CountAll()+1 ) )
		m_factory->Init4Instrument(p->bundle);


    const char * id = 0;
    TradeStatus * tStatus = 0;
    int data_len = Decode_InstrumentPreData(p->s->c_str(),p->s->Length(),&id,(const char **)&tStatus);

	m_factory->OnTradeStatus(p->bundle,tStatus);

	return 0;
}


long DiaDepthHandler::OnRemoveDT(E15_Msg * msg)
{
	DiaType * dt = (DiaType * )msg->params;
	m_factory->RemoveData(dt->class_name, dt->name, dt->param);
	return 0;
}

long DiaDepthHandler::OnRemoveTT(E15_Msg * msg)
{
	DiaType * dt = (DiaType * )msg->params;
	m_factory->RemoveTag(dt->class_name, dt->name, dt->param);
	return 0;
}

long DiaDepthHandler::OnMessage(E15_Msg * msg)
{
	switch( msg->msg )
	{
	case DiaDepthHandlerMsg_InitIns:
		return OnInit(msg);
	case DiaDepthHandlerMsg_Depth:
		return OnDepth(msg);
	case DiaDepthHandlerMsg_DepthZip:
		return OnDepthZip(msg);
	case DiaDepthHandlerMsg_DepthMinCache:
		return OnDepthMinCache(msg);
	
	case DiaDepthHandlerMsg_Bar:
		return OnBar(msg);
	case DiaDepthHandlerMsg_TradeStatus:
		return OnTradeStatus(msg);
		break;
/*	case DiaDepthHandlerMsg_AddDT:
		return OnAddDT(msg);
	case DiaDepthHandlerMsg_AddTT:
		return OnAddTT(msg);*/
	case DiaDepthHandlerMsg_RemoveDT:
		return OnRemoveDT(msg);
	case DiaDepthHandlerMsg_RemoveTT:
		return OnRemoveTT(msg);
	case DiaDepthHandlerMsg_ReInitIns:
	{

		m_factory->Init4Instrument( ((InstrumentDiaInfo*)msg->params)->dd.bundle);
	}
		return 0;
	case DiaDepthHandlerMsg_Reset:
	{
		do_ResetDiaBundle((E15_DiaBundle*)msg->params);
	}
		break;
	case DiaDepthHandlerMsg_AddType:
		((DiaFactoryHelper*)m_factory)->m_data.dia->Clone( (DiaTypeMap *) msg->params,1);
		((DiaFactoryHelper*)m_factory)->MapBarType();
		break;
	case DiaDepthHandlerMsg_MapType:
		((DiaFactoryHelper*)m_factory)->m_data.dia->Map( (DiaTypeMap *) msg->params);
		break;
	default:
		break;
	}
	return 0;
}

