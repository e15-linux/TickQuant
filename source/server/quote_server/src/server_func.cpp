#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_system.h"

#include "quote_server.h"
#include "quote_server_data.h"

#include "stock_msg.h"

#include "E15_http_embed.h"

int Quote_Server::HandleSubscribeById(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& json)
{
	int c = 0;
	E15_Value * v;
	E15_StringArray * sa = 0;

	QuoteSubscriberUser * user = (QuoteSubscriberUser*)info->user->user_obj;
	m_vt.Import(json->c_str(), json->Length());
	v = m_vt.ValueS("id_list");
	if (!v)
	{
		E15_Debug::Printf(0, "HandleSubscribeById error, not find id_list, req data len=%d\n", json->Length());
		return -1;
	}
	sa = v->GetStringArray();
	c = sa->Size();
	if (c == 0)
	{
		E15_Debug::Printf(0, "HandleSubscribeById error, 没指定合约\n");

		return -1;
	}

	int i;
	E15_String * s;
	E15_QIF_Instrument * ins;

	if (cmd->cmd == Stock_Msg_UnSubscribeById) //取消订阅
	{
		for (i = 0; i < c; i++)
		{
			s = sa->At(i);
			ins = cache->PeekInstrument(s->c_str() );

			E15_Debug::Printf(0, "[%x:%x] 取消订阅 %s\n", info->base->id.h, info->base->id.l, s->c_str());
			user->map->RemoveS(s->c_str());
			if( ins )
				ins->quote_obj->map->Remove2(info->base->id.h,info->base->id.l);
		}
	}
	else
	{
		for (i = 0; i < c; i++)
		{
			s = sa->At(i);
			ins = cache->PeekInstrument( s->c_str() );
			E15_Debug::Printf(0, "[%x:%x] 开始订阅 %s\n", info->base->id.h, info->base->id.l, s->c_str());
			user->map->SetAtS(info, s->c_str());
			if( ins )
				ins->quote_obj->map->SetAt2(user,info->base->id.h,info->base->id.l);
		}
	}

	return c;
}

void Quote_Server::NotifyInstrumentList(E15_ServiceInfo * info)
{
	if( notify_seq != cache_seq )
	{
		//制作缓存
		E15_String s;
		E15_Value vt;
		cache->Dump(&vt);

		m_instrument_buffer.Reset();
		vt.Dump(&s);

		m_zip.zip_start(&m_instrument_buffer);
		m_zip.zip(s.c_str(),s.Length());
		m_zip.zip_end();

		notify_seq = cache_seq;
	}

	//发送合约列表数据
	E15_ServiceCmd  cmd;
	cmd.cmd = Stock_Msg_InstrumentList; //合约代码信息
	cmd.status = E15_InstrumentType_Futures;
	cmd.zipType = m_zip.Method( m_store.zip_method);

	E15_Debug::Printf(0,"Notify Stock_Msg_InstrumentList --> [%x:%x],len = %ld\n",info->base->id.h,info->base->id.l,m_instrument_buffer.Length());
	Notify(&info->base->id,&cmd,m_instrument_buffer.c_str(),m_instrument_buffer.Length(),1 );
}

void do_build_depth_resp(const char * ins_id,const MarketDepthFull * depth,E15_Value * v,int dominant);

int do_NotifyDepth(unsigned long key1,unsigned long key2,unsigned long key3,QuoteSubscriberUser * user,Depth_Notify_Params * p)
{
    E15_Id id;
    id.h = key1;
    id.l = key2;

	if( key3 == 1 )
	{ //来自http的订阅
		MarketDepthData2 * depth = 0;
		const char * ins_id = GetInstrumentAndData(p->data->c_str(),p->data->Length(),(const char ** )&depth);
		p->cmd.receiver.id = id.id;

		E15_Value * v = new E15_Value ;
		MarketDepthFull depth_full;
		depth_full.base = &depth->base;
		depth_full.fix = &depth->fix;
		do_build_depth_resp(ins_id,&depth_full,v,0);

		p->http->SelfData(&p->cmd,v);
		return 0;
	}
	if( user->all_flag )
		return 0; //已经订阅全部的，不再继续	
   	p->server->Notify(&id,&p->cmd,p->data->c_str(),p->data->Length() );
    return 0;
}

int do_NotifyDepth2(QuoteSubscriberUser * user,Depth_Notify_Params * p)
{
    p->server->Notify(&user->id,&p->cmd,p->data->c_str(),p->data->Length());
    return 0;
}

extern Depth_Notify_Params g_dnp;

void Quote_Server::NotifyDepth(E15_QIF_Instrument * ins ,E15_String * data)
{
	g_dnp.data = data;
	ins->quote_obj->map->each( (int (*)(unsigned long,unsigned long,unsigned long,void *,void *))do_NotifyDepth, &g_dnp);
	m_subscribe_all->each( (int (*)(E15_Object *,void * ))do_NotifyDepth2, &g_dnp);
}


///辅助功能
int doPrintDepth(E15_QIF_Instrument * ins,const MarketDepthData2 * depth,E15_String * price_str)
{
	if( !ins )
		return 0;
	if( !ins->print_flag )
		return 0;
	if( depth->base.nTradeDay == 0 )
		return 0;

	const char * oc = "双开";
	const char * to = "换手";
	int bs = ins->delta->bid - ins->delta->ask;
	if( bs == 0 )
	{
		to = "换手";
		if( ins->delta->pos < 0 )
			oc = "双平";
		else
			oc = "双开";
	}
	else if( ins->delta->ask == 0 )
	{
		to = "多换";
		if( ins->delta->pos < 0 )
			oc = "多平";
		else
			oc = "多开";
	}
	else if( ins->delta->bid == 0 )
	{
		if( ins->delta->pos < 0 )
			oc = "空平";
		else
			oc = "空开";
		to = "空换";
	}
	else
	{
		if( ins->delta->pos < 0 )
			oc = "双平";
		else
			oc = "双开";
		to = "双换";
	}

	price_str[0].FormatPrice(depth->base.nPrice, ins->info->product->magnification, ins->info->product->rounded);
	price_str[1].FormatPrice(depth->base.bid_ask.Bid, ins->info->product->magnification, ins->info->product->rounded);
	price_str[2].FormatPrice(depth->base.bid_ask.Ask, ins->info->product->magnification, ins->info->product->rounded);

	E15_Debug::PrintfNT(0, "[%u:%09u] %s %s|%4d:%s/%s:%4d [p:%4ld,v:%4d, 买:%3d,卖:%3d:%s:%d,%s:%d,买撤:%d,卖撤=%d]\n",
		depth->base.nActionDay,depth->base.nTime,
		ins->nick_id,price_str[0].c_str(),
		depth->base.bid_ask.AskVolume,price_str[2].c_str(),
		price_str[1].c_str(),depth->base.bid_ask.BidVolume,
		ins->delta->pos,ins->delta->vol,ins->delta->bid,ins->delta->ask,to,ins->delta->turnover,oc,ins->delta->open_close,ins->delta->cancel.bid,ins->delta->cancel.ask);


	return 1;
}

void Quote_Server::PrintDepth(E15_String * s)
{
	if( !s )
		return ;
	const char * id = GetInstrumentByData(s->c_str(),s->Length());
	E15_QIF_Instrument * ins = cache->PeekInstrument( id );
	if( !ins )
		return;
	ins->print_flag = !ins->print_flag;
	if( !ins->print_flag )
	{
		E15_Debug::Printf(0,"%s 行情显示 关闭\n",ins->nick_id);
		return;
	}
	if( !print_flag )
		return;
	doPrintDepth(ins,ins->depth,price_str);
}



void on_arbitrage_depth(E15_QIF_Instrument * ins,void * obj)
{
	((Quote_Server *)obj)->doOnDepth(ins);
}

void Quote_Server::onRtnInsQry(InstrumentInitEvt * e)
{
//	E15_Debug::Printf(0,"%s %s\n",e->trade_ins->info->product->exchange,e->trade_ins->info->product->id,e->trade_ins->info->base->nick_id);
	e->ins = cache->CheckInstrument(e->trade_ins->info->base,e->trade_ins->info->product);
	do
	{
		if( !e->ins )
			break;
		if( e->ins->quote_obj )
			break;
		do
		{
			if( !e->trade_ins->ar_info )
				break;
			if( e->ins->ar_info )
				break;
			//这是一个自定义套利合约
			if( !e->trade_ins->ar_info->a )
				break;
			if( !e->trade_ins->ar_info->b )
				break;

			E15_QIF_Instrument * a = cache->PeekInstrument(e->trade_ins->ar_info->a->nick_id);
			if( !a )
				break;
			E15_QIF_Instrument * b = cache->PeekInstrument(e->trade_ins->ar_info->b->nick_id);
			if( !b )
				break;
			E15_QIF_Arbitrage * ar = Create_E15_QIF_Arbitrage();
			ar->Init(e->ins, a, b);
			ar->SetCallback(on_arbitrage_depth, this);
		}while(0);

		e->ins->Copy(e->depth);
		cache_seq++;
		InstrumentQuoteInfo * quote_obj = new InstrumentQuoteInfo;
		e->ins->SetData(quote_obj,Del_InstrumentQuoteInfo);

		// SpeedRef * ref = new SpeedRef;
		// ref->ins = e->ins;

		// m_speed->PutTail( ref);
	}while(0);
	e->e->Set();
}

int load_DepthLatest(void * obj,E15_QIF_Instrument * ins,const StockHistoryData * data);

void Quote_Server::doInsQryFinish()
{
	cache->ReSort(0);
	if( notify_seq != cache_seq )
	{
		E15_Value vt;
		E15_String s;
		cache->Dump(&vt);

		m_instrument_buffer.Reset();
		vt.Dump(&s);

		m_zip.zip_start(&m_instrument_buffer);
		m_zip.zip(s.c_str(),s.Length());
		m_zip.zip_end();

	}

	E15_ServiceCmd  cmd;
	cmd.cmd = Stock_Msg_InstrumentList; //合约代码信息
	cmd.status = E15_InstrumentType_Futures;

	cmd.zipType = m_zip.Method( m_store.zip_method);

	E15_Debug::Printf(0,"Notify Stock_Msg_InstrumentList --> [*:*],len = %ld\n",m_instrument_buffer.Length());

	//广播给所有用户
	E15_Id rid;
	rid.l = 0;
	rid.h = 3;
	Notify(&rid,&cmd,m_instrument_buffer.c_str(),m_instrument_buffer.Length(),1 );

}


