#include <string.h>
#include <unistd.h>
#include <stdarg.h>

#include "E15_debug.h"

#include "E15_system.h"
#include "E15_file.h"
#include "E15_string_array.h"
#include "E15_db_client.h"

#include "trade_sql.h"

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

const char * sql_CreateMoney = R"(
	CREATE TABLE IF NOT EXISTS T_Money(
		iid integer PRIMARY KEY, 
		day integer,
		minutes integer,
		money integer
	);
)";



const char * sql_CreateStrategyMoney = R"(
	CREATE TABLE IF NOT EXISTS T_StrategyMoney(
		ins varchar(48),
		dt integer,
		strategy integer  NOT NULL,
		level integer  NOT NULL,
		day integer,
		minutes integer,
		money integer,
		unique(ins,dt,strategy,level)
	);
)";

const char * sql_table_task_content = R"(
	ins_id varchar(48),
	strategy_user bigint  NOT NULL,
	day_time bigint  NOT NULL,
	trade   bigint  NOT NULL,
	strategy integer,
	level integer,
	Direction integer,
	overweight integer,
	date integer,
	time integer,
	multiple integer,
	price_tick integer,
	magnification integer,
	task_vol integer,
	vol_multi integer,
	order_price bigint,
	stop_price bigint,
	strategy_price bigint,
	trading_day integer,
	open_vol integer,
	close_vol integer,
	open_price bigint,
	close_price bigint,
	close_date integer,
	close_time integer,
	reason integer,
	finish_time datetime,
	ver		integer,
	unique(ins_id,day_time,strategy_user,trade)
)";

const char * sql_create_task = "create table if not exists %s(%s)";


const char * sql_ctb_trade = R"(
	create table if not exists t_trade(
		ins_id varchar(48),
		strategy_user bigint  NOT NULL,
		day_time bigint  NOT NULL,
		trade   bigint  NOT NULL,
		ExchangeID varchar(16),
		open_date integer,
		TradeID varchar(32),
		bs integer,
		price integer,
		oc integer,
		volume integer,
		unique(ins_id,ExchangeID,open_date,TradeID )
	) ;
)";


const char * sql_ctb_charge = R"(
	create table if not exists t_charge(
		ins VARCHAR(48) PRIMARY KEY, 
		charge_day integer null,	 --查询日期
		LongMargin integer not null,	 --多头保证金率
		ShortMargin integer not null,	--空头保证金率
		charge blob null
	);
)";


const char * sql_insert_task =
	"insert into t_task values(?,?,?,?,? ,?,?,?,?,?  ,  ?,?,? , ?,?,?,?,? ,   ?,?,?,? ,0,0,0,0,0,? )";

const char * sql_insert_trade =
	"insert or replace into t_trade values(  ?,?,?,?, ?,?,?,?,?,?,?) ";

const char * uuid_by_trade =
	"select strategy_user,day_time,trade from t_trade where ins_id = ? and ExchangeID=? and open_date=? and TradeID=? ";

const char * sql_update_open =
	"update t_task set trading_day=?,open_vol=?,open_price=? where ins_id=? and strategy_user=? and day_time=? and trade = ?";

const char * sql_update_close =
	"update t_task set close_vol=?,close_price=?,close_date=?,close_time=?,reason=?,finish_time=datetime() where ins_id=? and strategy_user=? and day_time=? and trade = ?";

const char * sql_update_money =
	"replace into  T_Money values(?,?,?,?) ";

const char * sql_update_profit =
	"replace into  T_StrategyMoney values(?,?,?,?,?,?,?) ";



E15_TradeSql::E15_TradeSql()
{
	m_basedir.Strcpy("./");
	m_task_db = 0;
	if( !l_db_Create )
		return ;
	m_task_db = l_db_Create();

	cmd_temp = m_task_db->CreateCmd();
	cmd_history = m_task_db->CreateCmd();
	cmd_insert_task = m_task_db->CreateCmd();
	cmd_insert_trade  = m_task_db->CreateCmd();
	cmd_update_task_open  = m_task_db->CreateCmd();
	cmd_update_task_close = m_task_db->CreateCmd();
	cmd_uuid_by_trade = m_task_db->CreateCmd();

	cmd_update_profit = m_task_db->CreateCmd();
	cmd_update_money = m_task_db->CreateCmd();

	cmd_insert_task->SetSql(sql_insert_task);
	cmd_insert_trade->SetSql(sql_insert_trade );

	cmd_update_task_open->SetSql(sql_update_open);
	cmd_update_task_close->SetSql(sql_update_close);
	cmd_uuid_by_trade->SetSql(uuid_by_trade);

	cmd_update_profit->SetSql(sql_update_profit);
	cmd_update_money->SetSql(sql_update_money);

	m_trading_day = 0;

}

E15_TradeSql::~E15_TradeSql()
{
	if( ! l_db_Create )
		return ;
	BackupFinishTask();

	delete cmd_history;
	delete cmd_temp;
	delete cmd_insert_task ;

	delete cmd_insert_trade ;
	delete cmd_update_task_open ;
	delete cmd_update_task_close ;
	delete cmd_uuid_by_trade ;
	delete cmd_update_profit;
	delete cmd_update_money;
	delete m_task_db;
}

void E15_TradeSql::Init(const char * fmt,...)
{
	va_list ap;
	va_start(ap,fmt);
	m_basedir.SprintfV(fmt, ap);
	va_end(ap);

	OpenWorkingDB();
}

void  E15_TradeSql::OpenWorkingDB()
{
	if( m_task_db->IsOk() )
		return ;

	m_dir.Sprintf("%s/task/working.db",m_basedir.c_str());
	const char * dbname = m_dir.c_str();

	m_task_db->Open(dbname);
	m_task_db->SetAutoCommit(0);

	//先创建表
	cmd_temp->SetSqlFmt(sql_create_task,"t_task",sql_table_task_content);
	cmd_temp->ExecuteSql();
	cmd_temp->SetSqlFmt(sql_create_task,"t_history",sql_table_task_content);
	cmd_temp->ExecuteSql();

	cmd_temp->SetSql(sql_ctb_trade);
	cmd_temp->ExecuteSql();

	cmd_temp->SetSql(sql_ctb_charge);
	cmd_temp->ExecuteSql();

	//资金表
	cmd_temp->SetSql(sql_CreateMoney);
	cmd_temp->ExecuteSql();
	cmd_temp->SetSql(sql_CreateStrategyMoney);
	cmd_temp->ExecuteSql();


	//再更新stmt
	cmd_insert_task->ReBuildSql();
	cmd_insert_trade->ReBuildSql();
	cmd_update_task_open->ReBuildSql();
	cmd_update_task_close->ReBuildSql();
	cmd_uuid_by_trade->ReBuildSql();

	cmd_update_profit->ReBuildSql();
	cmd_update_money->ReBuildSql();

}

void  E15_TradeSql::BackupFinishTask()
{
	if( 0 == m_trading_day )
		return ;

	cmd_history->SetSql("replace into t_history select *  from t_task where t_task.open_vol = t_task.close_vol ");
	cmd_history->ExecuteSql();

	cmd_temp->SetSql("delete from t_task where open_vol = close_vol ");
	cmd_temp->ExecuteSql();

	cmd_temp->SetSql("VACUUM");
	cmd_temp->ExecuteSql();

	m_task_db->Commit();

}

void E15_TradeSql::SetTradingDay(unsigned int trading_day)
{
	if( trading_day == 0 )
		return ;

	if( m_trading_day == trading_day )
		return ;

	BackupFinishTask();
	m_trading_day = trading_day;
}


void E15_TradeSql::RecordTask(const char * instrument,unsigned int multiple,	long long    price_tick,TradeTaskRequest2  *  req,long long strategy_price ,unsigned int trading_day)
{
	if (trading_day == 0 )
	{
		if( req->uuid.date == 0 )
			trading_day = m_trading_day;
		else
			trading_day = req->uuid.date;
	}

	int p_index = 0;
	cmd_insert_task->Reset();

	cmd_insert_task->GetParam(p_index++)->BindString(instrument);
	cmd_insert_task->GetParam(p_index++)->Bind(req->uuid.strategy_user);
	cmd_insert_task->GetParam(p_index++)->Bind(req->uuid.day_time);
	cmd_insert_task->GetParam(p_index++)->Bind(req->uuid.trade);

	cmd_insert_task->GetParam(p_index++)->Bind(req->uuid.strategy);
	cmd_insert_task->GetParam(p_index++)->Bind(req->uuid.level);
	cmd_insert_task->GetParam(p_index++)->Bind(req->Direct);
	cmd_insert_task->GetParam(p_index++)->Bind(req->uuid.overweight);
	cmd_insert_task->GetParam(p_index++)->Bind(req->uuid.date);
	cmd_insert_task->GetParam(p_index++)->Bind(req->uuid.time);

	cmd_insert_task->GetParam(p_index++)->Bind( multiple);
	cmd_insert_task->GetParam(p_index++)->Bind(price_tick);
	cmd_insert_task->GetParam(p_index++)->Bind(req->magnification);

	cmd_insert_task->GetParam(p_index++)->Bind(req->volume);
	cmd_insert_task->GetParam(p_index++)->Bind(req->multi);
	cmd_insert_task->GetParam(p_index++)->Bind(req->order_price);
	cmd_insert_task->GetParam(p_index++)->Bind(req->stop_price);
	cmd_insert_task->GetParam(p_index++)->Bind(req->strategy_price);

	cmd_insert_task->GetParam(p_index++)->Bind( trading_day ) ;// req->uuid.date );m_trading_day

	if( !strategy_price )
	{
		cmd_insert_task->GetParam(p_index++)->Bind( (unsigned int) 0 );
		cmd_insert_task->GetParam(p_index++)->Bind( (unsigned int) 0);
		cmd_insert_task->GetParam(p_index++)->Bind( (long long) 0);
	}
	else
	{
		cmd_insert_task->GetParam(p_index++)->Bind( (unsigned int) 0 );
		cmd_insert_task->GetParam(p_index++)->Bind( (unsigned int) 0);
		cmd_insert_task->GetParam(p_index++)->Bind( strategy_price );
	}

	cmd_insert_task->GetParam(p_index++)->Bind( req->version) ;

	cmd_insert_task->ExecuteSql();

}

void E15_TradeSql::UpdateOpen(const char * instrument,TradeUUID2  *  uid,unsigned int trading_day,long long open_price,int open_volume)
{
	int p_index = 0;

	cmd_update_task_open->Reset();
	cmd_update_task_open->GetParam(p_index++)->Bind(trading_day);
	cmd_update_task_open->GetParam(p_index++)->Bind(open_volume);
	//cmd_update_task_open->GetParam(p_index++)->Bind(open_volume);
	cmd_update_task_open->GetParam(p_index++)->Bind(open_price);

	cmd_update_task_open->GetParam(p_index++)->BindString(instrument);

	cmd_update_task_open->GetParam(p_index++)->Bind(uid->strategy_user);
	cmd_update_task_open->GetParam(p_index++)->Bind(uid->day_time);
	cmd_update_task_open->GetParam(p_index++)->Bind(uid->trade);

	cmd_update_task_open->ExecuteSql();

}


void E15_TradeSql::UpdateClose(const char * instrument,TradeUUID2  *  uid,long long close_price,int close_volume,unsigned int date,unsigned int time,int reason  )
{
	int p_index = 0;
	cmd_update_task_close->Reset();

	cmd_update_task_close->GetParam(p_index++)->Bind(close_volume);
	cmd_update_task_close->GetParam(p_index++)->Bind(close_price);

	cmd_update_task_close->GetParam(p_index++)->Bind(date);
	cmd_update_task_close->GetParam(p_index++)->Bind(time);
	cmd_update_task_close->GetParam(p_index++)->Bind(reason);

	cmd_update_task_close->GetParam(p_index++)->BindString(instrument);

	cmd_update_task_close->GetParam(p_index++)->Bind(uid->strategy_user);
	cmd_update_task_close->GetParam(p_index++)->Bind(uid->day_time);
	cmd_update_task_close->GetParam(p_index++)->Bind(uid->trade);

	cmd_update_task_close->ExecuteSql();

}


void E15_TradeSql::RecordTrade(const char * instrument,TradeUUID2  *  uid,
		unsigned int trading_day,unsigned int nTime,const char * exchange_id,const char * trade_id,
		int dir,int open_close,long long price,int volume)
{

	int p_index = 0;

	E15_StockDataUUID eid;
	eid.day = trading_day;
	eid.time = nTime;
	cmd_insert_trade->Reset();
	cmd_insert_trade->GetParam(p_index++)->BindString(instrument);
	if( uid )
	{
		cmd_insert_trade->GetParam(p_index++)->Bind(uid->strategy_user);
		cmd_insert_trade->GetParam(p_index++)->Bind(eid.uuid);
		cmd_insert_trade->GetParam(p_index++)->Bind(uid->trade);
	}
	else
	{

		cmd_insert_trade->GetParam(p_index++)->Bind((long long)0);
		cmd_insert_trade->GetParam(p_index++)->Bind(eid.uuid);
		cmd_insert_trade->GetParam(p_index++)->Bind((long long)0);
	}

	cmd_insert_trade->GetParam(p_index++)->BindString(exchange_id);
	cmd_insert_trade->GetParam(p_index++)->Bind(trading_day );
	cmd_insert_trade->GetParam(p_index++)->BindString(trade_id);

	cmd_insert_trade->GetParam(p_index++)->Bind(dir);
	cmd_insert_trade->GetParam(p_index++)->Bind(price );

	cmd_insert_trade->GetParam(p_index++)->Bind(open_close);

	cmd_insert_trade->GetParam(p_index++)->Bind(volume);

	cmd_insert_trade->ExecuteSql();
}

int E15_TradeSql::UUID_By_TradeID(const char * instrument,TradeUUID2 * uuid,unsigned int trading_day,const char * exchange_id,const char * trade_id)
{
	int p_index = 0;

	cmd_uuid_by_trade->Reset();

	cmd_uuid_by_trade->GetParam(p_index++)->BindString(instrument);
	cmd_uuid_by_trade->GetParam(p_index++)->BindString( exchange_id);
	cmd_uuid_by_trade->GetParam(p_index++)->Bind(trading_day );
	cmd_uuid_by_trade->GetParam(p_index++)->BindString(trade_id );

	cmd_uuid_by_trade->ExecuteSql();

	if( !cmd_uuid_by_trade->Fetch() )
		return 0;

	uuid->strategy_user = cmd_uuid_by_trade->GetResult(0)->GetInt();
	uuid->day_time = cmd_uuid_by_trade->GetResult(1)->GetInt();
	uuid->trade = cmd_uuid_by_trade->GetResult(2)->GetInt();

	return 1;
}


int E15_TradeSql::LoadTask(void * obj,const char * instrument,on_task_load pf)
{
	cmd_temp->Reset();

	cmd_temp->SetSql("select ins_id,strategy_user,day_time,trade,Direction,task_vol,order_price,stop_price,strategy_price,magnification,open_vol,close_vol,open_price,close_price,trading_day,ver,close_date,close_time,multiple,price_tick from t_task where open_vol > close_vol and ins_id = ?  " );

	cmd_temp->GetParam(0)->BindString(instrument);

	return doLoadTask(obj,cmd_temp,pf);
}

int E15_TradeSql::LoadTask(void * obj,on_task_load pf)
{
	cmd_temp->Reset();

	cmd_temp->SetSql("select ins_id,strategy_user,day_time,trade,Direction,task_vol,order_price,stop_price,strategy_price,magnification,open_vol,close_vol,open_price,close_price,trading_day,ver,close_date,close_time,multiple,price_tick from t_task where open_vol > close_vol " );

	return doLoadTask(obj,cmd_temp,pf);
}


int E15_TradeSql::LoadTask(void * obj,int strategy,on_task_load pf)
{
	cmd_temp->Reset();

	cmd_temp->SetSql("select ins_id,strategy_user,day_time,trade,Direction,task_vol,order_price,stop_price,strategy_price,magnification,open_vol,close_vol,open_price,close_price,trading_day,ver,close_date,close_time,multiple,price_tick from t_task where open_vol > close_vol and strategy = ? " );

	cmd_temp->GetParam(0)->Bind(strategy);

	return doLoadTask(obj,cmd_temp,pf);
}

int E15_TradeSql::doLoadTask(void * obj,E15_SqlCmd * cmd,on_history_load pf)
{
	TradeTaskRequest2  	req;
	task_cb.req = &req;
	task_cb.obj = obj;
	int index = 0;
	int cnt = 0;

	cmd->ExecuteSql();
	while( cmd->Fetch() )
	{
		index = 0;

		task_cb.instrument = cmd->GetResult(index++)->GetString();

		req.uuid.strategy_user = cmd->GetResult(index++)->GetInt();
		req.uuid.day_time = cmd->GetResult(index++)->GetInt();
		req.uuid.trade = cmd->GetResult(index++)->GetInt();

		req.Direct = cmd->GetResult(index++)->GetInt();

		req.volume = cmd->GetResult(index++)->GetInt();
		req.order_price = cmd->GetResult(index++)->GetInt();
		req.stop_price = cmd->GetResult(index++)->GetInt();
		req.strategy_price = cmd->GetResult(index++)->GetInt();
		req.magnification = cmd->GetResult(index++)->GetInt();

		task_cb.open_volume = cmd->GetResult(index++)->GetInt();
		task_cb.close_volume = cmd->GetResult(index++)->GetInt();

		task_cb.open_price = cmd->GetResult(index++)->GetInt();
		task_cb.close_price = cmd->GetResult(index++)->GetInt();

		task_cb.trading_day = cmd->GetResult(index++)->GetInt();

		req.version = cmd->GetResult(index++)->GetInt();

        task_cb.close_date = cmd->GetResult(index++)->GetInt();
        task_cb.close_time = cmd->GetResult(index++)->GetInt();

		task_cb.multiple = cmd->GetResult(index++)->GetInt();
		task_cb.price_tick = cmd->GetResult(index++)->GetInt();

		pf(&task_cb);
		cnt++;
	};
	return cnt;
}

int E15_TradeSql::LoadHistory(void * obj,unsigned int day,on_history_load pf)
{
	int cnt = 0;
	cmd_temp->SetSql( "select ins_id,strategy_user,day_time,trade,Direction,task_vol,order_price,stop_price,strategy_price,magnification,open_vol,close_vol,open_price,close_price,trading_day,ver,close_date,close_time,multiple,price_tick from t_task where trading_day = ? and close_vol >=open_vol ");
	cmd_temp->GetParam(0)->Bind(day);
	cnt += doLoadTask(obj,cmd_temp,pf);

	cmd_history->SetSql( "select ins_id,strategy_user,day_time,trade,Direction,task_vol,order_price,stop_price,strategy_price,magnification,open_vol,close_vol,open_price,close_price,trading_day,ver,close_date,close_time,multiple,price_tick from t_history where trading_day = ? ");
	cmd_history->GetParam(0)->Bind(day);
	cnt += doLoadTask(obj,cmd_history,pf);

	return cnt;
}

int E15_TradeSql::LoadTrade(void * obj,unsigned int day,on_trade_history pf)
{

	trade_cb.obj = obj;
	if( day )
	{
		cmd_temp->SetSql( "select ins_id,day_time,bs,price,oc,volume from t_trade where open_date = ? ");
		cmd_temp->GetParam(0)->Bind(day);
	}
	else
	{
		cmd_temp->SetSql( "select ins_id,day_time,bs,price,oc,volume from t_trade ");
		cmd_temp->GetParam(0)->Bind(day);
	}

	int index = 0;
	int cnt = 0;

	E15_SqlCmd * cmd = cmd_temp;
	cmd->ExecuteSql();
	while( cmd->Fetch() )
	{
		index = 0;

		trade_cb.instrument = cmd->GetResult(index++)->GetString();
		trade_cb.daytime.uuid = cmd->GetResult(index++)->GetInt();
		trade_cb.dir = cmd->GetResult(index++)->GetInt();
		trade_cb.price = cmd->GetResult(index++)->GetInt();
		trade_cb.open_close = cmd->GetResult(index++)->GetInt();
		trade_cb.volume = cmd->GetResult(index++)->GetInt();

		pf(&trade_cb);
		cnt++;
	};
	return cnt;
}

void E15_TradeSql::Write()
{
	if( !m_task_db )
		return ;

	m_task_db->Commit();
}

/*
 		"ins VARCHAR(32) PRIMARY KEY, "
		"charge_day integer null,"	 //查询日期
		"LongMargin integer not null,"	 //多头保证金率
		"ShortMargin integer not null,"	//空头保证金率
		"charge blob null"
		");";
 */

void E15_TradeSql::UpdateCharge(const char * ins,const E15_QIF_RateParams * rate)
{
	cmd_temp->SetSql("replace into t_charge values(?,?,?,?,?)");
	int p_index = 0;
	cmd_temp->Reset();
	cmd_temp->GetParam(p_index++)->BindString(ins);
	cmd_temp->GetParam(p_index++)->Bind(rate->charge->day);
	cmd_temp->GetParam(p_index++)->Bind((long long)rate->margin->LongMarginRatio);
	cmd_temp->GetParam(p_index++)->Bind((long long)rate->margin->ShortMarginRatio);
	cmd_temp->GetParam(p_index++)->BindBlob((const char *) &rate->charge,sizeof(E15_QIF_Charge),0);

	cmd_temp->ExecuteSql();
}

void E15_TradeSql::LoadCharge(void * callback_obj,void (*f)(const char * ins,const E15_QIF_RateParams * rate,void * callback_obj),const char * ins_filter )
{
	if( ins_filter )
	{
		cmd_temp->SetSql("select ins,LongMargin,ShortMargin,charge from t_charge where ins like ? ");
		cmd_temp->GetParam(0)->BindString(ins_filter);
	}
	else
		cmd_temp->SetSql("select ins,LongMargin,ShortMargin,charge from t_charge ");

	cmd_temp->ExecuteSql();

	int index = 0;
	const char * ins;

	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	rate.margin = &margin;

	while( cmd_temp->Fetch() )
	{
		index = 0;
		ins = cmd_temp->GetResult(index++)->GetString();
		margin.LongMarginRatio = cmd_temp->GetResult(index++)->GetInt();
		margin.ShortMarginRatio = cmd_temp->GetResult(index++)->GetInt();

		do
		{
			int charge_len;
			rate.charge = ( E15_QIF_Charge *)cmd_temp->GetResult(index++)->GetBlob(charge_len);
			if( charge_len != sizeof(E15_QIF_Charge) )
				break;
			margin.day = rate.charge->day;
			f(ins,&rate,callback_obj);
		}while(0);
	};
}

void E15_TradeSql::UpdateMoney(unsigned int day,unsigned int t,long long money)
{
	int p_index = 0;

	E15_StockDataUUID eid;
	eid.day = day;
	eid.time = (t/100000);
	eid.time *= 100; //保留分钟

	cmd_update_money->Reset();
	cmd_update_money->GetParam(p_index++)->Bind(eid.uuid);
	cmd_update_money->GetParam(p_index++)->Bind(day);
	cmd_update_money->GetParam(p_index++)->Bind(eid.time );
	cmd_update_money->GetParam(p_index++)->Bind(money);

	cmd_update_money->ExecuteSql();
}

void E15_TradeSql::UpdateProfit(const char * instrument,TradeUUID2  *  uid,unsigned int action_day,unsigned int time,long long money)
{
	int p_index = 0;

	E15_StockDataUUID eid;
	eid.day = action_day;
	eid.time = (time/100000);
	eid.time *= 100; //保留分钟

	cmd_update_profit->Reset();
	cmd_update_profit->GetParam(p_index++)->BindString(instrument);
	cmd_update_profit->GetParam(p_index++)->Bind(eid.uuid);
	if( uid )
	{
		cmd_update_profit->GetParam(p_index++)->Bind(uid->strategy);
		cmd_update_profit->GetParam(p_index++)->Bind(uid->level);
	}
	else
	{
		cmd_update_profit->GetParam(p_index++)->Bind((long long)0);
		cmd_update_profit->GetParam(p_index++)->Bind(0);
	}

	cmd_update_profit->GetParam(p_index++)->Bind(action_day);
	cmd_update_profit->GetParam(p_index++)->Bind(eid.time );
	cmd_update_profit->GetParam(p_index++)->Bind(money);

	cmd_update_profit->ExecuteSql();
}

void E15_TradeSql::ClearData()
{
	cmd_history->SetSql("DELETE FROM  t_task");
	cmd_history->ExecuteSql();
	cmd_history->SetSql("DELETE FROM  t_history");
	cmd_history->ExecuteSql();
	cmd_history->SetSql("DELETE FROM  T_Money");
	cmd_history->ExecuteSql();
	cmd_history->SetSql("DELETE FROM  t_charge");
	cmd_history->ExecuteSql();
	cmd_history->SetSql("DELETE FROM  T_StrategyMoney");
	cmd_history->ExecuteSql();
	cmd_history->SetSql("DELETE FROM  t_trade");
	cmd_history->ExecuteSql();

	cmd_temp->SetSql("VACUUM");
	cmd_temp->ExecuteSql();
}


E15_Trade_Record_API E15_TradeRecord * Create_E15_TradeRecord()
{
	return new E15_TradeSql();
}


E15_Trade_Record_API void TradeUUID2Conv1(TradeUUID2 * idv2,TradeUUID * idv1)
{
	idv1->day_time = idv2->day_time;
	idv1->src = idv2->strategy;
	idv1->seq = idv2->seq;
	idv1->strategy_id = idv2->level;
}

E15_Trade_Record_API void TradeUUID1Conv2(TradeUUID * idv1,TradeUUID2 * idv2,int Direct)
{
	idv2->strategy_user = 0;
	idv2->trade = 0;
	idv2->day_time = idv1->day_time;
	idv2->strategy = idv1->src;
	idv2->seq = idv1->seq;
	idv2->level = idv1->strategy_id;
	idv2->Direct = Direct;
}


