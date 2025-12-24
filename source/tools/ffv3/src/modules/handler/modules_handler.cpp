#include <string.h>
#include "E15_system.h"
#include "E15_debug.h"

#include "instrument_mgr.h"
#include "zip_store_api.h"

#include "modules_handler.h"
#include "callback_obj.h"
#include "modules.h"
#include "strategy_inf.h"

#include "ui.h"

AppModulesHandler::AppModulesHandler(E15_StockModuleBundle * m)
{
	task_state = 0;
	pause_flag = 0;
	m_speed_limit = 0;
	m_speed = 2;	//按照交易所相同速度
	m_speed_multi = 0;
	m_speed_adjust = 0;

	m_timer_ms = CalcSpeedTimer();
	m_real_ms = 0;

	modules = m;

	m_task_seq = 0;
	m_task = new E15_Queue(0,0);
	m_current = 0;

	task_tick_cnt = 0;
	m_elapse = 0;
	
	m_store = new TickStore(m->dispatch);
	m->cache = m_store->m_cache;
	test_suspend = 0;

	minute.minute = 0;
	minute.reserve = 0;
	depth_full.minute = &minute;
}

AppModulesHandler::~AppModulesHandler()
{
	StopBacktest();
	delete m_store;
	delete m_task;
}

long AppModulesHandler::OnMessage(E15_Msg * msg)
{
	if( E15_Msg_Type_Timer == msg->type )
	{
		//定时器，用来控制数据加载速度
		OnTimer(msg->timer);
		return 0;
	}

	switch( msg->msg & 0xffff0000)
	{
	case Modules_Msg_User: //用户交互指令
		OnUserMsg(msg);
		break;
	case Modules_Msg_Depth: //行情加载
		OnDepthMsg(msg);
		break;
	case Modules_Msg_Dia: //图表数据
		OnDiaMsg(msg);
		break;
	case Modules_Msg_Strategy: //策略
		OnStrategyMsg(msg);
		break;
	case Modules_Msg_Http:
		OnHttpMsg(msg);
		break;
	default:
		//不识别的内容
		break;
	}
	return 0;
}


int ff_on_ins(E15_QIF_Instrument * ins,void * obj)
{
	if( ins->data )
		return 0;

	InstrumentUserInfo * user_obj = new InstrumentUserInfo;
	ins->SetData(user_obj,Delete_InstrumentUserInfo);

	user_obj->dia.cb.si = user_obj;
	//图表
	user_obj->dia.bundle = CreateDiaBundle();
	user_obj->dia.bundle->ins = ins;
	user_obj->dia.bundle->triger = g_modules.dia_triger[ins->info->hash%4];
	user_obj->dia.bundle->cbdata = &user_obj->dia.cb;

	//g_modules.dia->InitInstrument(user_obj->dia.bundle);

	user_obj->dia_ins = g_modules.draw->Attach(ins);
	return 0;
}

void do_ins_change(DiaCallbackGroup * cbdata,const char * id);
int do_add_tags(DiaType * dt,DiaType * parent,void * p);

long AppModulesHandler::OnUserMsg(E15_Msg * msg)
{
	switch( msg->msg )
	{
	case Modules_Msg_User_LoadDepthDB :
		E15_Debug::Printf(1, "加载历史行情数据库 %s/*.db\n" ,modules->path.depth.c_str());
		m_store->ReloadDB(modules->path.depth.c_str());
		E15_Debug::Printf(1, "加载历史行情数据库 ok.\n");
		//更新合约窗口,方便选择
		m_store->m_cache->Each(ff_on_ins,0);
		g_modules.ui_loop->Push(0,0,E15_UI_Message_InstrumentList,0,(E15_Object *)m_store->m_cache,0);
		//刷新合约
		break;
	// case Modules_Msg_User_DiaConfig:
	// 	//需要重新生成dia对象
	// 	modules->dia->Init(modules->backtest.dia_json.c_str(),4);
	// 	break;
	case Modules_Msg_User_SetSpeed:
		doSetSpeed(msg->submsg);
		break;
	case Modules_Msg_User_TestCtrl:
	{
		int type = 1 - task_state;//g_modules.backtest.state;

		if( type )
		{
			if( g_modules.backtest.speed < 1 )
			{
				E15_Debug::Printf(0,"测试速度为 0,测试未启动\n");
				break;
			}

			E15_Debug::Printf(0,"开始测试：%s[%u:%u] speed=%d strategy=%s\n",g_modules.backtest.ins.c_str(),
				g_modules.backtest.day_begin,g_modules.backtest.day_end,g_modules.backtest.speed,
				g_modules.path.strategy.c_str()	);

			g_modules.ini.Write("ins",g_modules.backtest.ins.c_str());
			g_modules.ini.Write("day_start",g_modules.backtest.day_begin);
			g_modules.ini.Write("day_end",g_modules.backtest.day_end);
			g_modules.ini.Write("speed",g_modules.backtest.speed);
			g_modules.ini.Write("strategy",g_modules.path.strategy.c_str());
			g_modules.ini.Write("depth",g_modules.path.depth.c_str());

			g_modules.ini.Dump("../ini/backtest.ini");

			StartBacktest();
			//doSetSpeed(msg->submsg);
		}
		else
		{
			pause_flag = 0;
			StopBacktest();
		}
		g_modules.ui_loop->Push(0,0,E15_UI_Message_UpdateTestButton,1 - task_state,0,0);
		g_modules.ui_loop->Push(0,0,E15_UI_Message_UpdatePauseButton,0,0,0);
	}
	
		break;
	case Modules_Msg_User_PauseResume:
		if( task_state == 0)
			break; //已经停止
		pause_flag = 1 - pause_flag;
		if( pause_flag )
		{
			modules->dispatch->ResetTimer(&m_timer_id,1000);
		}
		else
		{
			modules->dispatch->ResetTimer(&m_timer_id,m_timer_ms);
		}
		g_modules.ui_loop->Push(0,0,E15_UI_Message_UpdatePauseButton,pause_flag,0,0);
		break;
	default:
		break;
	}
	return 0;
}

long AppModulesHandler::OnDepthMsg(E15_Msg * msg)
{
	switch(msg->msg)
	{
	case Modules_Msg_DepthLoadOk:
		UpdateLoadStatus((InstrumentTask *)msg->ptr);
		break;
	case Modules_Msg_DepthStatus:
		break;
	case Modules_Msg_DepthLoadFinish: //加载完毕
		break;
	default:
		break;
	}
	return 0;
}

long AppModulesHandler::OnDiaMsg(E15_Msg * msg)
{
	return 0;
}

long AppModulesHandler::OnStrategyMsg(E15_Msg * msg)
{
	switch( msg->msg )
	{
	case Modules_Msg_Strategy_BusyStatus:
		if( msg->submsg > 2048 )
		{
			E15_Debug::Printf(0,"Modules_Msg_Strategy_BusyStatus 1 \n");
			test_suspend = 1;
			break;
		}
		else if(msg->submsg < 1024 )
		{
			E15_Debug::Printf(0,"Modules_Msg_Strategy_BusyStatus 0 \n");
			test_suspend = 0;
			break;
		}
		break;
	case Modules_Msg_Strategy_Finish:
		test_suspend = 0;
		StopBacktest();
		g_modules.ui_loop->Push(0,0,E15_UI_Message_TestFinish,0,0,0);
		break;
	default:
		break;
	}
	return 0;
}

long AppModulesHandler::OnHttpMsg(E15_Msg * msg)
{
	return 0;
}

void AppModulesHandler::doSetSpeed(long speed)
{
	if( m_speed == speed )
	{
		if( m_timer_id.l != 0 )
		return ;
	}

	m_speed = speed;

	long ms = CalcSpeedTimer() ;
	if( ms == m_timer_ms )
		return ;
	m_timer_ms = ms;

//重置定时器
	if( m_timer_ms == m_real_ms )
		return;
	if( task_state == 0 )
		return ;
	m_real_ms = m_timer_ms;
	if( m_timer_id.l != 0 )
		modules->dispatch->ResetTimer(&m_timer_id,m_timer_ms);
	else
		modules->dispatch->SetTimer(this,0,0,0,0,m_timer_ms,0,&m_timer_id,0,0);
}

long AppModulesHandler::CalcSpeedTimer()
{
	m_speed_multi = 1;
	m_speed_adjust = 0;
	long ms = 0;
	long speed = m_speed;
	if( m_speed >= 1000 )
		speed = m_speed /1000;
		
	if( speed <1 )
		speed = 1;
	if( m_speed <= 100 )
	{
		ms = 1000 / speed;
		ms -= ms % 10; //保证为10的整数倍
		if( ms < 10 )
			ms = 10;
		return ms;
	}

	ms = 10;
	m_speed_multi = m_speed / 100;
	m_speed_adjust = m_speed % 100; //纠正速度误差
	return ms;
}

void NotifyJson(const char * json,int len)
{
}

int check_ins_depth_day(E15_StockModuleBundle * modules,E15_QIF_Instrument *ins)
{
	if( modules->backtest.day_begin > ins->info->base->day_max )
	{
		return 0;
	}
	if( modules->backtest.day_end < ins->info->base->day_min )
		return 0;
	if( modules->backtest.day_begin > modules->backtest.day_end )
		return 0;
	return 1;
}

int reinit_dia(E15_Object * obj,void * param);

struct E15_script_glue_api * func_script_glue_by_suffix(const char * suffix)
{
	ScriptSupportItemTi * si = (ScriptSupportItemTi*)g_modules.script_map.PeekItem(0,suffix);
	if( !si )
		return 0;
	return si->script->api;
}

#include "strategy_db.h"

void * func_db_Create(const void * app_data,int thd_index)
{
	return g_modules.db_info->Create(app_data, thd_index);
}

void func_db_Release(void * db_data,const void * app_data,int thd_index)
{
	g_modules.db_info->Release(db_data,app_data, thd_index);
}

void AppModulesHandler::StartBacktest()
{
	if( task_state )
		return;

	modules->backtest.ins_list.Remove();

	modules->dia_conf.Clear();
	g_modules.ui_draw->each(reinit_dia,0);
	//查看是否指定了有效的合约
	//需要生成行情回放任务,, 3605 ..
	int i;
	E15_String * s;
	E15_TreeItem * ti;
	E15_StringArray sa;
	sa.Split(&modules->backtest.ins,',',1);
	int ins_cnt = sa.Size();
	for( i=0; i< ins_cnt; i++ )
	{
		s = sa.At(i);
		g_modules.draw->Reset(s->c_str());
	}
	
	modules->driver = 0;
	task_state = 1;
	DiaTypeMap_API_Init(&modules->dia_conf,&modules->backtest.dia);
	modules->dia_conf.Print();

	if( modules->dia_conf.Count() > 0 )
	{
		modules->dia = CreateDiaModule();
		modules->dia->Init(modules->backtest.dia_json.c_str(),1);
	}
	modules->order = new E15_StrategyOrderHelper(modules);
	modules->strategy = Create_E15_StrategyModule( );
	modules->strategy->Init(1, 1,  modules->path.strategy.c_str() );
	
	E15_Value strategy_info;

	modules->plugin_info.NotifyJson = NotifyJson;
	modules->plugin_info.script_glue_by_suffix = func_script_glue_by_suffix;
	modules->plugin_info.triger = modules->order;
	modules->plugin_info.strategy_info = &strategy_info;
	modules->plugin_info.CreateDB = func_db_Create;
	modules->plugin_info.ReleaseDB = func_db_Release;


	modules->plugin = modules->strategy->CreatePlugin(&modules->plugin_info);
	if( !modules->plugin )
		return ;
		
	modules->plugin->ClearOldData();
	modules->strategy->Start(1);

	modules->driver = modules->strategy->TypeInfo();
	modules->dia_conf.Map(modules->driver);

	modules->driver->Map(&modules->dia_conf);

	if( modules->dia )
	{
		modules->dia->InitDrawType(&modules->dia_conf); //自动关联
		modules->dia->MapDriver(&modules->dia_conf); //自动关联
		modules->dia->Start();

	}

	for( i=0; i< ins_cnt; i++ )
	{
		s = sa.At(i);
		E15_QIF_Instrument *ins = modules->cache->PeekInstrument(s->c_str());
		if( !ins )
		{
			E15_Debug::Printf(0,"合约 %s 不存在\n",s->c_str());
			continue;
		}
		if( !check_ins_depth_day(modules,ins) )
		{
			E15_Debug::Printf(0,"合约%s 行情有效日期[%u:%u],指定日期为 [%u:%u]\n",ins->nick_id,ins->info->base->day_min,ins->info->base->day_max,modules->backtest.day_begin,modules->backtest.day_end);
			continue ;
		}

		ti = modules->backtest.ins_list.GetItem(0,ins->nick_id);
		ti->user_obj = ins;

		Delete_InstrumentUserInfo(ins->user_obj);
		ins->user_obj = 0;

		ff_on_ins(ins,0);	

		InstrumentUserInfo * user_obj = ins->user_obj;
		delete user_obj->strategy.bundle;
		delete user_obj->strategy.cb;

		user_obj->strategy.bundle = Create_E15_StrategyBundle(modules->plugin,ins);
		user_obj->strategy.cb = new E15_StrategyCallback;
		user_obj->strategy.cb->si = user_obj;

		user_obj->strategy.bundle->triger = modules->order;
		modules->strategy->InitInstrument(user_obj->strategy.bundle);

		if( modules->dia )
			modules->dia->InitInstrument(ins->user_obj->dia.bundle);

		g_modules.ui_draw->each(reinit_dia,ins);
	}

	doSetSpeed(g_modules.backtest.speed);
	doSpliteTask(&modules->backtest.ins);
}

void AppModulesHandler::StopBacktest()
{
	modules->dispatch->ClearTimer(&m_timer_id);
	m_timer_id.id = 0;
	m_real_ms = 0;

	task_state = 0;	
	if( modules->dia )
		modules->dia->Stop();
	if(modules->strategy )
		modules->strategy->Stop(modules->plugin);

	delete modules->plugin;
	modules->plugin = 0;
	delete modules->strategy;
	modules->strategy = 0;
	
	delete modules->dia;
	delete modules->order;

	modules->dia = 0;
	modules->driver = 0;
	modules->order = 0;
	m_current = 0;
	m_task->RemoveAll();
	test_suspend = 0;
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

void AppModulesHandler::doSpliteTask(E15_String * data)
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
	unsigned int day1 = modules->backtest.day_begin;
	unsigned int day2 = modules->backtest.day_end;

	while( day1 <= day2 )
	{
		cur_31 = CurrentMonth31(day1);
		if( cur_31 > day2 )
			cur_31 = day2;

		task = new DepthPushTask;
		task->req_task_last = 0;
		task->req_task_index = task_index++;		
		task->req_user.h = 3;
		task->req_user.l = 0;

		task->id_cmd = new E15_String;

		task->id_cmd->Strcpy(data->c_str(),data->Length());
		task->seq = m_task_seq++;
		task->day1 = day1;
		task->day2 =cur_31;
		task->id_cmd->Append(" %u %u", day1,cur_31);
		task->id_list.Split(data,  ',' , 1);
		task->is_csv = 0;
		cnt = task->id_list.Size();

		for( i=0; i< cnt; i++ )
		{
			id = task->id_list.At(i)->c_str();

			if( task->find_task(id))
				continue; //相同合约，忽略

			ins = m_store->m_cache->PeekInstrument(id); //表示合约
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
			break;
		}
		E15_Debug::Printf(0,"[%u,%u] 没有有效任务",day1,day2);
	} while (0);
	
	StartTask( 0 );
}


typedef struct DominantTaskCallback
{
	E15_InstrumentCache * cache;
	InstrumentTask * ins_task;
}DominantTaskCallback;

int add_task_on_dominant(DominantTaskCallback * cb,unsigned int day,const char * product,const char * dominant,const char * minor)
{
	if( !dominant )
		return 0;
	E15_QIF_Instrument * ins = cb->cache->PeekInstrument(dominant);
	if( !ins )
		return 0;
	InstrumentTaskReal * ins_task = cb->ins_task->current_sub;
	if( !ins_task || ins_task->ins != ins )
	{
		ins_task = new InstrumentTaskReal;
		cb->ins_task->sub_list->PutTail(ins_task);
		cb->ins_task->current_sub = ins_task;
	
		ins_task->ins = ins;
		
		if( day < ins->info->base->begin )
			day = ins->info->base->begin;
		if( day >  ins->info->base->end )
			day = ins->info->base->end;	

		ins_task->day_start = day;
		ins_task->day_finish = day;
		ins_task->day_current = day;
	}

	//当合约相同则延展日期
	ins_task->day_finish = day;
	if( day > cb->ins_task->day_finish )
		cb->ins_task->day_finish = day;
	return 0;
}

void AppModulesHandler::AddSubTask(DepthPushTask * task,E15_QIF_Instrument * ins ,int warning )
{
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
	ins_task->map_id = task->m_sub_map->Count();
	task->m_data->PutTail(ins_task);
	ins_task->ins = ins;
	ins_task->day_start = task->day1;
	ins_task->loader.report_msg_id = Modules_Msg_DepthLoadOk;

	if( ins->info->base->is_virtual )
	{
		//生成子任务（不同时段，对应的合约不相同）
		DominantTaskCallback info;
		info.cache = m_store->m_cache;
		info.ins_task = ins_task;

		DominantQueryParams dqp;
		dqp.cb_data = &info;
		dqp.cb_func = (History_OnDominant)add_task_on_dominant;
		dqp.product = ins->pid;
		dqp.range.day_min = task->day1;
		dqp.range.day_max = task->day2;
		m_store->QueryDominant(&dqp);

		ins_task->current_sub = 0;
	}
	else
	{
		ins_task->current_sub = new InstrumentTaskReal;
		ins_task->sub_list->PutTail(ins_task->current_sub);

		ins_task->current_sub->ins = ins;

		ins_task->current_sub->day_current = task->day1;
		ins_task->current_sub->day_finish = task->day2;
		ins_task->current_sub->day_start = task->day1;

		if( ins_task->current_sub->day_current < ins->info->base->begin )
			ins_task->current_sub->day_current = ins->info->base->begin;
		if( ins_task->current_sub->day_finish >  ins->info->base->end )
			ins_task->current_sub->day_finish =  ins->info->base->end;

		ins_task->day_start = ins_task->current_sub->day_start;
		ins_task->day_finish = ins_task->current_sub->day_finish;

	}
	
	InstrumentTaskRef * ref = new InstrumentTaskRef;
	ref->task = ins_task;
	task->m_sub_map->PutTail(ref);

	ins_task->current_sub = 0;
}

void AppModulesHandler::StartTask(DepthPushTask * task)
{
	if( m_current )
		return ; //任务执行当中

	if( !task )
	{
		if( task_state == 0 )
			m_task->RemoveAll();
		task = (DepthPushTask *)m_task->Head(0);
		if( !task )
		{
			if( 1000 == m_real_ms )
				return ;
			m_real_ms = 1000;
			modules->dispatch->ResetTimer(&m_timer_id,1000); //每秒
			return;
		}
	}

	if( m_current == task )
		return;//当前任务相同

	if( task->req_task_index == 0 )
		task_tick_cnt = 0;
	if( m_timer_id.l == 0 )
	{
		modules->dispatch->SetTimer(this,0,0,0,0,m_timer_ms,0,&m_timer_id,0,0);
	}

	InstrumentTask * ins_task = (InstrumentTask *)task->m_data->Head(0);
	if( !ins_task || ins_task->sub_list->Count() == 0)
	{
		if( task->req_user.id != 0 )
		{
			task_tick_cnt += task->depth_cnt;
			E15_Debug::Printf(0,"任务%u / %d 执行完毕,共  %lld 条行情",task->seq,task->req_task_last,task_tick_cnt);
		}
		if( task->req_task_last )
		{
			task_tick_cnt = 0;
		}
		delete task;
		m_current = 0;
		return ;
	}

	m_current = task;

	if( task->id_cmd )
		E15_Debug::PrintfNT(0,"启动任务 %u %s,ins cnt=%ld\n",task->seq,task->id_cmd->c_str(),task->m_data->Count());
	else
		E15_Debug::PrintfNT(0,"启动任务 %u [所有合约 ins cnt=%ld]\n",task->seq,task->m_data->Count());

	while( ins_task )
	{
		m_store->LoadDepth(ins_task);
		ins_task = (InstrumentTask *)ins_task->Next();
	}

	if( m_timer_ms != m_real_ms )
	{
		m_real_ms = m_timer_ms;
		modules->dispatch->ResetTimer(&m_timer_id,m_timer_ms);
	}
}

void AppModulesHandler::StopTask(DepthPushTask * task)
{
	task_state = 0;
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
		ins_task = (InstrumentTask *)ins_task->Next();
	}
}

void AppModulesHandler::UpdateLoadStatus(InstrumentTask * task)
{
	task->loader.is_loading = 0;
	if( !task->loader.current )
		return ;
	if( !m_current )
		return;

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
		// if( task->loader.current->ret <= 0)
		// {

		// 	break;
		// }
		if( (task->loader.current->ret <= 0 ) || (task->loader.uuid.day > task->current_sub->day_finish) )
		{
			delete task->current_sub;// = (InstrumentTaskReal *)task->current_sub->Next();
			task->current_sub = 0;
		}
		task->loader.current =0;
		CheckSecondLoader(task);
		return ;
	} while (0);
	task->loader.current = 0;
}

void do_msg_box(const char * fmt,...);

int AppModulesHandler::CheckSecondLoader(InstrumentTask * task)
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

	task_tick_cnt += m_current->depth_cnt;

	E15_Debug::Printf(0,"任务%u 执行完毕,共  %lld 条行情",m_current->req_task_index,task_tick_cnt);
	if( m_current->req_task_last )
	{
		do_msg_box("任务%u 执行完毕,共  %lld 条行情",m_current->req_task_index,task_tick_cnt);
		// E15_String * s = new E15_String;
		// s->Sprintf("任务%u 执行完毕,共  %lld 条行情",m_current->req_task_index,task_tick_cnt);
		// g_modules.ui_loop->Push(0,0,E15_UI_Message_TestFinish,0,s,1);
		// GtkWidget *dialog = 0;
	  
		// dialog = gtk_message_dialog_new (GTK_WINDOW (g_app_win),
		// 								 (GtkDialogFlags)(GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT),
		// 								 GTK_MESSAGE_INFO,
		// 								 GTK_BUTTONS_OK,
		// 								 msg->s->c_str());
		// gtk_dialog_run (GTK_DIALOG (dialog));
		// gtk_widget_destroy (dialog);

		// StopBacktest();
		// g_modules.ui_loop->Push(0,0,E15_UI_Message_TestFinish,0,0,0);
		task_tick_cnt = 0;
	}
	delete m_current ;
	m_current = 0;

	return -1;
}

int AppModulesHandler::doCheckSecondLoader(InstrumentTask * task)
{
	if( task_state == 0 )
		return -1;
	if( task->loader.is_loading )
		return 0; //正在加载

	//可以启动新的加载任务
	return m_store->LoadDepth(task);
}

void AppModulesHandler::OnTimer(E15_MsgTimer * info)
{
	if(!task_state )
		return;
	if( pause_flag )
		return;
	int print_flag = 0;
	if( info->repeat == 1 )
	{
		m_elapse = info->elapse;
	}
	else
	{
		if(  (info->elapse - m_elapse) > 5000 )
		{
			print_flag = 1;
			m_elapse = info->elapse;
		}
	}
	doTimerDriver(print_flag);
}

E15_DepthMinBlock * AppModulesHandler::PeekDepthBlock(InstrumentTask * ptask)
{
	E15_DepthMinBlock * depth = (E15_DepthMinBlock *)ptask->sending->data->Head(0);
	if( depth )
		return depth;
	if( !m_current )
		return 0;
	ptask->loader.cache_free->PutTail(m_current->current->task->sending);
	m_current->current->task->sending = 0;
	//没有可发送的数据
	CheckSecondLoader(ptask);
	if( !m_current )
		return 0;
	if( !m_current->current )
		return 0;
	depth = (E15_DepthMinBlock *)m_current->current->task->sending->data->Head(0);
	return depth;
}

void AppModulesHandler::doTimerDriver(int print_flag)
{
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
	}
	if( test_suspend )
		return ; //繁忙，暂停发送

	m_current->need_send_cnt += m_speed_multi; //每tick增加一次发送量

	int send_cnt = m_current->need_send_cnt;
	long i;
	int cnt = m_current->m_depth->Count();
	if( cnt == 0  )
		return ;

	InstrumentTask * ptask = m_current->current->task;

	E15_DepthMinBlock * depth = PeekDepthBlock(ptask);

	for(i=0;i < send_cnt; )
	{
		if( !depth )
			break;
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

		depth = (E15_DepthMinBlock *)m_current->current->task->sending->data->Head(0);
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
		do_cnt = handlerTick(depth,print_flag); //需要提交到图表和策略模块
		i += do_cnt;
		if( !depth )
			depth = PeekDepthBlock(ptask);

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

int AppModulesHandler::handlerTick(E15_DepthMinBlock *& depth,int print_flag)
{
	int ret = depth->items.item_cnt;

	if( task_state == 0 )
	{
		delete depth;
		depth = 0;
		return ret;
	}
	if( depth->info->minute.day > m_current->current->task->day_finish )
	{
		delete depth;
		depth = 0;
		return ret;
	}

	if( m_speed > 1000 )
	{
		m_current->depth_cnt += depth->items.item_cnt;
		if( modules->dia )
			modules->dia->OnTick(m_current->current->task->ins->user_obj->dia.bundle,m_current->current->task->ins->nick_id,depth,1);
		else
		{
			triger_no_dia.first = depth->At(&depth_full,0);
			triger_no_dia.tickdata = depth->At(&depth_tail,depth->items.item_cnt - 1);
			triger_no_dia.min_block = depth;
			modules->strategy->doTick(&m_current->current->task->ins->user_obj->strategy.bundle,1,&triger_no_dia,1);
		}

		//高速模式，按block处理
		delete depth;
		depth = 0;
		return ret;
	}
	//低速模式，逐tick回调
	MarketDepthFull * df = depth->At(&depth_full,depth->tick_offset);
	depth->tick_offset++;
	if( df )
	{
		if( modules->dia )
			modules->dia->OnTick(m_current->current->task->ins->user_obj->dia.bundle,m_current->current->task->ins->nick_id,df,1);
		else
			modules->strategy->doTick(&m_current->current->task->ins->user_obj->strategy.bundle,1,df,1);
	}

	if( depth->tick_offset >= depth->items.item_cnt )
	{
		m_current->depth_cnt += depth->items.item_cnt;
		delete depth;
		depth = 0;
	}
	return 1;
}