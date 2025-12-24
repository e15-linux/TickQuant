#include "E15_system.h"
#include "E15_debug.h"

#include "script_support.h"


ScriptSupportItem::ScriptSupportItem()
{
    api = 0;
    script_plugin_so = 0;
}

ScriptSupportItem::~ScriptSupportItem()
{
    if( !script_plugin_so )
        return;
    if( api )
        api->base->UnInit();
    E15_SystemApi::UnloadDll(script_plugin_so);
    script_plugin_so = 0;
}

E15_script_glue_api * ScriptSupportItem::Init(const char * dll_file,E15_script_share * share)
{
    if( script_plugin_so )
    {
        E15_SystemApi::UnloadDll(script_plugin_so);
        script_plugin_so = 0;
        api = 0;
    }
    script_plugin_so = E15_SystemApi::LoadDll(dll_file);
    if( !script_plugin_so )
    {
        E15_Debug::Log(0,"插件=%s 加载失败\n",dll_file);
        E15_Debug::Printf(0,"插件=%s 加载失败\n",dll_file);
        return 0;
    }
    E15_script_glue_api * (*func)() = (E15_script_glue_api * (*)()) E15_SystemApi::Function(script_plugin_so, "get_E15_script_glue_api");
    if( !func )
    {
        E15_Debug::Log(0,"插件=%s 不是有效的E15_glue( no get_E15_script_glue_api function)\n",dll_file);
        E15_Debug::Printf(0,"插件=%s 不是有效的E15_glue( no get_E15_script_glue_api function)\n",dll_file);
        return 0;
    }
    api = func();
    if( api )
        api->base->Init(share);
    return api;
}
