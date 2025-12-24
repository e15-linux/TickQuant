#ifndef __Ctrl_H
#define __Ctrl_H

#include "broker_ctrl.h"
#include "E15_queue.h"
#include "E15_tree.h"
#include "E15_ini.h"

class TimeCtrlFlag : public E15_QueueItem
{
public:
	unsigned char flag[25][60];
	const char * group_name;
public:
	TimeCtrlFlag();
	virtual ~TimeCtrlFlag();

};

typedef struct BrokerCtrlRes
{
	E15_Tree  tree;
	E15_Queue * item_list;
	E15_StringArray sa;
}BrokerCtrlRes;

class E15_BrokerCtrlHelper : public E15_BrokerCtrl
{
public:
	virtual void Init(const char * control_fn,const char * product_fn);
	virtual int  is_login_time(unsigned int day,unsigned int ms);
	virtual int  is_trade_time(const char * exchange,const char * product,unsigned int day,unsigned int ms);
	virtual int  subscribe_depth(int product_type);
	virtual unsigned int  get_open_time(const char * exchange,const char * product);
	virtual unsigned int  get_close_time(const char * exchange,const char * product);
	virtual unsigned int  get_night_time(const char * exchange,const char * product);
	virtual unsigned int  get_moning_time(const char * exchange,const char * product);
	virtual int is_class_type_enable(int class_type) ;
	virtual const   char * class_type_limit_info(int * class_cnt);
	virtual const char * GetName(int pt ,const char * exchange,const char * product,const char * name,const char * id);
	E15_MinuteMap * GetMinuteMap(const char * exchange,const char * product);
	virtual void SetApiVer(int api_ver);

public:
	E15_BrokerCtrlHelper();
	virtual ~E15_BrokerCtrlHelper();

	E15_BrokerCtrlParam param;

private:
	void do_time_item(int type,const char * name,const char * range);
	void do_login_week(const char * name,const char * range);
	void do_trade_group(const char * name,const char * range);

	void Init_Control(const char * fn);
	void Init_Product(const char * fn);
	void Init_MinuteMap(E15_Ini * ini);
private:
	union
	{
		struct
		{
			short login ;
			short trade;
		};
		unsigned int flag;
	}debug;

	TimeCtrlFlag login_flag[7];

	BrokerCtrlRes res;

	unsigned int login_day;
	unsigned int login_week;

	unsigned int trade_day;
	unsigned int trade_week;

	TimeCtrlFlag * def_flag;
	int subscribe_all;
	char subscribe_flag[256];
	char m_type_limit[256];
	int m_class_type_cnt;
	E15_Ini product_ini;
	int filter_mode; //合约过滤模式（0：不过滤，1：白名单，2：黑名单）

	int nick_id;
	E15_MinuteMap * minute_def;
	E15_Value broker_info_val;
};
#endif
