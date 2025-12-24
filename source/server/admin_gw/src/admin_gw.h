/*
 * Strategygw.h
 *
 *  Created on: 2017年7月12日
 *      Author: zhu
 */

#ifndef _Admin_Gw_H_
#define _Admin_Gw_H_

#include "E15_debug.h"
#include "E15_console.h"

#include "admin_server.h"

class E15_HttpPlugin;
class E15_HttpEmbed;

class TradeAdmin_Gw : public E15_ConsoleApp{
public:
	TradeAdmin_Gw();
	virtual ~TradeAdmin_Gw();

   virtual int OnInit(int argc,char * argv[]);
   virtual void OnDestroy();

   E15_Socket *m_socket;
   TradeAdminServer *server;

	E15_HttpPlugin * http_plugin;
	E15_HttpEmbed * http;
};

#endif /* _Admin_Gw_H_ */
