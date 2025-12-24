#include <string.h>

#include "E15_ini.h"
#include "E15_string.h"

#include "trade_safe.h"

void ReadBroker(E15_Ini * ini,E15_String * broker,E15_String * user,E15_String * pwd,const char * safe_pwd)
{
	const char * AccountName = 0;
	const char * AccountPwd = 0;

	AccountName = ini->ReadString("Account", "");
	AccountPwd = ini->ReadString("pwd", "");


	if( broker )
	{
		const char * BrokerID = 0;
		BrokerID = ini->ReadString("BrokerId", "");
		broker->Strcpy(BrokerID);
	}

	if( !safe_pwd )
	{
		user->Strcpy(AccountName);
		pwd->Strcpy(AccountPwd);
		return;
	}

	int safe_pwd_len = 32;
	E15_String sec_pwd;

	safe_pwd_len = strlen(safe_pwd);

	E15_String base64;
	base64.E15_64Decode(AccountName,strlen(AccountName));

	user->AES_Dec(base64.c_str(),base64.Length(),safe_pwd,safe_pwd_len);

	AccountName = user->c_str();

	base64.Reset();
	base64.E15_64Decode(AccountPwd,strlen(AccountPwd));

	sec_pwd.Addch('@',1);
	sec_pwd.Memcat(AccountName,strlen(AccountName));

	pwd->AES_Dec(base64.c_str(),base64.Length(),sec_pwd.c_str(),sec_pwd.Length());
}
