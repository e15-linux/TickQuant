#include <stdlib.h>

#include "E15_debug.h"
#include "admin_gw.h"

void PrintfServer(const char * cmd);
void RemoveServer(const char * cmd);

int main(int argc,char *argv[])
{
	TradeAdmin_Gw app;

	app.AddCmd("print_server","ps",PrintfServer,"显示交易服务器列表");
	app.AddCmd("remove_server","r",RemoveServer,"删除无效的服务器");

	app.Run(argc,argv);

	return 0;
}


