#ifndef __Store_Engine_H
#define __Store_Engine_H

#include "E15_ini.h"

#include "stock_history.h"

class E15_DepthStore;
class E15_DiaStore;

class E15_StoreEngine
{
public:
	E15_StoreEngine();
	virtual ~E15_StoreEngine();

	void InitStore(const char * ini_file);
	void InitSqliteDepth(const char * db_path); //用来读取tick

	E15_DepthStore * CreateDepth(int readonly = 0);
	E15_DiaStore *   CreateDia(int readonly = 0);
	const char * zip_method;
	int block_type ;//分钟或者8K
	
private:

	void doInitStore();
	void * InitEngine(const char * type);
	void * 				 m_engine_depth; //存储器插件
	void * 				 m_engine_dia; //存储器插件

	int						 m_market;
	E15_DepthStore * (*pCreate_E15_DepthStore) (int );
	E15_DiaStore   * (*pCreate_E15_DiaStore) (int );

	E15_Ini m_ini;
	const char * market_name;
	E15_String path_buffer;

};

#endif
