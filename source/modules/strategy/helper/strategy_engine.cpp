#include "E15_debug.h"
#include "E15_system.h"
#include "strategy_module.h"

#include "strategy_engine.h"
#include "strategy_pos.h"
#include "E15_strategy.h"

#include "E15_ini.h"
#include "E15_file.h"

#include "stock_data.h"

E15_StrategyEngine::E15_StrategyEngine()
{
	m_engine = 0;

	strategy_id = 0;

	pCreateFunc = 0;

	m_plugins = new E15_Queue(0,0);
}

E15_StrategyEngine::~E15_StrategyEngine()
{
	if( !m_engine )
		return;

	delete m_plugins;
	E15_SystemApi::UnloadDll(m_engine);
	m_engine = 0;
}

#ifdef DEBUG
const char * strategy_dll_dir = "debug";
#else
const char * strategy_dll_dir = "release";
#endif

void E15_StrategyEngine::Load(unsigned long id,const char * plugin_path)
{
	strategy_id = id;

	plugin_dir = plugin_path;
	m_ini.Sprintf("%s",plugin_path);
	m_bundle.Sprintf("%s/bundle.ini",plugin_path);
	m_limit.Sprintf("%s/limit.ini",plugin_path);

	E15_String str;
	str.Sprintf("%s/script",plugin_path);

	if( E15_FileApi::Exist(str.c_str()) )
	{
		m_engine = E15_SystemApi::LoadDll( "strategy_script.dll" );
	}
	else
	{
		str.Sprintf("%s/%s/strategy.dll",plugin_path,strategy_dll_dir);
		m_engine = E15_SystemApi::LoadDll( str.c_str() );
	}

	if( !m_engine )
	{
		E15_Debug::Printf(0, "加载策略插件 %s 失败\n", str.c_str() );
		return ;
	}
	pCreateFunc = (E15_StrategyPlugin * (*)(E15_StrategyPluginInitInfo * ))E15_SystemApi::Function(m_engine, "Create_E15_StrategyPlugin");

	if( !pCreateFunc )
	{
		E15_Debug::Printf(0, "策略插件 %s 无Create_E15_StrategyPlugin函数，请检查配置\n", str.c_str() );
		return ;
	}

	fInitDiaType = (int (*)(DiaTypeMap * ))E15_SystemApi::Function(m_engine, "E15_StrategyInitDiaType");
	int init_type_from_file = 1;
	do
	{
		if( !fInitDiaType )
			break;
		if( !fInitDiaType(&map) )
			break;

		init_type_from_file = 0;
	}while(0);

	if( init_type_from_file )
	{
		m_driver.Sprintf("%s/dia.ini",plugin_path);
		InitType( m_driver.c_str() );
	}

	E15_Debug::Printf(0, "成功加载策略 %u (%s)\n",strategy_id, str.c_str() );
}

E15_StrategyPluginObj * E15_StrategyEngine::CreatePlugin(StrategyPluginCreateInfo * create_info)
{
	if( !pCreateFunc )
		return 0;

	E15_StrategyPluginObjItem * qi = new E15_StrategyPluginObjItem ;

	E15_StrategyPluginInitInfo info;
	info.NotifyJson = create_info->NotifyJson;
	info.plugin_dir = m_ini.c_str();
	info.strategy_id = strategy_id;
	info.script_glue_by_suffix = create_info->script_glue_by_suffix;
	info.CreateDB = create_info->CreateDB;
	info.ReleaseDB = create_info->ReleaseDB;

	qi->pos = new E15_StrategyPosMgr(0);
	qi->plugin =  pCreateFunc(&info);
	qi->plugin->strategy_id = strategy_id;
	qi->InitGroup(m_bundle.c_str());
	qi->InitProductIns(plugin_dir.c_str());

	m_plugins->PutTail(qi);

	E15_String str;
	str.Sprintf("%s/limit.db",plugin_dir.c_str());
	qi->pos->limit->LoadConf(str.c_str(),strategy_id);

	return qi;
}

void E15_StrategyEngine::InitType(const char * ini_file)
{
	E15_Ini ini;
	ini.Read(ini_file);

	ini.SetSection("datas");

	int data_cnt = ini.GetChildSectionCount("data");

	int i;

	int k;

	const char * cls;
	const char * name;
	long param = 0;

	for( i=0; i< data_cnt; i++)
	{
		ini.ToChildSection("data",i);

		cls = ini.ReadString("class",0);
		name = ini.ReadString("name",0);
		ini.Read("param",param);

		if( cls && name )
		{
			map.Insert(cls,name,param);
		}

		ini.ToParentSection();
	}

	ini.SetSection("tags");
	int tag_cnt = ini.GetChildSectionCount("tag");
	for( i=0; i< tag_cnt; i++)
	{
		ini.ToChildSection("tag",i);

		cls = ini.ReadString("class",0);
		name = ini.ReadString("name",0);
		ini.Read("param",param);

		if( cls && name )
		{
			for( k=0; k< data_cnt; k++)
			{
				map.Insert(cls,name,param,k+1);
			}
		}

		ini.ToParentSection();
	}

}
