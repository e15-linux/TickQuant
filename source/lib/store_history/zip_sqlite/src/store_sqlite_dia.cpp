#include <string.h>
#include "E15_file.h"
#include "E15_debug.h"
#include "E15_ini.h"
#include "E15_system.h"

#include "store_sqlite.h"
#include "store_sqlite_cmdtext.h"
#include "ins_map.h"

#include "sql_inf.h"

extern E15_DB_Client * (*l_db_Create)();

DiaStore_sqlite::DiaStore_sqlite(int readonly )
{
	m_market = Exchange_UNKNOWN;
	m_last_year = 0;

	m_readonly = readonly;
	m_master = 0;
	m_slave = 0;

	m_db_read = l_db_Create();
	m_max_year = 0;

	m_zip.Method("zstd");
	
	if( m_readonly )
		return ;

	m_master = new DiaStore_DB;
	m_slave = new DiaStore_DB;
	m_slave->master_slave = 1;

}

DiaStore_sqlite::~DiaStore_sqlite()
{
	int close_flag = 3;
	m_mangle.Each(0,(int (*)(E15_TreeItem * ,void * ))do_close_stmt,&close_flag);
	delete m_master;
	delete m_slave;
	delete m_db_read;
}


void do_flush_dia_k(InstrumentInfo * sql,DiaStore_sqlite * obj,E15_KlineZipApi * k,DiaTypeID * did)
{
	if( !k )
		return;

	if( !k->CheckFinish(0) )
		return ;
	
	DiaStore_DB * db = obj->write_db_change(k->info->dt->day);
	sql->cmd[db->master_slave]->Reset();

	sql->cmd[db->master_slave]->GetParam(0)->Bind( did->id );
	sql->cmd[db->master_slave]->GetParam(1)->Bind( k->info->dt->uuid);
	sql->cmd[db->master_slave]->GetParam(2)->Bind( did->parent_index);
	sql->cmd[db->master_slave]->GetParam(3)->Bind( did->type_index);

	sql->cmd[db->master_slave]->GetParam(4)->Bind( k->info->dt->day  );
	sql->cmd[db->master_slave]->GetParam(5)->Bind( k->info->dt->time );
	sql->cmd[db->master_slave]->GetParam(6)->Bind( k->info->dia_cnt );
	sql->cmd[db->master_slave]->GetParam(7)->BindBlob( k->info->zip_data->c_str(), k->info->zip_data->Length(), 0);

	sql->cmd[db->master_slave]->ExecuteSql();
}

int do_flush_dia_zip(InstrumentInfo * sql,DiaStore_sqlite * obj)
{
	do_flush_dia_k(sql,obj,sql->zip_k_hour,&sql->hour_did);
	do_flush_dia_k(sql,obj,sql->zip_k_min,&sql->min_did);
	return 0;
}

void DiaStore_sqlite::Flush(int force_all)
{
	if( !m_master )
		return ;

	if( force_all )
	{
		m_mangle.Each( 0, ( int (*)(E15_TreeItem * ,void * ) )do_flush_dia_zip, this);
	}

	m_master->Flush();
	m_slave->Flush();
}

int DiaStore_sqlite::reload_ins_map()
{
	unsigned int cur_day ;
	E15_SystemApi::GetDayTime(&cur_day, 0);

	if( (cur_day/10000) <=  m_max_year )
		return 0;

	E15_String db_name;
	unsigned int year = find_latest_dia(&db_name,m_main_dir.c_str(),GetMarketNameByCode(m_market));
	if( year == 0 )
		return 0;

	if( m_master )
	{
		m_master->m_max_year = year;
	}
	if( m_slave )
		m_slave->m_max_year = year;

	m_max_year = year;
	do_load_pro_map(db_name.c_str(),&m_product);
	do_load_ins_map(db_name.c_str(),&m_mangle,&m_product,0);
	load_dia_map(db_name.c_str());
	return 1;
}

void DiaStore_sqlite::Init( E15_Ini * ini , int market,const char * market_name )
{
	m_market = (E15_ExchangeId)market;

	ini->SetSection("sqlite.dia");
	const char * root_dir = ini->ReadString("root_path","./dia_data/");
	E15_Debug::PrintfNT(0, "DiaStore_sqlite::Init(market=%d,main_dir=%s)\n",market,root_dir );

	E15_FileApi::GetRealPathName(root_dir,&m_main_dir);

	reload_ins_map();

	if( m_master )
	{
		m_master->m_main_dir = m_main_dir.c_str();
		if( market_name )
		{
			m_master->m_market_name = market_name;
		}
		else
			m_master->m_market_name = GetMarketNameByCode(m_market);
		m_master->m_max_year = m_max_year;
	}
	if( m_slave )
	{
		m_slave->m_main_dir = m_main_dir.c_str();
		if( market_name )
		{
			m_slave->m_market_name = market_name;
		}
		else
		{
			m_slave->m_market_name = GetMarketNameByCode(m_market);
		}
		m_slave->m_max_year = m_max_year;
	}

}

void DiaStore_sqlite::Init(int market , const char * ini_file ,const char * market_name )
{
	E15_Ini ini;
	ini.Read(ini_file);
	Init(&ini,market,market_name);
}

int do_create_dia_mangle(InstrumentInfo * ti,CreateMangleParams * p )
{
	p->cmd->SetSqlFmt(l_create_dia_mangle,ti->uuid);
	p->cmd->ExecuteSql();

	return 0;
}


void DiaStore_sqlite::read_db_change(unsigned int day)
{
	if (m_last_year == ( day / 10000) )
		return; //同一年，

	m_last_year = 0;
	m_db_read->Close();

	E15_String db_name;
	db_name.Sprintf("%s/%s/dia/dia_%u.db", m_main_dir.c_str(), GetMarketNameByCode(m_market), day/10000);

	if( !E15_FileApi::Exist(db_name.c_str()) )
		return ;

	m_last_year = day / 10000;

	m_db_read->Open(db_name.c_str() );

	return ;

}

DiaStore_DB *  DiaStore_sqlite::write_db_change(unsigned int day)
{
	if( day >= m_master->m_max_year * 10000 )
	{
		m_master->ChangeDB(&m_product,&m_mangle,&m_dia,day);
		return m_master;
	}

	m_slave->ChangeDB(&m_product,&m_mangle,&m_dia,day);
	return m_slave;

}

void DiaStore_sqlite::load_dia_map(const char * db_name)
{
	//加载当前最新文件

	E15_DB_Client * db =  l_db_Create();
	db->Open(db_name );
	E15_SqlCmd * cmd = db->CreateCmd() ;

	cmd->SetSql("SELECT class,name,param,type_index FROM dia_map WHERE parent_index=0;");
	cmd->ExecuteSql();

	while ( cmd->Fetch() )
	{
		const char *data_class = cmd->GetResult(0)->GetString();
		const char *data_name = cmd->GetResult(1)->GetString();

		int data_param = cmd->GetResult(2)->GetInt();
		int data_type_index = cmd->GetResult(3)->GetInt();

		m_dia.InsertAt(data_class,data_name,data_param,data_type_index,0);
	}

	cmd->SetSql("SELECT class,name,param,parent_index,type_index FROM dia_map WHERE parent_index !=0;");
	cmd->ExecuteSql();

	while ( cmd->Fetch() )
	{
		const char *tag_class = cmd->GetResult(0)->GetString();
		const char *tag_name = cmd->GetResult(1)->GetString();
		int tag_param = cmd->GetResult(2)->GetInt();
		int tag_parent_index = cmd->GetResult(3)->GetInt();
		int tag_type_index = cmd->GetResult(4)->GetInt();

		m_dia.InsertAt(tag_class,tag_name,tag_param,tag_type_index,tag_parent_index);
	}

	delete cmd;
	delete db;

}


InstrumentInfo * DiaStore_sqlite::GetDiaSql(DiaStore_DB * db,E15_QIF_Instrument * ins,unsigned int day,InstrumentInfo * sql)
{
	int need_write = 0;
	if( !sql )
		sql = do_get_sql_obj(&m_mangle,ins->nick_id,sql);

	if( !sql->user_obj ) //新创建的对象
	{
		sql->user_obj = sql;
		sql->uuid = m_mangle.Count();
		need_write = 1;
		sql->info.id = sql->Path();
		sql->info.nick_id = sql->info.id;
		sql->info.OpenDate = ins->info->base->OpenDate;
	}
	if( !sql->cmd[db->master_slave] )
	{
		need_write = 1;

		E15_SqlCmd * cmd = db->m_db->CreateCmd() ;
		cmd->SetSqlFmt(l_create_dia_mangle,sql->uuid);
		cmd->ExecuteSql();
		//新建表后需要重新生成stmt，否则插入数据失败
		CreateMangleParams cp;
		cp.db = db->m_db;
		cp.sql = l_insert_dia_sql;
		cp.master_slave = db->master_slave;

		m_mangle.Each(0,(int (*)(E15_TreeItem * ,void * ))do_init_save_stmt,&cp);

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
			sql->product->info.magnification = ins->product->base.magnification;
			sql->product->info.price_tick = ins->product->base.price_tick;
			sql->product->info.Multiple = ins->product->base.Multiple;
			sql->product->info.type = ins->product->base.type;
			sql->product->info.rounded = ins->product->base.rounded;
			sql->product->info.close_today_flag = ins->product->base.close_today_flag;			
		}
	}
	if( !sql->product->write_db )
	{
		//写入product_map
		E15_SqlCmd * cmd = db->m_db->CreateCmd() ;
		do_save_productmap(sql->product,cmd);
		sql->product->write_db = 1;
		delete cmd;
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
	if( sql->update_product )
	{
		need_write = 1;
		sql->update_product = 0;
	}
	if( sql->info.ExpireDate < ins->info->base->ExpireDate )
	{
		sql->info.ExpireDate = ins->info->base->ExpireDate;
		need_write = 1;
	}
	if( !need_write )
		return sql;


	E15_SqlCmd * cmd = db->m_db->CreateCmd() ;

	cmd->SetSql( "REPLACE INTO ins_map2 VALUES(?,?,?,?,?,?,?,?);");
	do_save_insmap(sql,cmd);

	delete cmd;

	return sql;
}


DiaType *DiaStore_sqlite::LocalDiaDataType(DiaType * dt,DiaStore_DB * db )
{
	if( dt->alias )
		return dt->alias;
	dt->alias = m_dia.Map(dt,0);
	if( dt->alias )
		return dt->alias;

	dt->alias = m_dia.Insert(dt->class_name,dt->name,dt->param,0);
	//新增加
	//存储该类型
	if( !db )
		return dt->alias;

	CreateMangleParams cp;
	//cp.db = m_db;
	memset(&cp,0,sizeof(cp));

	cp.cmd = db->m_db->CreateCmd();
	cp.cmd->SetSql(l_save_dia_map_sql);
	do_save_dia_map(dt->alias,0,&cp);
	delete cp.cmd;

	return dt->alias;
}


int DiaStore_sqlite::SaveDominant(unsigned int day,const char * product,const char * id,const char * minor)  //保存主力合约关系
{
	DiaStore_DB * db = write_db_change(day);
	E15_SqlCmd * cmd  = db->m_db->CreateCmd();

	cmd->SetSql( l_save_dominant_sql );

	cmd->GetParam(0)->BindString(product);
	cmd->GetParam(1)->Bind(day);
	cmd->GetParam(2)->BindString(id);
	cmd->GetParam(3)->BindString(minor);

	cmd->ExecuteSql();

	delete cmd;
	return 1;
}

int DiaStore_sqlite::QueryDominant(DominantQueryParams * params)  //查询主力合约列表
{
	read_db_change(m_max_year*10000); //切换到正确的数据库

	if( !m_db_read->IsOk() )
		return -1;
	E15_SqlCmd * cmd = m_db_read->CreateCmd();

	cmd->SetSql( l_dominant_sql );

	cmd->GetParam(0)->Bind( params->range.day_min );
	cmd->GetParam(1)->Bind( params->range.day_max );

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

		params->cb_func(params->cb_data,  day, product,ins_id,minor);

    }

	delete cmd;

	return cnt;
}

void * DiaStore_sqlite::SaveTag(E15_QIF_Instrument * ins, DiaType * dt, DiaType * tt, const char * data,int len,int mode,void * store_obj)
{
	return store_obj;
}

void * DiaStore_sqlite::SaveData(E15_QIF_Instrument * ins, DiaType * dt,const char * data,int len,int mode,void * store_obj)
{
	if( m_readonly )
		return store_obj;
	DiaDataBase * base = (DiaDataBase*)data;
	if( base->_date == 0 )
		return store_obj;

	DiaStore_DB * db = write_db_change(base->_date);

	InstrumentInfo * sql = GetDiaSql(db,ins,base->_date ,(InstrumentInfo *)store_obj);

	DiaType * ldt = LocalDiaDataType(dt,db);

	DiaTypeID tid;
	tid.type_index =ldt->type_index ;
	tid.parent_index = ldt->parent_index;
	E15_KlineZipApi * k_cache = 0;
	if( dt->bar_type == BarType_MinK )
	{
		if( !sql->zip_k_min)
		{
			sql->zip_k_min = E15_StockZipHelper::CreateKlineZipApi(E15_StockZipHelper::E15_PeriodHour);
			sql->min_did.parent_index = 0;
			sql->min_did.type_index = ldt->type_index;
		}
		k_cache = sql->zip_k_min;
	}
	else if( dt->bar_type >= BarType_HourK )
	{
		if( !sql->zip_k_hour)
		{
			sql->zip_k_hour = E15_StockZipHelper::CreateKlineZipApi(E15_StockZipHelper::E15_PeriodDay);
			sql->hour_did.parent_index = 0;
			sql->hour_did.type_index = ldt->type_index;			
		}
		k_cache = sql->zip_k_hour;
	}
	if( !k_cache )
	{
		return sql;
	}
	
	if( k_cache->CheckFinish(&base->suid,ins) )
	{
		sql->cmd[db->master_slave]->Reset();

		sql->cmd[db->master_slave]->GetParam(0)->Bind( tid.id );
		sql->cmd[db->master_slave]->GetParam(1)->Bind( k_cache->info->dt->uuid);
		sql->cmd[db->master_slave]->GetParam(2)->Bind( ldt->parent_index);
		sql->cmd[db->master_slave]->GetParam(3)->Bind( ldt->type_index);

		sql->cmd[db->master_slave]->GetParam(4)->Bind( k_cache->info->dt->day  );
		sql->cmd[db->master_slave]->GetParam(5)->Bind( k_cache->info->dt->time );
		sql->cmd[db->master_slave]->GetParam(6)->Bind( k_cache->info->dia_cnt );
		sql->cmd[db->master_slave]->GetParam(7)->BindBlob( k_cache->info->zip_data->c_str(), k_cache->info->zip_data->Length(), 0);

		sql->cmd[db->master_slave]->ExecuteSql();
	}

	k_cache->OnDia(ins->nick_id,data, len, mode);
	return sql;
}

void * DiaStore_sqlite::SaveDiaZip(E15_QIF_Instrument * ins,DiaType * dt,const E15_StockDataUUID * uid,int dia_cnt,const E15_String * s,void * store_obj )
{
	if( m_readonly )
		return store_obj;
	if( uid->day == 0 )
		return store_obj;

	DiaStore_DB * db = write_db_change( uid->day);

	InstrumentInfo * sql = GetDiaSql(db,ins,uid->day ,(InstrumentInfo *)store_obj);

	DiaType * ldt = LocalDiaDataType(dt,db);

	DiaTypeID tid;
	tid.type_index =ldt->type_index ;
	tid.parent_index = ldt->parent_index;

	sql->cmd[db->master_slave]->Reset();

	sql->cmd[db->master_slave]->GetParam(0)->Bind( tid.id );
	sql->cmd[db->master_slave]->GetParam(1)->Bind( uid->uuid);
	sql->cmd[db->master_slave]->GetParam(2)->Bind( ldt->parent_index);
	sql->cmd[db->master_slave]->GetParam(3)->Bind( ldt->type_index);

	sql->cmd[db->master_slave]->GetParam(4)->Bind( uid->day  );
	sql->cmd[db->master_slave]->GetParam(5)->Bind( uid->time );
	sql->cmd[db->master_slave]->GetParam(6)->Bind( dia_cnt );
	sql->cmd[db->master_slave]->GetParam(7)->BindBlob( s->c_str(), s->Length(), 0);

	sql->cmd[db->master_slave]->ExecuteSql();

	return sql;
}

unsigned int NextYear1(unsigned int date );
const char * l_dia_backward_sql =
		"SELECT day,seq,cnt,data FROM T%u WHERE  type_id = ? and dateseq >= ? limit ?;";
//flag: 1-同时加载数据和tag, 0-单独加载数据
int DiaStore_sqlite::LoadDiaBackward(InstrumentInfo * instrument,int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
			  unsigned int date,unsigned int seq,int cnt)
{
	if(instrument->info.day_max < date  && instrument->info.ExpireDate < date )
		return -1;

	if ( instrument->info.day_min > date )
	{
		date = instrument->info.day_min;
		seq = 0;
	}

	read_db_change(date);
	if( !m_db_read->IsOk() )
		return -2; //数据库打开失败

	E15_SqlCmd * cmd = m_db_read->CreateCmd();
	E15_StockDataUUID uid ;
	uid.day = date;
	uid.seq = seq;


	int read_cnt = 0;

	DiaTypeID tid;
	tid.type_index =dt->alias->type_index ;
	tid.parent_index = 0;

	cmd->SetSqlFmt(l_dia_backward_sql, instrument->uuid);

	cmd->GetParam(0)->Bind( tid.id );
	cmd->GetParam(1)->Bind( uid.uuid );
	cmd->GetParam(2)->Bind( (unsigned int)cnt );

	cmd->ExecuteSql();

	//f(obj, ins , dt, cbdata.day,cbdata.time, cbdata.data,cbdata.len);
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	cbdata.kinfo = 0;
	cbdata.kinfo_len = 0;
	do
	{
		if( read_cnt >= cnt )
			break;

		if( !cmd->Fetch() )
			break;

		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.seq = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len) ;
		f(obj, ins , dt,0, &cbdata);
		++read_cnt;
	
	}while(1);


	delete cmd;

	if( read_cnt >= cnt )
		return cnt;

	//继续
	//切换到下月1号
	unsigned int n_day = NextYear1(date);
	int ret = LoadDiaBackward(instrument,flag, f, obj,ins,dt,n_day,0,cnt - read_cnt);
	if( ret <= 0 )
		return read_cnt;

	read_cnt += ret;

	return read_cnt;

}

unsigned int PreYear31(unsigned int date );

int DiaStore_sqlite::LoadDiaForward(InstrumentInfo * instrument,int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
			  unsigned int date,unsigned int seq,int cnt)
{
	if(instrument->info.day_min > date )
		return -1;

	if( instrument->info.day_max < date )
	{
		date = instrument->info.day_max;
		seq = -1;
	}

	read_db_change(date);
	if( !m_db_read->IsOk() )
		return -2; //数据库打开失败

	E15_StockDataUUID uid ;
	uid.day = date;
	uid.seq = seq;


	E15_SqlCmd * cmd = m_db_read->CreateCmd();

	//先查看数据量是否足够
	cmd->SetSqlFmt("SELECT count(*) FROM T%u WHERE  type_id = ? and dateseq <= ?;", instrument->uuid);

	DiaTypeID tid;
	tid.type_index =dt->alias->type_index ;
	tid.parent_index = 0;

	cmd->GetParam(0)->Bind( tid.id );
	cmd->GetParam(1)->Bind( uid.uuid );

	cmd->ExecuteSql();

	int rec_cnt = cmd->GetResult(0)->GetInt(); //本库中的记录数

	int load_cnt = 0;

	do
	{
		if( rec_cnt >= cnt )
			break;
		//先获取上一个数据库的数据//上月最后一天的日期，不用精确，可以用始终用31号
		unsigned int p_day = PreYear31(date);
		if( p_day >= date )
			break;

		delete cmd;

		int ret = LoadDiaForward(instrument,flag,f,obj,ins,dt,p_day,-1,cnt - rec_cnt);
		if( ret > 0 )
			load_cnt += ret;
		//切换回当前数据库
		read_db_change(date);

		cmd = m_db_read->CreateCmd();
	}while(0);

	
	//加载本级别的数据
	cmd->SetSqlFmt("select day,seq,cnt,data from (SELECT day,seq,cnt,data,dataseq FROM T%u WHERE  type_id = ? and dateseq <= ?  order by dateseq desc limit ?) order by dateseq asc;", instrument->uuid);


	tid.type_index =dt->alias->type_index ;
	tid.parent_index = 0;

	cmd->GetParam(0)->Bind(  tid.id );
	cmd->GetParam(1)->Bind(  uid.uuid );
	cmd->GetParam(2)->Bind( (unsigned int) cnt );

	cmd->ExecuteSql();

	//f(obj, ins , dt, cbdata.day,cbdata.time, cbdata.data,cbdata.len);
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	cbdata.kinfo = 0;
	cbdata.kinfo_len = 0;

	do
	{
		if( load_cnt >= cnt )
			break;

		if( !cmd->Fetch() )
			break;

		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.seq = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len) ;
		f(obj, ins , dt,0, &cbdata);

		++load_cnt;

	}while(1);

	delete cmd;

	return load_cnt;
}


//flag: 1-同时加载数据和tag, 0-单独加载数据
int DiaStore_sqlite::load_dia_data(int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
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


int DiaStore_sqlite::LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct) //dir > 0 ，后向，<0 前向
{
    if (!direct)
        return -1;
    return load_dia_data(1, f, obj, ins, dt, date, seq, cnt, direct);
}


int DiaStore_sqlite::LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date) //dir > 0 ，后向，<0 前向
{
	return load_dia_data(1, f, obj, ins, dt, date);
}

int DiaStore_sqlite::LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date)//dir > 0 ，后向，<0 前向
{
	return 0;
}

int DiaStore_sqlite::LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date,unsigned int seq,int cnt,int direct)//dir > 0 ，后向，<0 前向
{
	return 0;
}

int DiaStore_sqlite::LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int max_cnt)
{
	return 0;
}
//单独加载数据 dir > 0 ，后向，<0 前向
int DiaStore_sqlite::LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct)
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
		return instrument->info.day_max;

	return date;
}

int DiaStore_sqlite::load_dia_data(int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt, unsigned int date)
{
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return 0;
	date = calculate_dia_date(instrument, date);
	if (!date)
		return -1;

	read_db_change(date);
	if( !m_db_read->IsOk() )
		return -1;

	DiaType * ldt = LocalDiaDataType(dt);

	E15_StockDataUUID a;
	E15_StockDataUUID b;
	E15_String sql;


	a.day = date;
	a.seq = 0;

	b.day = date;
	b.seq = -1;


	E15_SqlCmd * cmd = m_db_read->CreateCmd();

	cmd->SetSqlFmt("SELECT day,seq,cnt,data FROM T%u WHERE type_id=? and dateseq >= ? AND dateseq <= ? ", instrument->uuid);

	DiaTypeID tid;
	tid.type_index = ldt->type_index ;
	tid.parent_index = 0;

	cmd->GetParam(0)->Bind( tid.id );
	cmd->GetParam(1)->Bind( a.uuid );
	cmd->GetParam(2)->Bind( b.uuid );

	cmd->ExecuteSql();

	//f(obj, ins , dt, cbdata.day,cbdata.time, cbdata.data,cbdata.len);

	int load_cnt = 0;
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	cbdata.kinfo = 0;
	cbdata.kinfo_len = 0;

	while( cmd->Fetch() )
	{
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.seq = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len) ;
		f(obj, ins , dt,0, &cbdata);

		load_cnt++;
    }

	delete cmd;

	return load_cnt;


}

//单独加载数据
int DiaStore_sqlite::LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date)
{
    return load_dia_data(0, f, obj, ins, dt, date);
}


int DiaStore_sqlite::LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,E15_StockDataUUID  a,E15_StockDataUUID  b,unsigned int max_cnt)
{
	if( a.uuid > b.uuid )
		return 0;

	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return 0;

	if( a.day < instrument->info.day_min )
	{
		a.day = instrument->info.day_min;
		a.seq = 0;
	}
	if( b.day > instrument->info.day_max )
	{
		b.day = instrument->info.day_max;
		b.seq = -1;
	}


	unsigned int load_cnt = 0;

	read_db_change(a.day); //切换到正确的数据库

	LocalDiaDataType(dt);
	if( !m_db_read->IsOk() )
		return -1;
	E15_SqlCmd * cmd  = 0;
			//先查看数据量是否足够
	DiaTypeID tid;
	tid.type_index = dt->alias->type_index ;
	tid.parent_index = dt->alias->parent_index;

	//f(obj, ins , dt, cbdata.day,cbdata.time, cbdata.data,cbdata.len);
	StockHistoryData cbdata;
	cbdata.zip_flag = 1;
	cbdata.kinfo = 0;
	cbdata.kinfo_len = 0;

	while ( a.uuid <= b.uuid )
    {
		read_db_change(a.day); //切换到正确的数据库

		cmd = m_db_read->CreateCmd();
		cmd->SetSqlFmt("SELECT day,seq,cnt,data FROM T%u WHERE type_id = ? AND dateseq >= ? AND dateseq <= ? ", instrument->uuid);

		cmd->GetParam(0)->Bind( tid.id );
		cmd->GetParam(1)->Bind( a.uuid );
		cmd->GetParam(2)->Bind( b.uuid );

		cmd->ExecuteSql();

		while ( cmd->Fetch() )
		{
			cbdata.uid.day = cmd->GetResult(0)->GetInt();
			cbdata.uid.seq = cmd->GetResult(1)->GetInt();
			cbdata.item_cnt = cmd->GetResult(2)->GetInt();
			cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len) ;
			f(obj, ins , dt,0, &cbdata);

			load_cnt++;
			if( max_cnt && load_cnt >= max_cnt )
				break;
		}

		delete cmd;

		if( max_cnt && load_cnt >= max_cnt )
			break;

		a.day = NextYear1(a.day);
		a.seq = 0;
    }
	return load_cnt;
}

int DiaStore_sqlite::QueryInstrument(History_OnInstrument f,void * obj) //查询合约信息
{
	CreateQueryParams p;
	p.market = m_market;
	p.obj = obj;
	p.OnInstrument = f;
	p.cnt = 0;
	m_mangle.Each( 0, ( int (*)(E15_TreeItem * ,void * ) )do_QueryInstrument, &p);
	return p.cnt;
}

int DiaStore_sqlite::QueryDiaType(DiaTypeMap * m)
{
	m->Clone(&m_dia);
	return m->CountAll();
}

int DiaStore_sqlite::QueryProduct(History_OnProduct f,void * obj)
{
	ProductCB cb;
	cb.obj = obj;
	cb.f = f;
	cb.cnt = 0;
	m_product.Each((int (*)(E15_TreeItem *,void *))do_product_qry, &cb);
	return cb.cnt;
}

InstrumentInfo * DiaStore_sqlite::FindIns(const char * id)
{
	int db_update = reload_ins_map();
	InstrumentInfo * instrument = (InstrumentInfo *)m_mangle.PeekItem(0,id);
	if( !instrument )
		return 0;
	if( !db_update )
	{
		E15_SqlCmd * cmd = m_db_read->CreateCmd() ;
		update_ins_date(instrument,cmd);
		delete cmd;
	}
	return instrument;
}

void DiaStore_sqlite::SetZipMethod(const char * method )
{
	m_zip.Method(method);
}

E15_Stock_History_API E15_DiaStore * Create_E15_DiaStore(int readonly)
{
    return new DiaStore_sqlite(readonly);
}
