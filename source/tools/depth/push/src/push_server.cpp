#include <string.h>
#include <stdio.h>

#include "E15_tree.h"
#include "E15_file.h"
#include "E15_stream.h"
#include "E15_debug.h"
#include "E15_system.h"

#include "depth_load.h"
#include "stock_msg.h"

#include "push_server.h"

extern int Max_Load_Threads ;
extern int Load_Threads_Mask;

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
	cb->p = *p;
	cb->p.minutes_map = cb->time_ctrl->GetMinuteMap(p->exchange,p->id)->MapData();
	cb->p.trade_time.open_time = cb->time_ctrl->get_open_time(p->nick_exchange, p->id);
	cb->p.trade_time.close_time = cb->time_ctrl->get_close_time(p->nick_exchange, p->id);
	cb->p.trade_time.night_close = cb->time_ctrl->get_night_time(p->nick_exchange, p->id);
	cb->p.trade_time.moning_open = cb->time_ctrl->get_moning_time(p->nick_exchange, p->id);

	cb->stock->InitProduct(&cb->p);
	return 0;
}

void DepthLoaderReport(DepthLoaderParam *loader,E15_Server * ser)
{
	E15_ServerCmd cmd;
	cmd.cmd = DepthLoaderMsg_DepthLoadOk;
	ser->SelfCall(0,&cmd,(E15_Object *)loader->owner,0);
}

Push_Server::Push_Server()
{
	time_ctrl = CreateBrokerControl();
	time_ctrl->Init( "../ini/control.ini", "../ini/product.ini" );

	m_cache = Create_E15_InstrumentCache();
	m_current = 0;

	m_task = new E15_Queue(0,0);
	m_speed_limit = 0;
	m_speed = 2;
	m_speed_multi = 0;
	m_speed_adjust = 0;

	m_notify_id.l = 0;
	m_notify_id.h = 3;
	m_notify_cmd.type = 0;
	m_notify_cmd.cmd = Stock_Msg_DepthMarket; //行情数据
	m_notify_cmd.status = -1;
	m_notify_cmd.sender.h = 0;
	m_notify_cmd.sender.l = 0;
	notify_info = new E15_Value;
	m_recv_cnt = 0;

	m_day_s = 0;
	m_day_e = 0;
	m_task_seq = 0;

	m_timer_ms = CalcSpeedTimer();
	m_real_ms = 1000;

	m_dispatch = new E15_Dispatch*[Max_Load_Threads];
	m_loader = new DepthLoader*[Max_Load_Threads];

	//初始化合约信息

	//初始化产品信息
	int i;
	for(  i=0; i< Max_Load_Threads ; i++ )
	{
		m_dispatch[i] = new E15_Dispatch;
		m_loader[i] = new DepthLoader(m_dispatch[i],(fDepthLoaderReport)DepthLoaderReport,this);
		m_loader[i]->InitDB("../ini/store_engine.ini");
	}

	csv_engine.InitStore("../ini/csv.ini");
	csv_store = csv_engine.CreateDepth();

	zip_method = m_zip.Method(m_loader[0]->m_engine.zip_method);
	E15_Debug::Printf(0,"行情压缩格式:%d:%s\n",zip_method,m_loader[0]->m_engine.zip_method);

	Product_CallbackInfo cb;
	cb.stock = m_cache;
	cb.time_ctrl = time_ctrl;


	if( m_loader[0]->m_store )
	{
		m_loader[0]->m_store->QueryProduct( (History_OnProduct)do_OnProduct, &cb);

		m_loader[0]->m_store->QueryInstrument( (History_OnInstrument)depth_OnInstrument, m_cache);
		update_ins_list();
		//
		//m_cache->PrintInstrument();
	}
	for(  i=0; i< Max_Load_Threads ; i++ )
	{
		m_dispatch[i]->Start(m_loader[i],"tick行情加载");
	}

	m_elapse = 0;

	m_cache->ReSort(0);
	print_di = 0;
	stop_status = 0;
	task_tick_cnt = 0;
//	m_cache->PrintInstrument();
}

Push_Server::~Push_Server()
{
	delete csv_store;
	if( m_timer_id.l )
		ClearTimer(&m_timer_id);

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
	delete notify_info;
	delete time_ctrl;
}

	/* server callback */
int Push_Server::OnOpen(E15_ServerInfo * info,E15_String *& json)
{
	m_recv_cnt++;
	print_di = 0;
	if( m_instrument_buffer.Length() == 0 )
		return 0;


	E15_ServerCmd cmd;

	cmd.cmd = Stock_Msg_InstrumentList; //合约代码信息
	cmd.status = E15_InstrumentType_Futures;
	cmd.zipType = zip_method;

	Notify(&info->id, 0, &cmd, m_instrument_buffer.c_str(), m_instrument_buffer.Length(), 1);

	return 0;
}

int Push_Server::OnClose(E15_ServerInfo * info)
{
	m_recv_cnt--;
	return 0;
}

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
	0
};


int request_OnDepth(void * obj,E15_QIF_Instrument * ins,const StockHistoryData * data)
{
	E15_String buffer;
	MarketDepthFull depth;
	if( !E15_StockZipHelper::UnzipDepthLast(&depth,data->data,data->len,&buffer) )
		return 0;
	MarketDepthMinuteInfo m;
	m.minute = ins->product->Minute(depth.base->nTime);
	depth.minute = &m;

	E15_Value * v = ((E15_Value*)obj)->InsertAt(-1);
	v->InsertAt(-1)->SetData(ins->nick_id);
	v->InsertAt(-1)->SetData(depth.base->nActionDay);
	v->InsertAt(-1)->SetData(depth.base->nTradeDay);
	v->InsertAt(-1)->SetData(depth.base->nTime);
	v->InsertAt(-1)->SetInt64(depth.base->nPrice);
	v->InsertAt(-1)->SetInt64(depth.base->dyn.HighestPrice);
	v->InsertAt(-1)->SetInt64(depth.base->dyn.LowestPrice);
	v->InsertAt(-1)->SetInt64(depth.base->iVolume);
	v->InsertAt(-1)->SetInt64(depth.base->iTurnover);
	v->InsertAt(-1)->SetInt64(depth.fix->PreOpenInterest);
	v->InsertAt(-1)->SetInt64(depth.base->OpenInterest);
	v->InsertAt(-1)->SetInt64(depth.fix->OpenPrice);
	v->InsertAt(-1)->SetInt64(depth.fix->PreClose);
	v->InsertAt(-1)->SetInt64(depth.fix->PreSettlementPrice);
	v->InsertAt(-1)->SetInt64(depth.fix->SettlementPrice);
	v->InsertAt(-1)->SetInt64(depth.base->AveragePrice);
	v->InsertAt(-1)->SetInt64(depth.base->dyn.UpperLimitPrice);
	v->InsertAt(-1)->SetInt64(depth.base->dyn.LowerLimitPrice);

	v->InsertAt(-1)->SetInt64(depth.base->bid_ask.Bid);
	v->InsertAt(-1)->SetData(depth.base->bid_ask.BidVolume);
	v->InsertAt(-1)->SetInt64(depth.base->bid_ask.Ask);
	v->InsertAt(-1)->SetData(depth.base->bid_ask.AskVolume);
	v->InsertAt(-1)->SetData(depth.minute->minute);
	return 0;
}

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

void Push_Server::doCancelTask()
{
	E15_Debug::Printf(0,"doCancelTask\n");
	if( m_current )
	{
		m_current->Remove();
		m_task->RemoveAll();
		StopTask(m_current);
	}
}

void Push_Server::OnRequest(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data)
{
	switch( cmd->cmd )
	{
	case Stock_Msg_StrategyTestStartPush:
		E15_Debug::Printf(0,"Stock_Msg_StrategyTestStartPush %s [%u,%u]\n",data->c_str(),cmd->receiver.l,cmd->receiver.h);
		cmd->encryptType = 0;
		doAddTask(data,info,cmd);
		break;
	case Stock_Msg_StrategyTestStopPush:
		doCancelTask();
		break;
	case Stock_Msg_StrategyTestSetSpeed:
		E15_Debug::Printf(0,"Set Speed to %d\n",cmd->status);
		doSetSpeed(cmd->status);
		if( m_speed_limit != 0 )
			m_speed_limit = m_speed;
		break;
	case Stock_Msg_StrategyTestRange:
		m_day_s = cmd->receiver.l;
		m_day_e = cmd->receiver.h;	
		E15_Debug::Printf(0,"Set Date Range to [%u,%u]\n",m_day_s,m_day_e);
		break;
	case Stock_Msg_QryInstrument://查询指定日期之后的合约
	{
		if( cmd->status <= 0 )
		{
			E15_Debug::Printf(0,"ins buffer len=%ld\n",m_instrument_buffer.Length());
			Response(&info->id,0,cmd,m_instrument_buffer.c_str(),m_instrument_buffer.Length());		
			return;
		}
		E15_InstrumentImportCallback cb;
		cb.on_ins = filter_ins_by_day;
		cb.obj = &cmd->status;
		cb.on_product = 0;
		cb.new_ins_cnt = 0;
		cb.new_product_cnt = 0;
		E15_Value vt;
		m_cache->Dump(&vt,&cb);
		E15_String s;
		E15_String buffer;
		vt.Dump(&s);

		m_zip.zip_start(&buffer);
		m_zip.zip(s.c_str(),s.Length());
		m_zip.zip_end();
		Response(&info->id,0,cmd,buffer.c_str(),buffer.Length());
	}
		break;
	case Stock_Msg_QryDominant://查询指定日期主力合约
	{
		E15_DepthStore * store = m_loader[0]->m_store;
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
		Response(&info->id,0,cmd,buffer.c_str(),buffer.Length());
	}
		break;
	case Stock_Msg_QryClosePrice: //查询收盘价(这里给的是最新价格)
	{
		E15_DepthStore * store = m_loader[0]->m_store;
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
			store->LoadDepth(request_OnDepth,depth,m_cache,0);
		else
		{
			E15_StockDataUUID dt;
			dt.day = cmd->status;	//日期
			dt.time = 153000000; //每日收盘数据
			store->LoadDepth(request_OnDepth,depth,m_cache,&dt);
		}
		E15_String s;
		E15_String buffer;
		v.Dump(&s);

		m_zip.zip_start(&buffer);
		m_zip.zip(s.c_str(),s.Length());
		m_zip.zip_end();
		Response(&info->id,0,cmd,buffer.c_str(),buffer.Length());
	}
		break;		
	default:
		break;
	}
}

void Push_Server::OnResponse(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data)
{

}

int Is_Login_Time(unsigned int day,unsigned int t)
{
	int week_index = E15_SystemApi::GetDayWeek(day);
	if( week_index == 7 )
		return 0; //周日都无交易

#ifdef Future_NoneCN //外盘
	unsigned mmdd = day % 10000;

	//美国11月7日开始实施冬令时。11月8日开始至2011年3月11日这期间
	//冬令时，北京时间，平时的早上6～7点无交易，周6的6点到周一的7点无交易
	unsigned int t1 = 61000000;
	unsigned int t2 = 64000000;	//提前10分钟进入可登录状态

	if( mmdd > 311 && mmdd < 1108 )
	{
		//夏令时，提早1小时
		t1 -= 10000000;
		t2 -= 10000000;
	}

	if( week_index == 6)
	{
		if( t > t1 ) //
			return 0;
		return 1;
	}
	if( week_index == 1 )
	{
		if( t < t2 )
			return 0;
		return 1;
	}
	//其他时间
	if( t <= t1 || t >= t2 )
		return 1;
	return 0;
#else //内盘
	if( week_index == 6)
	{//周6
		//两点半后无交易
		if( t > 23500000 ) //
			return 0;
		return 1;
	}
	//提前15分钟进入可登录状态

	if( week_index == 1 ) //周1的9点前
		if( t < 85500000 )
			return 0;

	//中午11:30:00::000 ~ 13:00:00:000 无交易 （各调整5分钟）

	if( t > 113500000 && t < 125500000 )
		return 0; //用来计算主力和次主力

	//其他
	if( t <= 23500000 ) //02:35:00::000 避免本地时间误差，加5分钟
		return 1;
	if( t <  85500000 )	//预留20分钟查询保证金手续费
		return 0;
	if( t <= 152000000 ) //15:15:00::000 +5分钟
		return 1;
	if( t < 205500000 )
		return 0;

	return 1;
#endif
	return 1;
}

void Push_Server::doSetSpeed(long speed)
{
	if( m_speed == speed )
		return ;

	m_speed = speed;

	long ms = CalcSpeedTimer() ;
	if( ms == m_timer_ms )
		return ;
	m_timer_ms = ms;

//重置定时器
	if( m_timer_ms == m_real_ms )
		return;
	m_real_ms = m_timer_ms;
	ResetTimer(&m_timer_id,m_timer_ms);
}

long Push_Server::CalcSpeedTimer()
{
	m_speed_multi = 1;
	m_speed_adjust = 0;
	long ms = 0;

	long speed = m_speed;
	if( speed <1 )
		speed = 1;
	if( speed <= 100 )
	{
		ms = 1000 / speed;
		ms = ms/10;
		ms *= 10; //保证为10的整数倍
		return ms;
	}

	ms = 10;
	m_speed_multi = speed / 100;
	m_speed_adjust = speed % 100; //纠正速度误差
	return ms;
}


void Push_Server::update_ins_list()
{
	E15_String s;

	m_cache->Dump(&m_instrument_list);

	m_instrument_list.Dump(&s);
	m_instrument_buffer.Reset();
	m_zip.zip_start(&m_instrument_buffer);
	m_zip.zip(s.c_str(), s.Length());
	m_zip.zip_end();

	//发送给其它网关

	if( m_recv_cnt <= 0 )
		return ;

	E15_ServerCmd cmd;

	cmd.cmd = Stock_Msg_InstrumentList; //合约代码信息
	cmd.status = E15_InstrumentType_Futures;
	cmd.zipType = zip_method;

	E15_Id id;
	id.h = 0x3;
	id.l = 0;

	Notify(&id, 0, &cmd, m_instrument_buffer.c_str(), m_instrument_buffer.Length(), 1);

}

void Push_Server::AddSubTask(DepthPushTask * task,E15_QIF_Instrument * ins ,int warning)
{
	if( ins->info->base->is_virtual )
		return ; //虚拟主连合约

	if( task->day1 > ins->info->base->end || task->day2 < ins->info->base->begin  )
	{
		//不在有效数据时间内
		if( !warning )
			return ;
		E15_Debug::PrintfNT(0, "%s 指定的日期[%u,%u] 无行情数据 ,有效时间范围：【%u,%u】\n", ins->nick_id,task->day1,task->day2, ins->info->base->begin,ins->info->base->end);
		return  ; //指定范围内无数据
	}
	//生成任务合约列表
	InstrumentTask * ins_task = new InstrumentTask;
	ins_task->owner = task;
	task->m_data->PutTail(ins_task);

	ins_task->loader.ins = ins;
	ins_task->ins = ins;
	ins_task->day_current = task->day1;
	ins_task->day_finish = task->day2;

	if( ins_task->day_current < ins->info->base->begin )
		ins_task->day_current = ins->info->base->begin;
	if( ins_task->day_finish >  ins->info->base->end )
			ins_task->day_finish =  ins->info->base->end;

	ins_task->loader.uuid.day = ins_task->day_current;
	ins_task->loader.uuid.time = 0;
	ins_task->loader.day_finish = ins_task->day_finish;
	ins_task->map_id = task->m_sub_map->Count();

	InstrumentTaskRef * ref = new InstrumentTaskRef;
	ref->task = ins_task;
	task->m_sub_map->PutTail(ref);
}


static unsigned int NextMonth1(unsigned int date )
{
	unsigned int ret = date / 100; //月份
	ret += 1;
	if( (ret % 100 ) > 12 )
	{
		ret = date/ 10000;
		ret *= 10000;
		ret += 10101;
	}
	else
	{
		ret *= 100;
		ret += 1;
	}
	return ret;
}

static unsigned int CurrentMonth31(unsigned int date )
{
	unsigned int ret = date / 100; //月份
	ret *= 100;
	ret += 31;

	return ret;
}

void Push_Server::doAddTask(E15_String *& data,E15_ServerInfo * info,E15_ServerCmd * cmd)
{
	unsigned int day_min = m_day_s;
	unsigned int day_max = m_day_e;

	if( cmd->receiver.l !=0 )
		day_min = cmd->receiver.l;
	if( cmd->receiver.h !=0 )
		day_max = cmd->receiver.h;

	if( day_max < day_min )
	{
		E15_Debug::PrintfNT(0, "当前指定的日期范围不正确[%u > %u] \n",day_min,day_max);
		
		if( info )
		{
			cmd_notify_proc.receiver.id = cmd->sender.id;
			cmd_notify_proc.sender.id = cmd->receiver.id;
			cmd_notify_proc.cmd = Stock_Msg_StrategyTestFinish;
			cmd_notify_proc.isLast = 1;
			cmd_notify_proc.status = 1;
			cmd_notify_proc.seq = 1;
			notify_info->FmtSS("errmsg","当前指定的日期范围不正确[%u > %u]",day_min,day_max);
			Notify(&info->id,0,&cmd_notify_proc,notify_info); //通知请求者，
		}
		cmd->receiver.id = cmd->sender.id;
		return ;
	}
	stop_status = 0;
	doSpliteTask(data,info,cmd,day_min,day_max);
}

void Push_Server::doSpliteTask(E15_String *& data,E15_ServerInfo * info,E15_ServerCmd * cmd,unsigned int day1 ,unsigned int day2)
{
	//按月份拆分任务，避免频繁的发生数据库切换操作
	int i;
	int cnt;
	const char * id ;
	E15_QIF_Instrument * ins;
	DepthPushTask * task;
	unsigned int cur_31;
	int cnt1 = m_task->Count();
	int task_index = 0;
	while( day1 <= day2 )
	{
		cur_31 = CurrentMonth31(day1);
		if( cur_31 > day2 )
			cur_31 = day2;

		task = new DepthPushTask;
		task->req_task_last = 0;
		task->req_task_index = task_index++;		
		if( info )
		{
			task->req_user.id = info->id.id;
			task->req_obj.id = cmd->sender.id;
		}
		else
		{
			task->req_user.h = 3;
			task->req_user.l = 0;
		}

		task->id_cmd = new E15_String;

		task->id_cmd->Strcpy(data->c_str(),data->Length());
		task->seq = m_task_seq++;
		task->day1 = day1;
		task->day2 =cur_31;
		task->id_cmd->Append(" %u %u", day1,cur_31);
		task->id_list.Split(data,  ',' , 1);
		task->is_csv = cmd->encryptType;
		cnt = task->id_list.Size();

		for( i=0; i< cnt; i++ )
		{
			id = task->id_list.At(i)->c_str();

			if( task->find_task(id))
				continue; //相同合约，忽略

			ins = m_cache->PeekInstrument(id); //表示合约
			if( !ins )
			{
				E15_Debug::PrintfNT(0, "合约 %s 不存在 \n",id);
				continue;
			}
			AddSubTask(task,ins,1);
		}

		m_task->PutTail(task);

		day1 = NextMonth1(day1);
	}
	//第一个任务
	int cnt2 = m_task->Count() - cnt1;
	E15_Debug::Printf(0, "共生成 %d 个子任务\n",cnt2);
	do
	{
		if( cnt2 > 0 )
		{
			task = (DepthPushTask *)m_task->Tail(0);
			task->req_task_last = cnt2;
			cmd_notify_proc.status = cnt2;
			cmd_notify_proc.receiver.id = task->req_obj.id;
			cmd_notify_proc.sender.id = task->req_obj.id;
			cmd_notify_proc.cmd = Stock_Msg_StrategyTestFinish;
			cmd->isLast = 0;
			break;
		}
		if( !info )
			break;
		cmd->receiver.id = cmd->sender.id;
		Response(&info->id,0,cmd,(const E15_String * )0);

		cmd_notify_proc.receiver.id = info->id.id;
		cmd_notify_proc.sender.id = cmd->sender.id;
		cmd_notify_proc.cmd = Stock_Msg_StrategyTestFinish;
		cmd_notify_proc.isLast = 1;
		cmd_notify_proc.status = 1;
		cmd_notify_proc.seq = 1;
		notify_info->FmtSS("errmsg","[%u,%u] 没有有效任务",day1,day2);
		
		Notify(&info->id,0,&cmd_notify_proc,notify_info); //通知请求者
	} while (0);
	
	StartTask( 0 );
}

void Push_Server::doAddTaskAll(unsigned int day1 ,unsigned int day2 )
{
	if( day1 ==0 )
		day1 = m_day_s;
	if( day2==0 )
		day2 = m_day_e;

	if( day2 < day1 )
	{
		E15_Debug::PrintfNT(0,"日期范围不正确[%u,%u]\n",day1,day2);
		return ;
	}

	int cnt1 = m_task->Count();
	while( day1 <= day2 )
	{

		if( E15_SystemApi::GetDayWeek(day1) != 7) //周日肯定无行情
			CreateTaskByDay(day1,day1);//不知道为何，单日的速度最高？？？？？？？
		day1 = E15_SystemApi::NextDate(day1);
	}

	int cnt2 = m_task->Count() - cnt1;

	E15_Debug::Printf(0, "共生成 %d 个子任务\n",cnt2);
	//第一个任务
	StartTask( 0 );

}

void Push_Server::doAddTaskMainByDay(unsigned int day,E15_Value * list,int doninant_flag)
{
	int i;
	int cnt;
	const char * id ;

	DepthPushTask * task;

	E15_QIF_Instrument * ins;
	task = new DepthPushTask;
	task->id_cmd = new E15_String;
	task->dominant = doninant_flag;
	task->seq = m_task_seq++;
	task->day1 = day;
	task->day2 = day;
	task->id_cmd->Append(" %u %u", day,day);

	cnt = list->Count();

	E15_Key * key;
	E15_Value * v;

	for( i=0; i< cnt; i++ )
	{
		v = list->At(i, &key);
		id = v->GetBytes(0);

		if( task->find_task(id))
			continue; //相同合约，忽略

		ins = m_cache->PeekInstrument(id); //表示合约
		if( !ins )
		{
			E15_Debug::PrintfNT(0, "合约 %s 不存在 \n",id);
			continue;
		}
		AddSubTask(task,ins,1);
	}

	m_task->PutTail(task);

	E15_Debug::Printf(0, "共生成 1 个子任务\n");
	StartTask( 0 );
}

void Push_Server::doAddTaskMain(unsigned int day1 ,unsigned int day2 )
{
	if( day1 ==0 )
		day1 = m_day_s;
	if( day2==0 )
		day2 = m_day_e;

	if( day2 < day1 )
	{
		E15_Debug::PrintfNT(0,"日期范围不正确[%u,%u]\n",day1,day2);
		return ;
	}

	while( day1 <= day2 )
	{

		if( E15_SystemApi::GetDayWeek(day1) != 7) //周日肯定无行情
		{
			GetDominantByDay(day1);//不知道为何，单日的速度最高？？？？？？？
		}
		day1 = E15_SystemApi::NextDate(day1);
	}
}

void Push_Server::doAddTaskMain2(unsigned int day1 ,unsigned int day2 )
{
	if( day1 ==0 )
		day1 = m_day_s;
	if( day2==0 )
		day2 = m_day_e;

	if( day2 < day1 )
	{
		E15_Debug::PrintfNT(0,"日期范围不正确[%u,%u]\n",day1,day2);
		return ;
	}

	while( day1 <= day2 )
	{

		if( E15_SystemApi::GetDayWeek(day1) != 7) //周日肯定无行情
		{
			GetDominantByDay(day1,1);//不知道为何，单日的速度最高？？？？？？？
		}
		day1 = E15_SystemApi::NextDate(day1);
	}
}

struct BuidTaskParam
{
	Push_Server * server;
	DepthPushTask * task;
};

int build_task(E15_QIF_Instrument * pstock,BuidTaskParam * p)
{
	p->server->AddSubTask( p->task, pstock );
	return 0;
}


void Push_Server::CreateTaskByDay(unsigned int day1,unsigned int day2)
{
	DepthPushTask * task;
	task = new DepthPushTask;

	task->seq = m_task_seq++;
	task->day1 = day1;
	task->day2 =day2;

	BuidTaskParam p;
	p.server = this;
	p.task = task;
	m_cache->Each((int (*)(E15_QIF_Instrument *,void *))build_task,&p);

	E15_Debug::Printf(0, "CreateTaskByDay ins cnt = %ld\n",task->m_data->Count());
	m_task->PutTail(task);
}

void Push_Server::GetDominantByDay(unsigned int day,int minor )
{
	if( minor )
		m_dispatch[0]->Push(0,0,3,day,0,0);
	else
		m_dispatch[0]->Push(0,0,4,day,0,0);
}

void Push_Server::StopTask(DepthPushTask * task)
{
	stop_status = 1;
	task->need_send_cnt = 0x7fffffffffffffff;
	InstrumentTask * ins_task = (InstrumentTask *)task->m_data->Head(0);
	if( !ins_task )
	{
		delete task;
		m_current = 0;
		return ;
	}

	if(task->current )
	{
		m_current->current->task->loader.cache_ok->RemoveAll();
		m_current->current->task->sending = 0;
	}
	m_current = task;

	E15_Id sender;
	while( ins_task )
	{
		ins_task->loader.uuid.day = E15_SystemApi::NextDate(ins_task->loader.day_finish );

		// sender.h = task->seq;
		// sender.l = ins_task->map_id;

		// int index = ins_task->ins->info->hash & Load_Threads_Mask;
		// ins_task->loader.is_loading = 1;
		// ins_task->loader.current = (DepthLoaderCache*)ins_task->loader.cache_free->Head(0);
		// m_dispatch[index]->Push(&sender,0,3,0,&ins_task->loader,0);

		ins_task = (InstrumentTask *)ins_task->Next();
	}
}

void Push_Server::StartTask(DepthPushTask * task)
{
	if( m_current )
		return ; //任务执行当中

	if( !task )
	{
		if( stop_status )
			m_task->RemoveAll();
		task = (DepthPushTask *)m_task->Head(0);
		if( !task )
		{
			if( 1000 == m_real_ms )
				return ;
			m_real_ms = 1000;
			ResetTimer(&m_timer_id,1000); //每秒
			return;
		}
	}

	if( m_current == task )
		return;//当前任务相同

	if( task->req_task_index == 0 )
		task_tick_cnt = 0;
	if( m_timer_id.l == 0 )
	{
		E15_ServerCmd timer_cmd;
		SetTimer(0,0,m_timer_ms,&m_timer_id,&timer_cmd,0,0);
	}
	InstrumentTask * ins_task = (InstrumentTask *)task->m_data->Head(0);
	if( !ins_task )
	{
		if( task->req_user.id != 0 )
		{
			cmd_notify_proc.isLast = task->req_task_last;
			cmd_notify_proc.seq = task->req_task_index;
			task_tick_cnt += task->depth_cnt;
			notify_info->FmtSS("errmsg","任务%u / %d 执行完毕,共  %lld 条行情",task->seq,task->req_task_last,task_tick_cnt);
			Notify(&task->req_user,0,&cmd_notify_proc,notify_info); //通知请求者，
		}
		if( task->req_task_last )
			task_tick_cnt = 0;
		delete task;
		m_current = 0;
		return ;
	}

	m_current = task;

	if( task->id_cmd )
		E15_Debug::PrintfNT(0,"启动任务 %u %s,ins cnt=%ld\n",task->seq,task->id_cmd->c_str(),task->m_data->Count());
	else
		E15_Debug::PrintfNT(0,"启动任务 %u [所有合约 ins cnt=%ld]\n",task->seq,task->m_data->Count());

	E15_Id sender;
	while( ins_task )
	{
		sender.h = task->seq;
		sender.l = ins_task->map_id;

		int index = ins_task->ins->info->hash & Load_Threads_Mask;
		ins_task->loader.is_loading = 1;
		ins_task->loader.current = (DepthLoaderCache*)ins_task->loader.cache_free->Head(0);
		m_dispatch[index]->Push(&sender,0,1,0,&ins_task->loader,0);

		ins_task = (InstrumentTask *)ins_task->Next();
	}

	if( m_timer_ms != m_real_ms )
	{
		m_real_ms = m_timer_ms;
		ResetTimer(&m_timer_id,m_timer_ms);
	}
}

void Push_Server::OnTimer(E15_ServerInfo * s,E15_TimerInfo*info,E15_ServerCmd * cmd,E15_String *& data)
{
	cmd->status = 0;
	if( info->repeat == 1 )
	{
		m_elapse = info->elapse;
	}
	else
	{
		if(  (info->elapse - m_elapse) > 5000 )
		{
			cmd->status = 1;
			m_elapse = info->elapse;
		}
	}
	doTimerDriver(cmd->status);
}

void Push_Server::OnNotify(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data)
{
}

void Push_Server::OnSelfCall(E15_ServerInfo * info,E15_ServerCmd * cmd,E15_Object * o)
{
	E15_String * data = (E15_String *)o;
	//自己发给自己的消息
	switch( cmd->cmd)
	{
	case DepthLoaderMsg_SetSpeed: //设置速度
		doSetSpeed(cmd->status);
		if( m_speed_limit != 0 )
			m_speed_limit = m_speed;
		break;
	case DepthLoaderMsg_SetRange:	//设置日期范围
		m_day_s = cmd->receiver.l;
		m_day_e = cmd->receiver.h;
		break;
	case DepthLoaderMsg_AddTask:	//启动行情加载
		doAddTask(data,0,cmd);
		data = 0;
		break;
	case DepthLoaderMsg_AddTaskAll:
		//按天生成任务
		doAddTaskAll(cmd->receiver.l,cmd->receiver.h);
		break; //推送指定时间范围内所有合约的tick
	case DepthLoaderMsg_AddTaskMain:
		//按天生成任务
		doAddTaskMain(cmd->receiver.l,cmd->receiver.h);
		break; //推送指定时间范围内所有合约的tick
	case DepthLoaderMsg_AddTaskMain2:
		//按天生成任务
		doAddTaskMain(cmd->receiver.l,cmd->receiver.h);
		break; //推送指定时间范围内所有合约的tick
	case DepthLoaderMsg_DepthLoadOk: //加载完成的行情数据
		//更新当前任务的加载状态
		UpdateLoadStatus((InstrumentTask *)o);
		break;
	case DepthLoaderMsg_DominantList:
	{
		//更新当前任务的加载状态
		E15_Value vt;
		vt.Import(data->c_str(), data->Length() );
		doAddTaskMainByDay(cmd->status,&vt); //以主连id发送
	}
		break;
	case DepthLoaderMsg_DominantList2:
	{
		//更新当前任务的加载状态
		E15_Value vt;
		vt.Import(data->c_str(), data->Length() );
		doAddTaskMainByDay(cmd->status,&vt,0); //以原始ID发送
	}
		break;
	case DepthLoaderMsg_PrintInstrument:
		if( data )
			PrintInstrument(data->c_str());
		else
			PrintInstrument("");
		break;
	case DepthLoaderMsg_SetCsv:
		//
		break;
	default:
		break;
	}
}

struct PrintInstrumentCallback
{
	const char * filter;
	unsigned int day;
};

int do_print_ins(E15_QIF_Instrument * ins,PrintInstrumentCallback * cb)
{
	if( ins->info->base->is_virtual )
		return 0;
	if( cb->filter )
	{
		if( strstr(ins->nick_id,cb->filter) != ins->nick_id )
			return 0;
	}
	if( cb->day != 0 )
	{
		if( ins->info->base->begin > cb->day )
			return 0;
		if( ins->info->base->end < cb->day )
			return 0;
	}

	E15_Debug::PrintfNT(0, "%8s [%u,%u] price_tick = %lld,Multi=%ld %s\n",
			ins->nick_id,ins->info->base->begin,ins->info->base->end,
			ins->info->product->price_tick,ins->info->product->Multiple,ins->product->base.name);

	return 0;
}

int do_print_product(E15_QIF_Product * p,PrintInstrumentCallback * cb)
{
	p->instruments->each( (int (*)(E15_Object *,void * ))do_print_ins, cb);
	return 0;
}


void Push_Server::PrintInstrument(const char * cmd)
{
	E15_StringArray sa;
	sa.Split(cmd, ',', 0);

	PrintInstrumentCallback cb;
	cb.day = 0;
	cb.filter = 0;
	do
	{
		if( sa.Size() < 1 )
			break;
		E15_String * s = sa.At(0);
		if( s->Length() > 0 && !s->Equal("*") )
			cb.filter = s->c_str();
		if( sa.Size() < 2 )
			break;

		s = sa.At(1);
		if( s->Length() < 1 )
			break;
		cb.day = s->ToInt();
	}while(0);


	m_cache->Each((int (*)(E15_QIF_Product *,void *))do_print_product,&cb);
}

int Push_Server::doLoadDepth(InstrumentTask * task )
{
	if( task->loader.is_loading )
		return 0;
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
	int index = task->ins->info->hash & Load_Threads_Mask;
	
	m_dispatch[index]->Push(&sender,&receiver,1,0,&task->loader,0);
	return 1;
}

void Push_Server::UpdateLoadStatus(InstrumentTask * task)
{
	task->loader.is_loading = 0;
	if( !task->loader.current )
		return ;

	task->loader.cache_ok->PutTail(task->loader.current);
	if( !task->sending )
		task->sending = (DepthLoaderCache*)task->loader.cache_ok->Head(0);

	if( !task->m_ref )
	{
		task->m_ref = new InstrumentTaskRef;
		task->m_ref->task = task;
		m_current->m_depth->PutTail(task->m_ref);
	}
	if(  !m_current->current  )
		m_current->current = task->m_ref;

	do
	{
		if( task->loader.current->ret <= 0)
			break;
		if( task->loader.uuid.day > task->day_finish)
			break;
		task->loader.current =0;
		CheckSecondLoader(task);
		return ;
	} while (0);
	task->loader.current = 0;
}

int Push_Server::doCheckSecondLoader(InstrumentTask * task)
{
	if( stop_status )
		return -1;
	if( task->loader.is_loading )
		return 0; //正在加载
	if( task->loader.uuid.day > task->day_finish)
		return -1;//已经加载完毕
	//可以启动新的加载任务
	doLoadDepth(task);
	return 1;
}

int Push_Server::CheckSecondLoader(InstrumentTask * task)
{
	if( !task->sending )
	{
		task->sending = (DepthLoaderCache*)task->loader.cache_ok->Head(0);
		if( !task->sending ) //没有可发送数据
		{
			if( m_current->current == task->m_ref)
			{
				m_current->current = (InstrumentTaskRef*)task->m_ref->Next();
				task->m_ref->Remove();
				if( !m_current->current)
					m_current->current = (InstrumentTaskRef *)m_current->m_depth->Head(0);
			}
			delete task->m_ref;
			task->m_ref = 0;
		}

	}
	int ret = doCheckSecondLoader(task );
	if( ret >= 0 )
		return ret;
	//不需要加载了，查看是否发送完毕
	if( task->sending )
		return ret;

	//不需要加载，且发送完毕
	do
	{
		if( !m_current->current )
			break;
		if( m_current->current != task->m_ref )
			break;
		m_current->current = (InstrumentTaskRef *)m_current->current->Next();
		task->m_ref->Remove();//避免后面的Head(0)再取到自己
		if( m_current->current )
			break ;
		m_current->current = (InstrumentTaskRef *)m_current->m_depth->Head(0);
	}while(0);

	//没有更多数据了
	delete task->m_ref;
	task->m_ref = 0;
	delete task;
//	E15_Debug::Printf(0,"任务 %u对应合约 %s行情加载完毕,共  %d 条行情 ,剩余 %d个合约  \n",m_current->seq,id,depth_cnt,ins_cnt);
	if( m_current->m_data->Count() > 0 )
		return -1;

	m_current->current = 0 ;
	E15_Debug::Printf(0,"任务%u 执行完毕,共  %d 条行情  \n",m_current->req_task_index,m_current->depth_cnt);

	if( m_current->req_user.id != 0 )
	{
		cmd_notify_proc.isLast = m_current->req_task_last;
		cmd_notify_proc.seq = m_current->req_task_index;
		task_tick_cnt += m_current->depth_cnt;

		notify_info->FmtSS("errmsg","任务%u 执行完毕,共  %lld 条行情",m_current->req_task_index,task_tick_cnt);
		Notify(&m_current->req_user,0,&cmd_notify_proc,notify_info); //通知请求者，
		if( m_current->req_task_last )
			task_tick_cnt = 0;
	}

	delete m_current ;
	m_current = 0;

	return -1;
}


int get_id_month(const char * id)
{
	int ret = 0;
	while( *id )
	{
		if( *id >= '0' && *id <= '9' )
			break;
		id++;
	}
	while( *id )
	{
		if( *id < '0' && *id > '9' )
			break;

		ret *= 10;
		ret +=  *id - '0';
		id++;
	}
	return ret;
}

int Push_Server_on_unzip_depth(const char *ins_id, MarketDepthFull * depth,void * cbdata)
{
	DepthPrintItem * pi = new DepthPrintItem;
	pi->base = *depth->base;

	((E15_Queue*)cbdata)->PutTail(pi);
	return 0;
}

int Push_Server_on_unzip_depth2(const char *ins_id,const MarketDepthFull * depth,DepthPushTask * m_current)
{
	E15_Debug::PrintfNT(0,"[%u:%09u] [%10ld/%10ld] Depth::%s price=%lld,[buy-sale]=[%lld-%lld]\n",
		depth->base->nActionDay,depth->base->nTime,
		m_current->current->task->depth_cnt,m_current->depth_cnt, m_current->current->task->ins->nick_id ,
		depth->base->nPrice,
		depth->base->bid_ask.Bid,depth->base->bid_ask.Ask);
	return 0;
}

int Push_Server::doSend(E15_DepthZipBlock *& depth,int print_flag)
{
	if( stop_status )
	{
		int ret = depth->item_cnt;
		delete depth;
		depth = 0;
		return ret;
	}
	if( depth->minute.day > m_current->current->task->day_finish )
	{
		delete depth;
		depth = 0;
		return 0;
	}
	if( m_recv_cnt > 0 )
	{
		m_current->depth_cnt += depth->item_cnt;
		m_current->current->task->depth_cnt += depth->item_cnt;

		m_notify_cmd.status = depth->item_cnt;
		m_notify_cmd.sender.h = 1;//压缩格式
		m_notify_cmd.sender.l = 0;
		m_notify_cmd.zipType = zip_method;

		//压缩的分钟时间戳
		m_notify_cmd.receiver.h = depth->minute.day;
		m_notify_cmd.receiver.l = depth->minute.time;

		if( m_current->dominant )
		{
			//主连的月份
			m_notify_cmd.sender.l = get_id_month(m_current->current->task->ins->nick_id);
		}
		Notify(&m_current->req_user,0,&m_notify_cmd,depth->depth.c_str(),depth->depth.Length(),1);

		m_current->depth_cnt += depth->item_cnt;
		m_current->current->task->depth_cnt += depth->item_cnt;

		int ret = depth->item_cnt;
		delete depth;
		depth = 0;
		return ret;		
	}

	if( m_speed > 10000 )
	{
		MarketDepthFull tick;
		print_di = 0;
		m_current->depth_cnt += depth->item_cnt;
		m_current->current->task->depth_cnt += depth->item_cnt;
		//只显示最后1个tick
		//m_current,(on_unzip_depth)Push_Server_on_unzip_depth2,depth->depth.c_str(),depth->depth.Length());
		E15_String buffer;
		if( E15_StockZipHelper::UnzipDepthLast(&m_zip,&tick,depth->depth.c_str(),depth->depth.Length(),&buffer) )
		{
			E15_Debug::PrintfNT(0,"[%u:%09u] [%10ld/%10ld] Depth::%s price=%lld,[buy-sale]=[%lld-%lld] bid_ask_cnt = %lld\n",
				tick.base->nActionDay,tick.base->nTime,
				m_current->current->task->depth_cnt,m_current->depth_cnt, m_current->current->task->ins->nick_id ,
				tick.base->nPrice,
				tick.base->bid_ask.Bid,tick.base->bid_ask.Ask,
				tick.bid_ask_cnt);
		}
		
		int ret = depth->item_cnt;
		delete depth;
		depth = 0;
		return ret;			
	}

	if( !print_di )
	{
		if( depth->item_cnt > 0 && depth->unzip_items == 0 )
		{
			depth->unzip_items = new E15_Queue;
			E15_StockZipHelper::UnzipDepth(&m_zip,depth->unzip_items,Push_Server_on_unzip_depth,depth->depth.c_str(),depth->depth.Length());
			print_di = (DepthPrintItem*) depth->unzip_items->Head(0);
		}
		if( !print_di )
		{
			delete depth;
			depth = 0;
			return 0;
		}
	}

	E15_Debug::PrintfNT(0,"[%u:%09u] [%10ld/%10ld] Depth::%s price=%lld,[buy-sale]=[%lld-%lld]\n",
		print_di->base.nActionDay,print_di->base.nTime,
		m_current->current->task->depth_cnt,m_current->depth_cnt, m_current->current->task->ins->nick_id ,
		print_di->base.nPrice,
		print_di->base.bid_ask.Bid,print_di->base.bid_ask.Ask);
	if( m_speed <= 10000 )
	{
		m_current->depth_cnt += 1;
		m_current->current->task->depth_cnt += 1;
	}
	print_di = (DepthPrintItem*) print_di->Next();
	if( !print_di )
	{
		delete depth;
		depth = 0;
	}

	return 1;
}


void Push_Server::doTimerDriver(int print_flag)
{
	if( print_flag )
	{
		//数据库定时ping
		for( int i= 0; i< Max_Load_Threads; i++)
			m_dispatch[i]->Push(0,0,2,0,0,0);
	}
	if( m_speed < 1 )
		return ; //相当于暂停状态
	if( !m_current )
	{
		StartTask(0);
		return ;
	}

	if( !m_current->current )
		return ;


	if(  print_flag )
	{
		int ins_cnt = m_current->m_data->Count() ;
		E15_Debug::Printf(0,"任务 %u 剩余 %d个合约 \n",m_current->req_task_index,ins_cnt);
		cmd_notify_proc.isLast = 0;
		cmd_notify_proc.seq = m_current->req_task_index;
		notify_info->FmtSS("errmsg","正在执行任务%u,已完成  %lld 条行情",m_current->req_task_index,task_tick_cnt + m_current->depth_cnt);
		Notify(&m_current->req_user,0,&cmd_notify_proc,notify_info); //通知请求者，

	}

	m_current->need_send_cnt += m_speed_multi; //每tick增加一次发送量

	E15_DepthZipBlock * depth;
	InstrumentTask * ptask;

	int send_cnt = m_current->need_send_cnt;
	long i;
	int cnt = m_current->m_depth->Count();
	if( cnt == 0  )
		return ;

	for(i=0;i < send_cnt; i++ )
	{
		depth = 0;
		if(! m_current->current )
			break;
		ptask = m_current->current->task;
		if( !ptask->sending )
		{
			CheckSecondLoader(ptask);
			if( !m_current )
				break;
			continue;
		}

		depth = (E15_DepthZipBlock *)m_current->current->task->sending->data->Head(0);
		if( !depth )
		{
			ptask->loader.cache_free->PutTail(m_current->current->task->sending);
			m_current->current->task->sending = 0;
			//没有可发送的数据
			CheckSecondLoader(ptask);
			if( !m_current )
				break;
			continue;
		}
		int do_cnt = 0;
		if( m_current->is_csv )
		{
			do_cnt = depth->item_cnt;
			if( csv_store )
				csv_store->SaveDepthZip( m_current->current->task->ins, &depth->uid,depth->item_cnt,&depth->depth,&depth->kinfo);

			m_current->depth_cnt += depth->item_cnt;
			m_current->current->task->depth_cnt += depth->item_cnt;	
			delete depth;
			depth = 0;
		}
		else
			do_cnt = doSend(depth,print_flag);
		i += do_cnt;

		print_flag = 0; //保证只打印一次
		if( !m_current )
			return ;
		if( !m_current->current  )
			return;

		m_current->need_send_cnt -= do_cnt;

		if( cnt <= 1 ) //只有1个或者没有更多,不用切换
			continue;

		m_current->current = (InstrumentTaskRef *)m_current->current->Next();
		if( m_current->current )
			continue;

		//回到队列头
		m_current->current = (InstrumentTaskRef *)m_current->m_depth->Head(0);
		if( !m_current->current )
			break ;
	}
}

