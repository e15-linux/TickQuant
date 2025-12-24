#ifndef __Strategy_DB_H
#define __Strategy_DB_H

#include "E15_db_client.h"

//#include "E15_script_db.h"

class StrategyDB_Info
{
public:
    StrategyDB_Info();
    ~StrategyDB_Info();

public:
    E15_DB_Client * db_default;
    E15_String      db_url;
    int             db_port;
    E15_String      db_user;
    E15_String      db_pwd;

    int Init(const char * dll_name,const char * db_url,int port,const char * db_user,const char * pwd);
    void * Create(const void * app_data,int thd_index);
    void Release(void * thd_data,const void * app_data,int thd_index);

private:

    void * db_dll;
    E15_DB_Client * (*fCreate_DB_Client)(void );

    E15_Queue * cmd_list;

};

#endif