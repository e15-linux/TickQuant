#include "E15_console.h"

#include "E15_debug.h"
#include "E15_log.h"
#include "E15_db_module_api.h"
#include "db_callback.h"

class E15_Socket;
class Client_Mgr;
class E15_HttpPlugin;
class E15_HttpEmbed;

class E15_App : public E15_ConsoleApp
{
public:
    E15_App();

    virtual int OnInit(int argc,char * argv[]);
    virtual void OnDestroy();

public:
	E15_Socket * m_socket;
	Client_Mgr  * m_server;
	E15_Log    m_log;
    E15_DB_Module * db_module;
    DBCallbackHelper m_cb;

	E15_HttpPlugin * http_plugin;
	E15_HttpEmbed * http;	
    
};


