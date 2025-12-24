#include <string.h>
#include <stdlib.h>

#include "E15_system.h"

const char * protocal_prefix[] = 
{
	"tcp://",
	"tcp6://",
	"udp://",
	"udp6://",
	"sms://",
	"smk://",
	"smi://",
	"sma://",
	"sms6://",
	"smk6://",
	"smi6://",
	"sma6://"
};

const char * check_broker_addr(const char * addr ,long len,long *port_out,const char ** ip_out,int *ip_len)
{
	if( !addr )
		return 0;
	if( len < 0 )
		len = strlen(addr );

	if( len < 6 )
		return 0;

	int i = 0;
	int cnt = sizeof(protocal_prefix) / sizeof(const char *);
	const char * ip = 0;
	const char * port_start_ptr = 0;

	int index = 0;
	for( i=0; i< cnt; i++ )
	{
		ip = strstr(addr,protocal_prefix[i]);
		if( ip )
		{
			port_start_ptr = ip + strlen(protocal_prefix[i]);
			ip = port_start_ptr;
			index = i;
			break;
		}
	}

	if( !ip )
		return 0;

	if( !port_start_ptr )
		return 0;

	const char * port_end = port_start_ptr + (strlen(port_start_ptr) - 1);

	if( index > 3 )
	{
		while( port_end > port_start_ptr )
		{
			if( *port_end == '/')
			{
				port_end--;
				break;
			}
			port_end--;
		}
		//商密格式
	}

	const char * port_ptr = port_end;
	while( port_ptr > port_start_ptr )
	{
		if( *port_ptr == ':')
			break;
		port_ptr--;
	}
	if( port_ptr == port_start_ptr )
		return 0;

	if( ip_len )
	{
		*ip_len = port_ptr - ip;
	}

	if( port_ptr[0] == ':')
		port_ptr++;

	if( port_out )
	{
		*port_out = atol(port_ptr);
	}
	if( ip_out )
	{
		*ip_out = ip;
	}

	return addr;
}


const char * CheckServerAddr(const char * addr ,long len)
{
	return check_broker_addr(addr ,len,0,0,0);
}

