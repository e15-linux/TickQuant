#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

#include "E15_console.h"

#include "E15_debug.h"
#include "E15_log.h"

#include "quote_server.h"

class E15_Socket;
class E15_TradeModule;
class E15_TradeTriger;
class E15_HttpPlugin;

class E15_App : public E15_ConsoleApp
{
public:
    E15_App();

    virtual int OnInit(int argc,char * argv[]);
    virtual void OnDestroy();

public:
	E15_Socket * 	m_socket;
	Quote_Server  * m_server;
	E15_HttpPlugin * http_plugin;
	E15_HttpEmbed * http;

	E15_TradeModule			*trade;		//柜台交易模块
	E15_TradeTriger			*trade_triger;//

	E15_Log    m_log;

};


