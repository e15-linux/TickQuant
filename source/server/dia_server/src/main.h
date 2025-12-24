#include "E15_console.h"

#include "E15_debug.h"
#include "E15_log.h"


class E15_Socket;
class Data_Server;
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
	Data_Server  * m_server;
    E15_Log    m_log;
	E15_HttpPlugin * http_plugin;
	E15_HttpEmbed * http;
};


