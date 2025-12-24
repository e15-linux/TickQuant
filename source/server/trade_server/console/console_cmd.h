#ifndef __Console_Cmd_H
#define __Console_Cmd_H

void PrintfStrategy(const char * cmd,void * p);
void PrintfVolume(const char * cmd,void * p);
void PrintfProduct(const char * cmd,void * p);
void PrintfInstrument(const char * cmd,void * p);
void SetStrategy(const char * cmd,void * p);
void SetVolume(const char * cmd,void * p);

void PluginCmd(const char * cmd,void * p);

void plugin_EnableOpen(const char * cmd,void * p);
void plugin_DisableOpen(const char * cmd,void * p);

void plugin_EnableUserOpen(const char * cmd,void * p);
void plugin_DisableUserOpen(const char * cmd,void * p);

void PrintOrder(const char * cmd,void * p);
void CancelOrder(const char * cmd,void * p);

void PrintSwitch(const char * cmd,void * p);
void PrintDepth(const char * cmd,void * p);
void PrintInstrument(const char * cmd,void * p);
void PrintDominant(const char * cmd,void * p);

void ListUser(const char * cmd,void * obj);
void SelectUser(const char * cmd,void * p);
void AddUser(const char * cmd,void * p);
void Login(const char * cmd,void * p);
void Restart(const char * cmd,void * p);

void SetInitMoney(const char * cmd,void * p);
void PositionInfo(const char * cmd,void * p);
void PrintRate(const char * cmd,void * p);

void OpenBuy(const char * cmd,void * p);
void OpenSell(const char * cmd,void * p);
void CloseBuy(const char * cmd,void * p);
void CloseSell(const char * cmd,void * p);
void CloseAll( const char * cmd,void *p);

void TradeHistory(const char * cmd,void * p);

void ListTask(const char * cmd,void * p);

void CloseTask(const char * cmd,void * p);
void RemoveTask(const char * cmd,void * p);
void OpenTask(const char * cmd,void * p); //手动补仓，或者测试开策略仓
void UpdateDominant(const char * cmd,void * p);

#endif
