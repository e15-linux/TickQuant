#include "E15_c_system.h"
#include "E15_script_glue.h"

E15_script_glue_api * g_script_api = 0;
void * script_plugin_so = 0;

__attribute__((constructor)) void E15_db_lua_onstart(void)
{
    do
    {
        script_plugin_so = E15_system_api->LoadDll("E15_glue.lua.dll");
        if( !script_plugin_so )
            break;
        E15_script_glue_api * (*func)() = (E15_script_glue_api * (*)()) E15_system_api->Function(script_plugin_so, "get_E15_script_glue_api");
        if( !func )
            break;
        g_script_api = func();
    } while (0);
}

__attribute__((destructor)) void E15_db_lua_onstop(void)
{
    E15_system_api->UnloadDll(script_plugin_so);       
}
