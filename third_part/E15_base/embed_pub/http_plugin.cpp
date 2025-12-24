#include "E15_system.h"
#include "http_plugin.h"


E15_HttpPlugin::E15_HttpPlugin()
{
    dll= 0;
    func = 0;
}

E15_HttpPlugin::~E15_HttpPlugin()
{
    if( !dll )
        return;
    E15_SystemApi::UnloadDll(dll);
}


void E15_HttpPlugin::Init(const char * embed_dll)
{
    if( dll )
        return;
    dll = E15_SystemApi::LoadDll(embed_dll);
    if( !dll )
        return;

    func = (E15_HttpEmbed * (*)())E15_SystemApi::Function(dll,"E15_HttpEmbed_Create");
}

E15_HttpEmbed * E15_HttpPlugin::CreateEmbed()
{
    if( !func )
        return 0;
    return func();
}
