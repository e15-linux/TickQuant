#include <string.h>

#include "depth_copy.h"
#include "E15_tree.h"
#include "E15_file.h"
#include "E15_stream.h"
#include "E15_debug.h"
#include "E15_system.h"
#include "stock_msg.h"

#include "depth_load.h"
#include "store_engine.h"
#include "zip_store_api.h"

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
	if( ins->nick_id[0] == ':')
		return 0;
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

extern int force_re_zip ;

Depth_Copy::Depth_Copy()
{
	time_ctrl = CreateBrokerControl();
	time_ctrl->Init( "../ini/control.ini", "../ini/product.ini" );

	need_re_zip = force_re_zip;

	m_task = new E15_Queue(0,0);
	m_stock = Create_E15_InstrumentCache();
	m_speed_limit = 0;
	m_speed = 2;
	m_speed_multi = 0;
	m_speed_adjust = 0;

	m_day_s = 0;
	m_day_e = 0;
	m_task_seq = 0;

	m_timer_ms = CalcSpeedTimer();
	m_real_ms = 1000;

	//初始化合约信息

	//初始化产品信息
	int i;
	for( i=0; i< Max_Load_Threads; i++ )
	{
		m_dispatch[i] = new E15_Dispatch;
		m_loader[i] = new DepthLoader(m_dispatch[i],(fDepthLoaderReport)DepthLoaderReport,this);
		m_loader[i]->InitDB("../ini/src_engine.ini",0);
	}

	int method_src = m_zip_src.Method( m_loader[0]->m_engine.zip_method);

	m_engine.InitStore("../ini/target_engine.ini");
	m_store = m_engine.CreateDepth(0);

	int method_dst = m_zip_save.Method(m_engine.zip_method );

	if( method_dst != method_src )
	{
		need_re_zip = 1;
	}

	Product_CallbackInfo cb;
	cb.stock = m_stock;
	cb.time_ctrl = time_ctrl;

	if( m_loader[0]->m_store )
	{
		m_loader[0]->m_store->QueryProduct( (History_OnProduct)do_OnProduct, &cb);
		m_loader[0]->m_store->QueryInstrument( (History_OnInstrument)depth_OnInstrument, m_stock);
	}

	m_Parallelism = 0;
	m_elapse = 0;
//	m_stock->PrintInstrument();
	for( i=0; i< Max_Load_Threads; i++ )
	{
		m_dispatch[i]->Start(m_loader[i],"tick行情加载");
	}
}

Depth_Copy::~Depth_Copy()
{
	if( m_timer_id.l )
		ClearTimer(&m_timer_id);

	int i;
	for( i=0; i< Max_Load_Threads; i++ )
	{
		m_dispatch[i]->Stop();
	}
	for( i=0; i< Max_Load_Threads; i++ )
	{

		delete m_dispatch[i];
		delete m_loader[i];
	}
	delete m_task;
	delete m_store;
	delete m_stock;
	delete time_ctrl;
}

/* server callback */
int Depth_Copy::OnOpen(E15_ServerInfo * info,E15_String *& json)
{
	return 0;
}

int Depth_Copy::OnClose(E15_ServerInfo * info)
{
	return 0;
}

void Depth_Copy::OnRequest(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data)
{
}

void Depth_Copy::OnResponse(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data)
{

}

long Depth_Copy::CalcSpeedTimer()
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

typedef struct DominantTaskCallback
{
	E15_InstrumentCache * cache;
	DepthPushTask * task;
	InstrumentTask * ins_task;
	E15_QIF_Instrument * task_ins;
}DominantTaskCallback;

int add_task_on_dominant(DominantTaskCallback * cb,unsigned int day,const char * product,const char * dominant,const char * minor)
{
	if( !dominant )
		return 0;
	E15_QIF_Instrument * ins = cb->cache->PeekInstrument(dominant);
	if( !ins )
		return 0;
	InstrumentTask * ins_task = cb->ins_task;
	if( !ins_task || ins_task->ins != ins )
	{
		ins_task = new InstrumentTask;
		cb->ins_task = ins_task;
		ins_task->owner = cb->task;
	
		cb->task->m_data->PutTail(ins_task);
	
		ins_task->loader.ins = ins;
		ins_task->ins = ins;
		ins_task->day_current = day;
		ins_task->day_finish = day;
	
		if( ins_task->day_current < ins->info->base->begin )
			ins_task->day_current = ins->info->base->begin;
		if( ins_task->day_finish >  ins->info->base->end )
				ins_task->day_finish = ins->info->base->end;
	
		ins_task->loader.uuid.day = ins_task->day_current;
		ins_task->loader.uuid.time = 0;
		ins_task->loader.day_finish = ins_task->day_finish;
		ins_task->map_id = cb->task->m_sub_map->Count();
		ins_task->task_ins = cb->task_ins;
		InstrumentTaskRef * ref = new InstrumentTaskRef;

		ref->task = ins_task;
		cb->task->m_sub_map->PutTail(ref);
	}

	//当合约相同则延展日期
	ins_task->day_finish = day;
	ins_task->loader.day_finish = day;
	return 0;
}

void Depth_Copy::AddSubTask(DepthPushTask * task,E15_QIF_Instrument * ins,int warning )
{
	if( task->day1 > ins->info->base->end || task->day2 < ins->info->base->begin  )
	{
		//不在有效数据时间内
		if( !warning )
			return ;
		E15_Debug::PrintfNT(0, "%s 指定的日期[%u,%u] 无行情数据 ,有效时间范围：【%u,%u】\n", ins->nick_id,task->day1,task->day2, ins->info->base->begin,ins->info->base->end);
		return  ; //指定范围内无数据
	}

	if( ins->info->base->is_virtual )
	{
		//虚拟的主连，需要转换成真正的主力合约
		DominantTaskCallback info;
		info.cache = m_stock;
		info.ins_task = 0;
		info.task = task;
		info.task_ins = ins;
		DominantQueryParams dqp;
		dqp.cb_data = &info;
		dqp.cb_func = (History_OnDominant)add_task_on_dominant;
		dqp.product = ins->pid;
		dqp.range.day_min = task->day1;
		dqp.range.day_max = task->day2;
		m_loader[0]->m_store->QueryDominant(&dqp);
		return;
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
			ins_task->day_finish = ins->info->base->end;

	ins_task->loader.uuid.day = ins_task->day_current;
	ins_task->loader.uuid.time = 0;
	ins_task->loader.day_finish = ins_task->day_finish;
	ins_task->map_id = task->m_sub_map->Count();
	ins_task->task_ins = ins;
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


void Depth_Copy::doAddTaskP(E15_String *& data,unsigned int day1,unsigned int day2)
{
	unsigned int day_min = m_day_s;
	unsigned int day_max = m_day_e;

	if( day1 !=0 )
		day_min = day1;
	if( day2 !=0 )
		day_max = day2;

	if( day_max < day_min )
	{
		E15_Debug::PrintfNT(0, "当前指定的日期范围不正确[% > %u] \n",day_min,day_max);
		return ;
	}
	doSpliteTaskP(data,day_min,day_max);
}

void Depth_Copy::doSpliteTaskP(E15_String *& data,unsigned int day1 ,unsigned int day2 )
{
	//按月份拆分任务，避免频繁的发生数据库切换操作
	int i;
	int cnt;
	const char * pid;

	E15_QIF_Product * product;
	E15_QIF_Instrument * ins;
	DepthPushTask * task;
	unsigned int cur_31;

	while( day1 <= day2 )
	{
		//生成任务::
		cur_31 = CurrentMonth31(day1);
		if( cur_31 > day2 )
			cur_31 = day2;

		task = new DepthPushTask;
		task->id_cmd = new E15_String;
		task->id_cmd->Strcpy(data->c_str(),data->Length());
		task->seq = m_task_seq++;
		task->day1 = day1;
		task->day2 =cur_31;
		task->id_cmd->Append(" %u %u", day1,cur_31);

		task->id_list.Split(data,  ',' , 1);
		cnt = task->id_list.Size();

		for( i=0; i< cnt; i++ )
		{
			pid = task->id_list.At(i)->c_str();

			product = m_stock->PeekProduct(pid);
			if( !product )
				continue;

			ins = (E15_QIF_Instrument *)product->instruments->Head(0);
			while( ins )
			{
				if( !task->find_task(ins->nick_id))
					AddSubTask(task,ins,1);
				ins = (E15_QIF_Instrument *)ins->Next();
			}
		}

		m_task->PutTail(task);

		day1 = NextMonth1(day1);
	}
	//第一个任务
	StartTask( 0 );
}

void Depth_Copy::doAddTask(E15_String *& data,unsigned int day1 ,unsigned int day2 )
{
	unsigned int day_min = m_day_s;
	unsigned int day_max = m_day_e;

	if( day1 !=0 )
		day_min = day1;
	if( day2 !=0 )
		day_max = day2;

	if( day_max < day_min )
	{
		E15_Debug::PrintfNT(0, "当前指定的日期范围不正确[% > %u] \n",day_min,day_max);
		return ;
	}
	doSpliteTask(data,day_min,day_max);
}

void Depth_Copy::doSpliteTask(E15_String *& data,unsigned int day1 ,unsigned int day2 )
{
	//按月份拆分任务，避免频繁的发生数据库切换操作
	int i;
	int cnt;
	const char * id ;

	E15_QIF_Instrument * ins;
	DepthPushTask * task;
	unsigned int cur_31;

	while( day1 <= day2 )
	{
		//生成任务::
		cur_31 = CurrentMonth31(day1);
		if( cur_31 > day2 )
			cur_31 = day2;

		task = new DepthPushTask;
		task->id_cmd = new E15_String;
		task->id_cmd->Strcpy(data->c_str(),data->Length());
		task->seq = m_task_seq++;
		task->day1 = day1;
		task->day2 =cur_31;
		task->id_cmd->Append(" %u %u", day1,cur_31);

		task->id_list.Split(data,  ',' , 1);
		cnt = task->id_list.Size();

		for( i=0; i< cnt; i++ )
		{
			id = task->id_list.At(i)->c_str();

			if( task->find_task(id))
				continue; //相同合约，忽略

			ins = m_stock->PeekInstrument(id); //表示合约
			if( ! ins )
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
	StartTask( 0 );

}

void Depth_Copy::doAddTaskAll(unsigned int day1 ,unsigned int day2 )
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

	//按月份拆分任务，避免频繁的发生数据库切换操作
	//unsigned int cur_31;
	//int i;
	//unsigned int day_ref;
	while( day1 <= day2 )
	{
		//生成任务::
//		cur_31 = CurrentMonth31(day1);
//		if( cur_31 > day2 )
//			cur_31 = day2;
//		CreateTaskByDay(day1,cur_31);
		//每5天一个任务
/*		
		day_ref = day1;
		for( i=0; i< 10; i++ )
		{
			day_ref = E15_SystemApi::NextDate(day_ref);
			if( day_ref > day2 )
			{
				day_ref = day2;
				break;
			}
		}

		CreateTaskByDay(day1,day_ref);
		day1 = E15_SystemApi::NextDate(day_ref);
*/

		if( E15_SystemApi::GetDayWeek(day1) != 7) //周日肯定无行情
			CreateTaskByDay(day1,day1);//不知道为何，单日的速度最高？？？？？？？
		day1 = E15_SystemApi::NextDate(day1);

	}

	int sub_cnt = m_task->Count();
	if( sub_cnt == 0 )
	{
		E15_Debug::PrintfNT(0,"指定日期[%u:%u]内无指定合约的行情数据 \n",day1,day2);
	}

	E15_Debug::PrintfNT(0,"共生成 %d 个子任务 \n",sub_cnt);
	//第一个任务
	StartTask( 0 );

}

struct BuidTaskParam
{
	Depth_Copy * server;
	DepthPushTask * task;
};

int build_task(E15_QIF_Instrument * ins,BuidTaskParam * p)
{
	if( ins->info->base->is_virtual )
		return 0;
	p->server->AddSubTask( p->task, ins );
	return 0;
}


void Depth_Copy::CreateTaskByDay(unsigned int day1,unsigned int day2)
{
	DepthPushTask * task;
	task = new DepthPushTask;

	task->seq = m_task_seq++;
	task->day1 = day1;
	task->day2 =day2;

	BuidTaskParam p;
	p.server = this;
	p.task = task;
	m_stock->Each((int (*)(E15_QIF_Instrument * ,void * ))build_task,&p);

	if( task->m_data->Count() == 0 )
	{
		delete task;
		return ;
	}

	m_task->PutTail(task);
}

void Depth_Copy::OnTimer(E15_ServerInfo * s,E15_TimerInfo*info,E15_ServerCmd * cmd,E15_String *& data)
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


void Depth_Copy::StartTask(DepthPushTask * task)
{
	if( m_current )
		return ; //任务执行当中
	if( !task )
	{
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

	if( m_timer_id.l == 0 )
	{
		E15_ServerCmd timer_cmd;
		SetTimer(0,0,m_timer_ms,&m_timer_id,&timer_cmd,0,0);
	}

	InstrumentTask * ins_task = (InstrumentTask *)task->m_data->Head(0);
	if( !ins_task )
	{
		delete task;
		m_current = 0;
		return ;
	}

	m_current = task;

	if( task->id_cmd )
		E15_Debug::Printf(0,"启动任务 %u %s\n",task->seq,task->id_cmd->c_str());
	else
		E15_Debug::Printf(0,"启动任务 %u [所有合约 ]\n",task->seq);

	E15_Id sender;
	E15_Id receiver;
	int ins_index = 0;
	while( ins_task )
	{
		ins_index++;
		//刚启动的任务，ins_task->loader.current肯定为有效值
		sender.h = task->seq;
		sender.l = ins_task->map_id;
		int index = ins_task->ins->info->hash & (Max_Load_Threads -1);
		receiver.h = ins_task->loader.uuid.day;
		receiver.l = ins_task->loader.uuid.time;
		
		ins_task->loader.is_loading = 1;
		ins_task->loader.current = (DepthLoaderCache*)ins_task->loader.cache_free->Head(0);

		m_dispatch[index]->Push(&sender,&receiver,1,0,&ins_task->loader,0);

		ins_task = (InstrumentTask *)ins_task->Next();
	}

	if( m_timer_ms != m_real_ms )
	{
		m_real_ms = m_timer_ms;
		ResetTimer(&m_timer_id,m_timer_ms);
	}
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

void Depth_Copy::doSetSpeed(long speed)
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

void Depth_Copy::OnNotify(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data)
{
}

int dominant_on_string(E15_String * str,E15_String * p)
{
	str->Trim();
	if( p->Length() > 0 )
		p->Addch(',');
	p->Append("%s主连",str->c_str());
	return 0;
}

void Depth_Copy::OnSelfCall(E15_ServerInfo * info,E15_ServerCmd * cmd,E15_Object * o)
{

	E15_String * data = (E15_String *)o;
	//自己发给自己的消息
	switch( cmd->cmd)
	{
	case DepthLoaderMsg_TimerTriger:
		//行情驱动定时器
		doTimerDriver(cmd->status);
		break;
	case DepthLoaderMsg_SetSpeed: //设置速度
		doSetSpeed(cmd->status);
		if( m_speed_limit != 0 )
			m_speed_limit = m_speed;
		break;
	case DepthLoaderMsg_SetRange:	//设置日期范围
		m_day_s = cmd->receiver.l;
		m_day_e = cmd->receiver.h;
		break;
	case DepthLoaderMsg_AddInsTask:	//启动行情加载
		doAddTask(data,cmd->receiver.l,cmd->receiver.h);
		data = 0;
		break;
	case DepthLoaderMsg_AddProductTask:
		doAddTaskP(data,cmd->receiver.l,cmd->receiver.h);
		data = 0;
		break;
	case DepthLoaderMsg_AddProductDominant:
//		doAddTaskP(data,cmd->receiver.l,cmd->receiver.h); //fuck
		{
			E15_StringArray sa;
			sa.Split(data,',',0);
			data->Reset();
			sa.each((int (*)(E15_String * ,void * ))dominant_on_string,data);
			doAddTask(data,cmd->receiver.l,cmd->receiver.h);
		}
		data = 0;
		break;
	case DepthLoaderMsg_AddTaskAll:
		//按天生成任务
		doAddTaskAll(cmd->receiver.l,cmd->receiver.h);
		break; //推送指定时间范围内所有合约的tick
	case DepthLoaderMsg_DepthLoadOk: //加载完成的行情数据
		//更新当前任务的加载状态
		UpdateLoadStatus( (InstrumentTask * )o);
		break;
	case DepthLoaderMsg_SetParallelism:
		m_Parallelism = cmd->status;
		break;
	case DepthLoaderMsg_UpdateDominant:
		//更新主力合约表
		if( !m_loader[0]->m_store )
			break;
		m_loader[0]->m_store->UpdateDominant(cmd->status);
		break;
	default:
		break;
	}
}

int Depth_Copy::doLoadDepth(InstrumentTask * task )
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
	int index = task->ins->info->hash & (Max_Load_Threads -1);
	
	m_dispatch[index]->Push(&sender,&receiver,1,0,&task->loader,0);
	return 1;
}

void Depth_Copy::UpdateLoadStatus(InstrumentTask * task)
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

int Depth_Copy::doCheckSecondLoader(InstrumentTask * task)
{
	if( task->loader.is_loading )
		return 0; //正在加载
	if( task->loader.uuid.day > task->day_finish)
		return -1;//已经加载完毕
	//可以启动新的加载任务
	doLoadDepth(task);
	return 1;
}

int Depth_Copy::CheckSecondLoader(InstrumentTask * task)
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
	E15_Debug::Printf(0,"任务%u 执行完毕,共  %d 条行情  \n",m_current->seq,m_current->depth_cnt);
	delete m_current ;
	m_current = 0;

	if( m_store )
		m_store->Flush(1);
	return -1;
}

extern int fix_depth;

struct DepthCopyCallback
{
	E15_QIF_Instrument * ins;
	E15_DepthStore * store;
};


int Depth_Copy_on_unzip_depth(const char *ins_id,MarketDepthFull * depth,DepthCopyCallback * cb)
{
	depth->minute->minute = cb->ins->product->Minute(depth->base->nTime);
	cb->ins->data = cb->store->SaveDepth(cb->ins,depth,cb->ins->data);
	return 0;
}

void Depth_Copy::doSend(E15_DepthZipBlock *& depth,int print_flag)
{
	if( !depth )
		return ;

	if( depth->minute.day > m_current->current->task->day_finish )
		return ;

	m_current->depth_cnt += depth->item_cnt;
	m_current->current->task->depth_cnt += depth->item_cnt;

	if(  print_flag )
	{
		int ins_cnt = m_current->m_data->Count() -1;
		E15_Debug::Printf(0,"任务 %u 剩余 %d个合约 \n",m_current->seq,ins_cnt);
		E15_Debug::Printf(0,"[%10ld/%10ld] Depth::%s date=%u,time=%u\n",
				m_current->current->task->depth_cnt,m_current->depth_cnt, 
				m_current->current->task->task_ins->nick_id ,depth->minute.day,depth->minute.time);
	}

	do
	{
		if( !m_store )
			break;
		if( !need_re_zip )
		{
			m_current->current->task->task_ins->data = m_store->SaveDepthZip(
				m_current->current->task->task_ins,&depth->minute,depth->item_cnt,
				&depth->depth,&depth->kinfo,m_current->current->task->task_ins->data);
			break;
		}
		DepthCopyCallback cb;
		cb.ins = m_current->current->task->task_ins;
		cb.store = m_store;
		E15_StockZipHelper::UnzipDepth(&m_zip_src,&cb,(on_unzip_depth)Depth_Copy_on_unzip_depth,depth->depth.c_str(),depth->depth.Length());
	} while (0);

}


void Depth_Copy::doTimerDriver(int print_flag)
{
	do
	{
		if( !print_flag )
			break;
		//数据库ping
		m_dispatch[0]->Push(0,0,2,0,0,0);
		m_dispatch[1]->Push(0,0,2,0,0,0);
		m_dispatch[2]->Push(0,0,2,0,0,0);
		m_dispatch[3]->Push(0,0,2,0,0,0);

		break;
		unsigned int day = 0;
		unsigned int t = 0;
		E15_SystemApi::GetDayTime(&day, &t);
		int flag = Is_Login_Time(day,t);
		if(flag )
		{
			//有实时行情的时间，把速度降低，避免性能问题
			if( m_speed <= 10000 )
				break;
			m_speed_limit = m_speed;
			doSetSpeed(10000);
			E15_Debug::Printf(0, "交易时间，限速10000/s\n");
			E15_Debug::Log(0, "交易时间，限速10000/s\n");
		}
		else
		{
			//没有实时行情，可以提高速度
			if( m_speed_limit <= 10000 )
				break;
			doSetSpeed(m_speed_limit);
			m_speed_limit = 0;
			E15_Debug::Printf(0, "非交易时间，恢复速度到%ld/s\n",m_speed);
			E15_Debug::Log(0, "非交易时间，恢复速度到%ld/s\n",m_speed);
		}
	}while(0);

	if( m_speed < 1 )
		return ; //相当于暂停状态
	if( !m_current )
	{
		StartTask(0);
		return ;
	}

	if( !m_current->current )
		return ;

	E15_DepthZipBlock * depth;
	InstrumentTask * ptask;
	unsigned long i;
	int cnt = m_current->m_depth->Count();
	if( cnt == 0  )
		return ;

	for(i=0;i < m_speed_multi; i++ )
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

		i += depth->item_cnt;
		doSend(depth,print_flag);
		delete depth;
		depth = 0;

		print_flag = 0; //保证只打印一次
		if( !m_current )
			break ;
		if( !m_current->current  )
			break;

		do
		{
			if( cnt <= 1 ) //只有1个或者没有更多,不用切换
				break;
			if( m_Parallelism == 1 )
				break; //只并行一个发送
			if( m_current->current )
			{
				if( m_Parallelism == 0 || m_current->m_ParalleIndex < m_Parallelism )
				{
					m_current->current = (InstrumentTaskRef *)m_current->current->Next();
					if( m_current->current )
					{
						m_current->m_ParalleIndex++;
						break;
					}
				}
			}
			//回到队列头
			m_current->m_ParalleIndex = 0;
			m_current->current = (InstrumentTaskRef *)m_current->m_depth->Head(0);
		}while(0);
		if( !m_current->current )
			break ;
	}
}

