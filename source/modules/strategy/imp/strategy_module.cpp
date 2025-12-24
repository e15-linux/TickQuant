#include <string.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_file.h"
#include "E15_dispatch.h"

#include "strategy_module.h"
#include "strategy_engine.h"
#include "strategy_handler.h"
#include "strategy_ins.h"
#include "strategy_pos.h"
#include "strategy_msg.h"
#include "strategy_evt.h"
#include "product_bundle.h"
#include "E15_quote_api.h"
#include "bundle.h"
#include "zip_store_api.h"

#include "strategy_db.h"

#include "script_support.h"

static StrategyDB_Info * g_db_info = 0;
static E15_Tree * g_script_map = 0;


E15_StrategyModuleHelper::E15_StrategyModuleHelper( )
{
	memset(&user_empty,0,sizeof(user_empty) );

	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;
	
	user_empty.rate = &rate;
	m_trade_date = 0;

	m_handler_cnt = 0;
	m_dispatch = 0;
	m_handler = 0;

	running = 0;
	m_engine = new E15_StrategyEngine;
}

E15_StrategyModuleHelper::~E15_StrategyModuleHelper()
{
	int i;
	if( m_dispatch )
	{
		if( running )
		for( i=0; i< m_handler_cnt;  i++)
		{
			m_dispatch[i]->Stop();
		}

		for( i=0; i< m_handler_cnt;  i++)
		{
			delete m_dispatch[i];
			delete m_handler[i];
		}
		delete [] m_dispatch;
		m_dispatch = 0;

		delete [] m_handler;
		m_handler = 0;
	}

	delete m_engine;
}

unsigned long __get_mask(unsigned long data )
{
	if( data <= 1 )
		return 0;
	data -= 1;
	unsigned long ret = 0;
	do
	{
		ret <<= 1;
		ret |= 1;

		data >>= 1;
	}while(data);
	return ret;
}

void E15_StrategyModuleHelper::Init(int thread_cnt,unsigned int id , const char * plugin_path)
{
	strategy_id = id;
	unsigned long mask = __get_mask(thread_cnt) & 0xf;
	m_handler_cnt = mask + 1;

	m_engine->Load(strategy_id, plugin_path );

	m_dispatch = new E15_Dispatch*[m_handler_cnt];
	m_handler = new StrategyHandler *[m_handler_cnt];
	for(  int i=0; i< m_handler_cnt; i++)
	{
		m_dispatch[i] = new E15_Dispatch;
		m_handler[i] = new StrategyHandler(this,plugin_path,i,m_dispatch[i]);
	}
}

int g_backtest_mode = 0;

void E15_StrategyModuleHelper::Start(int BacktestMode )
{
	if( !m_dispatch )
		return ;
	if( running )
		return ;
	g_backtest_mode = BacktestMode;
	running = 1;
	for(  int i=0; i< m_handler_cnt; i++)
	{
		m_dispatch[i]->Start(m_handler[i],"StrategyHandler(%d)",i);

		m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_InitThread, 0, 0, 0);
	}
}

void E15_StrategyModuleHelper::Stop(E15_StrategyPluginObj * p)
{
	if( !p )
		return ;
	if( !m_dispatch )
		return ;
	int i;
	for( i=0; i< m_handler_cnt;  i++)
	{
		m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_StopThread, 0, (E15_Object*)((E15_StrategyPluginObjItem *)p)->plugin, 0);
		m_dispatch[i]->Stop();
	}
	running = 0;
}

const char * forbit_product_fmt =  R"(
[{
	"id":"%s",
	"ls":[
		{
			"l":-1,
			"all":{
				"b":0,
				"s":0,
				"o":0
			}
		}
	]
}]
)";

typedef struct ForbidProductParams
{
	unsigned long id;
	E15_String * s;
	E15_TradeLimit * limit;
}ForbidProductParams;

int on_forbid_product(const char * keyname,E15_String * raw,ForbidProductParams * p)
{
	p->s->Sprintf(forbit_product_fmt, keyname);
	p->limit->SetProduct(p->id,p->s);
	return 0;
}

extern StrategyPluginCreateInfo g_plugin_info;
extern E15_Tree * g_script_map ;
extern StrategyDB_Info * g_script_db ;

E15_StrategyPluginObj * E15_StrategyModuleHelper::CreatePlugin(StrategyPluginCreateInfo * create_info)
{
	StrategyPluginCreateInfo  info ;
	if( create_info )
	{
		info = *create_info;
		if (info.script_glue_by_suffix == 0 )
			info.script_glue_by_suffix = g_plugin_info.script_glue_by_suffix;

		if( !info.CreateDB )
		{
			info.CreateDB = g_plugin_info.CreateDB;
			info.ReleaseDB = g_plugin_info.ReleaseDB;
		}
		if( !info.NotifyJson )
			info.NotifyJson = g_plugin_info.NotifyJson;

	}
	else
	{
		info = g_plugin_info;
	}

	create_info = &info;
	E15_StrategyPluginObjItem * qi =  (E15_StrategyPluginObjItem*)m_engine->CreatePlugin(create_info);
	if( !qi )
		return 0 ;

	qi->module = this;

	const char * uuid = "_unknown_";
	if( create_info->triger )
	{
		create_info->triger->GetIdentify();
		create_info->triger->plugin = qi->plugin;
	}

	unsigned int trade_date;
	E15_SystemApi::GetDayTime(&trade_date,0);
	qi->pos->strategy_id = strategy_id;

	qi->pos->m_record->SetTradingDay(trade_date);
	qi->pos->m_record->Init("../run_data/strategy/%lu/%s/",strategy_id,uuid);

	qi->plugin->OnInit(0,&m_engine->map,m_engine->m_ini.c_str(),m_handler_cnt);

	if( ! create_info->strategy_info )
		return qi;
	E15_Value * li = qi->plugin->LevelInfo(&m_engine->map);

	E15_Debug::Printf(0,"\n\n策略ID: %u\n",m_engine->strategy_id);
	E15_Debug::Printf(0,"策略名称: %s\n",qi->plugin->Name());
	E15_Debug::Printf(0,"策略描述: %s\n",qi->plugin->Description());
	E15_Debug::Printf(0,"级别描述: \n");

	//发送策略信息给交易服务器
	E15_String temp;
	if( li )
	{
		create_info->strategy_info->InsertS("level")->SetRef(li);
	}
	else
	{
		E15_Value * level = create_info->strategy_info->InsertS("level");
		E15_Value * l = level->InsertAt(-1);
		l->SetSS("0","默认级别");
	}

	const char * desc = qi->plugin->Description();
	create_info->strategy_info->InsertS("id")->SetData(m_engine->strategy_id);
	create_info->strategy_info->InsertS("name")->SetData(qi->plugin->Name());
	create_info->strategy_info->InsertS("desc")->SetData(desc);

	if( !qi->pos->limit->FindStrategy(strategy_id) )
	{
		//当前没有配置该策略的交易限制，使用默认值
		qi->pos->limit->SetTradeCtrl(strategy_id,1,1,1); //(允许多，空，加仓)
		qi->pos->limit->SetProductCtrl(strategy_id,1,1,0); //允许主力，次主力
		qi->pos->limit->SetDefVolume(strategy_id,1,1,1); //默认允许所有品种

		do
		{
			E15_Ini forbid;
			if( !forbid.Read("../ini/forbid.ini") )
				break;
			
			E15_String s;
			ForbidProductParams pp;
			pp.id = strategy_id;
			pp.limit = qi->pos->limit;
			pp.s = &s;

			forbid.SetSection("product");
			forbid.Each( (int(*)(const char *,E15_String *,void * ))on_forbid_product,&pp);

		} while (0);
	}
	qi->pos->limit->SetStrategy(strategy_id,create_info->strategy_info);
	create_info->strategy_info->Reset();
	qi->pos->limit->Printf(strategy_id,0,create_info->strategy_info);

	if( li )
	{
		create_info->strategy_info->InsertS("level")->SetRef(li);
	}
	else
	{
		E15_Value * level = create_info->strategy_info->InsertS("level");
		E15_Value * l = level->InsertAt(-1);
		l->SetSS("0","默认级别");
	}

	int i;
	for( i=0 ; i< m_handler_cnt; i++ )
	{
		m_dispatch[i]->Push(0,0,StrategyHandler_MSG_Init,i,(E15_Object*)qi->plugin,0);
	}

	return qi;
}

struct task_load_cb_obj
{
	InstrumentStrategyInfo * info;
	E15_StrategyPosMgr * mgr;
	E15_QIF_Instrument * ins;

};

void do_task_load(HistoryCallbackData * cbdata)
{
	E15_Id resid;
	E15_StrategyPosRef * ref = 0;
	task_load_cb_obj * obj = (task_load_cb_obj *)cbdata->obj;
	obj->mgr->lock.Lock();

	do
	{
		ref = (E15_StrategyPosRef *) obj->mgr->res->Alloc(0, &resid);
		if( !ref )
			break;
	}while(0);

	obj->mgr->lock.Unlock();

	if( !ref )
	{
		E15_Debug::Printf(0, "加载历史仓位失败:资源不足\n" );
		return ;
	}
	E15_StrategyPos * pos = new E15_StrategyPos;
	pos->info = obj->info;

	pos->id = resid;
	ref->pos = pos;
	pos->ins = obj->ins;

	obj->info->pos_list->PutTail( pos );

	//新版本的接口
	pos->req2 = (TradeTaskRequest2 *)SerializeWithInstrumentID(pos->req_str,cbdata->instrument,sizeof(TradeTaskRequest2));
	int len = pos->req_str->Length();
	const char * ptr = pos->req_str->c_str();
	pos->ins_id = GetInstrumentAndData(ptr,len,(const char **)&pos->req2);

	*pos->req2 = *cbdata->req;

	pos->req2->req_task_id.id = resid.id;

	E15_String open_price;
	open_price.FormatPrice(cbdata->req->strategy_price, obj->ins->info->product->magnification, obj->ins->info->product->rounded);

	const char * pos_type = "多仓";
	if( cbdata->req->Direct < 0 )
		pos_type = "空仓";
	//格式化打印输出
	pos->msg.Sprintf("%s|%7s[%u:%u/%d/%03d/%d]@[%u:%09u] 开仓价=%10s ",
		pos_type,pos->ins_id,pos->req2->uuid.strategy,pos->req2->uuid.subpolicy,pos->req2->uuid.level,pos->req2->uuid.seq,pos->req2->uuid.overweight,
		pos->req2->uuid.date,pos->req2->uuid.time, open_price.c_str() );

	FormatTradeUUID2( &pos->req2->uuid,&pos->uuid_fmt);
}

void E15_StrategyModuleHelper::OnInsRemove(E15_StrategyBundle * bundle)
{
	if( !bundle->data )
		return ;
	if( !bundle->plugin )
		return ;

	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	InstrumentStrategyInfoRef * ref = new InstrumentStrategyInfoRef;
	ref->info = bundle->info;
	e->info_list = new E15_Queue(0,0);
	e->info_list->PutTail(ref);
	e->m_driver = &m_engine->map;
	m_dispatch[bundle->group->info->hash & ( m_handler_cnt - 1) ]->Push(0, 0, StrategyHandler_MSG_RemoveInstrument, 0, e);

}

void E15_StrategyModuleHelper::OnDominantChange(E15_StrategyBundle * bundle)
{
//	E15_Debug::Printf(0, "E15_StrategyModuleHelper::OnDominantChange (%s)\n",bundle->ins->nick_id);
	if( !bundle->data )
		return ;
	if( !bundle->plugin )
		return ;

	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	InstrumentStrategyInfoRef * ref = new InstrumentStrategyInfoRef;
	ref->info = bundle->info;
	e->info_list = new E15_Queue(0,0);
	e->info_list->PutTail(ref);
	e->m_driver = &m_engine->map;
	m_dispatch[bundle->group->info->hash & ( m_handler_cnt - 1) ]->Push(0, 0, StrategyHandler_MSG_DominantChange, 0, e);
}

E15_Queue * build_info_list(E15_StrategyBundle ** bundle,int bundle_cnt)
{
	E15_Queue * info_list = 0;
	int i;
	for( i=0; i< bundle_cnt; i++)
	{
		if( !bundle[i]->info )
			continue ;
		if( !bundle[i]->info->is_need )
		{
			if( bundle[i]->info->pos_list->Count() == 0 )
				continue;
		}
		InstrumentStrategyInfoRef * ref = new InstrumentStrategyInfoRef;
		ref->info = bundle[i]->info;

		if( !info_list )
			info_list = new E15_Queue(0,0);

		info_list->PutTail(ref);
	}
	return info_list;
}

E15_Queue * build_info_list_force(E15_StrategyBundle ** bundle,int bundle_cnt)
{
	E15_Queue * info_list = 0;
	int i;
	for( i=0; i< bundle_cnt; i++)
	{
		if( !bundle[i]->info )
			continue ;
		InstrumentStrategyInfoRef * ref = new InstrumentStrategyInfoRef;
		ref->info = bundle[i]->info;

		if( !info_list )
			info_list = new E15_Queue(0,0);

		info_list->PutTail(ref);
	}
	return info_list;
}

void E15_StrategyModuleHelper::Enable(E15_StrategyBundle ** bundle,int bundle_cnt,int flag)
{
	E15_Queue * info_list = build_info_list_force(bundle,bundle_cnt);
	if( !info_list )
		return ;
	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	e->info_list = info_list;

	e->data = new E15_String;
	e->data->Strcpy(bundle[0]->ins->nick_id);
	m_dispatch[bundle[0]->group->info->hash & ( m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_Eanble, flag, e);
}

void del_InstrumentStrategyInfo (InstrumentStrategyInfo * p)
{
	delete p;
}

void E15_StrategyModuleHelper::InitInstrument(E15_StrategyBundle * bundle)
{
	if( bundle->data )
	{
		E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;

		InstrumentStrategyInfoRef * ref = new InstrumentStrategyInfoRef;
		ref->info = bundle->info;
		e->info_list = new E15_Queue(0,0);

		e->info_list->PutTail(ref);

		e->m_driver = &m_engine->map;
		m_dispatch[bundle->group->info->hash & ( m_handler_cnt - 1) ]->Send(0, 0, StrategyHandler_MSG_ReInitInstrument, bundle->group->info->hash, e);
		return ;
	}
	if( !bundle->plugin )
		return ;

	//首先通过插件指定hash值
	int thd_id = bundle->group->info->hash & ( m_handler_cnt - 1);
	InstrumentStrategyInfo * info = new InstrumentStrategyInfo(bundle->ins);
	bundle->SetData(info,(void (*)(void *))del_InstrumentStrategyInfo);

	m_dispatch[thd_id]->Send(0, 0, StrategyHandler_MSG_InstrumentThreadHash, 0, (E15_Object *)bundle,0);

	bundle->info->app_bundle = bundle;
	bundle->info->bundle->group = bundle->group;
	bundle->info->bundle->group_index = bundle->group_index;
	E15_TreeItem * ti = ((E15_StrategyPluginObjItem*)bundle->plugin)->product.PeekItem(2,bundle->ins->info->product->id);
	if( ti )
		bundle->info->bundle->params.product = (E15_Value *)ti->user_obj;
	ti = ((E15_StrategyPluginObjItem*)bundle->plugin)->product.PeekItem(3,bundle->ins->info->base->id);
	if( ti )
		bundle->info->bundle->params.ins = (E15_Value *)ti->user_obj;

	do
	{//用户级别的开仓限制
		E15_StrategyBundleObj * a = (E15_StrategyBundleObj *)bundle->info->bundle;
		E15_StrategyBundleObj * c = (E15_StrategyBundleObj *)bundle;
		E15_StrategyPluginObjItem * b = (E15_StrategyPluginObjItem *)bundle->plugin;

		a->m_limit.disable.user = &b->disable_open;

		E15_TreeItem * ti = b->product.PeekItem(1,bundle->ins->product->id);
		if( !ti )
			break ;
		ProductBundleRef * ref = (ProductBundleRef *)ti->user_obj;

		if( bundle->ins->info->base->master_flag )
		{
			if( bundle->ins->info->base->master_flag == 1 )
				ref->bundle->info.products[ref->index]->dominant = bundle->info->bundle;
			else
				ref->bundle->info.products[ref->index]->minor = bundle->info->bundle;
		}

		int index = ref->bundle->info.products[ref->index]->bundle_cnt;
		if( index >= 32 )
			break ;
		if( ref->bundle->info.products[ref->index]->bundles[index]  )
			break;
		ref->bundle->info.products[ref->index]->bundles[index] = bundle->info->bundle;
		ref->bundle->info.products[ref->index]->bundle_cnt++;
		c->group_info.bundle_pos = index;
		a->group_info.bundle_pos = index;

	}while(0);
	//bundle->info->bundle->trade_limit = bundle->group;

	bundle->info->bundle->plugin = bundle->plugin;

	bundle->info->bundle->triger = ((E15_StrategyPluginObjItem*)bundle->plugin)->pos;
	bundle->info->bundle->cbdata = &bundle->info->scb;
	if( bundle->trade )
		bundle->info->bundle->trade = bundle->trade;
	else
		bundle->info->bundle->trade = &user_empty;

	if( bundle->log )
		bundle->info->bundle->log = bundle->log;
	//加载历史仓位
	task_load_cb_obj obj;
	obj.ins = bundle->ins;
	obj.mgr = ((E15_StrategyPluginObjItem*)bundle->plugin)->pos;
	obj.info = bundle->info;

	((E15_StrategyPluginObjItem*)bundle->plugin)->pos->m_record->LoadTask(&obj, bundle->ins->nick_id, (on_task_load)do_task_load);
	//发消息给处理线程进行初始化

	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;

	InstrumentStrategyInfoRef * ref = new InstrumentStrategyInfoRef;
	ref->info = bundle->info;
	e->info_list = new E15_Queue(0,0);

	e->info_list->PutTail(ref);

	e->m_driver = &m_engine->map;

	m_dispatch[bundle->group->info->hash & ( m_handler_cnt - 1) ]->Send(0, 0, StrategyHandler_MSG_InitInstrument, bundle->group->info->hash, e);
}

void E15_StrategyModuleHelper::doCmd(E15_String * cmd )
{
	int i;
	for( i=0; i< m_handler_cnt; i++ )
	{
		E15_String * s = new E15_String ;
		*s = *cmd;
		E15_StrategyAdminEvt * e = new E15_StrategyAdminEvt(s);
		e->plugins = m_engine->m_plugins;
		e->thread_index = i;
		m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_Admin_Cmd, 0, e);
	}
}

int E15_StrategyModuleHelper::IsNeed(E15_StrategyBundle ** bundle,int bundle_cnt)
{
	for(int i=0; i< bundle_cnt; i++)
	{
		if( !bundle[i]->info )
			continue ;
		if( bundle[i]->info->is_need )
			return 1;
	}
	return 0;
}

void E15_StrategyModuleHelper::doTick(E15_StrategyBundle ** bundle,int bundle_cnt,const E15_QIF_DepthData * tick)
{
	E15_Queue * info_list = build_info_list(bundle,bundle_cnt);
	if( !info_list )
		return ;
	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	e->info_list = info_list;

	if( tick )
	{
		e->data = new E15_String;
		tick->Dump(e->data);
	}
	m_dispatch[bundle[0]->group->info->hash & ( m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_Depth, 0, e);
}

void E15_StrategyModuleHelper::doTick(E15_StrategyBundle ** bundle,int bundle_cnt,const MarketDepthFull * tick,int history_flag )
{
	E15_Queue * info_list = build_info_list(bundle,bundle_cnt);
	if( !info_list )
		return ;
	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	e->info_list = info_list;

	e->data = new E15_String;
	if( tick )
	{
		SerializeDepth(e->data,bundle[0]->ins->nick_id,tick);
		if( tick->bid_ask_cnt > 0 )
			e->data->Memcat((const char *)tick->bid_ask,tick->bid_ask_cnt* sizeof(MarketBidAsk) );
	}
	e->history_flag = history_flag;

	m_dispatch[bundle[0]->group->info->hash & ( m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_Depth, 0, e);
}

void E15_StrategyModuleHelper::doTick(E15_StrategyBundle ** bundle,int bundle_cnt,const DiaDataTrigerDepthInfo * tick,int history_flag )
{
	E15_Queue * info_list = build_info_list(bundle,bundle_cnt);
	if( !info_list )
		return ;
	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	e->info_list = info_list;

	int min_block = 0;
	if( tick )
	{
		e->data = new E15_String;
		
		if( tick->min_block )
		{
			//SerializeWithInstrumentID(e->data,bundle[0]->ins->nick_id,0);
			e->data->Memcat(tick->min_block->buffer->c_str(),tick->min_block->buffer->Length());
			e->min_block_item_cnt = tick->min_block->items.item_cnt;
			min_block = 1;
		}
		else
		{
			SerializeDepth(e->data,bundle[0]->ins->nick_id,tick->tickdata);
			if( tick->tickdata->bid_ask_cnt > 0 )
				e->data->Memcat((const char *)tick->tickdata->bid_ask,tick->tickdata->bid_ask_cnt* sizeof(MarketBidAsk) );
		}
	}
	e->history_flag = history_flag;

	m_dispatch[bundle[0]->group->info->hash & ( m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_Depth, min_block, e);
}

void E15_StrategyModuleHelper::doTick(E15_StrategyBundle ** bundle,int bundle_cnt,E15_String *& depth,int history_flag) //depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData2)
{
	E15_Queue * info_list = build_info_list(bundle,bundle_cnt);
	if( !info_list )
	{
		delete depth;
		depth = 0;
		return ;
	}
	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	e->info_list = info_list;
	e->data = depth;
	depth = 0;
	e->history_flag = history_flag;

	m_dispatch[bundle[0]->group->info->hash & ( m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_Depth, history_flag, e);
}

//StrategyHandler_MSG_ZipDepth
void E15_StrategyModuleHelper::doZipTick(E15_StrategyBundle ** bundle,int bundle_cnt,E15_String *& depth,int history_flag)
{
	E15_Queue * info_list = build_info_list(bundle,bundle_cnt);
	if( !info_list )
	{
		delete depth;
		depth = 0;
		return ;
	}
	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	e->info_list = info_list;
	if( depth )
	{
		e->data = depth;
		depth = 0;
	}
	e->history_flag = history_flag;

	m_dispatch[bundle[0]->group->info->hash & ( m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_ZipDepth, history_flag, e);
}

void E15_StrategyModuleHelper::doDiaGroup(E15_StrategyBundle ** bundle,int bundle_cnt,DiaTypeMap * src_type,E15_String *& dia,int history_flag)
{
	E15_Queue * info_list = build_info_list(bundle,bundle_cnt);
	if( !info_list )
	{
		delete dia;
		dia = 0;
		return ;
	}
	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	e->info_list = info_list;
	e->history_flag = history_flag;
	e->data = dia;
	e->m_type_src = src_type;
	dia = 0;
	m_dispatch[bundle[0]->group->info->hash & ( m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_DiaGroup, history_flag, e);
}


void E15_StrategyModuleHelper::doDia(E15_StrategyBundle ** bundle,int bundle_cnt,const E15_QIF_DepthData * tick,DiaItem *& dia,int history_flag)
{
	E15_Queue * info_list = build_info_list(bundle,bundle_cnt);
	if( !info_list )
	{
		delete dia;
		dia = 0;
		return ;
	}
	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	e->info_list = info_list;
	e->history_flag = history_flag;

	e->dia = dia;
	dia = 0;

	e->data = new E15_String;
	SerializeDepth(e->data,bundle[0]->ins->nick_id,tick->info);
	e->history_flag = history_flag;
	if( tick->info->bid_ask_cnt > 0 )
		e->data->Memcat((const char *)tick->info->bid_ask,tick->info->bid_ask_cnt* sizeof(MarketBidAsk) );

	m_dispatch[bundle[0]->group->info->hash & ( m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_Dia, history_flag, e);
}

void E15_StrategyModuleHelper::doDia(E15_StrategyBundle ** bundle,int bundle_cnt,const MarketDepthFull * tick,DiaItem *& dia,int history_flag)
{
	E15_Queue * info_list = build_info_list(bundle,bundle_cnt);
	if( !info_list )
	{
		delete dia;
		dia = 0;
		return ;
	}
	E15_StrategyModuleEvent * e = new E15_StrategyModuleEvent;
	e->info_list = info_list;
	e->history_flag = history_flag;

	e->dia = dia;
	dia = 0;

	e->data = new E15_String;

	SerializeDepth(e->data,bundle[0]->ins->nick_id,tick);
	if( tick->bid_ask_cnt > 0 )
		e->data->Memcat((const char *)tick->bid_ask,tick->bid_ask_cnt* sizeof(MarketBidAsk) );

	m_dispatch[bundle[0]->group->info->hash & ( m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_Dia, history_flag, e);
}


void E15_StrategyModuleHelper::doObjDelete(void * obj, void (*del_func)(void *))
{
	E15_StrategyModuleDelObj * e = new E15_StrategyModuleDelObj;
	e->obj = obj;
	e->func = del_func;
	e->dispatch = m_dispatch;
	e->cnt = m_handler_cnt;
	e->index = 0;

	m_dispatch[0]->Push(0,0,StrategyHandler_MSG_DelObject,0,e);
}

void E15_StrategyModuleHelper::doTradingDayChange(unsigned int trading_day)
{
	E15_StrategyPluginObjItem * obj = (E15_StrategyPluginObjItem*)m_engine->m_plugins->Head(0);
	while( obj )
	{
		obj->pos->m_record->SetTradingDay(trading_day);
		obj = (E15_StrategyPluginObjItem*)obj->Next();
	}

}

struct DiaDescParams
{
	DiaTypeMap * server;
	DiaTypeMap * self;

	DiaType * parent;

	const char * cls;
	const char * name;
	long param;
	int print_flag;

	E15_Queue * q;
};

int on_tag_desc(E15_Key * k,E15_Value *v,DiaDescParams * p)
{
	unsigned int index = k->GetL();

	p->cls = v->BytesS("class",0);
	p->name = v->BytesS("name",0);
	p->param = v->BaseS("param");

	DiaType * dt = p->server->InsertAt(p->cls,p->name,p->param,index,p->parent->type_index );
	if( !p->parent->alias )
	{
		if( p->print_flag )
			E15_Debug::Printf(0,"tag %s : %s : %ld  dt [%u <--> 不需要的标签类型 ]\n",dt->class_name,dt->name,dt->param ,index);
		return 0;
	}

	dt->alias = p->self->Map(dt,p->parent->alias->type_index);
	if( !dt->alias )
	{
		if( p->print_flag )
			E15_Debug::Printf(0,"tag %s : %s : %ld  dt [%u <--> 不需要的标签类型 ] \n",dt->class_name,dt->name,dt->param ,index,dt->type_index);
	}
	return 0;
}

/*int do_plugin_mapdia(E15_StrategyPluginObjItem * qi,DiaTypeMap * dt)
{
	dt->Map(qi->m_map);
	return 0;
}*/

DiaTypeMap * E15_StrategyModuleHelper::TypeInfo()
{
	return &m_engine->map;
}

void E15_StrategyModuleHelper::MapDia(DiaTypeMap * dt)
{
	//m_engine->map.Map(dt);
	dt->Map(&m_engine->map);
	//m_engine->m_plugins->each((int (*)(E15_Object * ,void * ))do_plugin_mapdia,dt);
}


E15_StrategyModuleEvent::E15_StrategyModuleEvent()
{
	dia = 0;
	data = 0;
	t = 0;
	dt = 0;
	mode = 0;
	history_flag = 0;
	info_list = 0;
	min_block_item_cnt = 0;
}

E15_StrategyModuleEvent::~E15_StrategyModuleEvent()
{
	delete info_list;
/*	if( data )
	{
		const char * id = data->c_str();
		E15_Debug::Printf(0,"%s dddd = %p\n",id,data);
	}*/
	delete data;
	delete t;
	delete dia;
}

E15_StrategyModuleEvent3::E15_StrategyModuleEvent3()
{
	info = 0;
}

E15_StrategyModuleEvent3::~E15_StrategyModuleEvent3()
{
}

E15_StrategyModule * Create_E15_StrategyModule( )
{
	return new E15_StrategyModuleHelper();
}

E15_StrategyPluginObjItem::E15_StrategyPluginObjItem()
{
	plugin = 0;
	pos = 0;

	group_list = new E15_Queue(0,0);
	product_list = new E15_Queue(0,0);
	params_list = new E15_Queue(0,0);
}

E15_StrategyPluginObjItem::~E15_StrategyPluginObjItem()
{
	delete plugin;
	delete pos;

	delete group_list;
	delete product_list;
	delete params_list;
}

void E15_StrategyPluginObjItem::DisableOpen(int disable )
{
	if( disable_open.buy == disable )
		return ;
	disable_open.buy = disable;
	disable_open.sell = disable;

	if( disable )
	{
		E15_Debug::Printf(0,"当前停止开新仓\n");
		E15_Debug::Log(0,"当前停止开新仓\n");
	}
	else
	{
		E15_Debug::Printf(0,"当前可以开新仓\n");
		E15_Debug::Log(0,"当前可以开新仓\n");
	}
}

#include "E15_finder.h"

void E15_StrategyPluginObjItem::InitProductIns(const char * main_dir)
{
	E15_String filter_p;
	E15_String filter_i;
	E15_Finder ff_product;
	E15_Finder ff_ins;

	filter_p.Sprintf("%s/product/*",main_dir);
	ff_product.Find(filter_p.c_str());
	E15_File * fi_product = ff_product.First();


	E15_String fn;
	E15_TreeItem * ti;
	E15_File * fi_ins;
	
	while (fi_product)
	{
		if( fi_product->IsDir())
		{
			fn.Sprintf("%s/p.json",fi_product->FullName());
			if( E15_FileApi::Exist(fn.c_str()))
			{
				ti = product.GetItem(2,fi_product->Name());
				if( !ti->user_obj )
				{
					ProductParams * p = new ProductParams;
					params_list->PutTail(p);
					ti->user_obj = p->json;
					p->json->Load_JsonFile(fn.c_str());
				}
			}
			filter_i.Sprintf("%s/ins/*.json",fi_product->FullName());

			ff_ins.Find(filter_i.c_str());
			fi_ins = ff_ins.First();
			while( fi_ins )
			{
				if( !fi_ins->IsDir() )
				{
					ti = product.GetItem(3,fi_ins->BaseName());
					if( !ti->user_obj )
					{
						ProductParams * p = new ProductParams;
						params_list->PutTail(p);
						ti->user_obj = p->json;
						p->json->Load_JsonFile(fi_ins->FullName());
					}
				}
				fi_ins = ff_ins.Next();
			}
		}
		fi_product = ff_product.Next();
	}
}

void E15_StrategyPluginObjItem::InitGroup(const char * gf)
{
	E15_Ini ini;
	if (ini.Read(gf) <= 0 )
		return ;

	int group_limit = 0;
	int ins_limit = 0;

	ini.SetSection("limit");
	ini.Read("group",group_limit);
	ini.Read("ins",ins_limit);

	if( !ini.SetSection("bundle") )
		return ;

	int cnt = ini.GetChildSectionCount(0);
	int i;
	const char * g;
	E15_TreeItem * ti;
	ProductBundle * bundle;
	for( i=0; i< cnt; i++ )
	{
		g = ini.GetChildSectionName(i);
		ti = product.GetItem(0,g);
		if( !ti )
			continue;
		if( ti->user_obj)
			continue;
		bundle = new ProductBundle;
		bundle->info.name = ti->Path();
		bundle->info.hash = i;

		bundle->trade_limit.group = group_limit;
		bundle->trade_limit.ins = ins_limit;

		group_list->PutTail(bundle);
		ti->user_obj = bundle;
	}

	const char * p;
	ProductBundleRef * ref;
	bundle = (ProductBundle *)group_list->Head(0);
	int vol;

	int index;
	while(bundle)
	{
		ini.SetSection("bundle.%s",bundle->info.name);
		p = ini.GetFirstKey();
		index = 0;
		while( p )
		{
			vol = 0;
			ini.Read(p,vol);
			ti = product.GetItem(1,p);

			ref = new ProductBundleRef;
			ref->bundle = bundle;
			ref->vol = vol;
			ref->index = index;
			index++;
			ti->user_obj = ref;

			bundle->info.product_cnt++;

			product_list->PutTail( ref);
			p = ini.GetNextKey();
		}

		if( ini.ToChildSection("limit") )
		{
			ini.Read("group",bundle->trade_limit.group);
			ini.Read("ins",bundle->trade_limit.ins);
		}
		//初始化
		bundle->info.products = new ProductBundleMember *[bundle->info.product_cnt+1];
		for( i=0; i< bundle->info.product_cnt+1;i++)
		{
			bundle->info.products[i] = new ProductBundleMember;
		}

		bundle = (ProductBundle *)bundle->Next();
	}
}


long long E15_StrategyPluginObjItem::ListPos( int (*OnPos)(E15_StrategyTradeItem * pos,void * cbdata),void * cbdata, const char * id_filter)
{
	return pos->ListPosById(OnPos,cbdata, id_filter);
}

long long E15_StrategyPluginObjItem::ResetPos( const char * id_filter)
{
	return pos->ResetPosById(id_filter);
}

int E15_StrategyPluginObjItem::CtrlStrategy(E15_Value * s) //策略级别控制
{
	pos->limit->SetStrategy(pos->strategy_id,s);
	return 1;
}

int E15_StrategyPluginObjItem::CtrlProductIns(E15_Value * v)   //合约/品种级别控制	
{
	pos->limit->SetItem(pos->strategy_id,v);
	return 1;
}

void E15_StrategyPluginObjItem::GetCtrlInfo(E15_Value * s)
{
	s->Reset();
	pos->limit->Printf(pos->strategy_id,0,s);
	E15_Value * li = plugin->LevelInfo(0);
	if( li )
	{
		s->InsertS("level")->SetRef(li);
	}
	else
	{
		E15_Value * level = s->InsertS("level");
		E15_Value * l = level->InsertAt(-1);
		l->SetSS("0","默认级别");
	}
}

void E15_StrategyPluginObjItem::ClearOldData()
{
	pos->m_record->ClearData();
}

struct ReOrderParams
{
	int type;
	E15_StrategyTriger * triger;
	E15_Dispatch   		**m_dispatch;
//	E15_InstrumentCache * m_cache;
	int hash_mask;
};

int do_ClosePos(E15_StrategyTradeItem * pos,ReOrderParams * p)
{
	E15_StrategyModuleEvent3 * e = new E15_StrategyModuleEvent3;
	e->info = ((E15_StrategyPos*)pos)->info;
	e->uuid = pos->req2->uuid;
	e->triger = p->triger;

	p->m_dispatch[pos->hash & p->hash_mask]->Push(0, &pos->id, StrategyHandler_MSG_Close, 0, e);
	return 0;
}

void E15_StrategyPluginObjItem::ClosePos(const char * ins_id)
{
	ReOrderParams p;

	p.triger = pos;
	p.m_dispatch = module->m_dispatch;
	p.hash_mask = module->m_handler_cnt -1;
	pos->ListPosById((int (*)(E15_StrategyTradeItem *,void * ))do_ClosePos,&p, ins_id);
}

void E15_StrategyPluginObjItem::ClosePos(E15_StrategyBundle * bundle,E15_Id * rid,TradeUUID2 *uuid)
{
	//平指定合约的仓位
	E15_StrategyModuleEvent3 * e = new E15_StrategyModuleEvent3;
	e->info = bundle->info;
	e->uuid = *uuid;
	e->triger = pos;

	module->m_dispatch[bundle->group->info->hash & (module-> m_handler_cnt - 1)]->Push(0, rid, StrategyHandler_MSG_Close, 0, e);
}

void E15_StrategyPluginObjItem::ReOrder(E15_StrategyBundle * bundle,E15_Id * rid,TradeUUID2 *uuid)
{
	E15_StrategyModuleEvent3 * e = new E15_StrategyModuleEvent3;
	e->info = bundle->info;
	e->uuid = *uuid;
	e->triger = pos;

	module->m_dispatch[bundle->group->info->hash & ( module->m_handler_cnt - 1)]->Push(0, rid, StrategyHandler_MSG_ReOrder, 0, e);
}

int do_ReOrder(E15_StrategyTradeItem * pos,ReOrderParams * p)
{
	E15_StrategyModuleEvent3 * e = new E15_StrategyModuleEvent3;
	e->info = ((E15_StrategyPos*)pos)->info;
	e->uuid = pos->req2->uuid;
	e->triger = p->triger;

	p->m_dispatch[pos->hash& p->hash_mask]->Push(0, &pos->id, StrategyHandler_MSG_ReOrder, p->type, e);
	return 0;
}

void E15_StrategyPluginObjItem::ReOrderByType(int type ,const char * filter)
{
	ReOrderParams p;
	p.type = type;
	p.triger = pos;
	p.m_dispatch = module->m_dispatch;
	p.hash_mask = module->m_handler_cnt -1;
	if( type == 2 )
		pos->ListPosByProduct((int (*)(E15_StrategyTradeItem *,void * ))do_ReOrder,&p, filter);
	else
		pos->ListPosById((int (*)(E15_StrategyTradeItem *,void * ))do_ReOrder,&p, filter);
}

void E15_StrategyPluginObjItem::OnLoginOk(E15_TradeUser * user,unsigned int trading_day)
{
	int i;
	for( i=0; i< module->m_handler_cnt; i++ )
	{
		E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);

		e->user = user;
		module->m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_User_LoginOk, trading_day, e);
	}
}

void E15_StrategyPluginObjItem::OnUserReady(E15_TradeUser * user,unsigned int trading_day)
{
	int i;
	for( i=0; i< module->m_handler_cnt; i++ )
	{
		E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);

		e->user = user;
		module->m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_User_UserReady, trading_day, e);
	}
}

void E15_StrategyPluginObjItem::OnOpenQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	int i;
	E15_StrategyUserEvt * e ;

	for( i=0; i< module->m_handler_cnt; i++ )
	{
		e = new E15_StrategyUserEvt(this);
		e->user = user;
		e->sync_time = sync_time;
		module->m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_User_OpenQuotation, 0, e);
	}
}
//收盘信号
void E15_StrategyPluginObjItem::OnCloseQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	int i;
	for( i=0; i< module->m_handler_cnt; i++ )
	{
		E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);

		e->user = user;
		e->sync_time = sync_time;
		module->m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_User_CloseQuotation, 0, e);
	}
}
//交易所时间信息
void E15_StrategyPluginObjItem::OnExchangeTime(E15_TradeUser * user,ExchangeTimeStamp * sync_time )//交易所时间同步,diff是本地时间与交易所时间差,ms
{
	int i;
	E15_StrategyUserEvt * e;
	for( i=0; i< module->m_handler_cnt; i++ )
	{
		e = new E15_StrategyUserEvt(this);
		e->user = user;
		e->sync_time = sync_time;
		module->m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_User_ExchangeTime, 0, e);
	}
}
//同步定时器
void E15_StrategyPluginObjItem::OnSyncTimer(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	int i;
	E15_StrategyUserEvt * e;
	for( i=0; i< module->m_handler_cnt; i++ )
	{
		e = new E15_StrategyUserEvt(this);
		e->user = user;
		e->sync_time = sync_time;
		module->m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_User_SyncTimer, 0, e);
	}
}
//高速交易驱动
void E15_StrategyPluginObjItem::OnHighSpeedDriver(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	int i;
	for( i=0; i< module->m_handler_cnt; i++ )
	{
		E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);
		e->user = user;
		e->sync_time = sync_time;
		module->m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_User_HighSpeedDriver, 0, e);
	}
}

void E15_StrategyPluginObjItem::OnOpenFailed(E15_TradeUser * user,E15_StrategyBundle * bundle,TradeTaskCallback *cb)
{
	E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);
	e->user = user;
	e->bundle = bundle;
	e->cb = cb;

	e->id.id = cb->id.id;
	module->m_dispatch[bundle->group->info->hash & (module-> m_handler_cnt - 1)]->Send(0, 0, StrategyHandler_MSG_User_OpenFailed, 0, e);
}
//由交易系统回调(成交回报)
void E15_StrategyPluginObjItem::OnOpenTrade(E15_TradeUser * user,E15_StrategyBundle * bundle,TradePosition * position,long long price,int Trade_Volume,TradeTaskCallback *cb)
{
	E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);
	e->user = user;
	e->bundle = bundle;
	e->cb = cb;
	e->price = price;
	e->Trade_Volume =Trade_Volume;
	e->position = position;
	e->id.id = cb->id.id;
	module->m_dispatch[bundle->group->info->hash & (module-> m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_User_OpenTrade, 0, e);

}
//当开平仓结束后，系统自动释放任务
void E15_StrategyPluginObjItem::OnCloseTrade(E15_TradeUser * user,E15_StrategyBundle * bundle,TradePosition * position,long long price,int Trade_Volume,TradeTaskCallback *cb)
{
	E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);
	e->user = user;
	e->bundle = bundle;
	e->cb = cb;
	e->id.id = cb->id.id;
	e->price = price;
	e->Trade_Volume =Trade_Volume;
	e->position = position;
	module->m_dispatch[bundle->group->info->hash & (module-> m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_User_CloseTrade, 0, e);

}
void E15_StrategyPluginObjItem::OnOpenFinish(E15_TradeUser * user,E15_StrategyBundle * bundle,TradeTaskCallback *cb)
{
	E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);
	e->user = user;
	e->bundle = bundle;
	e->cb = cb;
	e->id.id = cb->id.id;
	module->m_dispatch[bundle->group->info->hash & (module-> m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_User_OpenFinish, 0, e);

}
//当开平仓结束后，系统自动释放任务
void E15_StrategyPluginObjItem::OnTaskFinish(E15_TradeUser * user,E15_StrategyBundle * bundle,TradeTaskCallback *cb)
{
	E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);
	e->user = user;
	e->bundle = bundle;
	e->cb = cb;
	e->id.id = cb->id.id;
	module->m_dispatch[bundle->group->info->hash & (module-> m_handler_cnt - 1)]->Send(0, 0, StrategyHandler_MSG_User_TaskFinish, 0, e);

}

void E15_StrategyPluginObjItem::OnCancel(E15_TradeUser * user,E15_StrategyBundle * bundle ,TradeTaskCallback *cb)
{
	E15_StrategyUserEvt * e = new E15_StrategyUserEvt(this);
	e->user = user;
	e->bundle = bundle;
	e->cb = cb;
	e->id.id = cb->id.id;

	module->m_dispatch[bundle->group->info->hash & (module-> m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_User_TaskCancel, 0, e);
}

void E15_StrategyPluginObjItem::OnProductStatus(ProductBaseInfo * info,int status,unsigned int day,unsigned int hhmiss )
{
	int i;

	for( i=0; i< module->m_handler_cnt; i++ )
	{
		E15_ProductInsStatusEvt * e = new E15_ProductInsStatusEvt(this);
		e->id.Strcpy(info->id);
		e->day = day;
		e->hhmiss = hhmiss;
		e->status = status;
		module->m_dispatch[i]->Push(0, 0, StrategyHandler_MSG_ProductStatus, status, e);
	}
}

void E15_StrategyPluginObjItem::OnInstrumentStatus(E15_StrategyBundle * bundle,int status,unsigned int day,unsigned int hhmiss )
{
	E15_ProductInsStatusEvt * e = new E15_ProductInsStatusEvt(this);
	e->id.Strcpy(bundle->ins->nick_id);
	e->day = day;
	e->hhmiss = hhmiss;
	e->status = status;
	module->m_dispatch[bundle->group->info->hash & (module-> m_handler_cnt - 1)]->Push(0, 0, StrategyHandler_MSG_InstrumentStatus, status, e);
}
