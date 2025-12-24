
#include "E15_strategy_module.h"
#include "strategy_db.h"

#include "script_support.h"

StrategyPluginCreateInfo g_plugin_info;
E15_Tree * g_script_map = 0;
StrategyDB_Info * g_script_db = 0;

class ScriptSupportItemTi : public E15_TreeItem
{
public:
	ScriptSupportItem * script;
public:
	ScriptSupportItemTi()
	{
		script = new ScriptSupportItem;
	}
	~ScriptSupportItemTi()
	{
		delete script;
	}
};


void NotifyJson(const char * json,int len)
{
}


struct E15_script_glue_api * func_script_glue_by_suffix(const char * suffix)
{
	if( !g_script_map )
		return 0;
	ScriptSupportItemTi * si = (ScriptSupportItemTi*)g_script_map->PeekItem(0,suffix);
	if( !si )
		return 0;
	return si->script->api;
}

E15_TreeItem * Create_Script_Api_Item()
{
	return new ScriptSupportItemTi;
}

void * func_db_Create(const void * app_data,int thd_index)
{
	if( !g_script_db )
		return 0;
	return g_script_db->Create(app_data, thd_index);
}

void func_db_Release(void * db_data,const void * app_data,int thd_index)
{
	if( !g_script_db )
		return ;
	g_script_db->Release(db_data,app_data, thd_index);
}

__attribute__((constructor)) void E15_StrategyModule_Dll_onstart(void)
{
    g_script_map = new E15_Tree;
	g_plugin_info.NotifyJson = NotifyJson;
	g_plugin_info.script_glue_by_suffix = func_script_glue_by_suffix;
	g_plugin_info.triger = 0;
	g_plugin_info.strategy_info = 0;
	g_plugin_info.CreateDB = func_db_Create;
	g_plugin_info.ReleaseDB = func_db_Release;

	ScriptSupportItemTi * si = (ScriptSupportItemTi *)g_script_map->GetItem(0,"lua",Create_Script_Api_Item);
	si->script->Init("E15_glue.lua.dll",0);

	si = (ScriptSupportItemTi *)g_script_map->GetItem(0,"py",Create_Script_Api_Item);
	si->script->Init("E15_glue.python.dll",0);

	g_script_db = new StrategyDB_Info;

	const char * runtime_data;
	g_script_db->Init("E15_db_sqlite.dll","../run_data/strategy.db",0,"","");
}

__attribute__((destructor)) void E15_StrategyModule_Dll_onstop(void)
{
    delete g_script_db;
    delete g_script_map;
}