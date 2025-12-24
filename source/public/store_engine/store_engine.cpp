#include "E15_debug.h"
#include "E15_system.h"

#include "store_engine.h"

#include "E15_ini.h"

#include "stock_data.h"

E15_StoreEngine::E15_StoreEngine()
{
	m_market = -1;
	m_engine_depth = 0;
	m_engine_dia = 0;

	pCreate_E15_DepthStore = 0;
	pCreate_E15_DiaStore = 0;

	zip_method = "zstd";
	market_name = 0;
}

E15_StoreEngine::~E15_StoreEngine()
{
	if( m_engine_depth )
	{
		E15_SystemApi::UnloadDll(m_engine_depth);
	}
	m_engine_depth = 0;

	if( m_engine_dia )
	{
		E15_SystemApi::UnloadDll(m_engine_dia);
	}
	m_engine_dia = 0;

}

void * E15_StoreEngine::InitEngine(const char * type)
{
	E15_Ini * ini = &m_ini;
	ini->SetSection("engine");

	const char * engine = ini->ReadString(type,0);
	market_name = ini->ReadString("market_name",market_name);

	if( !engine )
	{
		E15_Debug::PrintfNT(0,"未配置 %s 数据存储插件 【%s】\n",type,ini->FileName());
		return 0;
	}

	void * engine_dll = E15_SystemApi::LoadDll(engine);
	if( !engine_dll )
	{
		E15_Debug::PrintfNT(0,"无法加载 %s 数据存储插件 %s \n",type,engine);
	}

	return engine_dll;
}

void E15_StoreEngine::InitStore(const char * ini_file)
{
	m_ini.Read(ini_file);

	doInitStore();
}

void E15_StoreEngine::doInitStore()
{
	block_type = E15_StoreHistoryDepthBlockType_8K;
	E15_Ini * ini = &m_ini;
	ini->SetSection("engine");
	ini->Read("market",m_market);
	zip_method = ini->ReadString("zip","zstd");
	ini->Read("block",block_type);
	m_engine_depth = InitEngine("depth");

	m_engine_dia = InitEngine("dia");


	if( m_engine_depth)
		pCreate_E15_DepthStore = (E15_DepthStore * (*) (int ))E15_SystemApi::Function(m_engine_depth, "Create_E15_DepthStore");
	if( m_engine_dia )
		pCreate_E15_DiaStore   = (E15_DiaStore * (*) (int ))E15_SystemApi::Function(m_engine_dia, "Create_E15_DiaStore");
}

void E15_StoreEngine::InitSqliteDepth(const char * db_path)
{
	path_buffer = db_path;
	const char * tail = path_buffer.tail(1);
	if( *tail == '/' || *tail == '\\' )
	{
		*((char *)tail) = 0;
		tail--;
	}
	const char * head = path_buffer.c_str();
	while( tail > head )
	{
		if( *tail == '/' || *tail == '\\' )
		{
			*((char *)tail) = 0;
			market_name = tail + 1;
			break;
		}
		tail --;
	}
	

	E15_Ini * ini = &m_ini;
	ini->SetSection(0);
	ini->AddSection("engine");

	ini->Write("market",3605);
	ini->Write("depth","Zip_store_sqlite.dll");

	ini->SetSection(0);
	ini->AddSection("sqlite");
	ini->AddSection("tick");

	ini->Write("root_path",head);
	ini->Write("db_period",100);

	ini->Dump("/tmp/ffv3.ini");

	doInitStore();

}

E15_DepthStore * E15_StoreEngine::CreateDepth(int readonly )
{
	if( !pCreate_E15_DepthStore )
		return 0;
	E15_DepthStore * ret = pCreate_E15_DepthStore(readonly);
	if( !ret )
		return ret;

	ret->SetZipMethod(zip_method);
	ret->SetDepthBlockType((E15_StoreHistoryDepthBlockType)block_type);
	ret->Init(&m_ini,m_market,market_name);
	return ret;
}

E15_DiaStore *   E15_StoreEngine::CreateDia(int readonly )
{
	if( !pCreate_E15_DiaStore )
		return 0;
	E15_DiaStore * ret = pCreate_E15_DiaStore(readonly);
	if( !ret )
		return ret;

	ret->SetZipMethod(zip_method);
	E15_Debug::PrintfNT(0, "E15_StoreEngine::CreateDia(readonly=%d) market=%d\n",readonly,m_market);
	ret->Init(&m_ini,m_market,market_name);
	return ret;
}
