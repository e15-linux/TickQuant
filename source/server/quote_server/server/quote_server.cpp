#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_http_embed.h"
#include "quote_server.h"

#include "stock_msg.h"
#include "quote_server_msg.h"
#include "quote_server_data.h"

#include "E15_ini.h"
#include "E15_trade.h"

Depth_Notify_Params g_dnp;

Quote_Server::Quote_Server()
{
	print_flag = 1;
	cache = Create_E15_InstrumentCache();

	m_store.InitStore("../ini/store_master.ini");

	m_depth_store =  m_store.CreateDepth(0);

	m_engine_bak.InitStore("../ini/store_slave.ini");
	m_depth_store_bak =  m_engine_bak.CreateDepth(0);

	m_subscribe_all = new E15_Queue(0,0);

	check_dominant_flag = 61;
	force_check_dominant = 0;
	trade = 0;
	g_dnp.server = this;

	//启动转发
	g_dnp.cmd.cmd = Stock_Msg_DepthMarket; //行情数据
	g_dnp.cmd.status = 0;//
	g_dnp.cmd.sender.l = 0;
	g_dnp.cmd.sender.h = 0;
	g_dnp.cmd.zipType = 0;

	cache_seq = 0;
	notify_seq = 0 ;

	m_flush_cnt = 2;
	m_speed = new E15_Queue(0,0);

	m_zip.Method(m_store.zip_method);
}

Quote_Server::~Quote_Server()
{

	if(m_depth_store)
		m_depth_store->Flush(1);
	if( m_depth_store_bak)
		m_depth_store_bak->Flush(1);
	Stop();

	delete m_depth_store;
	delete m_depth_store_bak;
	delete m_subscribe_all;

	delete m_speed;
	delete cache;
}

void Quote_Server::Start(E15_Socket * sock)
{
	E15_Service::Start(sock, "../ini/server.ini");

	E15_ServiceCmd cmd;
	cmd.receiver.id = 0;
	cmd.sender.h = -1;
	cmd.sender.l = -1;
	cmd.cmd = QuoteServerMsg_CheckTimer;

	SetTimer(0,0,1000*60,&m_check_timer,&cmd,0,0);//写数据库

	cmd.receiver.id = 0;
	cmd.sender.h = -1;
	cmd.sender.l = -1;
	cmd.cmd = QuoteServerMsg_SpeedTimer;

	SetTimer(0,0,1000,&m_speed_timer,&cmd,0,0);//5秒计算一次速度
}

void Quote_Server::Stop()
{
	ClearTimer(&m_speed_timer);
	ClearTimer(&m_check_timer);
//	ClearTimer(&m_relogin_timer);
	E15_Service::Stop();
}


int Quote_Server::OnOpen(E15_ServiceInfo * info, E15_String *& json)
{
	E15_Debug::Printf(0, "[%x:%x] (N=%u,name=%s:role=%s) 上线\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role);
	E15_Debug::Log(0, "[%x:%x] (N=%u,name=%s:role=%s) 上线\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role);

	if( info->bus->N == -1 )
		return 1;

	QuoteSubscriberUser * subscriber =  new QuoteSubscriberUser;
	subscriber->id = info->base->id;
	info->user->user_obj = subscriber;

	do
	{
		if( info->bus->N )
			break;
		if( json->Equal("subscribe_all") )
			break;
		m_subscribe_all->PutTail( subscriber );

	}while(0);

	NotifyInstrumentList(info);

	return 1;
}

int onclose_each_subscribe(const char * ins_id, unsigned long ukey,void * info,E15_InstrumentCache * cache);

int Quote_Server::OnClose(E15_ServiceInfo * info )
{
	E15_Debug::Printf(0, "[%x:%x] (N=%u,name=%s:role=%s) 下线,info->user->user_obj=%p\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role,info->user->user_obj);
	E15_Debug::Log(0, "[%x:%x] (N=%u,name=%s:role=%s) 下线 info->user->user_obj=%p\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role,info->user->user_obj);

	if( info->user->user_obj )
	{
		QuoteSubscriberUser * subscriber = (QuoteSubscriberUser * )info->user->user_obj;
		subscriber->map->each((int (*)(const char * , unsigned long ,void * ,void * ))onclose_each_subscribe, cache);

		delete subscriber;
	}
	return -1;
}

//	virtual void Dump(E15_Value * t,E15_InstrumentImportCallback * filter = 0) = 0;
 int filter_ins_by_day(E15_QIF_Instrument * ins,void * p)
 {
	if( ins->info->base->OpenDate < *(int *)p )
		return 1;
	return 0;
 }

int request_OnDominant(void * v,unsigned int day,const char * product,const char * dominant,const char * minor)
{
	E15_Value * p = ((E15_Value*)v)->InsertS(product);
	if( dominant)
		p->SetSS("1",dominant);
	if( minor )
		p->SetSS("2",minor);
	return 0;
}

#include "zip_store_api.h"

const char * l_depth_fields[]=
{
	"合约id",
	"自然日",
	"交易日",
	"更新时间",
	"最新价",
	"最高价",
	"最低价",
	"成交量",
	"成交额",
	"昨持仓",
	"今持仓",
	"开盘价",
	"昨收",
	"昨结",
	"结算价",
	"均价",
	"涨停价",
	"跌停价",
	"买1价",
	"买1量",
	"卖1价",
	"卖1量",
	"主力标志",
	0
};

int request_OnDepth1(void * obj,E15_QIF_Instrument * ins,const StockHistoryData * data)
{
	E15_String buffer;
	MarketDepthFull depth;
	if( !E15_StockZipHelper::UnzipDepthLast(&depth,data->data,data->len,&buffer) )
		return 0;
	E15_String price;
	price.FormatPrice(depth.base->nPrice,10000,ins->info->product->rounded);
	E15_Debug::PrintfNT(0,"[%u:%09u] %10s %s\n",depth.base->nActionDay,depth.base->nTime,ins->nick_id,price.c_str());
	return 0;
}

void do_build_depth_resp(const char * ins_id,const MarketDepthFull * depth,E15_Value * v,int dominant)
{
	v->InsertAt(-1)->SetData(ins_id);
	v->InsertAt(-1)->SetData(depth->base->nActionDay);
	v->InsertAt(-1)->SetData(depth->base->nTradeDay);
	v->InsertAt(-1)->SetData(depth->base->nTime);
	v->InsertAt(-1)->SetInt64(depth->base->nPrice);
	v->InsertAt(-1)->SetInt64(depth->base->dyn.HighestPrice);
	v->InsertAt(-1)->SetInt64(depth->base->dyn.LowestPrice);
	v->InsertAt(-1)->SetInt64(depth->base->iVolume);
	v->InsertAt(-1)->SetInt64(depth->base->iTurnover);
	v->InsertAt(-1)->SetInt64(depth->fix->PreOpenInterest);
	v->InsertAt(-1)->SetInt64(depth->base->OpenInterest);
	v->InsertAt(-1)->SetInt64(depth->fix->OpenPrice);
	v->InsertAt(-1)->SetInt64(depth->fix->PreClose);
	v->InsertAt(-1)->SetInt64(depth->fix->PreSettlementPrice);
	v->InsertAt(-1)->SetInt64(depth->fix->SettlementPrice);
	v->InsertAt(-1)->SetInt64(depth->base->AveragePrice);
	v->InsertAt(-1)->SetInt64(depth->base->dyn.UpperLimitPrice);
	v->InsertAt(-1)->SetInt64(depth->base->dyn.LowerLimitPrice);

	v->InsertAt(-1)->SetInt64(depth->base->bid_ask.Bid);
	v->InsertAt(-1)->SetData(depth->base->bid_ask.BidVolume);
	v->InsertAt(-1)->SetInt64(depth->base->bid_ask.Ask);
	v->InsertAt(-1)->SetData(depth->base->bid_ask.AskVolume);
	v->InsertAt(-1)->SetData(dominant);
	v->InsertAt(-1)->SetData(depth->minute->minute);
}

void build_depth_response(E15_Value * obj,E15_QIF_Instrument * ins,MarketDepthFull * depth)
{
	E15_Value * v = obj->InsertAt(-1);
	do_build_depth_resp(ins->nick_id,depth,v,(int)ins->info->base->master_flag);
}

int request_OnDepth2(void * obj,E15_QIF_Instrument * ins,const StockHistoryData * data)
{
	E15_String buffer;
	MarketDepthFull depth;
	if( !E15_StockZipHelper::UnzipDepthLast(&depth,data->data,data->len,&buffer) )
		return 0;

	MarketDepthMinuteInfo m;
	m.minute = ins->product->Minute(depth.base->nTime);
	depth.minute = &m;
	build_depth_response((E15_Value*)obj,ins,&depth);

	return 0;
}

int load_DepthLatest(void * obj,E15_QIF_Instrument * ins,const StockHistoryData * data)
{
	E15_String buffer;
	MarketDepthFull depth;
	if( !E15_StockZipHelper::UnzipDepthLast(&depth,data->data,data->len,&buffer) )
		return 0;
	MarketDepthMinuteInfo m;
	m.minute = ins->product->Minute(depth.base->nTime);
	depth.minute = &m;
	ins->SetDepth(&depth);
	return 0;
}

struct QueryDepthParams
{
	E15_Value * depth;
	E15_StockDataUUID begin;
	E15_StockDataUUID end;
	E15_QIF_Instrument * ins;
};

int query_on_unzip_depth(const char *ins_id,MarketDepthFull * depth,QueryDepthParams * p)
{
	if( depth->base->uuid > p->end.uuid  )
		return 1;
	if( depth->base->uuid < p->begin.uuid  )
		return 0;
	
	depth->minute->minute = p->ins->product->Minute(depth->base->nTime);
	E15_Value * v = p->depth->InsertAt(-1);
	do_build_depth_resp(ins_id,depth,v,0);

	return 0;
}

int request_OnDepth3(void * obj,E15_QIF_Instrument * ins,const StockHistoryData * data)
{
	E15_StockZipHelper::UnzipDepth(obj,(on_unzip_depth)query_on_unzip_depth,data->data,data->len);
	return 0;
}

void Quote_Server::OnRequest(E15_ServiceInfo * info,  E15_ServiceCmd * cmd, E15_String *& json)
{
	//订阅指定合约，取消订阅指定合约，获取历史数据
	E15_Debug::Printf(0, "OnRequest::cmd=%u,len=%d\n", cmd->cmd, json->Length());
	E15_Id sender;
	sender.id = cmd->receiver.id;
	cmd->receiver.id = cmd->sender.id;
	cmd->sender.id = sender.id;	
	switch (cmd->cmd)
	{
	case Stock_Msg_UnSubscribeAll: //取消所有合约订阅
		((QuoteSubscriberUser *) info->user->user_obj)->all_flag = 0;
		((QuoteSubscriberUser *) info->user->user_obj)->map->each((int (*)(const char * , unsigned long ,void * ,void * ))onclose_each_subscribe, cache);

		((QuoteSubscriberUser *) info->user->user_obj)->Remove(); //从全订阅队列中删除
		break;
	case Stock_Msg_SubscribeAll: //订阅所有合约订阅
		((QuoteSubscriberUser *) info->user->user_obj)->all_flag = 1;
		//如果有单独订阅的，则删除
		((QuoteSubscriberUser *) info->user->user_obj)->map->each((int (*)(const char * , unsigned long ,void * ,void * ))onclose_each_subscribe, cache);
		m_subscribe_all->PutTail(((QuoteSubscriberUser *) info->user->user_obj)); //标记为全订阅
		break;
	case Stock_Msg_SubscribeById: //取消指定合约的订阅
	case Stock_Msg_UnSubscribeById: //订阅指定合约
		HandleSubscribeById(info, cmd, json);
		break;
	case Stock_Msg_QryInstrument://查询指定日期之后的合约
	{
		if( cmd->status <= 0 )
		{
			//查询所有
			if( notify_seq != cache_seq )
			{
				//制作缓存
				E15_Value vt;
				E15_String s;
				cache->Dump(&vt);

				m_instrument_buffer.Reset();
				vt.Dump(&s);

				m_zip.zip_start(&m_instrument_buffer);
				m_zip.zip(s.c_str(),s.Length());
				m_zip.zip_end();

				notify_seq = cache_seq;
			}
			E15_Debug::Printf(0,"ins buffer len=%ld\n",m_instrument_buffer.Length());
			Response(&info->base->id,cmd,m_instrument_buffer.c_str(),m_instrument_buffer.Length());		
			return;
		}
		E15_InstrumentImportCallback cb;
		cb.on_ins = filter_ins_by_day;
		cb.obj = &cmd->status;
		cb.on_product = 0;
		cb.new_ins_cnt = 0;
		cb.new_product_cnt = 0;
		E15_Value vt;
		cache->Dump(&vt,&cb);
		E15_String s;
		E15_String buffer;
		vt.Dump(&s);

		m_zip.zip_start(&buffer);
		m_zip.zip(s.c_str(),s.Length());
		m_zip.zip_end();

		Response(&info->base->id,cmd,buffer.c_str(),buffer.Length());
	}
		break;
	case Stock_Msg_QryDominant://查询指定日期主力合约
	{
		E15_DepthStore * store = m_depth_store ? m_depth_store : m_depth_store_bak;
		if( !store )
			break;
		E15_Value v;
		DominantQueryParams cb;
		cb.cb_data = &v;
		cb.cb_func = request_OnDominant;
		cb.product = 0;
		cb.range.day_max = cmd->status;
		cb.range.day_min = cmd->status;
		store->QueryDominant(&cb);
		E15_String s;
		E15_String buffer;
		v.Dump(&s);

		m_zip.zip_start(&buffer);
		m_zip.zip(s.c_str(),s.Length());
		m_zip.zip_end();

		Response(&info->base->id,cmd,buffer.c_str(),buffer.Length());
	}
		break;
	case Stock_Msg_QryClosePrice: //查询收盘价(这里给的是最新价格)
	{
		E15_DepthStore * store = m_depth_store ? m_depth_store : m_depth_store_bak;
		if( !store )
			break;
		E15_Value v;
		E15_Value * field = v.InsertS("fields");
		int i;
		for( i=0; i < sizeof(l_depth_fields)/sizeof(const char *);i++)
		{
			if( !l_depth_fields[i] )
				break;
			field->InsertAt(-1)->SetString(	l_depth_fields[i],-1);
		}
		E15_Value * depth = v.InsertS("depth");
		if( cmd->status == -1 )
			store->LoadDepth(request_OnDepth2,depth,cache,0);
		else
		{
			E15_StockDataUUID dt;
			dt.day = cmd->status;	//日期
			dt.time = 153000000; //每日收盘数据
			store->LoadDepth(request_OnDepth2,depth,cache,&dt);
		}
		E15_String s;
		E15_String buffer;
		v.Dump(&s);

		m_zip.zip_start(&buffer);
		m_zip.zip(s.c_str(),s.Length());
		m_zip.zip_end();

		Response(&info->base->id,cmd,buffer.c_str(),buffer.Length());
	}
		break;	
	case Stock_Msg_QryPriceByIdAndTimeRange:
		do
		{
			E15_DepthStore * store = m_depth_store ? m_depth_store : m_depth_store_bak;
			if( !store )
				break;
			if( cmd->sender.id == 0 )
				break;

			E15_Value input;
			input.Json_decode( json->c_str(),json->Length());
			const char * ins_id = input.BytesS("ins",0);
			if( !ins_id )
				break;
			E15_QIF_Instrument * ins = cache->PeekInstrument( ins_id );
			if( !ins )
				break;

			long t1 = input.BaseS("begin");
			long t2 = input.BaseS("end");

			QueryDepthParams params;
			params.ins = ins;

			params.begin.day = t1 / 1000000;
			params.begin.time = (t1 % 1000000) * 1000;

			params.end.day = t2 / 1000000;
			params.end.time = (t2 % 1000000) * 1000;
			//找到合约

			E15_Value v ;
			E15_Value * field = v.InsertS("fields");
			int i;
			for( i=0; i < sizeof(l_depth_fields)/sizeof(const char *);i++)
			{
				if( !l_depth_fields[i] )
					break;
				field->InsertAt(-1)->SetString(	l_depth_fields[i],-1);
			}
			params.depth = v.InsertS("depth");

			store->LoadDepth(request_OnDepth3,&params,ins, params.begin, params.end);
			E15_String s;
			E15_String buffer;
			v.Dump(&s);

			m_zip.zip_start(&buffer);
			m_zip.zip(s.c_str(),s.Length());
			m_zip.zip_end();

			Response(&info->base->id,cmd,buffer.c_str(),buffer.Length());
		} while (0);
		break;
	default:
		break;
	}
}


void Quote_Server::OnTimer(E15_ServiceInfo * info,E15_TimerInfo * ti, E15_ServiceCmd * cmd, E15_String *& data)
{
	if( cmd->cmd == QuoteServerMsg_SpeedTimer)
	{
		check_dominant_flag++;
		do
		{
			if( check_dominant_flag != 60 )
				break ;
			//行情停止后的第1分钟刷新主力合约，并写入收盘价。
			force_check_dominant = 0;
			//当超过1分钟无行情数据，则可以进行主力合约计算
			trade->doUpdateDomain();
			cache->UpdateDominant( 0, 0);
			//cache->PrintDominant();
			cache_seq++;
		}while(0);
		//计算涨速
		//doSpeedOnTimer(ti->repeat);
		return ;
	}
	if( cmd->cmd == QuoteServerMsg_CheckTimer)
	{
		if( m_flush_cnt >= 0 )
		{
			m_flush_cnt--;
			if( m_depth_store )
				m_depth_store->Flush(m_flush_cnt < 0 );
			if( m_depth_store_bak )
				m_depth_store_bak->Flush(m_flush_cnt < 0);
		}
		else
		{
			if( m_depth_store )
				m_depth_store->KeepAlive();
			if( m_depth_store_bak )
				m_depth_store_bak->KeepAlive();
		}
		return ;
	}
}

int doPrintDepth(E15_QIF_Instrument * ins,const MarketDepthData2 * depth,E15_String * price_str);

void Quote_Server::doOnDepth(E15_QIF_Instrument * ins)
{
	if( print_flag && ins->print_flag )
		doPrintDepth(ins,ins->depth,price_str);

	if( ins->info->product->type_e != E15_InstrumentType_Futures )
		return;//暂时只存储期货，避免内存过高问题

	m_flush_cnt = 2;

	if( m_depth_store  )
		ins->quote_obj->store_obj = m_depth_store->SaveDepth(ins,ins->depth_data->info,ins->quote_obj->store_obj);
	if( m_depth_store_bak  )
		ins->quote_obj->store_obj_bak = m_depth_store_bak->SaveDepth(ins,ins->depth_data->info,ins->quote_obj->store_obj_bak);
	doSpeedOnDepth(ins);
}

int build_depth_data(E15_QIF_Instrument * ins,E15_Value * obj)
{
	if( ins->info->base->is_virtual )
		return 0;
	build_depth_response(obj,ins,ins->depth_data->info);
	return 0;
}

int build_fut_depth_data(E15_QIF_Instrument * ins,E15_Value * obj)
{
	if( ins->info->base->is_virtual )
		return 0;
	if( ins->info->product->type != E15_InstrumentType_Futures )
		return 0;
	build_depth_response(obj,ins,ins->depth_data->info);
	return 0;
}

void build_depth_response_console(E15_Value * obj,E15_QIF_Instrument * ins,MarketDepthFull * depth)
{
	if( depth->base->nPrice == 0 )
		return;
	E15_Debug::Printf(0,"[%u %08u] %s %lld\n",depth->base->nActionDay,depth->base->nTime,ins->nick_id,depth->base->nPrice);
}


int build_fut_depth_data_console(E15_QIF_Instrument * ins,E15_Value * obj)
{
	if( ins->info->base->is_virtual )
		return 0;
	if( ins->info->product->type != E15_InstrumentType_Futures )
		return 0;
	build_depth_response_console(obj,ins,ins->depth_data->info);
	return 0;
}

int do_NotifyTradeStatusAll(QuoteSubscriberUser * user,Depth_Notify_Params * p)
{
    p->server->Notify(&user->id,&p->cmd,p->data->c_str(),p->data->Length());
    return 0;
}

int do_NotifyTradeStatus(unsigned long key1,unsigned long key2,unsigned long key3,QuoteSubscriberUser * user,Depth_Notify_Params * p)
{
    E15_Id id;
    id.h = key1;
    id.l = key2;

	if( key3 == 1 )
	{ //来自http的订阅
		return 0;
	}
	if( user->all_flag )
		return 0; //已经订阅全部的，不再继续	
   	p->server->Notify(&id,&p->cmd,p->data->c_str(),p->data->Length() );
    return 0;
}

void Quote_Server::OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj)
{
	switch(cmd->cmd)
	{
	case QuoteServerMsg_PrintProduct:
		cache->PrintDominant();
		return ;
	case QuoteServerMsg_PrintInstrument:
		cache->PrintInstrument();
		break;
	case QuoteServerMsg_PrintDepth:
		if( cmd->sender.id == 0 )
		{	
			PrintDepth( (E15_String*)obj);
		}
		else do
		{//来自web
			if( !http )
				break;
			if( !obj )
				break;
			E15_Value json;
			E15_String * s = (E15_String *)obj;
			json.Json_decode( s->c_str(),s->Length());
			const char * ins_id = json.BytesS("ins",0);
			if( !ins_id )
				break;
			//找到合约
			E15_QIF_Instrument * ins = cache->PeekInstrument( ins_id );
			if( !ins )
				break;
			if( cmd->status == 1)
			{
				ins->quote_obj->map->SetAt3(this,cmd->sender.h,cmd->sender.l,1);
				cmd->receiver.id = cmd->sender.id;

				E15_Value *v = new E15_Value;
				E15_Value * field = v->InsertS("fields");
				int i;
				for( i=0; i < sizeof(l_depth_fields)/sizeof(const char *);i++)
				{
					if( !l_depth_fields[i] )
						break;
					field->InsertAt(-1)->SetString(	l_depth_fields[i],-1);
				}
				cmd->cmd = 1;
				http->SelfData(cmd,v);
			}
			else
				ins->quote_obj->map->Remove3(cmd->sender.h,cmd->sender.l,1);
		}while(0);
		break;
	case QuoteServerMsg_SwitchPrintDepth:
		print_flag = 1 - print_flag;
		if( print_flag )
		{
			E15_Debug::Printf(0,"行情显示总开关 on\n");
		}
		else
			E15_Debug::Printf(0,"行情显示总开关 off\n");
		return;
	case QuoteServerMsg_DepthData:
		{
			DepthEvt * e = (DepthEvt*)obj;
			if( cmd->status == 0 )//非結算價格
				NotifyDepth(e->ins ,e->depth);
			MarketDepthData2 * depth = 0;
			const char * id = GetInstrumentAndData(e->depth->c_str(),e->depth->Length(),(const char ** )&depth);
			
			m_depth_time.uuid = depth->base.uuid;
			do
			{
				if( force_check_dominant )
					break;
				if( cmd->status == 1 )
					break; //结算价，不参与计算主力合约
				if(e->ins->info->product->type == E15_InstrumentType_Stock_A )
					break;

				if( e->ins->product->dominant.tradeDay != 0 ) //depth->base.nTradeDay )
					break;//当没有主力标识的情况下，才临时计算，否则等待收盘信号再计算
				//主力合约无标识，初始启动时可能出现。所以强制计算主力合约
				force_check_dominant = 1;
				check_dominant_flag = 40;
				// if( check_dominant_flag > 59 )
				// {
				// 	if( e->ins->product->dominant.tradeDay == 0 )
				// 		check_dominant_flag = 56; //check_dominant_flag = 60即开始计算主力，这里设置为57,
				// 	else
				// 		check_dominant_flag = 1;
				// }
			}while(0);

			if( cmd->status == 0 )
			{
				e->ins->SetDepth(depth);
				doOnDepth(e->ins);
			}
			else
			{
				e->ins->SetSettlement(depth->fix.SettlementPrice);
			}
			return ;
		}
		break;
	case QuoteServerMsg_InsInit:
		onRtnInsQry((InstrumentInitEvt *)obj);
		break;
	case QuoteServerMsg_InsFinish:
		doInsQryFinish();
		break;
	case QuoteServerMsg_InsStatus:
	{
		E15_String * s = (E15_String*)obj;
		const char * ptr = s->c_str();
		TradeStatus * st = (TradeStatus*)ptr;
		const char * id = ptr + sizeof(TradeStatus);
		E15_QIF_Instrument * ins = cache->PeekInstrument( id );
		if( !ins )
			break;

		g_dnp.cmd.cmd = Stock_Msg_InstrumentStatus;//Stock_Msg_ProductStatus;
		ins->quote_obj->map->each( (int (*)(unsigned long,unsigned long,unsigned long,void *,void *))do_NotifyTradeStatus, &g_dnp);
		m_subscribe_all->each( (int (*)(E15_Object *,void * ))do_NotifyTradeStatusAll, &g_dnp);
		g_dnp.cmd.cmd = Stock_Msg_DepthMarket;

	}
		break;
	case QuoteServerMsg_ProductStatus:
	{
		E15_String * s = (E15_String*)obj;
		const char * ptr = s->c_str();
		TradeStatus * st = (TradeStatus*)ptr;
		const char * id = ptr + sizeof(TradeStatus);
		E15_QIF_Product * pro = cache->PeekProduct( id );
		if( !pro )
			break;

		do
		{
			if( force_check_dominant )
				break;
			if( st->state != TradingTime_Closed )
				break;
			//收盘，计算主力
			force_check_dominant = 1;
			check_dominant_flag = 40;
		} while (0);

		//广播给所有客户端
		g_dnp.cmd.cmd = Stock_Msg_ProductStatus;//Stock_Msg_ProductStatus;
		g_dnp.data = s;
		m_subscribe_all->each( (int (*)(E15_Object *,void * ))do_NotifyTradeStatusAll, &g_dnp);
		g_dnp.cmd.cmd = Stock_Msg_DepthMarket;
		g_dnp.data = 0;
	}
		break;
	case QuoteServerMsg_QryClosePrice: //查询收盘价(这里给的是最新价格)
	{
		E15_Value * v = 0;
		long long id = cmd->receiver.id;
		cmd->receiver.id = cmd->sender.id;
		cmd->sender.id = id;
		do
		{
			E15_DepthStore * store = m_depth_store ? m_depth_store : m_depth_store_bak;
			if( !store )
				break;
			if( cmd->sender.id == 0 )
			{
				store->LoadDepth(request_OnDepth1,0,cache,0);
				break;
			}

			v = new E15_Value;
			E15_Value * field = v->InsertS("fields");
			int i;
			for( i=0; i < sizeof(l_depth_fields)/sizeof(const char *);i++)
			{
				if( !l_depth_fields[i] )
					break;
				field->InsertAt(-1)->SetString(	l_depth_fields[i],-1);
			}
			E15_Value * depth = v->InsertS("depth");

			store->LoadDepth(request_OnDepth2,depth,cache,0);
			if( http )
				http->SelfData(cmd,v);
			else
			{
				v->Print();
				delete v;
			}
		} while (0);
	}
		break;	
	case QuoteServerMsg_QryPriceByIdAndTimeRange:
		do
		{
			if( !http )
				break;
			E15_DepthStore * store = m_depth_store ? m_depth_store : m_depth_store_bak;
			if( !store )
				break;
			if( cmd->sender.id == 0 )
				break;

			E15_Value json;
			E15_String * s = (E15_String *)obj;
			json.Json_decode( s->c_str(),s->Length());
			const char * ins_id = json.BytesS("ins",0);
			if( !ins_id )
				break;
			long t1 = json.BaseS("begin");
			long t2 = json.BaseS("end");

			QueryDepthParams params;

			params.begin.day = t1 / 1000000;
			params.begin.time = (t1 % 1000000) * 1000;

			params.end.day = t2 / 1000000;
			params.end.time = (t2 % 1000000) * 1000;
			//找到合约
			E15_QIF_Instrument * ins = cache->PeekInstrument( ins_id );
			if( !ins )
				break;
			E15_Value * v = new E15_Value;
			E15_Value * field = v->InsertS("fields");
			int i;
			for( i=0; i < sizeof(l_depth_fields)/sizeof(const char *);i++)
			{
				if( !l_depth_fields[i] )
					break;
				field->InsertAt(-1)->SetString(	l_depth_fields[i],-1);
			}
			params.depth = v->InsertS("depth");

			store->LoadDepth(request_OnDepth3,&params,ins, params.begin, params.end);
			long long id = cmd->receiver.id;
			cmd->receiver.id = cmd->sender.id;
			cmd->sender.id = id;
			http->SelfData(cmd,v);
		} while (0);
		break;
	case QuoteServerMsg_QryInstrument:
	do
	{
		if( !http )
			break;
		if( cmd->sender.id == 0 )
			break;
		E15_Value * v = new E15_Value;
		if( cmd->status <= 0 )
		{
			//查询所有
			cache->Dump(v);
			if( notify_seq != cache_seq )
			{
				//制作缓存
				E15_String s;
				m_instrument_buffer.Reset();
				v->Dump(&s);

				m_zip.zip_start(&m_instrument_buffer);
				m_zip.zip(s.c_str(),s.Length());
				m_zip.zip_end();

				notify_seq = cache_seq;
			}
		}
		else
		{
			E15_InstrumentImportCallback cb;
			cb.on_ins = filter_ins_by_day;
			cb.obj = &cmd->status;
			cb.on_product = 0;
			cb.new_ins_cnt = 0;
			cb.new_product_cnt = 0;
			cache->Dump(v,&cb);
		}
		long long id = cmd->receiver.id;
		cmd->receiver.id = cmd->sender.id;
		cmd->sender.id = id;
		http->SelfData(cmd,v);
	}while(0);
		break;

	case QuoteServerMsg_QryLatestPrice://查询最新价，
	{
		E15_Value *v = new E15_Value;
		E15_Value * field = v->InsertS("fields");
		int i;
		for( i=0; i < sizeof(l_depth_fields)/sizeof(const char *);i++)
		{
			if( !l_depth_fields[i] )
				break;
			field->InsertAt(-1)->SetString(	l_depth_fields[i],-1);
		}
		E15_Value * depth = v->InsertS("depth");
		cache->Each((int (*)(E15_QIF_Instrument *,void *))build_depth_data,depth);
		long long id = cmd->receiver.id;
		cmd->receiver.id = cmd->sender.id;
		cmd->sender.id = id;
		if( http )
			http->SelfData(cmd,v);
		else
		{
			v->Print();
			delete v;
		}
	}
	case QuoteServerMsg_QryFutLatestPrice:
	{
		if( cmd->sender.id == 0 )
		{
			cache->Each((int (*)(E15_QIF_Instrument *,void *))build_fut_depth_data_console,0);
			break;
		}
		E15_Value *v = new E15_Value;
		E15_Value * field = v->InsertS("fields");
		int i;
		for( i=0; i < sizeof(l_depth_fields)/sizeof(const char *);i++)
		{
			if( !l_depth_fields[i] )
				break;
			field->InsertAt(-1)->SetString(	l_depth_fields[i],-1);
		}
		E15_Value * depth = v->InsertS("depth");
		cache->Each((int (*)(E15_QIF_Instrument *,void *))build_fut_depth_data,depth);
		long long id = cmd->receiver.id;
		cmd->receiver.id = cmd->sender.id;
		cmd->sender.id = id;
		if( http )
			http->SelfData(cmd,v);
		else
		{
			v->Print();
			delete v;
		}
	}	
		break;
	case QuoteServerMsg_UpdateDominant:
		trade->doUpdateDomain();
		cache->UpdateDominant( 0, 0);
		break;
	case QuoteServerMsg_LoadHistory:
		do
		{
			//从存储中加载历史最新行情数据
			E15_DepthStore * store = m_depth_store ? m_depth_store : m_depth_store_bak;
			if( !store )
				break;

			store->LoadDepth(load_DepthLatest,0,cache,0);
		} while (0);
		break;
	default:
		break;
	
	}
}


void Quote_Server::OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)
{
}

extern E15_Socket * g_sock ;

void Quote_Server::OnStart(E15_ServiceBus * self_info)
{
	E15_String path;
	E15_SystemApi::ExePath(&path);
	E15_Debug::Log(0,"Quote_Server::OnStart http=%p,%s\n",http,path.c_str());
	if( http )
	{
		http->OnServiceStart(this,self_info);
	}
}

void Quote_Server::OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)
{

}


void Quote_Server::OnRegister(E15_ServiceBus * self_info,E15_ServiceInfo * domain_info)
{

}
