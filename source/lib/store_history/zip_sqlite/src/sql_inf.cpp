#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "E15_system.h"
#include "E15_finder.h"

#include "sql_inf.h"
#include "ins_map.h"
#include "store_sqlite_cmdtext.h"

void * l_db_so = 0;
E15_DB_Client * (*l_db_Create)() = 0;

unsigned int NextYear1(unsigned int date );

//获取上年1231号的日期
unsigned int PreYear31(unsigned int date );

unsigned int NextMonth1(unsigned int date );
unsigned int PreMonth31(unsigned int date );

__attribute__((constructor)) void E15_store_zip_dep_dia_onstart(void)
{

	l_db_so = E15_SystemApi::LoadDll("E15_db_sqlite.dll");

	if( !l_db_so )
		return ;
	l_db_Create = ( E15_DB_Client * (*)() ) E15_SystemApi::Function(l_db_so, "Create_DB_Client");
}

__attribute__((destructor)) void E15_store_zip_dep_dia_onstop(void)
{
	if( !l_db_so )
		return ;
	E15_SystemApi::UnloadDll(l_db_so);
}

DepthStore_DB::DepthStore_DB()
{
	m_period_x = 10000; //年
	m_year_month = 0;
	m_max_db = 0;
	m_db = l_db_Create();
	pre_db_day = PreYear31;
	next_db_day = NextYear1;		
}

DepthStore_DB::~DepthStore_DB()
{
	m_db->Commit();
	delete m_db;
}

void DepthStore_DB::Flush()
{
	m_db->Commit();
}

unsigned int DepthStore_DB::ChangeReadDB(unsigned int day)
{
	if ( m_year_month == ( day / m_period_x ) )
		return m_year_month; //同一年份，

	m_db->Close();
	m_year_month = 0;

	E15_String db_name;
	db_name.Sprintf("%s/%s/tick_%u.db", m_main_dir, m_market_name, day/m_period_x);

	if( !E15_FileApi::Exist(db_name.c_str()) )
		return 0;

	m_db->Open(db_name.c_str() );
	m_year_month = day / m_period_x;

	return m_year_month;
}

struct ExpireFilterCallback
{
	E15_StringArray sa;
	unsigned long day;
};

int do_filter_expire(InstrumentInfo * ti,ExpireFilterCallback * p )
{
	if( ti->info.ExpireDate < p->day )
		return 0;
	p->sa.Add(ti->info.nick_id);
	return 0;
}

int do_remove_expire(E15_String * str,void * p)
{
	((E15_Tree*)p)->Remove(0,str->c_str());
	return 0;
}

void clear_Expire_ins(E15_Tree * m_mangle,unsigned long day)
{
	return; //废弃该动作，保留代码

	ExpireFilterCallback cb;
	cb.day = day;
	m_mangle->Each(0,(int (*)(E15_TreeItem * ,void * ))do_filter_expire,&cb);

	if( cb.sa.Size() < 1 )
		return;
	cb.sa.each(do_remove_expire,m_mangle);
}

unsigned int DepthStore_DB::ChangeWriteDB(E15_Tree * m_product,E15_Tree * m_mangle,unsigned int day)
{
	if (m_year_month == ( day / m_period_x) )
		return m_year_month; //同一年份，

	if (m_db->IsOk() )
	{
		int close_flag = 1; //depth数据，不会频繁切换数据库 ，只用一个写即可
		m_mangle->Each(0,(int (*)(E15_TreeItem * ,void * ))do_close_stmt,&close_flag); //关闭所有的stmt
	}

	m_db->Close();
	m_year_month = 0;

	E15_String db_name;
	db_name.Sprintf("%s/%s/tick_%u.db", m_main_dir, m_market_name, day/m_period_x);

	do
	{
		if( E15_FileApi::Exist(db_name.c_str()) )
		{
			if( !m_db->Open(db_name.c_str()) )
				return 0;
			m_db->SetAutoCommit(0);

			E15_SqlCmd * cmd = m_db->CreateCmd();

			cmd->SetSql(l_create_dominant);
			cmd->ExecuteSql();

			delete cmd;

			break;
			//已经存在，直接打开就行
		}

		//新创建的库
		E15_FileApi::Mkdir4File(db_name.c_str(),0755);
		if( !m_db->Open(db_name.c_str()) )
			return 0;//创建失败

		m_db->SetAutoCommit(0);

		//写入最新的映射数据
		//创建相应的表
		CreateMangleParams cp;
		cp.db = m_db;
		cp.cmd = m_db->CreateCmd();

		cp.cmd->SetSql(l_create_ins_map);
		cp.cmd->ExecuteSql();

		cp.cmd->SetSql(l_create_dominant);
		cp.cmd->ExecuteSql();

		cp.cmd->SetSql(l_CreateProductMap);
		cp.cmd->ExecuteSql();

		cp.sql = l_create_tick_mangle;
		cp.day = day;

		clear_Expire_ins(m_mangle, day);

		m_mangle->Each(0,(int (*)(E15_TreeItem * ,void * ))do_create_mangle,&cp);
		//插入stmt初始化
		cp.sql = l_save_depth;
		cp.master_slave = 0;

		m_mangle->Each(0,(int (*)(E15_TreeItem * ,void * ))do_init_save_stmt,&cp);

		//写入合约映射关系
		cp.cmd->SetSql(l_save_ins_map);
		m_mangle->Each(0,(int (*)(E15_TreeItem * ,void * ))do_save_insmap,cp.cmd);

		cp.cmd->SetSql("replace into T_Pmap values(?,?,?,?,?,?,?,?,?)");
		m_product->Each((int (*)(E15_TreeItem * obj,void * param))do_save_productmap, cp.cmd);

		//前一个文件的名称
		//需要把历史的主力表信息copy到当前库文件
		//cp.cmd->SetSql("ATTACH DATABASE 'secondary.db' AS secondary; ");
		unsigned int p_day = pre_db_day(day);
		cp.cmd->SetSqlFmt("ATTACH DATABASE '%s/%s/tick_%u.db' AS predb; ",m_main_dir, m_market_name, p_day/m_period_x);
		cp.cmd->ExecuteSql();

		cp.cmd->SetSql("replace into dominant select * from predb.dominant ");
		cp.cmd->ExecuteSql();

		cp.cmd->SetSql("DETACH DATABASE predb;");
		cp.cmd->ExecuteSql();
		
		delete cp.cmd;
	}while(0);

	m_year_month = day / m_period_x;

	return m_year_month;
}

unsigned int f2year(E15_File * fi,int offset)
{
	if( fi->IsDir() )
		return 0;

	const char * name = fi->BaseName();
	if( strlen(name) < (offset+4) )
		return 0;

	return atol (name + offset);
}

unsigned int find_latest_depth(E15_String * dbname,const char * m_main_dir,const char * m_market_name)
{
	E15_File * fi;
	E15_Finder finder;
	E15_String filter;
	filter.Sprintf("%s/%s/tick_*.db",m_main_dir,m_market_name);
	finder.Find( filter.c_str() );

	finder.SortName();
	fi = finder.First();
	unsigned int year = 0;

	while( fi )
	{
		unsigned int year_2 = f2year( fi,5);
		if ( year_2 > year )
		{
			year = year_2;
			dbname->Strcpy( fi->FullName() );
		}
		fi = finder.Next();
	}

	if( year < 1900 )
		return 0; //未找到

	return year;
}


unsigned int find_latest_dia(E15_String * dbname,const char * m_main_dir,const char * m_market_name)
{
	E15_File * fi;
	E15_Finder finder;
	E15_String filter;
	filter.Sprintf("%s/%s/dia/dia_*.db",m_main_dir,m_market_name);

	finder.Find( filter.c_str() );

	finder.SortName();

	fi = finder.First();

	unsigned int year = 0;

	while( fi )
	{
		unsigned int year_2 = f2year( fi,4);
		if ( year_2 > year )
		{
			dbname->Strcpy( fi->FullName() );
			year = year_2;
		}
		fi = finder.Next();
	}

	if( year < 1900 )
		return 0; //未找到

	return year;
}

DiaStore_DB::DiaStore_DB()
{
	m_db = l_db_Create();
	m_year = 0;
	m_market_name = "unknown";
	m_main_dir = "./dia_data/";

	m_max_year = 0; //最新数据库
	master_slave = 0;
}

DiaStore_DB::~DiaStore_DB()
{
	delete m_db;
}

void DiaStore_DB::Flush()
{
	m_db->Commit();
}


unsigned int DiaStore_DB::ChangeDB(E15_Tree * m_product,E15_Tree * m_mangle,DiaTypeMap * dia,unsigned int day)
{
	if (m_year == ( day / 10000) )
		return m_year; //同一年，

	//需要切换
	if (m_db->IsOk() )
	{
		int close_flag = 0x1 << master_slave;
		m_mangle->Each(0,(int (*)(E15_TreeItem * ,void * ))do_close_stmt,&close_flag);
		m_db->Close();
	}

	m_year = 0;

	E15_String db_name;
	db_name.Sprintf("%s/%s/dia/dia_%u.db", m_main_dir, m_market_name , day/10000);

	if( E15_FileApi::Exist(db_name.c_str()) )
	{
		m_year = day / 10000;
		m_db->Open(db_name.c_str() );
		m_db->SetAutoCommit(0);

		E15_SqlCmd * cmd = m_db->CreateCmd();

		cmd->SetSql(l_create_dominant);
		cmd->ExecuteSql();

		delete cmd;
		if( m_year > m_max_year )
			m_max_year = m_year;
		return m_year;
	}


	//新创建的库
	E15_FileApi::Mkdir4File(db_name.c_str(),0755);

	m_db->Open( db_name.c_str() );
	m_db->SetAutoCommit(0);

	//创建相应的表
	CreateMangleParams cp;
	cp.db = m_db;
	cp.cmd = m_db->CreateCmd();

	cp.cmd->SetSql(l_create_ins_map);
	cp.cmd->ExecuteSql();

	cp.cmd->SetSql(l_create_dia_map_sql);
	cp.cmd->ExecuteSql();

	cp.cmd->SetSql(l_create_dominant);
	cp.cmd->ExecuteSql();

	cp.cmd->SetSql(l_CreateProductMap);
	cp.cmd->ExecuteSql();

	cp.sql = l_create_dia_mangle;
	cp.master_slave = master_slave;
	cp.day = day;

	clear_Expire_ins(m_mangle, day);

	m_mangle->Each(0,(int (*)(E15_TreeItem * ,void * ))do_create_mangle,&cp);
	//插入stmt初始化
	cp.sql = l_insert_dia_sql;
	m_mangle->Each(0,(int (*)(E15_TreeItem * ,void * ))do_init_save_stmt,&cp);

	//写入合约映射关系
	cp.cmd->SetSql(l_save_ins_map);
	m_mangle->Each(0,(int (*)(E15_TreeItem * ,void * ))do_save_insmap,cp.cmd);

	cp.cmd->SetSql("replace into T_Pmap values(?,?,?,?,?,?,?,?,?)");
	m_product->Each((int (*)(E15_TreeItem * obj,void * param))do_save_productmap, cp.cmd);

	//图表映射关系
	cp.cmd->SetSql(l_save_dia_map_sql);
	dia->Each( (int (*)(DiaType * ,DiaType * ,void * ))do_save_dia_map , &cp );

	delete cp.cmd;

	m_year = day / 10000;
	if( m_year > m_max_year )
		m_max_year = m_year;

	return m_year;

}

//获取下年1月1号的日期
unsigned int NextYear1(unsigned int date )
{
	unsigned int ret = date / 10000; //下一年份
	ret *= 10000;
	ret += 10101;
	return ret;
}

//获取上年1231号的日期
unsigned int PreYear31(unsigned int date )
{
	unsigned int ret = (date / 10000) - 1; //上一年份
	ret *= 10000;
	ret += 1231;
	return ret;
}

unsigned int NextMonth1(unsigned int date )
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

//获取上月31号的日期
unsigned int PreMonth31(unsigned int date )
{
	unsigned int ret = date / 100; //月份
	ret -= 1;
	if( (ret % 100 ) > 12 || (ret % 100 ) == 0 )
	{
		ret = (date/ 10000) - 1;
		ret *= 10000;
		ret += 1231;
	}
	else
	{
		ret *= 100;
		ret += 31;
	}
	return ret;
}