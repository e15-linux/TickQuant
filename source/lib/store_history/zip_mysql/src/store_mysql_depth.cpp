#include <string.h>

#include "E15_debug.h"
#include "store_mysql.h"
#include "E15_system.h"
#include "sql_inf.h"

#include "ins_map.h"
#include "stock_data.h"
#include "dia_base.h"
#include "zip_store_api.h"

extern E15_DB_Client * (*l_db_Create)();

//获取下月1号的日期
unsigned int NextYear1(unsigned int date );

//获取上年1231号的日期
unsigned int PreYear31(unsigned int date );

unsigned int NextMonth1(unsigned int date );
unsigned int PreMonth31(unsigned int date );

#define DepthCache_Cnt 100

DepthStore_Mysql::DepthStore_Mysql(int readonly)
{
	m_year_month = 0;
	m_market = -1;
	m_readonly = readonly;

	m_save_dominant = 0;
	m_save_cmd = 0;

	m_db = 0;
	m_db_update = 0;
	m_commit_cnt = 0;

	m_temp_cmd = 0;
	m_backward_cmd = 0;
	m_forward_cmd = 0;
	m_range_cmd = 0;

	m_cnt_cmd = 0;
	m_period_x = 10000; //年
	db_partition = 0;
	kinfo_only = 0;

	pre_db_day = PreYear31;
	next_db_day = NextYear1;

	m_is_ok = 0;
	max_db_day = 0;

	m_mangle_by_uuid = new E15_Pool(Create_InstrumentById);
	m_block_type = E15_StoreHistoryDepthBlockType_8K;

}

DepthStore_Mysql::~DepthStore_Mysql()
{
	delete m_save_dominant;
	delete m_save_cmd;
	delete m_temp_cmd;

	delete m_backward_cmd;
	delete m_forward_cmd;
	delete m_range_cmd;


	delete m_cnt_cmd;

	do
	{
		if( !m_db )
			break;
		if( m_readonly )
			break;
		m_db->Commit();
		delete m_db;
		m_db = 0;
	}while(0);

	delete m_mangle_by_uuid;
}

int check_db(E15_SqlCmd * mysql,const char *db_name) ;

int DepthStore_Mysql::InitTickDB(E15_Ini * ini)
{
	if( !ini->SetSection("mysql.tick") )
		return 0;

	int port = 3306;
	ini->Read("port",port);
	ini->Read("db_period",m_period_x);
	if( m_period_x != 10000 )
	{
		m_period_x = 100;
		pre_db_day = PreMonth31;
		next_db_day = NextMonth1;
	}
	else
	{
		pre_db_day = PreYear31;
		next_db_day = NextYear1;
	}
	ini->Read("db_partition",db_partition);
	if( db_partition > 97 )
		db_partition = 97;

	ini->Read("kinfo_only",kinfo_only);

	const char * host = ini->ReadString("host","localhost");
	const char * user = ini->ReadString("user",0);
	const char * pwd = ini->ReadString("pwd",0);
	const char * db = ini->ReadString("db_prefix","tick");

	if( !user || ! pwd )
		return 0;

	m_db_prefix.Strcpy(db);

	m_db = l_db_Create();
	m_db->Open(host,user,pwd,port);

	m_temp_cmd = m_db->CreateCmd();
	m_backward_cmd = m_db->CreateCmd();
	m_forward_cmd = m_db->CreateCmd();
	m_range_cmd = m_db->CreateCmd();
	m_cnt_cmd = m_db->CreateCmd();

	//合约表为一个单独的库
	if( m_readonly )
		return 1;

	m_save_dominant = m_db->CreateCmd();
	m_save_cmd = m_db->CreateCmd();

	return 1;
}

int DepthStore_Mysql::check_db_change(unsigned int day )
{
	if (m_year_month == ( day / m_period_x) )
		return 0; //同一年份，
	if( !m_readonly )
	{
		m_db->Commit();
	}

	m_year_month = day / m_period_x;

	m_dbname_depth.Sprintf("%s_depth_%u",m_db_prefix.c_str(),m_year_month);

	m_is_ok = 0;

	if( m_readonly )
	{
		if( !m_db->ChangeDB(m_dbname_depth.c_str()) )
		{
			m_year_month = 0;
			return 0;
		}
	}

	if( m_readonly )
	{
		int err_cnt = 0;
		err_cnt += !m_backward_cmd->SetSql(l_tick_backward_sql);
		err_cnt += !m_forward_cmd->SetSql(l_depth_forward_sql);
		err_cnt += !m_range_cmd->SetSql(l_depth_range_sql);

		err_cnt += !m_cnt_cmd->SetSql(l_depth_cnt_sql);

		if( !err_cnt )
			m_is_ok = 1;
		else
			m_year_month = 0;
		return m_is_ok;
	}

	E15_String create_db;
	create_db.Sprintf("create database if not exists %s CHARACTER SET 'utf8' ;", m_dbname_depth.c_str() );
	check_db(m_temp_cmd,create_db.c_str() );

	if( !m_db->ChangeDB(m_dbname_depth.c_str()) )
	{
		m_year_month = 0;
		return 0;
	}
	m_db->SetAutoCommit(0);
	m_db->StartTransition();
	check_db(m_temp_cmd, "SET UNIQUE_CHECKS=0");

	check_db(m_temp_cmd, l_create_ins_map );

	if( db_partition <= 0 )
		check_db(m_temp_cmd, l_create_tick_mangle );
	else
	{
		E15_String tick_db_partion ;
		tick_db_partion.Sprintf("%s partition by linear key (iid) partitions %d;",l_create_tick_mangle,db_partition);
		check_db(m_temp_cmd, tick_db_partion.c_str() );
	}

	check_db(m_temp_cmd, l_depth_index_sql );
	check_db(m_temp_cmd, l_create_dominant );
	check_db(m_temp_cmd, l_CreateProductMap);

	int err_cnt = 0;
	err_cnt += !m_backward_cmd->SetSql(l_tick_backward_sql);
	err_cnt += !m_forward_cmd->SetSql(l_depth_forward_sql);
	err_cnt += !m_range_cmd->SetSql(l_depth_range_sql);

	err_cnt += !m_cnt_cmd->SetSql(l_depth_cnt_sql);

	err_cnt += !m_save_dominant->SetSql(l_save_dominant_sql);
	err_cnt += !m_save_cmd->SetSql(l_save_depth);

	if( err_cnt )
	{
		m_year_month = 0;
		return m_is_ok;
	}

	m_is_ok = 1;
	//数据库发生切换，保存合约映射表
	m_temp_cmd->SetSql(l_save_ins_map_sql);
	m_mangle.Each((int (*)(E15_TreeItem * obj,void * param))do_save_insmap, m_temp_cmd);

	m_temp_cmd->SetSql("replace into T_Pmap values(?,?,?,?,?,?,?,?,?)");
	m_product.Each((int (*)(E15_TreeItem * obj,void * param))do_save_productmap, m_temp_cmd);
	m_temp_cmd->Reset();

	return m_is_ok;
}

void DepthStore_Mysql::Init(E15_Ini * ini,int market,const char * market_name)
{
	m_market = market;

	InitTickDB(ini);
	load_ins_map();
}

void DepthStore_Mysql::Init(int market , const char * ini_file,const char * market_name )
{
	if( !ini_file )
		return;
	E15_Ini ini;
	ini.Read(ini_file);

	Init(&ini,market);
}

int DepthStore_Mysql::do_update_ins_map(unsigned int day)
{
	if( !m_db )
		return 0;
	//数据库按月生成
	if( day/100 <= m_db_update )
		return 0;

	E15_String  dbname;
	max_db_day = find_latest_db(m_temp_cmd,&dbname,m_db_prefix.c_str(),"depth");
	if( m_dbname_depth.Equal(dbname) )
		return 0;
	if( !m_db->ChangeDB(dbname.c_str()) )
		return 0;
	m_db_update = day / 100;
	m_dbname_depth = dbname;
	//先加载产品
	do_load_pro_map(m_temp_cmd,&m_product );
	//再加载合约
	do_load_ins_map(m_temp_cmd,&m_mangle,&m_product,m_mangle_by_uuid);

	return 1;
}

int DepthStore_Mysql::load_ins_map()
{
	//加载当前最新文件
	unsigned int day = 0;
	E15_SystemApi::GetDayTime(&day,0);
	return do_update_ins_map(day);
}

InstrumentInfo * DepthStore_Mysql::GetTickSql(E15_QIF_Instrument * ins,unsigned int day,InstrumentInfo * sql)
{
	if( !sql )
	{
		sql = do_get_sql_obj(&m_mangle,ins->nick_id,sql);//(InstrumentInfo*)m_mangle.GetItem(0,ins->nick_id,Create_InstrumentInfo);
	}
	if( !sql->user_obj ) //新创建的对象
	{
		sql->user_obj = sql;
		sql->uuid = m_mangle.Count();
		sql->info.id = sql->Path();
		sql->info.nick_id = sql->info.id;
		sql->info.OpenDate = ins->info->base->OpenDate;
		E15_Id rid;
		InstrumentById *p = (InstrumentById *)m_mangle_by_uuid->Alloc(sql->uuid,0,&rid);
		p->info = sql;
		p->ins_id = sql->Path();

	}
	if( !sql->zip_depth)
	{
		switch( m_block_type )
		{
		case E15_StoreHistoryDepthBlockType_OldMinute:
			//sql->zip_depth = E15_StockZipHelper::CreateDepthZipApi_OldMinute();
			//老的格式，不再支持写了，可以读
			break;
		case E15_StoreHistoryDepthBlockType_Minute:
			sql->zip_depth = E15_StockZipHelper::CreateDepthZipApi_Minute();
			break;
		case E15_StoreHistoryDepthBlockType_8K:
			sql->zip_depth = E15_StockZipHelper::CreateDepthZipApi_8K();
			break;
		default:
			break;
		}
		if( !sql->zip_depth)
			return sql;
	}

	if( !sql->product )
	{
		sql->product = (ProductInfo*)m_product.GetItem(0, ins->product->base.id,Create_ProductInfo);
		if( !sql->product->user_obj )
		{
			sql->product->user_obj = sql->product;
			sql->product->info.id = sql->product->Path();
			sql->product->exch_buf.Strcpy(ins->product->base.exchange);
			sql->product->name_buf.Strcpy(ins->product->base.name);
			sql->product->info.name = sql->product->name_buf.c_str();
			sql->product->info.exchange = sql->product->exch_buf.c_str();
			sql->product->info.nick_exchange = sql->product->info.exchange;

			sql->product->info.magnification = ins->info->product->magnification;
			sql->product->info.price_tick = ins->info->product->price_tick;
			sql->product->info.Multiple = ins->info->product->Multiple;
			sql->product->info.type = ins->product->base.type;

			sql->product->info.rounded = ins->product->base.rounded;
			sql->product->info.close_today_flag = ins->product->base.close_today_flag;
		}
	}
	int need_write = 0;
	if( sql->update_product )
	{
		sql->info.OpenDate = ins->info->base->OpenDate;
		sql->info.ExpireDate = ins->info->base->ExpireDate;

		need_write = 1;
		sql->update_product = 0;
	}

	if( !sql->product->write_db )
	{
		//写入product_map
		do_save_productmap(sql->product,m_temp_cmd);
		sql->product->write_db = 1;
	}

	if( sql->info.day_max < day )
	{
		need_write = 1;
		sql->info.day_max = day;
		if( sql->info.ExpireDate < day )
			sql->info.ExpireDate = day;
	}
	if( sql->info.day_min > day )
	{
		need_write = 1;
		sql->info.day_min = day;
	}
	if( sql->info.ExpireDate < ins->info->base->ExpireDate )
	{
		sql->info.ExpireDate = ins->info->base->ExpireDate;
		need_write = 1;
	}


	if( !need_write )
		return sql;

	m_temp_cmd->SetSql(l_save_ins_map_sql);
	do_save_insmap(sql,m_temp_cmd);

	return sql;
}

int DepthStore_Mysql::SaveDominant(unsigned int day,const char * product,const char * dominant,const char * minor)  //保存主力合约关系
{
	if( !product )
		return 0;

	check_db_change(day);
	if( !m_is_ok )
		return 0;

	m_save_dominant->GetParam(0)->BindString(product);
	m_save_dominant->GetParam(1)->Bind(day);
	m_save_dominant->GetParam(2)->BindString(dominant);
	m_save_dominant->GetParam(3)->BindString(minor);

	m_save_dominant->ExecuteSql();
	m_save_dominant->Reset();
	return 1;
}

int DepthStore_Mysql::QueryDominant(DominantQueryParams * params)  //查询主力合约列表
{
	load_ins_map();
	check_db_change(max_db_day);
	if( !m_is_ok )
		return 0;

	E15_SqlCmd * cmd = m_temp_cmd;
	if( params->product )
		cmd->SetSql( l_dominant_by_pid_sql );
	else
		cmd->SetSql( l_dominant_sql );
	cmd->GetParam(0)->Bind( params->range.day_min );
	cmd->GetParam(1)->Bind( params->range.day_max );
	if( params->product )
		cmd->GetParam(2)->BindString( params->product );

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year_month = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;

	const char * product = 0;
	const char * ins_id = 0;
	const char * minor = 0;
	int cnt = 0;
	unsigned int day = 0;
	while( cmd->Fetch( ) )
	{
		cnt ++;
		day = cmd->GetResult(0)->GetInt();
		product = cmd->GetResult(1)->GetString();
		ins_id = cmd->GetResult(2)->GetString();
		minor = cmd->GetResult(3)->GetString();

		params->cb_func(params->cb_data, day, product,ins_id,minor);

    }

	cmd->Reset();
	return cnt;
}


int DepthStore_Mysql::QueryProduct(History_OnProduct f,void * obj)
{
	ProductCB cb;
	cb.obj = obj;
	cb.f = f;
	cb.cnt = 0;
	m_product.Each((int (*)(E15_TreeItem *,void *))do_product_qry, &cb);
	return cb.cnt;
}

void * DepthStore_Mysql::SaveDepth(E15_QIF_Instrument * ins,const MarketDepthFull * depth,void * store_obj)
{
	if( depth->base->nActionDay == 0 )
		return store_obj;

	if( depth->base->nActionDay > max_db_day )
		max_db_day = depth->base->nActionDay;
	check_db_change(depth->base->nActionDay); //切换到正确的库（按月切换）
	if( !m_is_ok )
		return store_obj;
	InstrumentInfo * sql = GetTickSql(ins,depth->base->nActionDay,(InstrumentInfo *)store_obj);
	if( !sql->zip_depth )
		return sql;
	if( !sql->zip_depth->CheckFinish(&depth->base->suid,ins) )
	{
		sql->zip_depth->OnTick(ins->nick_id,depth);
		return sql;
	}

	if( !m_year_month )
		return sql;
	m_save_cmd->GetParam(0)->Bind(sql->uuid);
	m_save_cmd->GetParam(1)->Bind(sql->zip_depth->info->minute->uuid);
	m_save_cmd->GetParam(2)->Bind(sql->zip_depth->info->minute->day);
	m_save_cmd->GetParam(3)->Bind(sql->zip_depth->info->minute->time);
	m_save_cmd->GetParam(4)->Bind(sql->zip_depth->info->depth_cnt);
	m_save_cmd->GetParam(5)->BindBlob(sql->zip_depth->info->zip_data->c_str(),sql->zip_depth->info->zip_data->Length(),0);
	m_save_cmd->GetParam(6)->BindVarchar(sql->zip_depth->info->kinfo_data->c_str(),sql->zip_depth->info->kinfo_data->Length(),0);
	if( m_save_cmd->ExecuteSql() < 0 )
	{
		m_year_month = 0;
	}
	m_save_cmd->Reset();

	m_commit_cnt++;
	if( m_commit_cnt >= 1000 )
	{
		m_db->Commit();
		m_commit_cnt = 0;
	}
	return sql;
}

void * DepthStore_Mysql::SaveDepth(E15_QIF_Instrument * ins,E15_String *& buffer,void * store_obj)
{
	InstrumentInfo * sql = 0;
	const char * ins_id = 0;
    MarketDepthData2 * depth = 0;
    int data_len = Decode_InstrumentPreData(buffer->c_str(),buffer->Length(),&ins_id,(const char **)&depth);
	do
	{
		if( depth->base.nActionDay == 0 )
			break;
		check_db_change(depth->base.nActionDay); //切换到正确的库（按月切换）
		if( !m_is_ok )
			break;
		sql = GetTickSql(ins,depth->base.nActionDay,(InstrumentInfo *)store_obj);
		if( !sql->zip_depth )
			return sql;
		if( !sql->zip_depth->CheckFinish(&depth->base.suid,ins) )
		{
			break;
		}

		if( !m_year_month )
			break;
		m_save_cmd->GetParam(0)->Bind(sql->uuid);
		m_save_cmd->GetParam(1)->Bind(sql->zip_depth->info->minute->uuid);
		m_save_cmd->GetParam(2)->Bind(sql->zip_depth->info->minute->day);
		m_save_cmd->GetParam(3)->Bind(sql->zip_depth->info->minute->time);
		m_save_cmd->GetParam(4)->Bind(sql->zip_depth->info->depth_cnt);
		m_save_cmd->GetParam(5)->BindBlob(sql->zip_depth->info->zip_data->c_str(),sql->zip_depth->info->zip_data->Length(),0);
		m_save_cmd->GetParam(6)->BindVarchar(sql->zip_depth->info->kinfo_data->c_str(),sql->zip_depth->info->kinfo_data->Length(),0);
		if( m_save_cmd->ExecuteSql() < 0 )
		{
			m_year_month = 0;
		}
		m_save_cmd->Reset();

		m_commit_cnt++;
		if( m_commit_cnt >= 1000 )
		{
			m_db->Commit();
			m_commit_cnt = 0;
		}
	} while (0);
	
	sql->zip_depth->OnTick(buffer);
	delete buffer;
	buffer = 0;
	return sql;
}

void * DepthStore_Mysql::SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s,const E15_String * k ,void * store_obj )
{
	InstrumentInfo * sql = 0;
	do
	{
		check_db_change(uid->day); //切换到正确的库（按月切换）
		if( !m_is_ok )
			break;
		sql = GetTickSql(ins,uid->day,(InstrumentInfo *)store_obj);
		if( !m_year_month )
			break;

		m_save_cmd->GetParam(0)->Bind(sql->uuid);
		m_save_cmd->GetParam(1)->Bind(uid->uuid);
		m_save_cmd->GetParam(2)->Bind(uid->day);
		m_save_cmd->GetParam(3)->Bind(uid->time);
		m_save_cmd->GetParam(4)->Bind(tick_cnt);
		m_save_cmd->GetParam(5)->BindBlob(s->c_str(),s->Length(),0);
		m_save_cmd->GetParam(6)->BindVarchar(k->c_str(),k->Length(),0);
		if( m_save_cmd->ExecuteSql() < 0 )
		{
			m_year_month = 0;
		}
		m_save_cmd->Reset();

		m_commit_cnt++;
		if( m_commit_cnt >= 1000 )
		{
			m_db->Commit();
			m_commit_cnt = 0;
		}
	} while (0);

	return sql;
}


unsigned int DepthStore_Mysql::check_max_day(InstrumentInfo * instrument,unsigned int day)
{
	if(instrument->info.day_max >= day )
		return day;
	return 0;
}

//day,time,cnt,tick

int DepthStore_Mysql::LoadDepthBackward(InstrumentInfo * instrument,History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt)
{
	//超过了记录日期
	if( !check_max_day(instrument,date ) )
		return -1;
	if(instrument->info.day_min > date ) //避免切换数据库失败
	{
		date = instrument->info.day_min;
		time = 0;
	}
	check_db_change(date);
	if( !m_is_ok )
		return -9;
	E15_StockDataUUID uid ;
	uid.day = date;
	uid.time = time;


	E15_SqlCmd * cmd = m_backward_cmd;

	cmd->Reset();
	cmd->GetParam(0)->Bind(instrument->uuid);
	cmd->GetParam(1)->Bind(uid.uuid);
	cmd->GetParam(2)->Bind((unsigned int)cnt);

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year_month = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;

	int read_cnt = 0;
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	while( cmd->Fetch())
	{
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.time = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);
		cbdata.kinfo = cmd->GetResult(4)->GetBlob(cbdata.kinfo_len);

		read_cnt ++;
		cbdata.minute_cnt = E15_StockZipHelper::ZipDepthMinuteCnt(cbdata.data,cbdata.len);
		f(obj, ins, &cbdata);
		if( read_cnt >= cnt )
			return cnt;
	};

	cmd->Reset();
	if( read_cnt >= cnt )
		return cnt;


	unsigned int n_day = next_db_day(date);
	int ret = LoadDepthBackward(instrument,f,obj,ins,n_day,0,cnt - read_cnt);

	if( ret < 0 )
		return read_cnt;

	read_cnt += ret;

	return read_cnt;
}

inline unsigned int calculate_tick_date(InstrumentInfo * instrument, unsigned int date)
{
	if( date == 0 ) //最早一天
		return instrument->info.day_min;

	if( date == (unsigned int)-1 ) //最新一天
		date = instrument->info.day_max;
	return date;
}

int DepthStore_Mysql::LoadDepthForward(InstrumentInfo * instrument,History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt)
{
	//前向加载，需要纠正顺序问题
	//超过了记录日期
	if( instrument->info.day_min > date )
		return -3;
	if( date > instrument->info.day_max )
	{
		date = instrument->info.day_max;
		time=240000000;
	}

	E15_StockDataUUID uid ;
	uid.day = date;
	uid.seq = time;

	check_db_change(date);
	if( !m_is_ok )
		return -9;
	//先获取数量
	E15_SqlCmd * cmd = m_cnt_cmd;

	cmd->GetParam(0)->Bind(instrument->uuid );
	cmd->GetParam(1)->Bind(uid.uuid );

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year_month = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;

	cmd->Fetch();

	int rec_cnt = cmd->GetResult(0)->GetInt();

	cmd->Reset();

	int read_cnt = 0;

	do
	{
		if( rec_cnt >= cnt  )
			break;

		//先获取上一个数据库的数据//上月最后一天的日期，不用精确，可以用始终用31号
		unsigned int p_day = pre_db_day(date);
		if( p_day >= date )
			break;
		if( p_day < instrument->info.day_min )
			break;
		if( p_day > instrument->info.day_max )
			break;

		int ret = LoadDepthForward(instrument,f,obj,ins,p_day,-1,cnt - rec_cnt);
		if( ret > 0 )
			read_cnt += ret;
		//切换回当前数据库
		check_db_change(date);
	}while(0);

	if( !m_is_ok )
		return read_cnt;
	cmd = m_forward_cmd;
	cmd->Reset();

	cmd->GetParam(0)->Bind(instrument->uuid);
	cmd->GetParam(1)->Bind(uid.uuid);
	cmd->GetParam(2)->Bind((unsigned int)cnt);

	cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year_month = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	while( cmd->Fetch())
	{
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.time = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);
		cbdata.kinfo = cmd->GetResult(4)->GetBlob(cbdata.kinfo_len);
		read_cnt ++;
		cbdata.minute_cnt = E15_StockZipHelper::ZipDepthMinuteCnt(cbdata.data,cbdata.len);
		f(obj, ins, &cbdata);
		if( read_cnt >= cnt )
			return cnt;
	};
	//加载当前数据
	cmd->Reset();
	return read_cnt;
}



//指定时间点加载指定数量，可以是前向，也可以是后向 dir > 0 ，后向，<0 前向
int DepthStore_Mysql::LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt,int direct)
{
	if (!direct)
		return -1;
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return -2;

	if( direct > 0 ) //后向加载，自然查询 + 日期顺延 即可
	{
		if( date < instrument->info.day_min )
		{
			date = instrument->info.day_min;
			time = 0;
		}
		return LoadDepthBackward(instrument,f,obj,ins,date,time,cnt);
	}
	//当前库不足时，先加载历史库
	if( date > instrument->info.day_max )
	{
		date = instrument->info.day_max;
		time = 240000000;
	}
	return LoadDepthForward(instrument,f,obj,ins,date,time,cnt);
}

InstrumentInfo * DepthStore_Mysql::FindIns(const char * id)
{
	int db_update = load_ins_map();
	InstrumentInfo * instrument = (InstrumentInfo *)m_mangle.PeekItem(0,id);
	if( !instrument )
		return 0;
	if( !db_update )
		update_ins_date(instrument,m_temp_cmd);

	return instrument;
}

//加载指定日期的全部数据
int DepthStore_Mysql::LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date)
{
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return 0;
	if( !check_max_day(instrument,date ) )
		return -1;
	date = calculate_tick_date(instrument, date);
	if( date > instrument->info.day_max )
		return -1;

	check_db_change(date);
	if( !m_is_ok )
		return -9;
	E15_StockDataUUID a;
	E15_StockDataUUID b;

	a.day = date;
	a.seq = 0;

	b.day = date;
	b.seq = -1;

	E15_SqlCmd * cmd = m_range_cmd;
	cmd->Reset();
	cmd->GetParam(0)->Bind( instrument->uuid );
	cmd->GetParam(1)->Bind( a.uuid );
	cmd->GetParam(2)->Bind(  b.uuid );

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year_month = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;

	int load_cnt = 0;
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	while( cmd->Fetch( ) )
	{
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.time = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);
		cbdata.kinfo = cmd->GetResult(4)->GetBlob(cbdata.kinfo_len);
		load_cnt ++;
		cbdata.minute_cnt = E15_StockZipHelper::ZipDepthMinuteCnt(cbdata.data,cbdata.len);
		f(obj, ins, &cbdata);
    }
	cmd->Reset();
	return load_cnt;
}

int DepthStore_Mysql::LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,E15_StockDataUUID  a,E15_StockDataUUID  b,unsigned int max_cnt )
{
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return -1;

	if( a.day < instrument->info.day_min )
	{
		a.day = instrument->info.day_min;
		a.time = 0;
	}

	do
	{
		if( instrument->info.day_max >= b.day )
			break;
		b.day = instrument->info.day_max;
		b.time = 240000000;
	}while(0);

	check_db_change(a.day);
	if( !m_is_ok )
		return -9;
	E15_SqlCmd * cmd = m_range_cmd;
	cmd->Reset();

	cmd->GetParam(0)->Bind( instrument->uuid );
	cmd->GetParam(1)->Bind( a.uuid );
	cmd->GetParam(2)->Bind( b.uuid );

	int cmd_ret = cmd->ExecuteSql();
	if( cmd_ret < 0 )
	{
		m_year_month = 0;
		return -999;
	}

	if( cmd_ret == 0 )
	{
		E15_Debug::Printf(0, "LoadDepthHistory %s [%u:%09u]-->[%u:%09u] cmd_ret = 0\n",ins->nick_id,a.day,a.time,b.day,b.time);
		return 0;
	}
	unsigned int load_cnt = 0;

	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	while( cmd->Fetch( ) )
	{
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.time = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);
		cbdata.kinfo = cmd->GetResult(4)->GetBlob(cbdata.kinfo_len);
		load_cnt ++;
		cbdata.minute_cnt = E15_StockZipHelper::ZipDepthMinuteCnt(cbdata.data,cbdata.len);
		f(obj, ins, &cbdata);

		a.uuid = cbdata.uid.uuid;

		if( max_cnt && load_cnt >= max_cnt )
			break;
    }

	cmd->Reset();
	if( load_cnt == 0 )
	{
		//E15_Debug::Printf(0, "LoadDepthHistory %s [%u:%09u]-->[%u:%09u] load_cnt = 0\n",id,a.day,a.time,b.day,b.time);
		return 0;
	}

	if( load_cnt < 0 )
		return load_cnt;

	if( max_cnt && load_cnt >= max_cnt )
		return load_cnt;

	a.day = next_db_day(a.day);
	a.time = 0;

	if( a.uuid < b.uuid )
	{

		int cnt = LoadDepth(f, obj,ins,a,b ,max_cnt ? max_cnt - load_cnt : 0);
		if( cnt > 0 )
			load_cnt += cnt;
	}

	return load_cnt;
}

int DepthStore_Mysql::LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins_list[],int ins_cnt,E15_StockDataUUID  begin,E15_StockDataUUID  end)
{
	return 0;
}

//int (*f)(E15_QIF_Instrument * ins,void * obj)
struct load_latest_depth_param
{
	void * cb_obj;
	History_OnDepth cb_func;
	E15_DepthStore * store;
	int load_cnt;
};


int do_load_latest_depth(E15_QIF_Instrument * ins,load_latest_depth_param * p)
{
	if( p->store->LoadDepth(p->cb_func,p->cb_obj,ins,-1,-1,1,-1)  > 0 )
		p->load_cnt++;
	return 0;
}

int DepthStore_Mysql::LoadDepth(History_OnDepth f,void * obj,E15_InstrumentCache * ins_map,E15_StockDataUUID  *dt )
{
	if( dt )
	{
		check_db_change(dt->day);
		if( !m_is_ok )
			return -9;
		E15_SqlCmd * cmd = m_temp_cmd;
		cmd->SetSql( "SELECT iid,tick FROM depth WHERE datetime = ? ");
		cmd->GetParam(0)->Bind( dt->uuid );

		int cmd_ret = cmd->ExecuteSql();

		if( cmd_ret < 0 )
		{
			m_year_month = 0;
			return -999;
		}
		if( cmd_ret == 0 )
			return 0;


		int load_cnt = 0;
		InstrumentById * pid;

		unsigned int iid = 0;
		
		StockHistoryData cbdata;
		cbdata.item_cnt = 1;
		cbdata.kinfo = 0;
		cbdata.kinfo_len = 0;
		cbdata.zip_flag = 0;
		E15_QIF_Instrument * ins;
		while( cmd->Fetch( ) )
		{

			iid = cmd->GetResult(0)->GetInt();
			pid = (InstrumentById * )m_mangle_by_uuid->Peek(iid);
			if( !pid )
				continue;
			ins = ins_map->PeekInstrument(pid->info->info.id);
			if( !ins )
				continue;

			load_cnt++;
			cbdata.data = cmd->GetResult(1)->GetBlob(cbdata.len);
			cbdata.uid.uuid = ((MarketDepthData2*)cbdata.data)->base.uuid;
			cbdata.minute_cnt = E15_StockZipHelper::ZipDepthMinuteCnt(cbdata.data,cbdata.len);
			f(obj, ins, &cbdata );
		}
		cmd->Reset();
		return load_cnt;
	}

	//获取最新的数据
	load_latest_depth_param cb;
	cb.cb_func = f;
	cb.cb_obj = obj;
	cb.store = this;
	cb.load_cnt = 0;
	ins_map->Each((int (*)(E15_QIF_Instrument *,void *))do_load_latest_depth,&cb);
	return cb.load_cnt;
}

struct flush_depth_zip_param
{
	E15_SqlCmd * cmd;
	int kinfo_only;
};

int do_flush_depth_zip(InstrumentInfo * sql, flush_depth_zip_param * p )
{
	if( !sql->zip_depth )
		return 0;
	if( !sql->zip_depth->CheckFinish( 0) )
		return 0;

	int cnt = 0;
	if( !p->kinfo_only )
		cnt = sql->zip_depth->info->depth_cnt;

	p->cmd->GetParam(0)->Bind(sql->uuid);
	p->cmd->GetParam(1)->Bind(sql->zip_depth->info->minute->uuid);
	p->cmd->GetParam(2)->Bind(sql->zip_depth->info->minute->day);
	p->cmd->GetParam(3)->Bind(sql->zip_depth->info->minute->time);
	p->cmd->GetParam(4)->Bind(cnt);
	p->cmd->GetParam(5)->BindBlob(sql->zip_depth->info->zip_data->c_str(),sql->zip_depth->info->zip_data->Length(),0);
	p->cmd->GetParam(6)->BindVarchar(sql->zip_depth->info->kinfo_data->c_str(),sql->zip_depth->info->kinfo_data->Length(),0);
	p->cmd->ExecuteSql();
	p->cmd->Reset();

	return 0;
}

void DepthStore_Mysql::Flush(int force_all)
{
	if( !m_db )
		return;

	m_db->Ping();

	if( m_readonly )
		return ;

	if( force_all )
	{
		//需要把所有缓存刷新
		flush_depth_zip_param pp;
		pp.cmd = m_save_cmd;
		pp.kinfo_only = kinfo_only;
		m_mangle.Each((int (*)(E15_TreeItem * obj,void * param))do_flush_depth_zip, &pp);
	}

	m_db->Commit();
	m_commit_cnt = 0;
}

void DepthStore_Mysql::KeepAlive()
{
	if( !m_db )
		return;
	m_db->Ping();
}

int DepthStore_Mysql::QueryInstrument(History_OnInstrument f,void * obj) //查询合约信息
{
	CreateQueryParams p;
	p.market = m_market;
	p.obj = obj;
	p.OnInstrument = f;
	p.cnt = 0;
	m_mangle.Each(  ( int (*)(E15_TreeItem * ,void * ) )do_QueryInstrument, &p);
	return p.cnt;
}

void DepthStore_Mysql::SetZipMethod(const char * method )
{
}

void DepthStore_Mysql::SetDepthBlockType(E15_StoreHistoryDepthBlockType t )
{
	m_block_type = t;
}

E15_Stock_History_API E15_DepthStore * Create_E15_DepthStore(int readonly)
{
	return new DepthStore_Mysql(readonly);
}


void DepthStore_Mysql::UpdateDominant(unsigned int day_begin)
{

}