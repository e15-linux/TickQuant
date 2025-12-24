#pragma once

#include "E15_string.h"
#include "DiaTypeMap.h"
#include "zip_store_api.h"

class E15_SqlCmd;
class E15_Queue;
class E15_DB_Client;
class E15_Tree;

typedef unsigned int (*CalcDatabaseDay)(unsigned int date );

class DepthStore_DB
{
public:
	E15_DB_Client * m_db;
	unsigned int m_year_month;//每年一个文件
	const char * m_market_name;
	const char * m_main_dir;

	unsigned int m_max_db; //最大日期

	unsigned int m_period_x ; 

	CalcDatabaseDay pre_db_day;
	CalcDatabaseDay next_db_day;	
public:
	DepthStore_DB();
	~DepthStore_DB();

	void Flush();
	unsigned int ChangeReadDB(unsigned int day);
	unsigned int ChangeWriteDB(E15_Tree * m_product,E15_Tree * m_mangle,unsigned int day);
};

class DiaStore_DB
{
public:
	E15_DB_Client * m_db;
	unsigned int m_year;
	const char * m_market_name;
	const char * m_main_dir;

	unsigned int m_max_year; //最新数据库
	int master_slave;
public:
	DiaStore_DB();
	~DiaStore_DB();

	void Flush();
	unsigned int ChangeDB(E15_Tree * m_product,E15_Tree * m_mangle , DiaTypeMap * dia, unsigned int day);
};


unsigned int find_latest_depth(E15_String * dbname,const char * m_main_dir,const char * m_market_name);
unsigned int find_latest_dia(E15_String * dbname,const char * m_main_dir,const char * m_market_name);
