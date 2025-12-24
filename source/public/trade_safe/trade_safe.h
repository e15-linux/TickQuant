#ifndef __Trade_Safe_H
#define __Trade_Safe_H

class E15_Ini;
class E15_String;

void ReadBroker(E15_Ini * ini,E15_String * broker,E15_String * user,E15_String * pwd,const char * safe_pwd);

#endif
