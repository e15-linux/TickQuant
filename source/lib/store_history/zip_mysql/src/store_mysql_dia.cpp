#include <string.h>
#include <stdlib.h>

#include "E15_debug.h"
#include "E15_system.h"

#include "store_mysql.h"
#include "sql_inf.h"
#include "ins_map.h"

extern E15_DB_Client * (*l_db_Create)();


DiaStore_Mysql::DiaStore_Mysql(int readonly)
{
	m_market = -1;
	m_year = 0;
	m_db_max = 0;
	m_readonly = readonly;

	m_save_current = new DiaStore_SaveCmd;
	m_save_old = new DiaStore_SaveCmd;
	m_save = m_save_current;

	m_read = new DiaStore_ReadCmd;

	m_db_data = 0;

	m_temp_cmd = 0;
	m_commit_cnt = 0;
	m_zip.Method("zstd");

}

DiaStore_Mysql::~DiaStore_Mysql()
{
	delete m_save_current;
	delete m_save_old;

	delete m_temp_cmd;

	delete m_read;


	if( m_db_data )
	{
		m_db_data->Commit();
		delete m_db_data;
	}

}


void DiaStore_Mysql::read_db_change(unsigned int day )
{
	//每年一个库
	do
	{
		if( m_read->m_year != ( day / 10000 ) )
			break;
		if( m_read->m_year != m_year )
			break;

		return ;
	}while(0);

	if( m_read->m_year == day / 10000 )
	{
		m_db_data->ChangeDB(m_read->m_db_name.c_str()) ;
		return ;
	}

	m_read->m_year = day / 10000;
	m_read->m_db_name.Sprintf("%s_dia_%u",m_db_prefix.c_str(),m_read->m_year);
	m_read->m_is_ok = 0;

	m_year = m_read->m_year;
	//读取用的stmt cmd

	int err_cnt = 0;
	err_cnt += !m_db_data->ChangeDB(m_read->m_db_name.c_str()) ;
	err_cnt += !m_read->m_dia_range->SetSql(l_dia_range_sql) ;
	err_cnt += !m_read->m_backward_dia->SetSql(l_dia_backward_sql);
	err_cnt += !m_read->m_forward_dia->SetSql(l_dia_forward_sql);

	err_cnt += !m_read->m_cnt_dia->SetSql(l_dia_cnt_sql);
	if( err_cnt  == 0 )
		m_read->m_is_ok = 1;
	return ;
}

DiaStore_SaveCmd * DiaStore_Mysql::write_db_change(unsigned int day )
{
	//每年一个库
	if( day >= m_db_max * 10000 )
	{
		m_year = m_save_current->ChangeDB(m_year,m_db_prefix.c_str(), m_db_data, m_temp_cmd,day,0);

		if( m_year > m_db_max )
		{
			//新的库
			//把map信息记录到新的库表
			m_temp_cmd->SetSql(l_save_dia_map_sql);
			m_dia.Each((int (*)(DiaType * ,DiaType *,void * ))do_save_dia_map, m_temp_cmd);

			m_temp_cmd->SetSql("replace into T_Pmap values(?,?,?,?,?,?,?,?,?)");
			m_product.Each((int (*)(E15_TreeItem * obj,void * param))do_save_productmap, m_temp_cmd);

			m_temp_cmd->SetSql(l_save_ins_map_sql);
			m_mangle.Each((int (*)(E15_TreeItem * obj,void * param))do_save_insmap, m_temp_cmd);

			m_db_max = m_year;
		}
		return m_save_current;
	}

	m_year = m_save_old->ChangeDB(m_year,m_db_prefix.c_str(), m_db_data, m_temp_cmd,day,0);
	return m_save_old;

}


int DiaStore_Mysql::InitDiaDB(E15_Ini * ini)
{
	if( !ini->SetSection("mysql.dia") )
		return 0;

	int port = 3306;
	ini->Read("port",port);
	const char * host = ini->ReadString("host","localhost");
	const char * user = ini->ReadString("user",0);
	const char * pwd = ini->ReadString("pwd",0);
	const char * db = ini->ReadString("db_prefix","");

	m_db_prefix.Strcpy(db);

	if( !user || ! pwd )
		return 0;


	m_db_data = (( E15_DB_Client * (*)() )l_db_Create)();
	m_db_data->Open(host,user,pwd,port);

	m_temp_cmd = m_db_data->CreateCmd();

	m_read->Init(m_db_data);

	if( !m_readonly )
	{
		m_save_current->Init(m_db_data);
	}
	return 1;
}


void DiaStore_Mysql::Init(E15_Ini * ini,int market,const char * market_name )
{
	m_market = market;

	if( !InitDiaDB(ini) )
		return ;

	//找到最新的库
	reload_db_data();
}

int DiaStore_Mysql::reload_db_data()
{
	unsigned int cur_day;
	E15_SystemApi::GetDayTime(&cur_day, 0);
	if( (cur_day / 10000 ) <= m_db_max )
		return 0;
	unsigned int db_max;
	E15_String dbname;
	db_max = find_latest_db(m_temp_cmd,&dbname,m_db_prefix.c_str(),"dia");
	if( db_max <= m_db_max)
		return 0;

	if( !m_db_data->ChangeDB(dbname.c_str()) )
		return 0;

	m_db_max = db_max;
	m_dbname_dia = dbname;
	load_dia_map();
	do_load_pro_map(m_temp_cmd,&m_product );
	do_load_ins_map(m_temp_cmd,&m_mangle,&m_product);
	return 1;
}

void DiaStore_Mysql::Init(int market , const char * ini_file ,const char * market_name)
{
	if( !ini_file )
		return;

	E15_Ini ini;
	ini.Read(ini_file);
	Init(&ini,market);

}


void DiaStore_Mysql::load_dia_map()
{
	//加载当前最新文件
	if( !m_db_data )
		return ;

	E15_SqlCmd * cmd = m_temp_cmd;

	cmd->SetSql("SELECT class,name,param,type_index FROM dia_map WHERE parent_index= 0 order by type_index;");

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year = 0;
		return;
	}
	if( cmd_ret == 0 )
		return ;

	while ( cmd->Fetch() )
	{
		const char *data_class = cmd->GetResult(0)->GetString();
		const char *data_name = cmd->GetResult(1)->GetString();
		int data_param = cmd->GetResult(2)->GetInt();
		int data_type_index = cmd->GetResult(3)->GetInt();

		m_dia.InsertAt(data_class,data_name,data_param,data_type_index,0);
	}

	cmd->Reset();
}


InstrumentInfo * DiaStore_Mysql::GetDiaSql(E15_QIF_Instrument * ins,unsigned int day,void * store_obj)
{
	int need_write = 0;
	InstrumentInfo * sql = (InstrumentInfo *)store_obj;
	if( !sql )
		sql = do_get_sql_obj(&m_mangle,ins->nick_id,sql);//(InstrumentInfo*)m_mangle.GetItem(0,ins->nick_id,Create_InstrumentInfo);

	if( !sql->user_obj ) //新创建的对象
	{
		sql->user_obj = sql;
		sql->uuid = m_mangle.Count();
		need_write = 1;
		sql->info.id = sql->Path();
		sql->info.nick_id = sql->info.id;
		sql->info.OpenDate = ins->info->base->OpenDate;
	}

	if( !sql->product )
	{
		sql->product = (ProductInfo*)m_product.GetItem(0, ins->product->id,Create_ProductInfo);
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

	if( sql->update_product )
	{
		sql->info.OpenDate = ins->info->base->OpenDate;
		sql->info.ExpireDate = ins->info->base->ExpireDate;

		m_temp_cmd->SetSql(l_save_ins_map_sql);
		do_save_insmap(sql,m_temp_cmd);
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

	if( m_readonly )
		return sql;

	m_temp_cmd->SetSql(l_save_ins_map_sql);
	do_save_insmap(sql,m_temp_cmd);

	return sql;
}



DiaType *DiaStore_Mysql::LocalDiaDataType(DiaType * dt)
{
	if( dt->alias )
		return dt->alias;
	dt->alias = m_dia.Map(dt,0);
	if( dt->alias )
		return dt->alias;

	dt->alias = m_dia.Insert(dt->class_name,dt->name,dt->param,0);
	//新增加

	if( m_readonly )
		return dt->alias;

	//存储该类型
	unsigned int year;
	m_temp_cmd->SetSql(l_save_dia_map_sql);
	E15_String db_name;
	for( year = m_year;year <= m_db_max; year++)
	{
		if( m_year != year )
		{
			db_name.Sprintf("%s_dia_%u",m_db_prefix.c_str(),year );
			m_db_data->ChangeDB(db_name.c_str() );
		}
		do_save_dia_map(dt->alias,0,m_temp_cmd);
	}

	m_db_data->ChangeDB(m_save->m_dbname_dia.c_str() );

	return dt->alias;
}


int DiaStore_Mysql::SaveDominant(unsigned int day,const char * product,const char * id,const char * minor)  //保存主力合约关系
{
	if( !product )
		return 1;
	m_save = write_db_change(day);
	if( !m_save->m_is_ok )
		return -9;

	m_save->m_save_dominant->GetParam(0)->BindString(product);
	m_save->m_save_dominant->GetParam(1)->Bind(day);
	m_save->m_save_dominant->GetParam(2)->BindString(id);
	m_save->m_save_dominant->GetParam(3)->BindString(minor);

	m_save->m_save_dominant->ExecuteSql();

	m_save->m_save_dominant->Reset();
	return 1;
}

int DiaStore_Mysql::QueryDominant(DominantQueryParams * params)  //查询主力合约列表
{
	read_db_change(m_db_max);
	if( !m_read->m_is_ok )
		return -9;

	E15_SqlCmd * cmd = m_temp_cmd;
	cmd->SetSql( l_dominant_sql );

	cmd->GetParam(0)->Bind( params->range.day_min );
	cmd->GetParam(1)->Bind( params->range.day_max );

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;

	unsigned int day = 0;
	const char * product = 0;
	const char * ins_id = 0;
	const char * minor = 0;
	int cnt = 0;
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

int DiaStore_Mysql::QueryProduct(History_OnProduct f,void * obj)
{
	ProductCB cb;
	cb.obj = obj;
	cb.f = f;
	cb.cnt = 0;
	m_product.Each((int (*)(E15_TreeItem *,void *))do_product_qry, &cb);
	return cb.cnt;
}


void * DiaStore_Mysql::SaveData(E15_QIF_Instrument * ins,DiaType * dt,const char * data,int len,int mode,void * store_obj ) 
{
	if( m_readonly )
		return store_obj;
	DiaDataBase * base = (DiaDataBase*)data;
	if( base->_date == 0 )
		return store_obj;
	if( base->_date < 19000000 )
	{
		//日期有问题
		return store_obj;
	}
	m_save = write_db_change(base->_date);
	if( !m_save->m_is_ok )
		return store_obj;

	InstrumentInfo * sql = GetDiaSql(ins,base->_date,store_obj);

	DiaType * ldt = LocalDiaDataType(dt);

	E15_KlineZipApi * k_cache = 0;
	if( dt->bar_type == BarType_MinK )
	{
		if( !sql->zip_k_min)
		{
			sql->zip_k_min = E15_StockZipHelper::CreateKlineZipApi(E15_StockZipHelper::E15_PeriodHour);
			sql->min_did.iid = sql->uuid;
			sql->min_did.parent_index = 0;
			sql->min_did.index = ldt->type_index;
		}
		k_cache = sql->zip_k_min;
	}
	else if( dt->bar_type >= BarType_HourK )
	{
		if( !sql->zip_k_hour)
		{
			sql->zip_k_hour = E15_StockZipHelper::CreateKlineZipApi(E15_StockZipHelper::E15_PeriodDay);
			sql->hour_did.iid = sql->uuid;
			sql->hour_did.parent_index = 0;
			sql->hour_did.index = ldt->type_index;
		}
		k_cache = sql->zip_k_hour;
	}

	if( !k_cache )
		return sql;

	if( k_cache->CheckFinish(&base->suid,ins))
	{
		if( m_year )
		{
			dia_id dia;
			dia.iid = sql->uuid;
			dia.parent_index = 0;
			dia.index = ldt->type_index;

			int offset = 0;
			m_save->m_save_cmd->GetParam(0+offset)->Bind(dia.uuid);
			m_save->m_save_cmd->GetParam(1+offset)->Bind(sql->uuid);
			m_save->m_save_cmd->GetParam(2+offset)->Bind(base->uuid);
			m_save->m_save_cmd->GetParam(3+offset)->Bind( 0);
			m_save->m_save_cmd->GetParam(4+offset)->Bind( ldt->type_index);

			m_save->m_save_cmd->GetParam(5+offset)->Bind( base->suid.day);
			m_save->m_save_cmd->GetParam(6+offset)->Bind( base->suid.seq);

			m_save->m_save_cmd->GetParam(7+offset)->BindBlob(k_cache->info->zip_data->c_str(),k_cache->info->zip_data->Length(), 0 );
			m_save->m_save_cmd->GetParam(8+offset)->Bind( k_cache->info->dia_cnt);

			if( m_save->m_save_cmd->ExecuteSql() < 0 )
				m_year = 0;
			m_save->m_save_cmd->Reset();

			m_commit_cnt++;
			if( m_commit_cnt >= 1000 )
			{
				m_db_data->Commit();
				m_commit_cnt = 0;
			}			
		}		
	}

	k_cache->OnDia(ins->nick_id,data, len, mode);

	return sql;
}

void * DiaStore_Mysql::SaveDiaZip(E15_QIF_Instrument * ins,DiaType * dt,const E15_StockDataUUID * uid,int dia_cnt,const E15_String * s,void * store_obj )
{
	if( dia_cnt < 1 )
		return store_obj;
	if( m_readonly )
		return store_obj;
	if( uid->day == 0 )
		return store_obj;
	if( uid->day < 19000000 )
	{
		//日期有问题
		return store_obj;
	}
	m_save = write_db_change(uid->day);
	if( !m_save->m_is_ok )
		return store_obj;

	InstrumentInfo * sql = GetDiaSql(ins,uid->day,store_obj);

	DiaType * ldt = LocalDiaDataType(dt);

	if( m_year )
	{
		dia_id dia;
		dia.iid = sql->uuid;
		dia.parent_index = 0;
		dia.index = ldt->type_index;

		int offset = 0;
		m_save->m_save_cmd->GetParam(0+offset)->Bind(dia.uuid);
		m_save->m_save_cmd->GetParam(1+offset)->Bind(sql->uuid);
		m_save->m_save_cmd->GetParam(2+offset)->Bind(uid->uuid);
		m_save->m_save_cmd->GetParam(3+offset)->Bind( 0);
		m_save->m_save_cmd->GetParam(4+offset)->Bind( ldt->type_index);

		m_save->m_save_cmd->GetParam(5+offset)->Bind( uid->day);
		m_save->m_save_cmd->GetParam(6+offset)->Bind( uid->seq);

		m_save->m_save_cmd->GetParam(7+offset)->BindBlob(s->c_str(),s->Length(), 0 );
		m_save->m_save_cmd->GetParam(8+offset)->Bind( dia_cnt);

		if( m_save->m_save_cmd->ExecuteSql() < 0 )
			m_year = 0;
		m_save->m_save_cmd->Reset();
		m_commit_cnt++;
		if( m_commit_cnt >= 1000 )
		{
			m_db_data->Commit();
			m_commit_cnt = 0;
		}			
	}	
	return sql;
}

void * DiaStore_Mysql::SaveTag(E15_QIF_Instrument * ins, DiaType * dt, DiaType * tt, const char * data,int len,int mode,void * store_obj)
{
	return store_obj;
}


int DiaStore_Mysql::check_max_day(InstrumentInfo * instrument,unsigned int day)
{
	if(instrument->info.day_max >= day )
		return 1;
	return 0;
}

//获取下年1月1号的日期
unsigned int NextYear1(unsigned int date );
//获取上年1231号的日期
unsigned int PreYear31(unsigned int date );

//flag: 1-同时加载数据和tag, 0-单独加载数据
int DiaStore_Mysql::LoadDiaBackward(InstrumentInfo * instrument,int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt)
{
	if( !check_max_day(instrument,date) )
		return -1;

	if ( instrument->info.day_min > date )
	{
		date = instrument->info.day_min;
		seq = 0;
	}

	read_db_change(date);
	if( !m_read->m_is_ok )
		return -9;
	E15_StockDataUUID uid ;
	uid.day = date;
	uid.seq = seq;

	E15_SqlCmd * cmd = m_read->m_backward_dia;

	int read_cnt = 0;

	dia_id dia;
	dia.iid = instrument->uuid;
	dia.parent_index = 0;
	dia.index = dt->alias->type_index;

	cmd->GetParam(0)->Bind(dia.uuid);
	cmd->GetParam(1)->Bind(uid.uuid);
	cmd->GetParam(2)->Bind( (unsigned int)cnt);

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	cbdata.kinfo = 0;
	cbdata.kinfo_len = 0;
	do
	{
		if( !cmd->Fetch())
			break;

		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.seq = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);
		
		++read_cnt;
		f(obj, ins, dt, 0, &cbdata);

	}while(1);

	cmd->Reset();
	if( read_cnt >= cnt )
		return cnt;


	unsigned int n_day = NextYear1(date);
	if( n_day > instrument->info.day_max  )
		return read_cnt;

	int ret = LoadDiaBackward(instrument,flag,f,obj,ins,dt,n_day,0,cnt - read_cnt);

	if( ret <= 0 )
		return read_cnt;

	read_cnt += ret;

	return read_cnt;

}


int DiaStore_Mysql::LoadDiaForward(InstrumentInfo * instrument,int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
			  unsigned int date,unsigned int seq,int cnt)
{
	if(instrument->info.day_min > date )
		return -1;
	check_max_day(instrument,date);

	do
	{
		if( instrument->info.day_max >= date )
			break;
		date = instrument->info.day_max;
		seq = -1;
	}while(0);


	E15_StockDataUUID uid ;
	uid.day = date;
	uid.seq = seq;

	read_db_change(date);
	if( !m_read->m_is_ok )
		return -9;
	E15_SqlCmd * cmd = m_read->m_cnt_dia;

	cmd->Reset();


//	E15_Debug::Log(0,"## [%s %u:%u ] LoadDiaForward (%s:%s:%ld) get cnt  ... \n",id,uid.day,uid.seq,dt->class_name,dt->name,dt->param);

	dia_id dia;
	dia.iid = instrument->uuid;
	dia.parent_index = 0;
	dia.index = dt->alias->type_index;

	cmd->GetParam(0)->Bind(dia.uuid );
	cmd->GetParam(1)->Bind(uid.uuid );
	cmd->GetParam(2)->Bind( (unsigned int )cnt  );

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;

	cmd->Fetch();

	int rec_cnt = cmd->GetResult(0)->GetInt();

//	E15_Debug::Log(0,"## [%s %u:%u ] LoadDiaForward(%s:%s:%ld) get cnt  ok. \n",id,uid.day,uid.seq,dt->class_name,dt->name,dt->param);

	cmd->Reset();
	int read_cnt = 0;

	do
	{
		if( rec_cnt >= cnt  )
			break;

		//先获取上一个数据库的数据//上月最后一天的日期，不用精确，可以用始终用31号
		unsigned int p_day = PreYear31(date);
		if( p_day >= date )
			break;
		if( p_day < instrument->info.day_min )
			break;
		if( p_day > instrument->info.day_max )
			break;
		int ret = LoadDiaForward(instrument,flag,f,obj,ins,dt,p_day,-1,cnt - rec_cnt);
		if( ret > 0 )
			read_cnt += ret;
		//切换回当前数据库
		read_db_change(date);
	}while(0);

	if( !m_read->m_is_ok )
		return read_cnt;
	cmd = m_read->m_forward_dia;
	//先查看数据量是否足够
	//加载本级别的数据
	dia.iid = instrument->uuid;
	dia.parent_index = 0;
	dia.index = dt->alias->type_index;

//	E15_Debug::Log(0,"##[%s %u:%u ] LoadDiaForward (%s:%s:%ld) get data  ... \n",id,uid.day,uid.seq,dt->class_name,dt->name,dt->param);

	cmd->GetParam(0)->Bind(dia.uuid);
	cmd->GetParam(1)->Bind(uid.uuid);
	cmd->GetParam(2)->Bind((unsigned int) cnt);

	cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	cbdata.kinfo = 0;
	cbdata.kinfo_len = 0;
	do
	{
		if( !cmd->Fetch())
			break;
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.seq = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);

		++read_cnt;
		f(obj, ins, dt, 0, &cbdata);

	}while(1);

	cmd->Reset();
//	E15_Debug::Log(0,"##[%s %u:%u ] LoadDiaForward(%s:%s:%ld) get data ok . \n",id,uid.day,uid.seq,dt->class_name,dt->name,dt->param);

	return read_cnt;

}



//flag: 1-同时加载数据和tag, 0-单独加载数据
int DiaStore_Mysql::load_dia_data(int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
                                unsigned int date,unsigned int seq,int cnt,int direct)
{
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return -1;

	LocalDiaDataType(dt);

	if( direct > 0 )
		return LoadDiaBackward(instrument,flag,f,obj,ins,dt,date,seq,cnt);
	return LoadDiaForward(instrument,flag,f,obj,ins,dt,date,seq,cnt);
}

//把数据和tag组合成一个包 dir > 0 ，后向，<0 前向
int DiaStore_Mysql::LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument *  ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct)
{
    if (!direct)
        return -1;
    return load_dia_data(1, f, obj, ins, dt, date, seq, cnt, direct);
}

int DiaStore_Mysql::LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date)
{
	return load_dia_data(1, f, obj, ins, dt, date);
}

//单独加载数据 dir > 0 ，后向，<0 前向
int DiaStore_Mysql::LoadData(History_OnDia f,void * obj,E15_QIF_Instrument *  ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct)
{
    if (!direct)
        return -1;
    return load_dia_data(0, f, obj, ins, dt, date, seq, cnt, direct);
}


inline unsigned int calculate_dia_date(InstrumentInfo * instrument, unsigned int date)
{
	if( date == 0 ) //最早一天
		return instrument->info.day_min;

	if( date == (unsigned int )-1 ) //最新一天
	{
		return instrument->info.day_max;
	}
	return date;
}

int DiaStore_Mysql::load_dia_data(int flag, History_OnDia f,void * obj,E15_QIF_Instrument *  ins,DiaType * dt, unsigned int date)
{
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return 0;
	check_max_day(instrument,date);

	date = calculate_dia_date(instrument, date);
	if (!date)
		return -1;

	DiaType * ldt = LocalDiaDataType(dt);

	E15_StockDataUUID a;
	E15_StockDataUUID b;

	a.day = date;
	a.seq = 0;

	b.day = date;
	b.seq = -1;

	read_db_change(a.day);
	if( !m_read->m_is_ok )
		return -9;
	E15_SqlCmd * cmd = m_read->m_dia_range;

	dia_id dia;
	dia.iid = instrument->uuid;
	dia.parent_index = 0;
	dia.index = ldt->alias->type_index;

	cmd->GetParam(0)->Bind( dia.uuid );
	cmd->GetParam(1)->Bind(  a.uuid );
	cmd->GetParam(2)->Bind(  b.uuid );

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;

	int load_cnt = 0;
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	cbdata.kinfo = 0;
	cbdata.kinfo_len = 0;
	while(cmd->Fetch())
	{
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.seq = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);

		f(obj, ins, dt, 0, &cbdata);
		load_cnt++;

    }

	cmd->Reset();
	return load_cnt;

}


//单独加载数据
int DiaStore_Mysql::LoadData(History_OnDia f,void * obj,E15_QIF_Instrument *  ins,DiaType * dt,unsigned int date)
{
    return load_dia_data(0, f, obj, ins, dt, date);
}


int DiaStore_Mysql::LoadData(History_OnDia f,void * obj,E15_QIF_Instrument *  ins,DiaType * dt,E15_StockDataUUID  a,E15_StockDataUUID  b,unsigned int max_cnt)
{
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return 0;

	check_max_day(instrument,b.day);

	LocalDiaDataType(dt);

	if( a.day < instrument->info.day_min )
	{
		a.day = instrument->info.day_min;
		a.seq = 0;
	}
	do
	{
		if( instrument->info.day_max >= b.day )
			break;
		b.day = instrument->info.day_max;
		b.time = 240000000;
	}while(0);

	read_db_change(a.day);
	if( !m_read->m_is_ok )
		return -9;
	E15_SqlCmd * cmd = m_read->m_dia_range;

	unsigned int load_cnt = 0;


	if( a.uuid > b.uuid )
		return 0;

	dia_id dia;
	dia.iid = instrument->uuid;
	dia.parent_index = dt->alias->parent_index;
	dia.index = dt->alias->type_index;

	cmd->GetParam(0)->Bind( dia.uuid );
	cmd->GetParam(1)->Bind( a.uuid );
	cmd->GetParam(2)->Bind( b.uuid );

	int cmd_ret = cmd->ExecuteSql();

	if( cmd_ret < 0 )
	{
		m_year = 0;
		return -999;
	}
	if( cmd_ret == 0 )
		return 0;

	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	cbdata.kinfo = 0;
	cbdata.kinfo_len = 0;
	while ( cmd->Fetch() )
	{
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.seq = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);

		f(obj, ins, dt, dt, &cbdata);
		load_cnt++;
		if( max_cnt && load_cnt >= max_cnt )
			break;
	}
	cmd->Reset();
	if( max_cnt && load_cnt >= max_cnt )
		return load_cnt ;

	a.seq = 0;
	a.day = NextYear1(a.day);

	if( a.uuid > b.uuid )
		return load_cnt;

	int ret = LoadData(f, obj,ins,dt, a, b , max_cnt ? max_cnt - load_cnt : 0);
	if( ret > 0 )
		load_cnt += ret;
	return load_cnt;
}

int DiaStore_Mysql::LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date)//dir > 0 ，后向，<0 前向
{
	return 0;
}

int DiaStore_Mysql::LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date,unsigned int seq,int cnt,int direct)//dir > 0 ，后向，<0 前向
{
	return 0;
}

//加载指定范围内的指定tag
int DiaStore_Mysql::LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int max_cnt)
{
	return 0;
}


struct flush_dia_zip_param
{
	E15_Zip * zip;
	E15_SqlCmd * cmd;
};

int do_flush_dia_zip(InstrumentInfo * sql, flush_dia_zip_param * p )
{
	int offset = 0;
	do
	{
		if( !sql->zip_k_hour )
			break;
		if( !sql->zip_k_hour->CheckFinish( 0 ) )
			break;
	
		p->cmd->GetParam(0+offset)->Bind( sql->hour_did.uuid ) ;
		p->cmd->GetParam(1+offset)->Bind( sql->uuid );
		p->cmd->GetParam(2+offset)->Bind( sql->zip_k_hour->info->dt->uuid);
		p->cmd->GetParam(3+offset)->Bind( sql->hour_did.parent_index);
		p->cmd->GetParam(4+offset)->Bind( sql->hour_did.index);

		p->cmd->GetParam(5+offset)->Bind( sql->zip_k_hour->info->dt->day );
		p->cmd->GetParam(6+offset)->Bind( sql->zip_k_hour->info->dt->seq );

		p->cmd->GetParam(7+offset)->BindBlob( sql->zip_k_hour->info->zip_data->c_str(),sql->zip_k_hour->info->zip_data->Length(), 0 );
		p->cmd->GetParam(8+offset)->Bind( sql->zip_k_hour->info->dia_cnt);

		p->cmd->ExecuteSql();
		p->cmd->Reset();
	} while (0);
	
	do
	{
		if( !sql->zip_k_min )
			break;
		if( !sql->zip_k_min->CheckFinish( 0 ) )
			break;
	
		p->cmd->GetParam(0+offset)->Bind( sql->min_did.uuid ) ;
		p->cmd->GetParam(1+offset)->Bind( sql->uuid );
		p->cmd->GetParam(2+offset)->Bind( sql->zip_k_min->info->dt->uuid);
		p->cmd->GetParam(3+offset)->Bind( sql->min_did.parent_index);
		p->cmd->GetParam(4+offset)->Bind( sql->min_did.index);

		p->cmd->GetParam(5+offset)->Bind( sql->zip_k_min->info->dt->day );
		p->cmd->GetParam(6+offset)->Bind( sql->zip_k_min->info->dt->seq );

		p->cmd->GetParam(7+offset)->BindBlob( sql->zip_k_min->info->zip_data->c_str(),sql->zip_k_min->info->zip_data->Length(), 0 );
		p->cmd->GetParam(8+offset)->Bind( sql->zip_k_min->info->dia_cnt);

		p->cmd->ExecuteSql();
		p->cmd->Reset();
	} while (0);

	return 0;
}

void DiaStore_Mysql::Flush(int force_all)
{
	if( !m_db_data )
		return;
	m_db_data->Ping();

	if( !m_save )
		return ;

	if( m_save != m_save_current )
	{
		m_db_data->ChangeDB(m_save_current->m_dbname_dia.c_str() ) ;
	}
	else
	{
		m_db_data->ChangeDB(m_save_old->m_dbname_dia.c_str() ) ;
	}

	m_db_data->ChangeDB(m_save->m_dbname_dia.c_str() ) ;

	if( force_all )
	{
		flush_dia_zip_param pp;
		pp.zip = &m_zip;

		if( m_save != m_save_current )
		{
			pp.cmd = m_save_current->m_save_cmd;
		}
		else
		{
			pp.cmd = m_save_old->m_save_cmd;
		}

		m_mangle.Each((int (*)(E15_TreeItem * obj,void * param))do_flush_dia_zip, &pp);

		m_db_data->ChangeDB(m_save->m_dbname_dia.c_str() ) ;

	}

	m_db_data->Commit();
}

void DiaStore_Mysql::KeepAlive()
{
	if( !m_db_data )
		return;
	m_db_data->Ping();
}


int DiaStore_Mysql::QueryInstrument(History_OnInstrument f,void * obj) //查询合约信息
{
	CreateQueryParams p;
	p.market = m_market;
	p.obj = obj;
	p.OnInstrument = f;
	p.cnt = 0;
	m_mangle.Each(  ( int (*)(E15_TreeItem * ,void * ) )do_QueryInstrument, &p);
	return p.cnt;
}

int DiaStore_Mysql::QueryDiaType(DiaTypeMap * m)
{
	m->Clone(&m_dia);
	return m->CountAll();
}

InstrumentInfo * DiaStore_Mysql::FindIns(const char * id)
{
	int db_update = reload_db_data();
	InstrumentInfo * instrument = (InstrumentInfo *)m_mangle.PeekItem(0,id);
	if( !instrument )
		return 0;
	if( !db_update )
		update_ins_date(instrument,m_temp_cmd);

	return instrument;
}

void DiaStore_Mysql::SetZipMethod(const char * method )
{
	m_zip.Method(method);
}

E15_Stock_History_API E15_DiaStore * Create_E15_DiaStoreZip(int readonly)
{
    return new DiaStore_Mysql(readonly);
}


