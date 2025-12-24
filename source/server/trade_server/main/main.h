#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

#include "E15_console.h"
#include "E15_value.h"

#include "E15_debug.h"
#include "E15_log.h"
#include "E15_ini.h"

#include "trade_server.h"

#include "trade_inf.h"

#include "stock_modules.h"

class E15_Socket;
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
	E15_TradeServer  * m_server;

	E15_StockModuleBundle bundle;

	E15_Log    m_log;
	E15_String m_ext;

	E15_Ini m_inf;

private:	
	E15_HttpPlugin * http_plugin;
	E15_HttpEmbed * http;
};


