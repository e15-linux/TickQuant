#include "strategy_db.h"
#include "E15_system.h"
#include "E15_debug.h"

#include "E15_script_db.h"

StrategyDB_Info::StrategyDB_Info()
{
    db_dll = 0;
    db_default = 0;
    db_port = 0;
    cmd_list = new E15_Queue(1,0);
}

StrategyDB_Info::~StrategyDB_Info()
{
    delete db_default;
    delete cmd_list;
    if( db_dll )
        E15_SystemApi::UnloadDll(db_dll);
}

class Script_db_obj : public E15_QueueItem
{
public:
    E15_DB_Client * db;
public:
    Script_db_obj(){db = 0;}
    ~Script_db_obj()
    {
        if( !db )
            return;
        db->Close();
        delete db;
    }
};

int StrategyDB_Info::Init(const char * dll_name,const char * url,int port,const char * user,const char * pwd)
{
    db_dll = E15_SystemApi::LoadDll(dll_name);
    if( !db_dll )
        return 0;
    db_url = url;
    db_port = port;
    db_user = user;
    db_pwd = pwd;
    fCreate_DB_Client = (E15_DB_Client * (*)())E15_SystemApi::Function(db_dll ,"Create_DB_Client");
    if( fCreate_DB_Client )
    {
        db_default = fCreate_DB_Client();
        db_default->Open(db_url.c_str(),db_user.c_str(),db_pwd.c_str(),db_port);
        db_default->SetAutoCommit(0);
    }

    return 1;
}


void * StrategyDB_Info::Create(const void * app_data,int thd_index)
{
    if( !fCreate_DB_Client )
        return 0;
    if( !db_default )
        return 0;
    E15_DB_Client * db = 0;

    if( db_default->DB_Type() == 0 )
        db = db_default;
    else
    {
        db = fCreate_DB_Client();
        if( !db )
            return 0;
        db->Open(db_url.c_str(),db_user.c_str(),db_pwd.c_str(),db_port);
        db->SetAutoCommit(0);
        Script_db_obj * qi = new Script_db_obj;
        qi->db = db;
        cmd_list->PutTail(qi);
    }

    E15_Script_db_runtime * obj = new E15_Script_db_runtime;

    obj->api = get_E15_Script_db_api();
    obj->db = db;
    obj->cmd = db->CreateCmd();

    obj->request.input_json = 0;
    obj->request.input_array = 0;
    obj->request.input_field = 0;

    obj->log = new E15_Log(0);
    obj->log->SetTimeFormat(0, 1, 0);
    obj->req_index = 0;    

	obj->log->Init("debug_script_0", 100);    

    obj->cache.v1 = new E15_Value;
    obj->cache.v2 = new E15_Value;

    obj->cache.s1 = new E15_String;
    obj->cache.s2 = new E15_String;

    obj->cache.sa1 = new E15_StringArray;
    obj->cache.sa2 = new E15_StringArray;    

    return obj;
}

void StrategyDB_Info::Release(void * thd_data,const void * app_data,int thd_index)
{
    if( !thd_data )
        return;

    E15_Script_db_runtime * obj = (E15_Script_db_runtime*)thd_data;

    delete obj->cache.v1;
    delete obj->cache.v2;
    delete obj->cache.s1;
    delete obj->cache.s2;
    delete obj->cache.sa1;
    delete obj->cache.sa2;
    delete obj->log;
    delete obj;
}

