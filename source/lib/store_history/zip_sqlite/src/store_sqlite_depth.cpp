#include <string.h>
#include "E15_file.h"
#include "E15_debug.h"

#include "E15_ini.h"
#include "E15_system.h"
#include "store_sqlite.h"

#include "E15_db_client.h"
#include "ins_map.h"
#include "store_sqlite_cmdtext.h"
#include "sql_inf.h"

extern E15_DB_Client * (*l_db_Create)();
//获取下月1号的日期
unsigned int NextYear1(unsigned int date );

//获取上年1231号的日期
unsigned int PreYear31(unsigned int date );

unsigned int NextMonth1(unsigned int date );
unsigned int PreMonth31(unsigned int date );

DepthStore_sqlite::DepthStore_sqlite(int readonly )
{
	m_market = Exchange_UNKNOWN;
	m_last_month = 0;
	m_readonly = readonly;

	m_db_write = 0;
	m_db_read = new DepthStore_DB;
	day_range.day_min = -1;
	day_range.day_max = 0;

	commit_cnt = 0;
	m_block_type = E15_StoreHistoryDepthBlockType_8K ;

	m_period_x = 10000;
	pre_db_day = PreYear31;
	next_db_day = NextYear1;

	if( m_readonly )
		return;

	m_db_write = new DepthStore_DB;
}

DepthStore_sqlite::~DepthStore_sqlite()
{
	if( m_db_write )
	{
		int close_flag = 1;
		m_mangle.Each(0,(int (*)(E15_TreeItem * ,void * ))do_close_stmt,&close_flag);
		delete m_db_write;
	}

	delete m_db_read;
}

void DepthStore_sqlite::Init( E15_Ini * ini , int market ,const char * market_name)
{
	m_market = (E15_ExchangeId)market;

	ini->SetSection("sqlite.tick");
	const char * root_dir = ini->ReadString("root_path","./history");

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

	E15_FileApi::GetRealPathName(root_dir,&m_main_dir);

	if( market_name )
		m_db_read->m_market_name = market_name;
	else
		m_db_read->m_market_name = GetMarketNameByCode(m_market);
	m_db_read->m_main_dir = m_main_dir.c_str();

	m_db_read->m_period_x = m_period_x;
	m_db_read->pre_db_day = pre_db_day;
	m_db_read->next_db_day = next_db_day;

	if( m_db_write )
	{
		m_db_write->m_market_name = GetMarketNameByCode(m_market);
		m_db_write->m_main_dir = m_main_dir.c_str();

		m_db_write->m_period_x = m_period_x;
		m_db_write->pre_db_day = pre_db_day;
		m_db_write->next_db_day = next_db_day;
	}

	load_ins_map();
}

void DepthStore_sqlite::Init(int market , const char * ini_file ,const char * market_name )
{
	E15_Ini ini;
	ini.Read(ini_file);
	Init(&ini,market,market_name);
}

int DepthStore_sqlite::load_ins_map()
{
	int ret = reload_ins_map();
	if( m_db_write )
		m_db_write->m_max_db = m_db_read->m_max_db;

	return ret;
}

int DepthStore_sqlite::reload_ins_map()
{
	//加载当前最新文件
	unsigned int cur_day;
	E15_SystemApi::GetDayTime(&cur_day, 0);
	if( (cur_day / 10000 ) <= m_db_read->m_max_db )
		return 0;
	E15_String db_name;
	unsigned int year = find_latest_depth(&db_name,m_main_dir.c_str(),m_db_read->m_market_name);
	if( year == 0 )
		return 0 ;

	if( year <= m_db_read->m_max_db )
		return 0;

	m_db_read->m_max_db = year;

	do_load_pro_map(db_name.c_str(),&m_product);
	do_load_ins_map(db_name.c_str(),&m_mangle,&m_product,&day_range);

	return 1;
}

// int do_update_dominant(InstrumentInfo * sql,E15_Zip * zip)
// {
// 	return 0;
// }

typedef struct DominantCallbackInfo
{
	E15_DepthStore * store;

	E15_Zip * zip;
	E15_InstrumentCache * cache;
	unsigned int day;
	MarketDepthFull depth;
	MarketDepthMinuteInfo minute;
	E15_String buffer;
}DominantCallbackInfo;


int update_domain_on_depth(DominantCallbackInfo * p,E15_QIF_Instrument * ins,const StockHistoryData * data)
{
	//解压后获取最后一个tick
	p->buffer.Reset();
	if( !E15_StockZipHelper::UnzipDepthLast(p->zip,&p->depth,data->data,data->len,&p->buffer) )
		return 0;
	
	p->minute.minute = ins->product->Minute(p->depth.base->nTime);
	ins->SetDepth(&p->depth);
	return 0;
}

int do_load_ins_close_price(InstrumentInfo * ins,DominantCallbackInfo * p)
{
//	E15_Debug::PrintfNT(0,"%2s [%u:%u] %s\n",obj->info.id,obj->day_min,obj->day_max,obj->info.name);
	if( ins->info.day_min > p->day )
		return 0;
	if( ins->info.day_max < p->day )
		return 0;

	E15_QIF_Instrument *pi = p->cache->CheckInstrument(&ins->info,&ins->product->info);
	if( !pi )
		return 0;

	p->store->LoadDepth((History_OnDepth)update_domain_on_depth,p,pi,p->day,145500000,1,-1); //向前找,15:15:01：000即收盘价

	return 0;
}

int do_write_dominant(E15_QIF_Product * p,DominantCallbackInfo * cb)//,void * callback_obj
{
	const char * m = "";
	const char * s = "";
	if( p->dominant.dominant ) 
		m = p->dominant.dominant->nick_id;
	if( p->dominant.minor ) 
		s= p->dominant.minor->nick_id;
	cb->store->SaveDominant(cb->day,p->id,m,s);
	return 0;
}

void DepthStore_sqlite::UpdateDominant(unsigned int day_begin)
{
	//当主力信息缺失，则更正对应信息
	//先查看是否有主力信息，没有则更新
//	m_product.Each( 0, ( int (*)(E15_TreeItem * ,void * ) )do_update_dominant, 0);
	E15_Zip zip;
	DominantCallbackInfo cb;
	cb.depth.minute = &cb.minute;

	cb.store = this;
	cb.zip = &zip;
	zip.Method(2);
	cb.cache = Create_E15_InstrumentCache();

	cb.day = day_begin;
	if( cb.day < day_range.day_min )
		cb.day = day_range.day_min;

	DepthStore_DB * w_db_bak = m_db_write;
	DepthStore_DB * w_db = 0;
	if( !m_db_write )
	{
		w_db = new DepthStore_DB;
		m_db_write = w_db;

		m_db_write->m_market_name = GetMarketNameByCode(m_market);
		m_db_write->m_main_dir = m_main_dir.c_str();

		m_db_write->m_period_x = m_period_x;
		m_db_write->pre_db_day = pre_db_day;
		m_db_write->next_db_day = next_db_day;
		m_db_write->m_max_db = m_db_read->m_max_db;
	}
	while( cb.day <= day_range.day_max )
	{
		m_mangle.Each( 0, ( int (*)(E15_TreeItem * ,void * ) )do_load_ins_close_price, &cb);
		//计算主力
		//更新主力数据库
		cb.cache->UpdateDominant();
		//更新主力表
		cb.cache->Each( (int (*)(E15_QIF_Product * ,void *))do_write_dominant,&cb);
		cb.day = E15_SystemApi::NextDate(cb.day);
	}
	delete cb.cache;
	delete w_db;
	m_db_write = w_db_bak;
}

InstrumentInfo * DepthStore_sqlite::WriteGetTickSql(E15_QIF_Instrument * ins,unsigned int day,InstrumentInfo * sql)
{
	if( !sql )
		sql = do_get_sql_obj(&m_mangle,ins->nick_id,sql);
	int need_write = 0;
	if( !sql->user_obj ) //新创建的对象
	{
		sql->user_obj = sql;
		sql->uuid = m_mangle.Count();
		need_write = 1;
		sql->info.id = sql->Path();
		sql->info.nick_id = sql->info.id;
		sql->info.OpenDate = ins->info->base->OpenDate;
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

	if( !sql->cmd[0] )
	{
		//首先需要创建表
		E15_SqlCmd * cmd = m_db_write->m_db->CreateCmd();

		cmd->SetSqlFmt(l_create_tick_mangle,sql->uuid);
		cmd->ExecuteSql();

		delete cmd;

		CreateMangleParams cp;
		memset(&cp,0,sizeof(cp));
		cp.db = m_db_write->m_db;
		cp.sql = l_save_depth;
		cp.master_slave = 0;
		//m_mangle.Each(0,(int (*)(E15_TreeItem * ,void * ))do_init_save_stmt,&cp);
		do_init_save_stmt(sql,&cp);

		need_write = 1;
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
		E15_SqlCmd * cmd = m_db_write->m_db->CreateCmd() ;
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

	E15_SqlCmd * cmd = m_db_write->m_db->CreateCmd() ;
	cmd->SetSql( l_save_ins_map );

	do_save_insmap(sql,cmd);

	delete cmd;

	return sql;
}

int do_flush_depth_zip(InstrumentInfo * sql,E15_Zip * zip)
{
	if( !sql->zip_depth)
		return 0;

	if( !sql->zip_depth->CheckFinish((E15_StockDataUUID *)0) )
		return 0;

	sql->cmd[0]->Reset();
	sql->cmd[0]->GetParam(0)->Bind( sql->zip_depth->info->minute->uuid );
	sql->cmd[0]->GetParam(1)->Bind( sql->zip_depth->info->minute->day );
	sql->cmd[0]->GetParam(2)->Bind( sql->zip_depth->info->minute->time );
	sql->cmd[0]->GetParam(3)->Bind( sql->zip_depth->info->depth_cnt );
	sql->cmd[0]->GetParam(4)->BindBlob( sql->zip_depth->info->zip_data->c_str(), sql->zip_depth->info->zip_data->Length());
	sql->cmd[0]->GetParam(5)->BindVarchar( sql->zip_depth->info->kinfo_data->c_str(), sql->zip_depth->info->kinfo_data->Length() );

	sql->cmd[0]->ExecuteSql();

	return 0;
}

void DepthStore_sqlite::Flush( int force_all )
{
	if( !m_db_write )
		return;

	if( force_all )
	{
		m_mangle.Each( 0, ( int (*)(E15_TreeItem * ,void * ) )do_flush_depth_zip, 0);
	}
	m_db_write->m_db->Commit();
}


int DepthStore_sqlite::SaveDominant(unsigned int day,const char * product,const char * id,const char * minor)  //保存主力合约关系
{
	if( !m_db_write )
		return -1;
	if( !m_db_write->ChangeWriteDB(&m_product,&m_mangle, day_range.day_max) )
		return -2;

	E15_SqlCmd * cmd  = m_db_write->m_db->CreateCmd();

	cmd->SetSql( l_save_dominant_sql );

	cmd->GetParam(0)->BindString(product);
	cmd->GetParam(1)->Bind(day);
	cmd->GetParam(2)->BindString(id);
	cmd->GetParam(3)->BindString(minor);

	cmd->ExecuteSql();

	delete cmd;
	return 1;
}

int DepthStore_sqlite::QueryDominant(DominantQueryParams * params)  //查询主力合约列表
{
	if( !m_db_read->ChangeReadDB(day_range.day_max) )
		return -2;

	E15_SqlCmd * cmd = m_db_read->m_db->CreateCmd() ;

	if( params->product )
		cmd->SetSql( l_dominant_by_pid_sql );
	else
		cmd->SetSql( l_dominant_sql );
	cmd->GetParam(0)->Bind( params->range.day_min );
	cmd->GetParam(1)->Bind( params->range.day_max );
	if( params->product )
		cmd->GetParam(2)->BindString( params->product );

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

	delete cmd;

	return cnt;
}


void * DepthStore_sqlite::SaveDepth(E15_QIF_Instrument * ins, const MarketDepthFull * depth,void * store_obj)
{
	if( !m_db_write )
		return store_obj;
	if( !m_db_write->ChangeWriteDB(&m_product,&m_mangle, depth->base->nActionDay) )
		return store_obj;

	InstrumentInfo * sql = WriteGetTickSql(ins,depth->base->nActionDay,(InstrumentInfo *)store_obj);
	if( !sql->zip_depth )
		return sql;

	if( depth->base->nActionDay > day_range.day_max )
		day_range.day_max = depth->base->nActionDay;
		
	if( !sql->zip_depth->CheckFinish(&depth->base->suid,ins) )
	{
		sql->zip_depth->OnTick(ins->nick_id,depth);
		return sql;
	}

	sql->cmd[0]->Reset();
	sql->cmd[0]->GetParam(0)->Bind( sql->zip_depth->info->minute->uuid );
	sql->cmd[0]->GetParam(1)->Bind( sql->zip_depth->info->minute->day );
	sql->cmd[0]->GetParam(2)->Bind( sql->zip_depth->info->minute->time );
	sql->cmd[0]->GetParam(3)->Bind( sql->zip_depth->info->depth_cnt );
	sql->cmd[0]->GetParam(4)->BindBlob(sql->zip_depth->info->zip_data->c_str(), sql->zip_depth->info->zip_data->Length());
	sql->cmd[0]->GetParam(5)->BindBlob(sql->zip_depth->info->kinfo_data->c_str(), sql->zip_depth->info->kinfo_data->Length());

	sql->cmd[0]->ExecuteSql();

	sql->zip_depth->OnTick(ins->nick_id,depth);

	commit_cnt++;
	//if(commit_cnt > 1000 )
	{
		m_db_write->m_db->Commit();
		commit_cnt = 0;
	}

	return sql;
}

void * DepthStore_sqlite::SaveDepth(E15_QIF_Instrument * ins,E15_String *& buffer,void * store_obj)
{
	const char * ins_id = 0;
    MarketDepthData2 * depth = 0;
    int data_len = Decode_InstrumentPreData(buffer->c_str(),buffer->Length(),&ins_id,(const char **)&depth);	
	do
	{
		if( !m_db_write )
			break;
		if( !m_db_write->ChangeWriteDB(&m_product,&m_mangle, depth->base.nActionDay) )
			break;

		InstrumentInfo * sql = WriteGetTickSql(ins,depth->base.nActionDay,(InstrumentInfo *)store_obj);
		if( !sql->zip_depth )
			return sql;		
		if( sql->zip_depth->CheckFinish(&depth->base.suid,ins) )
		{
			sql->cmd[0]->Reset();
			sql->cmd[0]->GetParam(0)->Bind( sql->zip_depth->info->minute->uuid );
			sql->cmd[0]->GetParam(1)->Bind( sql->zip_depth->info->minute->day );
			sql->cmd[0]->GetParam(2)->Bind( sql->zip_depth->info->minute->time );
			sql->cmd[0]->GetParam(3)->Bind( sql->zip_depth->info->depth_cnt );
			sql->cmd[0]->GetParam(4)->BindBlob(sql->zip_depth->info->zip_data->c_str(), sql->zip_depth->info->zip_data->Length());
			sql->cmd[0]->GetParam(5)->BindBlob(sql->zip_depth->info->kinfo_data->c_str(), sql->zip_depth->info->kinfo_data->Length());

			sql->cmd[0]->ExecuteSql();
			commit_cnt++;
			if(commit_cnt > 1000 )
			{
				m_db_write->m_db->Commit();
				commit_cnt = 0;
			}			
		}

		sql->zip_depth->OnTick(buffer);

	} while (0);

	delete buffer;
	buffer = 0;
	return store_obj;
}

void * DepthStore_sqlite::SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s ,const E15_String * k ,void * store_obj)
{
	//主要是数据库迁移用的
	do
	{
		if( !m_db_write )
			break;
		if( !m_db_write->ChangeWriteDB(&m_product,&m_mangle,uid->day) )
			break;

		InstrumentInfo * sql = WriteGetTickSql(ins,uid->day,(InstrumentInfo *)store_obj);

		sql->cmd[0]->Reset();
		sql->cmd[0]->GetParam(0)->Bind( uid->uuid );
		sql->cmd[0]->GetParam(1)->Bind( uid->day );
		sql->cmd[0]->GetParam(2)->Bind( uid->time );
		sql->cmd[0]->GetParam(3)->Bind( tick_cnt );
		sql->cmd[0]->GetParam(4)->BindBlob(s->c_str(), s->Length());
		sql->cmd[0]->GetParam(5)->BindBlob(k->c_str(), k->Length());

		sql->cmd[0]->ExecuteSql();
		commit_cnt++;
		if(commit_cnt > 1000 )
		{
			m_db_write->m_db->Commit();
			commit_cnt = 0;
		}
	}while(0);
	return store_obj;
}


int DepthStore_sqlite::LoadDepthBackward(InstrumentInfo * instrument,History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt)
{
	//超过了记录日期
	if(instrument->info.day_max < date)
		return -1;
	if(instrument->info.day_min > date ) //避免切换数据库失败
	{
		date = instrument->info.day_min;
		time = 0;
	}

	if( !m_db_read->ChangeReadDB(date) )
		return -2;

	E15_StockDataUUID uid ;
	uid.day = date;
	uid.time = time;

	E15_SqlCmd * cmd = m_db_read->m_db->CreateCmd() ;

	int read_cnt = 0;

	cmd->SetSqlFmt("SELECT day,time,cnt,tick,kinfo FROM T%u WHERE datetime >= ? limit ?;", instrument->uuid);

	cmd->GetParam(0)->Bind(uid.uuid );
	cmd->GetParam(1)->Bind( cnt );

	cmd->ExecuteSql();
	StockHistoryData cbdata;
	cbdata.zip_flag = 2;
	do
	{
		if( !cmd->Fetch() )
			break;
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
	}while(1);

	delete cmd;

	if( read_cnt >= cnt )
		return cnt;

	//继续
	//切换到下年1月1号
	unsigned int n_day = next_db_day(date);
	int ret = LoadDepthBackward(instrument,f,obj,ins,n_day,0,cnt - read_cnt);

	if( ret <= 0 )
		return read_cnt;

	read_cnt += ret;

	return read_cnt;
}


int DepthStore_sqlite::LoadDepthForward(InstrumentInfo * instrument,History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt)
{
	//前向加载，需要纠正顺序问题
	//超过了记录日期
	if( instrument->info.day_min > date )
		return -3;
	if( instrument->info.day_max < date )
	{
		date = instrument->info.day_max;
		time=240000000;
	}

	if( !m_db_read->ChangeReadDB(date) )
		return -4;

	E15_StockDataUUID uid ;
	uid.day = date;
	uid.time= time;

	E15_SqlCmd * cmd = m_db_read->m_db->CreateCmd() ;

	cmd->SetSqlFmt("SELECT count(*) FROM T%u WHERE datetime <= ? ;", instrument->uuid);

	cmd->GetParam(0)->Bind(uid.uuid );
	cmd->ExecuteSql();

	int rec_cnt = cmd->GetResult(0)->GetInt();

	int load_cnt = 0;

	do
	{
		if( rec_cnt >= cnt )
			break;
		//先获取上一个数据库的数据//上月最后一天的日期，不用精确，可以用始终用31号
		unsigned int p_day = pre_db_day(date);
		if( p_day >= date )
			break;
		delete cmd;
		int ret = LoadDepthForward(instrument,f,obj,ins,p_day,-1,cnt - rec_cnt);
		if( ret > 0 )
			load_cnt += ret;
		//切换回当前数据库
		m_db_read->ChangeReadDB(date);
		cmd = m_db_read->m_db->CreateCmd() ;
	}while(0);

	//加载当前库
	cmd->SetSqlFmt("select day,time,cnt,tick,kinfo from (SELECT day,time,cnt,tick,kinfo,datetime FROM T%u WHERE datetime <= ? order by datetime desc limit ?) order by datetime asc ;", instrument->uuid);

	cmd->GetParam(0)->Bind(uid.uuid );
	cmd->GetParam(1)->Bind( (unsigned int )cnt );

	cmd->ExecuteSql();

	StockHistoryData cbdata;
	cbdata.zip_flag = 2;
	do
	{
		if( !cmd->Fetch() )
			break;
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.time = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);
		cbdata.kinfo = cmd->GetResult(4)->GetBlob(cbdata.kinfo_len);
		cbdata.minute_cnt = E15_StockZipHelper::ZipDepthMinuteCnt(cbdata.data,cbdata.len);
		f(obj, ins, &cbdata);
		++load_cnt;
	}while(1);

	delete cmd;

	//加载当前数据
	return load_cnt;
}

//指定时间点加载指定数量，可以是前向，也可以是后向 dir > 0 ，后向，<0 前向
int DepthStore_sqlite::LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt,int direct)
{
	if (!direct)
		return -1;
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return -2;

	if( direct > 0 ) //后向加载，自然查询 + 日期顺延 即可
		return LoadDepthBackward(instrument,f,obj,ins,date,time,cnt);

	//当前库不足时，先加载历史库
	return LoadDepthForward(instrument,f,obj,ins,date,time,cnt);
}

inline unsigned int calculate_date(InstrumentInfo * instrument, unsigned int date)
{
	if( date == 0 ) //最早一天
		return instrument->info.day_min;

	if( date == (unsigned int)-1 ) //最新一天
		return instrument->info.day_max;

	return date;
}


//加载指定日期的全部数据
int DepthStore_sqlite::LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date)
{
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return 0;
	date = calculate_date(instrument, date);
	if (!date)
		return -1;

	if( !m_db_read->ChangeReadDB(date) )
		return -2;

	E15_SqlCmd * cmd = m_db_read->m_db->CreateCmd() ;

	E15_StockDataUUID a;
	E15_StockDataUUID b;

	a.day = date;
	a.time = 0;

	b.day = date;
	b.time = -1;

	cmd->SetSqlFmt("SELECT day,time,cnt,tick,kinfo FROM T%u WHERE datetime >= ? AND datetime <= ? ", instrument->uuid);

	cmd->GetParam(0)->Bind(a.uuid );
	cmd->GetParam(1)->Bind(b.uuid );

	cmd->ExecuteSql();

	int load_cnt = 0;
	StockHistoryData cbdata;
	cbdata.zip_flag = 2;
	while( cmd->Fetch() )
	{
		load_cnt++;
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.time = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);
		cbdata.kinfo = cmd->GetResult(4)->GetBlob(cbdata.kinfo_len);
		cbdata.minute_cnt = E15_StockZipHelper::ZipDepthMinuteCnt(cbdata.data,cbdata.len);
		f(obj, ins, &cbdata);
    }

	delete cmd;

	return load_cnt;
}

//加载指定时间范围的数据
int DepthStore_sqlite::LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,E15_StockDataUUID  a,E15_StockDataUUID  b,unsigned int max_cnt )
{
	InstrumentInfo * instrument = FindIns(ins->nick_id);
	if( !instrument )
		return 0;

	if( instrument->info.day_min > a.day )
	{
		a.day = instrument->info.day_min;
		a.time = 0;
	}
	if( instrument->info.day_max < b.day )
	{
		b.day = instrument->info.day_max;
		b.time = 240000000;
	}

	if( !m_db_read->ChangeReadDB(a.day) )
		return -2;

	E15_SqlCmd * cmd = m_db_read->m_db->CreateCmd() ;

	cmd->SetSqlFmt("SELECT day,time,cnt,tick,kinfo FROM T%u WHERE datetime >= ? AND datetime <= ? ", instrument->uuid);

	cmd->GetParam(0)->Bind(a.uuid );
	cmd->GetParam(1)->Bind(b.uuid );

	cmd->ExecuteSql();

	long load_cnt = 0;
	StockHistoryData cbdata;
	cbdata.zip_flag = 2;
	while( cmd->Fetch() )
	{
		load_cnt++;
		if( max_cnt && load_cnt >= max_cnt )
			break;
		cbdata.uid.day = cmd->GetResult(0)->GetInt();
		cbdata.uid.time = cmd->GetResult(1)->GetInt();
		cbdata.item_cnt = cmd->GetResult(2)->GetInt();
		cbdata.data = cmd->GetResult(3)->GetBlob(cbdata.len);
		cbdata.kinfo = cmd->GetResult(4)->GetBlob(cbdata.kinfo_len);
		cbdata.minute_cnt = E15_StockZipHelper::ZipDepthMinuteCnt(cbdata.data,cbdata.len);
		f(obj, ins, &cbdata);

    }

	delete cmd;

	if( max_cnt && load_cnt >= max_cnt )
		return load_cnt;

	a.day = next_db_day(a.day);
	a.time = 0;

	if( load_cnt > 0 && a.uuid < b.uuid )
	{
		int cnt = LoadDepth(f, obj,ins,a,b,max_cnt ? max_cnt - load_cnt : 0 );
		if( cnt > 0 )
			load_cnt += cnt;
	}
	return load_cnt;
}

int DepthStore_sqlite::LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins_list[],int ins_cnt,E15_StockDataUUID  begin,E15_StockDataUUID  end)
{
	return 0;
}


//int (*f)(E15_QIF_Instrument * ins,void * obj)
struct load_latest_depth_param
{
	void * cb_obj;
	History_OnDepth cb_func;
	E15_StockDataUUID  *dt;
	E15_DepthStore * store;
	int load_cnt;
};


int do_load_latest_depth(E15_QIF_Instrument * ins,load_latest_depth_param * p)
{
	if( !p->dt )
	{
		if( p->store->LoadDepth(p->cb_func,p->cb_obj,ins,-1,-1,1,-1)  > 0 )
			p->load_cnt++;
	}
	else
	{
		if( p->store->LoadDepth(p->cb_func,p->cb_obj,ins,p->dt->day,p->dt->time,1,-1)  > 0 )
			p->load_cnt++;

	}
	return 0;
}

int DepthStore_sqlite::LoadDepth(History_OnDepth f,void * obj,E15_InstrumentCache * ins_map,E15_StockDataUUID  *dt)
{
	if( dt )
	{
		if( !m_db_read->ChangeReadDB(dt->day) )
			return -2;
	}

	//获取最新的数据
	load_latest_depth_param cb;
	cb.cb_func = f;
	cb.cb_obj = obj;
	cb.store = this;
	cb.load_cnt = 0;
	cb.dt = dt;
	ins_map->Each((int (*)(E15_QIF_Instrument *,void *))do_load_latest_depth,&cb);
	return cb.load_cnt;
}


int DepthStore_sqlite::QueryInstrument(History_OnInstrument f,void * obj) //查询合约信息
{
	CreateQueryParams p;
	p.market = m_market;
	p.obj = obj;
	p.OnInstrument = f;
	p.cnt = 0;
	m_mangle.Each( 0, ( int (*)(E15_TreeItem * ,void * ) )do_QueryInstrument, &p);
	return p.cnt;
}

int DepthStore_sqlite::QueryProduct(History_OnProduct f,void * obj)
{
	ProductCB cb;
	cb.obj = obj;
	cb.f = f;
	cb.cnt = 0;
	m_product.Each((int (*)(E15_TreeItem *,void *))do_product_qry, &cb);
	return cb.cnt;
}

InstrumentInfo * DepthStore_sqlite::FindIns(const char * id)
{
	int db_update = reload_ins_map();
	InstrumentInfo * instrument = (InstrumentInfo *)m_mangle.PeekItem(0,id);
	if( !instrument )
		return 0;
	if( !db_update )
	{
		E15_SqlCmd * cmd = m_db_read->m_db->CreateCmd() ;
		update_ins_date(instrument,cmd);
		delete cmd;
	}
	return instrument;
}

void DepthStore_sqlite::SetZipMethod(const char * method )
{

}

void DepthStore_sqlite::SetDepthBlockType(E15_StoreHistoryDepthBlockType t )
{
	m_block_type = t;
}


E15_Stock_History_API E15_DepthStore * Create_E15_DepthStore(int readonly)
{
    return new DepthStore_sqlite(readonly);
}

