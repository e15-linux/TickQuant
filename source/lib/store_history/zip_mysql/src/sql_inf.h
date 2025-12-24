#pragma once

#include "E15_string.h"
#include "dia_base.h"
#include "zip_store_api.h"

extern const char * l_depth_cnt_sql ;
extern const char * l_dia_cnt_sql ;


extern const char * l_depth_range_sql ;

extern const char * l_tick_backward_sql ;
extern const char * l_depth_forward_sql ;


extern const char * l_dia_range_sql ;

extern const char * l_dia_forward_sql ;
extern const char * l_dia_backward_sql ;


extern const char * l_CreateProductMap;

extern const char * l_create_ins_map ;

extern const char * l_create_tick_mangle ;

extern const char * l_create_dia_mangle ;

extern const char * l_depth_index_sql;
extern const char * l_dia_index_sql ;

extern const char * l_create_dominant;
extern const char * l_create_dia_map_sql ;

extern const char * l_save_dia_map_sql ;
extern const char * l_save_ins_map_sql;
extern const char * l_save_dominant_sql;
extern const char * l_dominant_sql;
extern const char * l_dominant_by_pid_sql;

extern const char * l_save_depth ;
extern const char * l_save_depth_batch;
extern const char * l_save_depth_batch80;
extern const char * l_save_depth_batch60;
extern const char * l_save_depth_batch40;
extern const char * l_save_depth_batch20;
extern const char * l_save_depth_batch10;

extern const char * l_save_dia_data ;
extern const char * l_save_dia_batch;


class E15_SqlCmd;
class E15_DB_Client;

int check_db(E15_SqlCmd * cmd,const char *create_db );

unsigned int find_latest_db(E15_SqlCmd * cmd,E15_String * dbname,const char * prefix,const char * type);


struct dia_id
{
	union
	{
		struct
		{
			unsigned short index;
			unsigned short parent_index;
			unsigned int iid;
		};
		long long uuid;
	};
};

class DiaStore_Cache : public E15_QueueItem
{
public:
	unsigned int uuid;
	E15_StockDataUUID data_id;

//	long long data_seq;
	unsigned int parent_index;
	unsigned int type_index;

	union 
	{
		/* data */
		E15_Object * cache;
		E15_KlineZipApi * zip_cache;
		E15_String * 	raw_cache;
	};
	
	const E15_String * cache_data;
	int zip_cnt;
public:
	DiaStore_Cache()
	{
		cache = 0;
		cache_data = 0;
		zip_cnt = 0;
	}
	~DiaStore_Cache()
	{
		delete cache;
	}

};


class E15_Queue;
#define DiaCache_Cnt 20

class DiaStore_SaveCmd
{
public:
	E15_SqlCmd 		 * 		m_save_dominant;
	E15_SqlCmd 		 * 		m_save_cmd;

	E15_String				m_dbname_dia;
	unsigned int			m_year;
	int						m_is_ok ;

public:
	DiaStore_SaveCmd();

	~DiaStore_SaveCmd();

	void Init(E15_DB_Client  * m_db_data);

	unsigned int ChangeDB(unsigned int db_year,const char * prefix,E15_DB_Client  * m_db_data,E15_SqlCmd *m_tem_cmd,unsigned int day,int partition);
};


class DiaStore_ReadCmd
{
public:
	E15_SqlCmd 		 * 		m_dia_range;
	E15_SqlCmd 		 * 		m_backward_dia;
	E15_SqlCmd 		 * 		m_forward_dia;

	E15_SqlCmd 		 * 		m_cnt_dia;

	E15_String				m_db_name;
	unsigned int 			m_year;
	int						m_is_ok ;

public:
	DiaStore_ReadCmd();
	~DiaStore_ReadCmd();

	void Init(E15_DB_Client  * m_db_data);

	unsigned int ChangeDB(unsigned int db_year,const char * prefix,E15_DB_Client  * m_db_data,E15_SqlCmd *m_tem_cmd,unsigned int day);
};
