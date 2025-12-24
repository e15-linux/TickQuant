#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>


#include "E15_console.h"
#include "E15_value.h"

#include "E15_debug.h"
#include "E15_log.h"

#include "E15_fsm.h"

#include "push_server.h"


class E15_App : public E15_ConsoleApp
{
public:
	E15_App();

	virtual int OnInit(int argc,char * argv[]);
	virtual void OnDestroy();

public:
	E15_Log    m_log;

	E15_Socket *m_socket;

	Push_Server * m_server;
};


