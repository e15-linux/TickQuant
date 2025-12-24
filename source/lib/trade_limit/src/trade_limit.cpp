#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#include "E15_debug.h"

#include "E15_system.h"
#include "E15_file.h"

#include "E15_string_array.h"

#include "trade_limit_imp.h"
#include "strategy_limit.h"
#include "instrument_mgr.h"

#include "stock_data.h"

void * l_db_so = 0;
E15_DB_Client * (*l_db_Create)() = 0;

__attribute__((constructor)) void E15_store_dep_dia_onstart(void)
{
	l_db_so = E15_SystemApi::LoadDll("E15_db_sqlite.dll");
	if( !l_db_so )
		return ;
	l_db_Create = ( E15_DB_Client * (*)() ) E15_SystemApi::Function(l_db_so, "Create_DB_Client");
}

__attribute__((destructor)) void E15_app_onstop(void)
{
	if( !l_db_so )
		return ;
	E15_SystemApi::UnloadDll(l_db_so);
}

const char * sql_ctb_strategy =
	"create table if not exists t_strategy("
	"id  int  NOT NULL,"
	"buy int not null,"
	"sell int not null,"
	"over int not null,"

	"defbuy int not null,"
	"defsell int not null,"
	"defover int not null,"
	
	"dominant int not null," 	//主力
	"minor int not null,"		//次主力
	"normal int not null,"		//其他

	"name varchar(256),"
	"detail blob not null,"
	"unique(id))";

const char * sql_ctb_product =
	"create table if not exists p_limit("
	"strategy  int  NOT NULL,"
	"id varchar(128),"

	"buy int not null,"
	"sell int not null,"
	"over int not null,"
	"unique(strategy,id))";

const char * sql_ctb_instrument =
	"create table if not exists i_limit("
	"strategy  int  NOT NULL,"
	"id varchar(128),"
	"buy int not null,"
	"sell int not null,"
	"over int not null,"
	"unique(strategy,id))";

E15_TradeLimitImp::E15_TradeLimitImp( )
{
	m_db = 0;
	cmd_temp = 0;
	m_strategy = new E15_Pool(Create_StrategyLimit);

	m_db = l_db_Create();
	cmd_temp = m_db->CreateCmd();

	memset(&m_base,0,sizeof(m_base));
	memset(&m_pinfo,0,sizeof(m_pinfo));

	// E15_QIF_RateParams rate;
	// E15_QIF_Margin     margin;
	// E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;	
	
	m_base.rate = &rate;
	m_contact.base = &m_base;
	m_contact.product = &m_pinfo;	
	//加载
}

E15_TradeLimitImp::~E15_TradeLimitImp()
{
	delete m_strategy;

	delete cmd_temp;
	delete m_db;
}


void E15_TradeLimitImp::LoadStrategy(unsigned int strategy_id)
{
	if( !m_db )
		return ;

	if( strategy_id == 0 )
		cmd_temp->SetSql("select id,buy,sell,over,defbuy,defsell,defover,dominant,minor,normal, name,detail from t_strategy" );
	else
	{
		cmd_temp->SetSql("select id,buy,sell,over,defbuy,defsell,defover,dominant,minor,normal,name,detail from t_strategy where id = ?" );
		cmd_temp->GetParam(0)->Bind(strategy_id);
	}
	cmd_temp->ExecuteSql();

	E15_Id rid;
	unsigned int strategy;
	E15_StrategyLimit * sl = 0;

	const char * level;
	int len;

	int index;
	while( cmd_temp->Fetch() )
	{
		strategy = cmd_temp->GetResult(0)->GetInt();

		if( !sl || sl->id  != strategy )
		{
			sl = (E15_StrategyLimit *)m_strategy->Peek(strategy);
			if( !sl )
				sl = (E15_StrategyLimit *)m_strategy->Alloc(strategy, 0,&rid );
			if( !sl )
				continue ;
			sl->id = strategy;
		}
		index = 1;
		sl->ctrl.main.buy = cmd_temp->GetResult(index++)->GetInt();
		sl->ctrl.main.sell = cmd_temp->GetResult(index++)->GetInt();
		sl->ctrl.main.over = cmd_temp->GetResult(index++)->GetInt();

		sl->ctrl.volume.buy = cmd_temp->GetResult(index++)->GetInt();
		sl->ctrl.volume.sell = cmd_temp->GetResult(index++)->GetInt();
		sl->ctrl.volume.over = cmd_temp->GetResult(index++)->GetInt();		

		sl->ctrl.product.dominat = cmd_temp->GetResult(index++)->GetInt();
		sl->ctrl.product.minor = cmd_temp->GetResult(index++)->GetInt();
		sl->ctrl.product.normal = cmd_temp->GetResult(index++)->GetInt();		

		sl->m_name.Strcpy (cmd_temp->GetResult(index++)->GetString() );
		const char * desc = cmd_temp->GetResult(index++)->GetBlob() ;
		sl->m_desc.Strcpy(desc);
	}
}

void E15_TradeLimitImp::LoadProductLimit(unsigned int strategy_id)
{
	if( !m_db )
		return ;
	if( strategy_id == 0 )
		cmd_temp->SetSql("select strategy,id,buy,sell,over from p_limit order by strategy" );
	else
	{
		cmd_temp->SetSql("select strategy,id,buy,sell,over from p_limit where strategy = ? order by strategy" );
		cmd_temp->GetParam(0)->Bind(strategy_id);
	}
	cmd_temp->ExecuteSql();

	E15_Id rid;
	unsigned int strategy;
	E15_StrategyLimit * sl = 0;

	const char * id;
	E15_TreeItem * ti;

	int l;
	E15_TradeLimitData * pl;

	while( cmd_temp->Fetch() )
	{
		strategy = cmd_temp->GetResult(0)->GetInt();
		id = cmd_temp->GetResult(1)->GetString();

		if( !sl || sl->id  != strategy )
		{
			sl = (E15_StrategyLimit *)m_strategy->Peek(strategy);
			if( !sl )
				sl = (E15_StrategyLimit *)m_strategy->Alloc(strategy, 0,&rid );
			if( !sl )
				continue ;
			sl->id = strategy;
		}

		ti = sl->m_data.GetItem(0, id );
		if( !ti->user_obj )
		{
			ti->user_obj = new E15_TradeLimitData;
		}

		pl = (E15_TradeLimitData *)ti->user_obj;

		pl->buy = cmd_temp->GetResult(2)->GetInt();
		pl->sell = cmd_temp->GetResult(3)->GetInt();
		pl->over = cmd_temp->GetResult(4)->GetInt();
	}

}

void E15_TradeLimitImp::LoadInstrumentLimit(unsigned int strategy_id)
{
	if( !m_db )
		return ;

	if( strategy_id == 0)
		cmd_temp->SetSql("select strategy,id,buy,sell,over from i_limit order by strategy" );
	else
	{
		cmd_temp->SetSql("select strategy,id,buy,sell,over from i_limit where strategy = ? order by strategy" );
		cmd_temp->GetParam(0)->Bind(strategy_id);
	}
	cmd_temp->ExecuteSql();

	E15_Id rid;
	unsigned int strategy;
	E15_StrategyLimit * sl = 0;

	const char * id;
	E15_TreeItem * ti;

	E15_TradeLimitData * il;

	while( cmd_temp->Fetch() )
	{
		strategy = cmd_temp->GetResult(0)->GetInt();
		id = cmd_temp->GetResult(1)->GetString();

		if( !sl || sl->id  != strategy )
		{
			sl = (E15_StrategyLimit *)m_strategy->Peek(strategy);
			if( !sl )
				sl = (E15_StrategyLimit *)m_strategy->Alloc(strategy, 0,&rid );
			if( !sl )
				continue ;
			sl->id = strategy;
		}

		ti = sl->m_data.GetItem(1, id );
		if( !ti->user_obj )
		{
			ti->user_obj = new E15_TradeLimitData;
		}

		E15_TradeLimitLevelData * tld = 0;
		il = (E15_TradeLimitData *)ti->user_obj;
		il->buy = cmd_temp->GetResult(2)->GetInt();
		il->sell =cmd_temp->GetResult(3)->GetInt();
		il->over =cmd_temp->GetResult(4)->GetInt();
	}
}

int E15_TradeLimitImp::LoadConf(const char * dbname,unsigned int strategy_id ) //策略信息（名称，描述，级别）,从策略直接发给交易软件
{
	E15_FileApi::Mkdir4File(dbname,00755);
	m_db->Open(dbname);
//	m_db->SetAutoCommit(0);

	//先创建表
	cmd_temp->SetSql(sql_ctb_strategy);
	cmd_temp->ExecuteSql();

	cmd_temp->SetSql(sql_ctb_product);
	cmd_temp->ExecuteSql();
	cmd_temp->SetSql(sql_ctb_instrument);
	cmd_temp->ExecuteSql();

	LoadStrategy(strategy_id);
	LoadProductLimit(strategy_id);
	LoadInstrumentLimit(strategy_id);

	return 1;
}

int get_limit_by_instrument(const char * id,E15_StrategyLimit * sl,E15_TradeLimitData * il,int direct,int overweight,E15_String * errmsg)
{
	//查看是否有独立的合约配置
	if( overweight > il->over )
	{
		if( errmsg )
			errmsg->Sprintf("\n指定合约 (%s) 超过加仓限制 %d > %d ",id,overweight , il->over);
		return -11;
	}
	if( direct > 0 )
	{
		if( il->buy > 0 )
			return il->buy;
		if( errmsg )
			errmsg->Sprintf("\n指定合约 (%s) 禁止开多仓",id);
		return -12;
	}
	if( il->sell > 0 )
		return il->sell;
	if( errmsg )
		errmsg->Sprintf("\n指定合约 (%s) 禁止开空仓",id);
	return -13;
}

int get_limit_by_product(E15_StrategyLimit * sl,E15_TradeLimitData * pl,TradeVolumeParams * p)
{
	//品种本身配置
	if( p->overweight > pl->over )
	{
		if( p->errmsg )
			p->errmsg->Sprintf("当前合约 (%s/%s)超过加仓限制 %d > %d ",p->instrument,p->product, p->overweight , pl->over);
		return -23;
	}
	if( p->direct > 0 )
	{
		if( pl->buy > 0 )
			return pl->buy;

		if( p->errmsg )
			p->errmsg->Sprintf("当前合约(%s/%s) 禁止开多仓 ",p->instrument,p->product);
		return -24;
	}
	if( pl->sell > 0 )
		return pl->sell;
	if( p->errmsg )
		p->errmsg->Sprintf("当前合约主力(%s/%s) 禁止开空仓 ",p->instrument,p->product);
	return -25;
}

E15_TradeLimitData * E15_TradeLimitImp::PeekInstrumentLimit(E15_StrategyLimit * sl,const char * id)
{
	E15_TreeItem * ti = sl->m_data.PeekItem(1, id);
	if( !ti )
		return 0;
	return (E15_TradeLimitData *)ti->user_obj;
}

int E15_TradeLimitImp::GetTradeVolume(unsigned int strategy_id,TradeVolumeParams * p )
{
	int ret = -1;
	int vol_ref = 1;
	if( p->vol_ref > 0 )
		vol_ref = p->vol_ref;

	E15_StrategyLimit * sl = (E15_StrategyLimit *)m_strategy->Peek(strategy_id);
	if( !sl )
	{
		if( p->errmsg )
			p->errmsg->Sprintf("未找到策略 %u 的开仓配置",strategy_id);
		return -2; //未找到
	}
	if( p->overweight > 0  && !sl->ctrl.main.over )
	{
		if( p->errmsg )
			p->errmsg->Sprintf("当前策略 %u 禁止加仓",strategy_id);
		return -5;
	}

	if( p->direct > 0 )
	{
		if( !sl->ctrl.main.buy )
		{
			p->errmsg->Sprintf("当前策略 %u 禁止开多仓",strategy_id);
			return -3;
		}
	}
	else
	{
		if( !sl->ctrl.main.sell )
		{
			if( p->errmsg )
				p->errmsg->Sprintf("当前策略 %u 禁止开空仓",strategy_id);
			return -4;
		}		
	}

	ret = -1;
	do
	{
		E15_TradeLimitData * il = PeekInstrumentLimit(sl,p->instrument);
		if( !il )
			break;
		ret = get_limit_by_instrument(p->instrument,sl,il,p->direct,p->overweight,p->errmsg);
		if( ret > 0 )
		{
			return ret*vol_ref;
		}
		return -1;//配置为禁止开仓
	} while (0);
	
	//没有指定合约，则查看品种级别配置是否禁止开仓
	if( p->master_flag == 1 )
	{
		if( sl->ctrl.product.dominat == 0)
		{
			return -1;
		}
	}
	else if( p->master_flag == 2 )
	{
		if( sl->ctrl.product.minor == 0 )
		{
			return -2;
		}
	}
	else 
	{
		if( sl->ctrl.product.normal == 0)
			return -3;
	}

	do
	{
		if( !p->product )
			break;
		E15_TreeItem * ti = sl->m_data.PeekItem(0, p->product);
		if( !ti )
			break;
		E15_TradeLimitData * pl = (E15_TradeLimitData * )ti->user_obj;
		if( !pl )
			break;

		ret = get_limit_by_product(sl,pl,p);
		if( ret > 0 )
			return ret * vol_ref;
		return -1;
	} while (0);

	//合约/品种均未配置的情况下
	// if( limit_type != TradeLimitType_Strategy )
	// {
	// 	if( p->errmsg )
	// 		p->errmsg->Sprintf("当前策略 %u 未配置 %s/%s 开仓属性,禁止开仓",strategy_id,p->instrument,p->product);
	// 	return -1;
	// }
	//策略服务器，可以不指定头寸，由交易端自行决定头寸量
	const char * type = "";
	ret = 0;
	if( p->direct > 0 )
	{
		type = "多仓";
		ret = sl->ctrl.volume.buy;
	}
	else
	{
		ret = sl->ctrl.volume.sell;
		type = "空仓";
	}
	do
	{
		if( p->overweight <= 0 )
			break;
		if( p->direct > 0 )
			type = "多仓加仓";
		else
			type = "空仓加仓";
		if( ret <= 0 )
			break;
		ret = sl->ctrl.volume.over;
	} while (0);

	if( ret < 1 )
	{
		if( p->errmsg )
			p->errmsg->Sprintf("当前合约(%s/%s %d)默认 %s 量配置 为 %d",p->instrument,p->product,p->master_flag,type,ret);
		return -1;
	}
	return ret * p->vol_ref;
}

E15_TradeLimitData * E15_TradeLimitImp::GetLimitItem(unsigned int strategy_id,const char * id,int type)
{
	E15_StrategyLimit * sl = (E15_StrategyLimit *)m_strategy->Peek(strategy_id);
	if( !sl )
		return 0;

	E15_TreeItem * ti = sl->m_data.GetItem(type, id);
	if( !ti )
		return 0;
	if( !ti->user_obj )
		ti->user_obj = new E15_TradeLimitData;

	E15_TradeLimitData * pl = (E15_TradeLimitData * )ti->user_obj;
	return pl;
}

unsigned int E15_TradeLimitImp::FindStrategy(unsigned int strategy_id)
{
	E15_StrategyLimit * sl = (E15_StrategyLimit *)m_strategy->Peek(strategy_id);
	if( !sl )
		return 0;
	return 	strategy_id;
}

E15_StrategyLimit * E15_TradeLimitImp::GetStrategy(unsigned int strategy_id)
{
	E15_StrategyLimit * sl = (E15_StrategyLimit *)m_strategy->Peek(strategy_id);
	if( sl )
		return sl;
	E15_Id rid;
	sl = (E15_StrategyLimit *)m_strategy->Alloc(strategy_id, 0,&rid );
	if( !sl )
		return 0;
	sl->id = strategy_id;
	return sl;
}

//设置策略的总开关，买方向，卖方向，
void E15_TradeLimitImp::SetTradeCtrl (unsigned int strategy_id,int buy,int sell,int over ) // 当值 < 0,表示保留原值
{
	E15_StrategyLimit * sl = GetStrategy(strategy_id);
	if( !sl )
		return;

	if( buy >= 0 )
		sl->ctrl.main.buy = buy;
	if( sell >= 0 )
		sl->ctrl.main.sell = sell;
	if( over >= 0 )
		sl->ctrl.main.over = over;

}
// 设置 主力，次主力、其他合约的开仓总开关
void E15_TradeLimitImp::SetProductCtrl (unsigned int strategy_id,int Dominant,int minor,int normal ) // 当值 < 0,表示保留原值
{
	E15_StrategyLimit * sl = GetStrategy(strategy_id);
	if( !sl )
		return;

	if( Dominant >= 0 )
		sl->ctrl.product.dominat = Dominant;
	if( minor >= 0 )
		sl->ctrl.product.minor = minor;
	if( normal >= 0 )
		sl->ctrl.product.normal = normal;

}

// 没有配置合约或品种的情况下，默认开仓量
void E15_TradeLimitImp::SetDefVolume (unsigned int strategy_id,int buy,int sell,int over )// 当值 < 0,表示保留原值	
{
	E15_StrategyLimit * sl = GetStrategy(strategy_id);
	if( !sl )
		return;
	if( buy >= 0 )
		sl->ctrl.volume.buy = buy;
	if( buy >= 0 )
		sl->ctrl.volume.sell = sell;
	if( buy >= 0 )
		sl->ctrl.volume.over = over;
}

struct TradeLimitOperateParam
{
	E15_StrategyLimit * sl;
	E15_InstrumentCache * mgr;
	E15_Value * s;
	int strategy_only;
	int json_obj;
};

void do_json_product(const char * id,E15_StrategyLimit * sl,E15_TradeLimitData * pl,E15_InstrumentCache * mgr,E15_Value * s,int is_console )
{
	E15_Value * v = s->InsertAt(-1);
	v->InsertS("id")->SetData(id);

	E15_Value * ctrl = v->InsertS("ctrl");
	if( !is_console )
	{
		ctrl->InsertS("b")->SetData(pl->buy);
		ctrl->InsertS("s")->SetData(pl->sell);
		ctrl->InsertS("o")->SetData(pl->over);
	}
	else
	{
		ctrl->InsertS("买")->SetData(pl->buy);
		ctrl->InsertS("卖")->SetData(pl->sell);
		ctrl->InsertS("加仓")->SetData(pl->over);
	}
}

int json_product(E15_TreeItem * ti,TradeLimitOperateParam * p)
{
	int i;
	E15_TradeLimitData * pl = (E15_TradeLimitData * )ti->user_obj;
	do_json_product(ti->Path(),p->sl,pl,p->mgr,p->s,!p->json_obj);
	return 0;
}

void do_json_instrument(const char * id,E15_StrategyLimit * sl,E15_TradeLimitData * il,E15_InstrumentCache * mgr,E15_Value * s,int is_console)
{
	E15_Value * v = s->InsertAt(-1);
	v->InsertS("id")->SetData(id);
	E15_Value * ctrl = v->InsertS("ctrl");

	if( !is_console )
	{
		ctrl->InsertS("b")->SetData(il->buy);
		ctrl->InsertS("s")->SetData(il->sell);
		ctrl->InsertS("o")->SetData(il->over);
	}
	else
	{
		ctrl->InsertS("买")->SetData(il->buy);
		ctrl->InsertS("卖")->SetData(il->sell);
		ctrl->InsertS("加仓")->SetData(il->over);
	}
}

int json_instrument(E15_TreeItem * ti,TradeLimitOperateParam * p)
{
	E15_TradeLimitData * il = (E15_TradeLimitData * )ti->user_obj;
	do_json_instrument(ti->Path(),p->sl,il,p->mgr,p->s,!p->json_obj);
	return 0;
}

void do_print_sl(E15_StrategyLimit * sl,E15_InstrumentCache * mgr,E15_Value * s,int ctrl_pi = 0)
{
	if( s )
	{
		s->InsertS("id")->SetData(sl->id);
		s->InsertS("name")->SetData(sl->m_name.c_str());
		s->InsertS("desc")->SetData(sl->m_desc.c_str());
		E15_Value * ctrl = s->InsertS("ctrl");
		E15_Value * v = ctrl->InsertS("m");
		v->InsertS("b")->SetData(sl->ctrl.main.buy);
		v->InsertS("s")->SetData(sl->ctrl.main.sell);
		v->InsertS("o")->SetData(sl->ctrl.main.over);

		v = ctrl->InsertS("v");
		v->InsertS("b")->SetData(sl->ctrl.volume.buy);
		v->InsertS("s")->SetData(sl->ctrl.volume.sell);
		v->InsertS("o")->SetData(sl->ctrl.volume.over);

		v = ctrl->InsertS("p");
		v->InsertS("d")->SetData(sl->ctrl.product.dominat);
		v->InsertS("m")->SetData(sl->ctrl.product.minor);
		v->InsertS("n")->SetData(sl->ctrl.product.normal);

		if( !ctrl_pi )
			return;

		TradeLimitOperateParam p;
		p.mgr = mgr;
		p.sl = sl;
		p.strategy_only = 0;
		p.json_obj = 1;

		p.s = s->InsertS("ctrl_p");
		sl->m_data.Each(0,(int (*)(E15_TreeItem *,void *))json_product, &p );

		p.s = s->InsertS("ctrl_i");
		sl->m_data.Each(1,(int (*)(E15_TreeItem *,void *))json_instrument, &p );

		return ;
	}

	E15_Value vp;
	E15_Value * v = vp.InsertS("策略");
	v->InsertS("id")->SetData(sl->id);
	v->InsertS("多")->SetData(sl->ctrl.main.buy);
	v->InsertS("空")->SetData(sl->ctrl.main.sell);
	v->InsertS("加仓")->SetData(sl->ctrl.main.over);

	v->InsertS("主力")->SetData(sl->ctrl.product.dominat);
	v->InsertS("次主力")->SetData(sl->ctrl.product.minor);
	v->InsertS("其他")->SetData(sl->ctrl.product.normal);

	v->InsertS("名称")->SetData(sl->m_name.c_str());
	v->InsertS("描述")->SetData(sl->m_desc.c_str());
	E15_Value * def = v->InsertS("默认值");
	def->InsertS("多")->SetData(sl->ctrl.volume.buy);
	def->InsertS("空")->SetData(sl->ctrl.volume.sell);
	def->InsertS("加仓")->SetData(sl->ctrl.volume.over);

	if( !ctrl_pi )
		return;
	TradeLimitOperateParam p;
	p.mgr = mgr;
	p.sl = sl;
	p.strategy_only = 0;
	p.json_obj = 1;

	p.s = vp.InsertS("品种");
	sl->m_data.Each(0,(int (*)(E15_TreeItem *,void *))json_product, &p );

	p.s = vp.InsertS("合约");
	sl->m_data.Each(1,(int (*)(E15_TreeItem *,void *))json_instrument, &p );

	vp.Print();
}

struct PrintStrategyParam
{
	E15_TradeLimitImp * imp;
	E15_InstrumentCache * mgr;
	E15_Value * s;
	int json_obj;
};

int do_print_strategy(E15_Object * obj,PrintStrategyParam * p)
{
	E15_StrategyLimit * sl = (E15_StrategyLimit * )obj;
	E15_Value * v = p->s->InsertAt(-1);
	do_print_sl(sl,p->mgr,v,1);

	return 0;
}

int do_list_strategy(E15_Object * obj,PrintStrategyParam * p)
{
	E15_StrategyLimit * sl = (E15_StrategyLimit * )obj;

	E15_Value * v = 0;
	if( p->s )
		v = p->s->InsertAt(-1);
	do_print_sl(sl,p->mgr,v);

	return 0;
}


void E15_TradeLimitImp::ListStrategy(E15_Value * s)
{
	E15_Value v;
	PrintStrategyParam p;
	p.imp = this;
	p.mgr = 0;
	p.s = s;
	p.json_obj = s ? 1 : 0;
	if( !s )
		p.s = &v;

	m_strategy->each( (int (*)(E15_Object * ,void * ))do_list_strategy, &p);
	if( s )
		return;
	v.Print();
}

void E15_TradeLimitImp::PrintfAll(E15_InstrumentCache * mgr,E15_Value * s)
{
	E15_Value v;
	PrintStrategyParam p;
	p.imp = this;
	p.mgr = mgr;
	p.s = s;
	p.json_obj = s ? 1 : 0;
	if( !s )
		p.s = &v;

	m_strategy->each( (int (*)(E15_Object * ,void * ))do_print_strategy, &p);
	if( s )
	{
		return ;
	}
	v.Print();
}

void E15_TradeLimitImp::Printf(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s )
{
	E15_StrategyLimit * sl = (E15_StrategyLimit *)m_strategy->Peek(strategy_id);
	if( !sl )
		return ;

	do_print_sl(sl,mgr,s,1);
}

void E15_TradeLimitImp::Printf(E15_StrategyLimit * sl,E15_InstrumentCache * mgr,E15_Value * s)
{
	do_print_sl(sl,mgr,s,1);
}

void E15_TradeLimitImp::Printf( TradeLimitOperateParam * p)
{
	E15_Value * raw = p->s;
	if( p->json_obj )
	{
		do_print_sl(p->sl,p->mgr,p->s,!p->strategy_only);
		return ;
	}
	do_print_sl(p->sl,p->mgr,0,!p->strategy_only);
}

void E15_TradeLimitImp::PrintfUser(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s )
{
	E15_StrategyLimit * sl = (E15_StrategyLimit *)m_strategy->Peek(strategy_id);
	if( !sl )
		return ;

	do_print_sl(sl,mgr,s,0);
}

void E15_TradeLimitImp::PrintfProduct(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s )
{
	E15_StrategyLimit * sl = (E15_StrategyLimit *)m_strategy->Peek(strategy_id);
	if( !sl )
		return ;

	E15_Value console;
	TradeLimitOperateParam p;
	p.mgr = mgr;
	p.s = s;
	p.sl = sl;
	p.strategy_only = 0;
	p.json_obj = s ? 1  : 0;
	if( !s )
		p.s = &console;

	sl->m_data.Each(0,(int (*)(E15_TreeItem *,void *))json_product, &p );
	if( s )
		return;

	console.Print();
}

void E15_TradeLimitImp::PrintfInstrument(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s )
{
	E15_StrategyLimit * sl = (E15_StrategyLimit *)m_strategy->Peek(strategy_id);
	if( !sl )
		return ;

	E15_Value console;
	TradeLimitOperateParam p;
	p.mgr = mgr;
	p.s = s;
	p.sl = sl;
	p.json_obj = s ? 1  : 0;
	if( !s )
		p.s = &console;
	p.strategy_only = 0;

	sl->m_data.Each(1,(int (*)(E15_TreeItem *,void *))json_instrument, &p );
	if( s )
		return;
	console.Print();
}


void E15_TradeLimitImp::PrintfStrategy(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s )
{
	E15_StrategyLimit * sl = (E15_StrategyLimit *)m_strategy->Peek(strategy_id);
	if( !sl )
		return ;

	do_print_sl(sl, mgr,s);
}

E15_StrategyLimit * safe_get_strategy_limit(E15_Pool * pool,unsigned int id)
{
	E15_StrategyLimit * sl = (E15_StrategyLimit *)pool->Peek(id);
	if( sl )
		return sl;

	E15_Id rid;
	sl = (E15_StrategyLimit *)pool->Alloc( id, 0, &rid);
	if( !sl )
		return 0;
	sl->id = id;
	return sl;
}

void E15_TradeLimitImp::Set(unsigned int strategy_id,E15_Value * vt)
{
	if( !vt )
		return ;
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;

	ImportStrategy(sl,vt);

	E15_Value *t = vt->ValueS("ctrl_p");
	ImportProduct(sl,t);

	t = vt->ValueS("ctrl_i");
	ImportInstrument(sl,t);
}

void E15_TradeLimitImp::Set(unsigned int strategy_id,E15_String * json)
{
	E15_Value v;
	const char * ptr = json->c_str();
	long len = json->Length();
	v.Json_decode(ptr, len );

	Set(strategy_id,&v);
}

void E15_TradeLimitImp::Set(unsigned int strategy_id,const char * json )
{
	if( !json )
		return ;

	E15_Value v;
	const char * ptr = json;
	long len = strlen(json);

	v.Json_decode(ptr, len );

	Set(strategy_id,&v);
}

void E15_TradeLimitImp::SetStrategy(unsigned int strategy_id,E15_Value * vt)
{
	if( !vt )
		return ;
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;

	ImportStrategy(sl,vt);
}
void E15_TradeLimitImp::SetStrategy(unsigned int strategy_id,E15_String * json)
{
	E15_Value v;
	const char * ptr = json->c_str();
	long len = json->Length();
	v.Json_decode(ptr, len );

	SetStrategy(strategy_id,&v);
}

void E15_TradeLimitImp::SetStrategy(unsigned int strategy_id,const char * json )
{
	if( !json )
		return ;

	E15_Value v;
	const char * ptr = json;
	long len = strlen(json);
	v.Json_decode(ptr, len );

	SetStrategy(strategy_id,&v);
}

void E15_TradeLimitImp::SetProduct(unsigned int strategy_id,E15_Value * vt)
{
	if( !vt )
		return ;

	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;

	ImportProduct(sl, vt);
}

void E15_TradeLimitImp::SetProduct(unsigned int strategy_id,E15_String * json)
{
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;

	E15_Value v;
	const char * ptr = json->c_str();
	long len = json->Length();
	v.Json_decode(ptr, len );

	ImportProduct(sl, &v );
}

void E15_TradeLimitImp::SetProduct(unsigned int strategy_id,const char * json )
{
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;

	E15_Value v;
	const char * ptr = json;
	long len = strlen(json);

	v.Json_decode(ptr, len );
	ImportProduct(sl, &v );
}


void E15_TradeLimitImp::SetInstrument(unsigned int strategy_id,E15_Value * vt)
{
	if( !vt )
		return ;

	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;

	ImportInstrument(sl, vt);
}

void E15_TradeLimitImp::SetInstrument(unsigned int strategy_id,E15_String * json)
{
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;
	E15_Value v;
	const char * ptr = json->c_str();
	long len = json->Length();
	v.Json_decode(ptr, len );
	ImportInstrument(sl, &v);
}

void E15_TradeLimitImp::SetInstrument(unsigned int strategy_id,const char * json )
{
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;
	E15_Value v;
	const char * ptr = json;
	long len = strlen(json);
	v.Json_decode(ptr, len );
	ImportInstrument(sl, &v);
}


struct ImportParams
{
	E15_StrategyLimit * sl;
	E15_DB_Client * m_db;
	E15_SqlCmd * cmd_temp;
};

int  do_import_item(E15_Key * k ,E15_Value * v ,ImportParams * p);

void E15_TradeLimitImp::SetItem(unsigned int strategy_id,E15_Value * vt)
{
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;
	ImportParams p;
	p.sl = sl;
	p.m_db = m_db;
	p.cmd_temp = cmd_temp;
	vt->each( (int (*)(E15_Key *,E15_Value *,void *) )do_import_item, &p);
}

void E15_TradeLimitImp::SetItem(unsigned int strategy_id,E15_String * json) 
{
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;
	E15_Value v;
	const char * ptr = json->c_str();
	long len = json->Length();
	v.Json_decode(ptr, len );

	ImportParams p;
	p.sl = sl;
	p.m_db = m_db;
	p.cmd_temp = cmd_temp;
	v.each( (int (*)(E15_Key *,E15_Value *,void *) )do_import_item, &p);
}

void E15_TradeLimitImp::SetItem(unsigned int strategy_id,const char * json ) 
{
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;
	E15_Value v;
	const char * ptr = json;
	long len = strlen(json);

	v.Json_decode(ptr, len );

	ImportParams p;
	p.sl = sl;
	p.m_db = m_db;
	p.cmd_temp = cmd_temp;
	v.each( (int (*)(E15_Key *,E15_Value *,void *) )do_import_item, &p);
}


void E15_TradeLimitImp::ClearProduct(unsigned int strategy_id)
{
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;
	sl->m_data.Remove(0);
	cmd_temp->SetSql("delete from p_limit where strategy=? ");
	cmd_temp->GetParam(0)->Bind(strategy_id);
	cmd_temp->ExecuteSql();
}

void E15_TradeLimitImp::ClearInstrument(unsigned int strategy_id)
{
	E15_StrategyLimit * sl = safe_get_strategy_limit(m_strategy,strategy_id);
	if( !sl )
		return ;
	sl->m_data.Remove(1);
	cmd_temp->SetSql("delete from i_limit where strategy=? ");
	cmd_temp->GetParam(0)->Bind(strategy_id);
	cmd_temp->ExecuteSql();
}

void E15_TradeLimitImp::ImportStrategy(E15_StrategyLimit * sl,E15_Value * vt )
{
	if( !vt )
		return ;
	E15_Value * v;
	do
	{
		E15_Value * ctrl = vt->ValueS("ctrl");
		if( !ctrl )
			break;
		E15_Value * ctrl_v = ctrl->ValueS("m");
		if( ctrl_v )
		{
			v = ctrl_v->ValueS("b");
			if( v )
				sl->ctrl.main.buy = v->GetInt();
			v = ctrl_v->ValueS("s");
			if( v )
				sl->ctrl.main.sell = v->GetInt();
			v = ctrl_v->ValueS("o");
			if( v )
				sl->ctrl.main.over = v->GetInt();
		}
		ctrl_v = ctrl->ValueS("v");
		if( ctrl_v )
		{
			v = ctrl_v->ValueS("b");
			if( v )
				sl->ctrl.volume.buy = v->GetInt();
			v = ctrl_v->ValueS("s");
			if( v )
				sl->ctrl.volume.sell = v->GetInt();
			v = ctrl_v->ValueS("o");
			if( v )
				sl->ctrl.volume.over = v->GetInt();
		}
		ctrl_v = ctrl->ValueS("p");
		if( ctrl_v )
		{
			v = ctrl_v->ValueS("d");
			if( v )
				sl->ctrl.product.dominat = v->GetInt();
			v = ctrl_v->ValueS("m");
			if( v )
				sl->ctrl.product.minor = v->GetInt();
			v = ctrl_v->ValueS("n");
			if( v )
				sl->ctrl.product.normal = v->GetInt();
		}
	} while (0);

	v = vt->ValueS("name");
	if( v )
	{
		sl->m_name = v->GetBytes(0);
	}

	v = vt->ValueS("desc");
	if( v )
	{
		sl->m_desc = v->GetBytes(0);
	}


	int index;
	if( !m_db )
		return ;
	index = 0;
	cmd_temp->SetSql("replace into t_strategy values(?,?,?,?,?,?,?,?,?,?,?,?)");
	cmd_temp->GetParam(index++)->Bind(sl->id);
	cmd_temp->GetParam(index++)->Bind(sl->ctrl.main.buy);
	cmd_temp->GetParam(index++)->Bind(sl->ctrl.main.sell);
	cmd_temp->GetParam(index++)->Bind(sl->ctrl.main.over);

	cmd_temp->GetParam(index++)->Bind(sl->ctrl.volume.buy);
	cmd_temp->GetParam(index++)->Bind(sl->ctrl.volume.sell);
	cmd_temp->GetParam(index++)->Bind(sl->ctrl.volume.over);

	cmd_temp->GetParam(index++)->Bind(sl->ctrl.product.dominat);
	cmd_temp->GetParam(index++)->Bind(sl->ctrl.product.minor);
	cmd_temp->GetParam(index++)->Bind(sl->ctrl.product.normal);

	cmd_temp->GetParam(index++)->BindString(sl->m_name.c_str());
	cmd_temp->GetParam(index++)->BindString(sl->m_desc.c_str());

	cmd_temp->ExecuteSql();
	m_db->Commit();

}

int  do_import_product(E15_Key * k ,E15_Value * v ,ImportParams * p)
{
	E15_Value * vt = v;
	if( !vt )
		return 0;

	E15_TreeItem * ti;
	const char * product = vt->BytesS("id",0);
	if( !product )
		return 0;

	E15_Value * ctrl = vt->ValueS("ctrl");
	if( !ctrl )
	{
		p->sl->m_data.Remove(0,product);
		//需要删除
		p->cmd_temp->SetSql("delete from p_limit where strategy=? and id=?");
		p->cmd_temp->GetParam(0)->Bind(p->sl->id);
		p->cmd_temp->GetParam(1)->BindString(product);
		p->cmd_temp->ExecuteSql();
		return 0;
	}

	ti = p->sl->m_data.GetItem(0, product);
	if( !ti )
		return 0;
	if( !ti->user_obj )
		ti->user_obj = new E15_TradeLimitData;

	E15_TradeLimitData * pi = (E15_TradeLimitData*)ti->user_obj;

	E15_Value * vol = ctrl->ValueS("b");
	if( vol )
		pi->buy = vol->GetInt();
	vol = ctrl->ValueS("s");
	if( vol )
		pi->sell = vol->GetInt();
	vol = ctrl->ValueS("o");
	if( vol )
		pi->over = vol->GetInt();

	int index = 0;
	p->cmd_temp->SetSql("replace into p_limit values(?,?,?,?,?)");
	p->cmd_temp->GetParam(index++)->Bind(p->sl->id);
	p->cmd_temp->GetParam(index++)->BindString(product);
	p->cmd_temp->GetParam(index++)->Bind(pi->buy);
	p->cmd_temp->GetParam(index++)->Bind(pi->sell);
	p->cmd_temp->GetParam(index++)->Bind(pi->over);
	p->cmd_temp->ExecuteSql();

	return 0;
}

void E15_TradeLimitImp::ImportProduct(E15_StrategyLimit * sl,E15_Value * vt)
{
	if( !vt )
		return ;
	ImportParams p;
	p.sl = sl;
	p.m_db = m_db;
	p.cmd_temp = cmd_temp;
	vt->each( (int (*)(E15_Key *,E15_Value *,void *) )do_import_product, &p);
}

int  do_import_instrument(E15_Key * k ,E15_Value * v ,ImportParams * p)
{
	E15_Value * vt = v;
	if( !vt )
		return 0;

	E15_TreeItem * ti;
	const char * id = vt->BytesS("id",0);
	if( !id )
		return 0;

	E15_Value * ctrl = vt->ValueS("ctrl");
	if( !ctrl )
	{
		p->sl->m_data.Remove( 1, id );
		p->cmd_temp->SetSql("delete from i_limit where strategy=? and id=?");
		p->cmd_temp->GetParam(0)->Bind(p->sl->id);
		p->cmd_temp->GetParam(1)->BindString(id);
		p->cmd_temp->ExecuteSql();
		return 0;		
	}
	ti = p->sl->m_data.GetItem(1,  id );
	if( !ti )
		return 0;
	if( !ti->user_obj )
		ti->user_obj = new E15_TradeLimitData;

	E15_TradeLimitData * li = (E15_TradeLimitData*)ti->user_obj;
	E15_Value * vol = ctrl->ValueS("b");
	if( vol )
		li->buy = vol->GetInt();
	vol = ctrl->ValueS("s");
	if( vol )
		li->sell = vol->GetInt();
	vol = ctrl->ValueS("o");
	if( vol )
		li->over = vol->GetInt();

	int index = 0;
	p->cmd_temp->SetSql("replace into i_limit values(?,?,?,?,?)");
	p->cmd_temp->GetParam(index++)->Bind(p->sl->id);
	p->cmd_temp->GetParam(index++)->BindString(id);
	p->cmd_temp->GetParam(index++)->Bind(li->buy);
	p->cmd_temp->GetParam(index++)->Bind(li->sell);
	p->cmd_temp->GetParam(index++)->Bind(li->over);
	p->cmd_temp->ExecuteSql();

	return 0;
}

void E15_TradeLimitImp::ImportInstrument(E15_StrategyLimit * sl,E15_Value * vt)
{
	if( !vt )
		return ;
	ImportParams p;
	p.sl = sl;
	p.m_db = m_db;
	p.cmd_temp = cmd_temp;
	vt->each((int (*)(E15_Key *,E15_Value *,void *))do_import_instrument, &p);

}

int  do_import_item(E15_Key * k ,E15_Value * v ,ImportParams * p)
{
	unsigned long id_len = 0;
	const char * id = v->BytesS("id",&id_len );
	if( !id )
		return 0;
	E15_Value * type = v->ValueS("type");
	if( !type )
	{
		if( id_len < 3 )
		{
			do_import_product(k,v,p);
		}
		else
		{
			do_import_instrument(k,v,p);
		}
		return 0;
	}
	else
	{
		if( type->GetInt() == 2 )
		{
			do_import_instrument(k,v,p);
		}
		else
		{
			do_import_product(k,v,p);
		}
	}
	return 0;
}


extern "C"
{
	E15_Trade_Limit_API E15_TradeLimit * Create_E15_TradeLimit()
	{
		return new E15_TradeLimitImp();
	}
}

