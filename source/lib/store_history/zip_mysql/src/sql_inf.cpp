#include <string.h>
#include <stdlib.h>

#include "E15_string.h"
#include "E15_queue.h"

#include "E15_system.h"

#include "sql_inf.h"

#include "E15_db_client.h"

void * l_db_so = 0;
void *l_db_create ;

E15_DB_Client * (*l_db_Create)() = 0;

__attribute__((constructor)) void E15_store_dep_dia_onstart(void)
{
	l_db_so = E15_SystemApi::LoadDll("E15_db_mysql.dll");

	if( !l_db_so )
		return ;
	l_db_Create = (E15_DB_Client * (*)())E15_SystemApi::Function(l_db_so, "Create_DB_Client");
}

__attribute__((destructor)) void E15_app_onstop(void)
{
	if( !l_db_so )
		return ;
	E15_SystemApi::UnloadDll(l_db_so);
}

const char * l_depth_range_sql = "SELECT day,time,cnt,tick,kinfo FROM depth WHERE iid = ? and datetime >= ? AND datetime <= ? ";
const char * l_tick_backward_sql = "SELECT day,time,cnt,tick,kinfo FROM depth WHERE iid = ? and datetime >= ? limit ?;";
const char * l_depth_forward_sql = "select day,time,cnt,tick,kinfo from (SELECT day,time,cnt,tick,kinfo,datetime FROM depth WHERE iid=? and datetime <= ? order by datetime desc limit ?) tt order by datetime asc ;";

const char * l_depth_cnt_sql = "SELECT count(1) FROM   depth WHERE iid = ? and datetime <= ? ;";
const char * l_dia_cnt_sql = "SELECT count(1) FROM  ( select dia from dia_data WHERE dia = ? and  dateseq <= ? order by dateseq desc limit  ?)   a;" ;

const char * l_dia_range_sql = "SELECT day,seq,cnt,data FROM dia_data WHERE dia = ? and dateseq >= ? AND dateseq <= ? order by dateseq";
const char * l_dia_forward_sql = "select day,seq,cnt,data from (SELECT day,seq,cnt,data,dateseq FROM dia_data WHERE dia = ? and dateseq <= ?  order by dateseq desc limit ? ) dt    order by dateseq asc ;";
const char * l_dia_backward_sql = "SELECT day,seq,cnt,data FROM dia_data WHERE dia = ? and dateseq >= ? order by dateseq limit ?;";

const char * l_create_ins_map = "CREATE TABLE IF NOT EXISTS ins_map2("
		            "ins_id VARCHAR(64) PRIMARY KEY, "
		            "mangle int NOT NULL,"
					"begin_day int not null,"
					"end_day int not null,"
					"exchange varchar(32) null,"
					"product varchar(32) null,"
					"OpenDate int null,"
					"ExpireDate int null"
					") DEFAULT CHARSET=utf8 ;";

const char * l_CreateProductMap =
		"CREATE TABLE IF NOT EXISTS T_Pmap("
		"product VARCHAR(32) PRIMARY KEY, "
		"exchange varchar(64) ,"
		"name varchar(128),"
		"mangle int NOT NULL,"
		"price_tick int not null,"
		"multi int not null,"
		"begin_day int not null,"
		"end_day int not null,"
		"ProductType integer null"
		") DEFAULT CHARSET=utf8;";

const char * l_dominant_sql = "select day,pid,ins,minor from dominant where day >= ? and day <= ?;" ;
const char * l_dominant_by_pid_sql = "select day,pid,ins,minor from dominant where day >= ? and day <= ? and  pid= ? ;" ;

const char * l_create_dominant =
		"CREATE TABLE IF NOT EXISTS dominant("
		"pid varchar(32) not null,"
		"day int not null,"
		"ins varchar(64) NOT NULL,"
		"minor varchar(64)  NULL,"
		"PRIMARY KEY(pid,day) )"
		" DEFAULT CHARSET=utf8 ;";

const char * l_create_tick_mangle =
		"CREATE TABLE IF NOT EXISTS depth("
		"iid int not null," //合约转换后的ID,全局唯一
		"datetime BIGINT not null,"
		"day int not null,"
		"time int not null,"
		"cnt int not null,"
		"tick BLOB NOT NULL,"
		"kinfo varbinary(128) NULL,"
		"PRIMARY KEY(iid,datetime) )"
		" ENGINE=MyISAM DEFAULT CHARSET=utf8 ";

const char * l_depth_index_sql = "CREATE INDEX IF NOT EXISTS depth_idx ON depth(datetime);";

const char * l_create_dia_mangle =
	"CREATE TABLE IF NOT EXISTS dia_data("
	"dia bigint not null,"
	"iid int not null,"
	"dateseq BIGINT NOT NULL,"
	"parent_index SMALLINT NOT NULL,"
	"type_index SMALLINT NOT NULL, "
	"day int not null,"
	"seq int not null,"
	"data BLOB NOT NULL,"
	"cnt int not null,"	//包含的元素个数(压缩的情况下)
	"PRIMARY KEY(dia,dateseq))"
	"ENGINE=MyISAM DEFAULT CHARSET=utf8 ";

const char * l_dia_index_sql = "CREATE INDEX IF NOT EXISTS dia_idx ON dia_data(dia,dateseq);";
//
const char * l_create_dia_map_sql =
	"CREATE TABLE IF NOT EXISTS dia_map("
	"class VARCHAR(32) NOT NULL,"
	"name VARCHAR(32) NOT NULL,"
	"param INT NOT NULL,"
	"parent_index INT NOT NULL,"
	"type_index INT NOT NULL,"
	"PRIMARY KEY(class, name, param, parent_index)) DEFAULT CHARSET=utf8 ;";

const char * l_save_dia_map_sql = "replace INTO dia_map VALUES(?,?, ?,?, ?);";
const char * l_save_ins_map_sql = "REPLACE INTO ins_map2 VALUES(?,?,?,?,?,?,?,?);";
const char * l_save_dominant_sql = "REPLACE INTO dominant VALUES(?,?,?,?);";

const char * l_save_depth = "insert ignore INTO depth VALUES(?,?,?,?,?,?,?);";

const char * l_save_dia_data =
		"REPLACE INTO dia_data(dia,iid,dateseq, parent_index, type_index,day,seq, data,cnt) "
		"VALUES(?,?, ?, ?, ?, ?, ?,?,?);";

const char * l_save_dia_batch =
		"REPLACE INTO dia_data(dia,iid,dateseq, parent_index, type_index,day,seq, data,cnt) "
		"VALUES"
		"(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),"
		"(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),"
		"(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),"
		"(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?),(?,?, ?, ?, ?, ?, ?,?,?)"
		";";

int check_db(E15_SqlCmd * cmd,const char *create_db )
{
	cmd->SetSql(create_db);
	cmd->ExecuteSql();
	return 1;
}

unsigned int find_latest_db(E15_SqlCmd * cmd,E15_String * dbname,const char * prefix,const char * type)
{
	cmd->SetSqlFmt("show databases like '%s_%s_%%'",prefix,type );

	unsigned int pre_len = strlen(prefix) + strlen(type) + 2;
	cmd->ExecuteSql();

	unsigned int ret = 0;
	unsigned int temp = 0;
	while ( cmd->Fetch() )
	{
		const char * db  = cmd->GetResult(0)->GetString();
		if( strlen ( db ) < pre_len )
			continue;

		if( db[pre_len - 1] != '_' )
			continue;
		if( dbname->Length() < pre_len )
		{
			dbname->Strcpy(db);
			ret = atol(db + pre_len);
			continue;
		}

		temp = atol(db + pre_len);
		if( temp < ret )
			continue;

		ret = temp;
		dbname->Strcpy(db);
	}

	return ret;
}


DiaStore_SaveCmd::DiaStore_SaveCmd()
{
	m_save_dominant = 0;
	m_save_cmd = 0;

	m_year = 0;
	m_is_ok = 0;
}

DiaStore_SaveCmd::~DiaStore_SaveCmd()
{
	delete m_save_dominant;
	delete m_save_cmd;

}

void DiaStore_SaveCmd::Init(E15_DB_Client  * m_db_data)
{
	if( m_save_cmd )
		return ;

	m_save_dominant = m_db_data->CreateCmd();
	m_save_cmd = m_db_data->CreateCmd();
}

unsigned int DiaStore_SaveCmd::ChangeDB(unsigned int db_year,const char * prefix,E15_DB_Client  * m_db_data,E15_SqlCmd *m_temp_cmd,unsigned int day,int partition)
{
	//ret 需要切换了
	do
	{
		if( db_year != m_year )
			break;
		if( m_year != (day / 10000 ) )
			break;

		return m_year;
	}while(0);

	Init( m_db_data );

	m_db_data->ChangeDB(m_dbname_dia.c_str());
	if( m_year == (day / 10000 ) )
	{
		//只需要把库切换过来即可
		return m_year;
	}

	//新创建的库，
	m_db_data->Commit();

	m_year = day / 10000;
	m_dbname_dia.Sprintf("%s_dia_%u",prefix,m_year);

	m_is_ok = 0;
	//读取用的stmt cmd

	E15_String create_db;

	create_db.Sprintf("create database  if not exists %s CHARACTER SET 'utf8';", m_dbname_dia.c_str() );
	check_db(m_temp_cmd,create_db.c_str() );

	m_db_data->ChangeDB(m_dbname_dia.c_str()) ;

	check_db(m_temp_cmd, l_create_ins_map );
	check_db(m_temp_cmd, l_create_dia_map_sql );
	check_db(m_temp_cmd, l_create_dominant );
	check_db(m_temp_cmd, l_CreateProductMap);

	m_db_data->SetAutoCommit(0);
	m_db_data->StartTransition();

	if( partition > 0 )
	{
		E15_String create_db_sql;
		create_db_sql.Sprintf("%s partition by linear key (dia) partitions %d",l_create_dia_mangle,partition);
		check_db(m_temp_cmd, create_db_sql.c_str() );
	}
	else
		check_db(m_temp_cmd, l_create_dia_mangle );

	check_db(m_temp_cmd, l_dia_index_sql );

	//避免因为数据库或者表不存在而无效的cmd_sql
	int err_cnt = 0;

	err_cnt += !m_save_dominant->SetSql(l_save_dominant_sql);
	err_cnt += !m_save_cmd->SetSql(l_save_dia_data);

	if( err_cnt  != 0 )
	{
		m_year = 0;
		return 0;
	}
	m_is_ok = 1;

	return m_year;
}

DiaStore_ReadCmd::DiaStore_ReadCmd()
{
	m_dia_range = 0;
	m_backward_dia = 0;
	m_forward_dia = 0;

	m_cnt_dia = 0;

	m_year = 0;
	m_is_ok = 0;
}

DiaStore_ReadCmd::~DiaStore_ReadCmd()
{
	delete m_dia_range;
	delete m_backward_dia ;
	delete m_forward_dia ;

	delete m_cnt_dia ;
}

void DiaStore_ReadCmd::Init(E15_DB_Client  * m_db_data)
{
	if( m_dia_range )
		return ;
	m_dia_range = m_db_data->CreateCmd();
	m_backward_dia = m_db_data->CreateCmd();
	m_forward_dia = m_db_data->CreateCmd();

	m_cnt_dia = m_db_data->CreateCmd();
}

unsigned int DiaStore_ReadCmd::ChangeDB(unsigned int db_year,const char * prefix,E15_DB_Client  * m_db_data,E15_SqlCmd *m_temp_cmd,unsigned int day)
{
	//ret 需要切换了
	do
	{
		if( db_year != m_year )
			break;
		if( m_year != (day / 10000 ) )
			break;

		return m_year;
	}while(0);

	m_db_data->ChangeDB(m_db_name.c_str());
	//每年一个库
	if( m_year == day / 10000 )
	{
		//只要切换库即可
		return m_year;
	}

	m_year = day / 10000;
	m_db_name.Sprintf("%s_dia_%u",prefix,m_year);
	m_is_ok = 0;
	//读取用的stmt cmd

	int err_cnt = 0;
	err_cnt += !m_db_data->ChangeDB(m_db_name.c_str()) ;
	err_cnt += !m_dia_range->SetSql(l_dia_range_sql) ;
	err_cnt += !m_backward_dia->SetSql(l_dia_backward_sql);
	err_cnt += !m_forward_dia->SetSql(l_dia_forward_sql);

	err_cnt += !m_cnt_dia->SetSql(l_dia_cnt_sql);
	if( err_cnt  != 0 )
	{
		m_year = 0;
		m_is_ok = 0;
		return 0;
	}
	m_is_ok = 1;
	return m_year;
}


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