#include <stdlib.h>
#include <string.h>

#include "E15_ini.h"
#include "E15_string_array.h"
#include "E15_system.h"

#include "control.h"
#include "minute_map.h"

enum E15_BrokerCtrl_Type
{
	E15_BrokerCtrl_LoginTimeItem = 0,
	E15_BrokerCtrl_TradeTimeItem,
	E15_BrokerCtrl_TradeTimeGroup,
	E15_BrokerCtrl_ProductTime,
	E15_BrokerCtrl_ProductDefault,
	E15_BrokerCtrl_MinuteMapItem,
	E15_BrokerCtrl_MinuteMapGroup,
};

class TimeCtrlItem : public E15_QueueItem
{
public:
	struct
	{
		unsigned int hour;
		unsigned int min;
		unsigned int sec;
	}begin,end;

public:
	TimeCtrlItem(){};
	virtual ~TimeCtrlItem(){};

};

TimeCtrlFlag::TimeCtrlFlag()
{
	int i,j;
	for( i=0; i< 24 ; i++ )
	{
		for( j=0; j< 60; j++ )
			flag[i][j] = 0;
	}
	group_name = "";
}

TimeCtrlFlag::~TimeCtrlFlag()
{

}

E15_BrokerCtrlHelper::E15_BrokerCtrlHelper()
{
	res.item_list = new E15_Queue(0,0);
	debug.login = 1;
	debug.trade = 1;

	login_day = 0;
	login_week = 0;

	trade_day = 0;
	trade_week = 0;
	def_flag = &login_flag[0];

	param.need_auth = 1;
	param.amplification = 10000;
	param.CheckActionDay = 1;
	param.BullAndBearPos = 1;
	param.depth_reversible = 0;
	param.depth_deep = 1;
	param.batch_subscribe_limit = 512;
	param.api_ver_index = 0;
	param.QryClassifiedInstrument = 0;
	param.QryMarginCommissionType = -1;

	info = &param;
	broker = &broker_info_val;

	subscribe_all = 1;
	memset(subscribe_flag,0,sizeof(subscribe_flag));
	memset(m_type_limit,0,sizeof(m_type_limit));
	m_type_limit[1] = 1; //默认打开期货
	m_class_type_cnt = 2;
	filter_mode = 0;
	nick_id = 0;


	minute_def = new E15_MinuteMap_Helper;

	MimuteMapItem * mmi = new MimuteMapItem(8);
	mmi->minute[59] = 90000;
	res.item_list->PutTail(mmi);
	((E15_MinuteMap_Helper*)minute_def)->SetHour(8,mmi->minute);

	mmi = new MimuteMapItem(10);
	mmi->minute[15] = 101400;
	res.item_list->PutTail(mmi);

	((E15_MinuteMap_Helper*)minute_def)->SetHour(10,mmi->minute);

	mmi = new MimuteMapItem(11);
	mmi->minute[30] = 112900;
	res.item_list->PutTail(mmi);
	((E15_MinuteMap_Helper*)minute_def)->SetHour(11,mmi->minute);

	mmi = new MimuteMapItem(15);
	mmi->minute[0] = 145900;
	res.item_list->PutTail(mmi);
	((E15_MinuteMap_Helper*)minute_def)->SetHour(15,mmi->minute);

	mmi = new MimuteMapItem(20);
	mmi->minute[59] = 210000;
	res.item_list->PutTail(mmi);
	((E15_MinuteMap_Helper*)minute_def)->SetHour(20,mmi->minute);

	// mmi = new MimuteMapItem(23);
	// mmi->minute[0] = 225900;
	// res.item_list->PutTail(mmi);
	// ((E15_MinuteMap_Helper*)minute_def)->SetHour(23,mmi->minute);

	mmi = new MimuteMapItem(2);
	mmi->minute[30] = 22900;
	res.item_list->PutTail(mmi);
	((E15_MinuteMap_Helper*)minute_def)->SetHour(2,mmi->minute);

}

E15_BrokerCtrlHelper::~E15_BrokerCtrlHelper()
{
	delete res.item_list;
	delete minute_def;
}

//
int on_default_ctrl_item(const char * keyname,E15_String * raw,E15_Tree * tree)
{
	const char * range = raw->c_str();
	do
	{
		if( !range )
			break;
		E15_TreeItem * ti = tree->PeekItem(E15_BrokerCtrl_TradeTimeGroup, range);
		if( !ti )
			break;
		if( !ti->user_obj )
			break;
		TimeCtrlFlag * tcf = (TimeCtrlFlag*)ti->user_obj;		
		do
		{
			ti = tree->GetItem(E15_BrokerCtrl_ProductDefault, keyname);
			if( !ti )
				break;
			ti->user_obj = tcf;	
		}while(0);
		
	}while(0);
	return 0;
}

void E15_BrokerCtrlHelper::Init(const char * control_fn,const char * product_fn)
{
	Init_Control(control_fn);
	Init_Product(product_fn);
}

int on_minute_item(const char * keyname,E15_String * raw,BrokerCtrlRes * res)
{
	res->sa.Reset();
	res->sa.Split(raw,',',0);
	if( res->sa.Size() < 2 )
		return 0;

	unsigned int a = res->sa.At(0)->ToInt();

	unsigned int hour = (a / 10000) % 100;
	unsigned int minute = (a / 100) % 100;

	if( hour > 23 )
		return 0;
	if( minute > 59 )
		return 0;

	MimuteMapItem * minute_map = new MimuteMapItem(hour);
	res->item_list->PutTail(minute_map);
	unsigned int b = res->sa.At(1)->ToInt();
	minute_map->minute[minute] = b;

	E15_TreeItem * ti = res->tree.GetItem(E15_BrokerCtrl_MinuteMapItem,keyname);
	ti->user_obj = minute_map;
	return 0;
}


int on_minute_group(const char * keyname,E15_String * raw,BrokerCtrlRes * res)
{
	res->sa.Reset();
	res->sa.Split(raw,',',0);
	int cnt = res->sa.Size();
	if( cnt < 1 )
		return 0;

	E15_MinuteMap_HelperItem * h = new E15_MinuteMap_HelperItem;
	res->item_list->PutTail(h);
	E15_TreeItem * ti = res->tree.GetItem(E15_BrokerCtrl_MinuteMapGroup,keyname);
	ti->user_obj = h->helper;

	int i;
	E15_String * s;
	for(i=0; i< cnt; i++ )
	{
		s = res->sa.At(i);
		ti = res->tree.PeekItem(E15_BrokerCtrl_MinuteMapItem,s->c_str());
		if( !ti )
			continue;
		if( !ti->user_obj )
			continue;

		h->helper->SetHour( ((MimuteMapItem*)ti->user_obj)->hour,((MimuteMapItem*)ti->user_obj)->minute);
	}
	return 0;
}

void E15_BrokerCtrlHelper::Init_MinuteMap(E15_Ini * ini)
{
	if( !ini->SetSection("minute") )
		return;
	ini->Each((int (*)(const char *,E15_String *,void * tr))on_minute_item,&res);

	if( !ini->SetSection("minute.group") )
		return;

	ini->Each((int (*)(const char *,E15_String *,void * tr))on_minute_group,&res);
}

void E15_BrokerCtrlHelper::Init_Control(const char * fn)
{
	if( !fn )
		return;
	E15_Ini ini;
	if( ini.Read(fn) < 0 )
		return ;

	const char * need_auth = ini.ReadString("auth","yes");
	if( strcmp(need_auth,"no" ) == 0 )
		param.need_auth = 0;
	const char * BullAndBearPos = ini.ReadString("BullAndBearPos", "yes") ;
	if( strcmp(BullAndBearPos,"no" ) == 0 )
		param.BullAndBearPos = 0;
	const char * reversible = ini.ReadString("depth_reversible", "no") ;
	if( strcmp(reversible,"yes") == 0 )
		param.depth_reversible = 1;
	const char * CheckActionDay = ini.ReadString("CheckActionDay", "yes") ;
	if( strcmp(CheckActionDay,"no" ) == 0 )
		param.CheckActionDay = 0;

	ini.Read("QryMarginCommissionType",param.QryMarginCommissionType);
	ini.Read("QryClassifiedInstrument",param.QryClassifiedInstrument);

	ini.Read("amplification",param.amplification);
	ini.Read("depth_deep",param.depth_deep);
	ini.Read("batch_subscribe_limit",param.batch_subscribe_limit);

	if( param.depth_deep < 1)
		param.depth_deep = 1;


	const char * key;
	do
	{
		subscribe_all = 1;
		if( !ini.SetSection("depth.enable") )
			break;
		subscribe_all = 0;
		int flag_p;
		key = ini.GetFirstKey();
		while( key )
		{
			flag_p = 0;
			ini.Read(key,flag_p);
			if( flag_p > 0 && flag_p < 255 )
				subscribe_flag[flag_p] = 1;
			key = ini.GetNextKey();
		}
	} while (0);
	
	ini.SetSection("login");

	const char * dbg = ini.ReadString("debug","no");
	if( strcmp(dbg,"yes") ==0 )
		debug.login =1 ;
	else
		debug.login = 0;

	
	const char * range;

	if( ini.SetSection("login.item") )
	{
		key = ini.GetFirstKey();
		while( key )
		{
			range = ini.ReadString(key,0);
			do_time_item( E15_BrokerCtrl_LoginTimeItem, key,range );
			key = ini.GetNextKey();
		}

	}

	if( ini.SetSection("login.week") )
	{
		key = ini.GetFirstKey();
		while( key )
		{
			range = ini.ReadString(key,0);
			do_login_week( key,range );
			key = ini.GetNextKey();
		}
	}

//交易时间,用来过滤非正常合约行情
	ini.SetSection("trade");
	dbg = ini.ReadString("debug","no");
	if( strcmp(dbg,"yes") ==0 )
		debug.trade = 1 ;
	else
		debug.trade = 0 ;


	if( ini.SetSection("trade.item") )
	{
		key = ini.GetFirstKey();
		while( key )
		{
			range = ini.ReadString(key,0);
			do_time_item( E15_BrokerCtrl_TradeTimeItem, key,range );
			key = ini.GetNextKey();
		}
	}

	if( ini.SetSection("trade.group") )
	{
		key = ini.GetFirstKey();
		while( key )
		{
			range = ini.ReadString(key,0);
			do_trade_group( key,range );
			key = ini.GetNextKey();
		}
	}

	Init_MinuteMap(&ini);

	//产品交易时间
	ini.SetSection("product");
	//默认时间区间（新交易所，新品种上市）
	ini.Each((int (*)(const char *,E15_String *,void * ))on_default_ctrl_item,&res.tree);

	int i;
	const char * def_group = ini.ReadString("default","debug");
	int cnt = ini.GetChildSectionCount(0);

	for( i=0 ;i< cnt; i++ )
	{
		const char * sn = ini.GetChildSectionName(i);
		ini.SetSection("product.%s",sn);
		key = ini.GetFirstKey();
		while( key )
		{
			range = ini.ReadString(key,0);
			do
			{
				if( !range )
					break;

				do
				{
					//处理品种时间
					E15_TreeItem * ti = res.tree.PeekItem(E15_BrokerCtrl_TradeTimeGroup, range);
					if( !ti )
						break;
					if( !ti->user_obj )
						break;
					TimeCtrlFlag * tcf = (TimeCtrlFlag*)ti->user_obj;
					ti = res.tree.GetItem(E15_BrokerCtrl_ProductTime, key);
					if( !ti )
						break;
					ti->user_obj = tcf;
	
				} while (0);
				
			}while(0);

			key = ini.GetNextKey();
		}
		ini.ToParentSection();
	}

	E15_TreeItem * ti = res.tree.PeekItem(E15_BrokerCtrl_TradeTimeGroup, def_group);
	if( !ti )
	{
		return ;
	}
	def_flag = (TimeCtrlFlag *)ti->user_obj;
}

void E15_BrokerCtrlHelper::Init_Product(const char * fn)
{
	if( !fn )
		return;

	if( product_ini.Read(fn) < 0 )
		return ;

	int i;

	int type_index;

	if( product_ini.SetSection("types") )
	{
		for( i=0; i< 256; i++)
		{
			m_type_limit[i] =  0;
			m_class_type_cnt = 0;
		}

		const char * key = product_ini.GetFirstKey();
		while( key )
		{
			type_index = -1;
			product_ini.Read(key,type_index);

			if( type_index >= 0 )
			{
				type_index &= 0xff;
				m_type_limit[type_index] = 1;
				if( (type_index +1 ) > m_class_type_cnt )
					m_class_type_cnt = type_index + 1;
			}
			key = product_ini.GetNextKey();
		}
	}

	product_ini.SetSection("filter");
	product_ini.Read("mode",filter_mode);
	product_ini.Read("nick_id",nick_id);
}

int  E15_BrokerCtrlHelper::is_login_time(unsigned int day,unsigned int ms)
{
	if( debug.login )
		return 1;

	if( login_day != day )
	{
		login_day = day;
		login_week = E15_SystemApi::GetDayWeek(day) - 1;
	}

	unsigned int h = ms / 10000000;
	unsigned int m = (ms / 100000) % 100;

	if( h > 24 )
		return 0;
	if( m > 59 )
		return 0;
	return login_flag[login_week].flag[h][m];
}

int E15_BrokerCtrlHelper::is_class_type_enable(int class_type)
{
	if( class_type < 0 )
		return 0;
	if( class_type > 255 )
		return 0;
	return m_type_limit[class_type];
}

const   char * E15_BrokerCtrlHelper::class_type_limit_info(int * class_cnt)
{
	if( class_cnt )
		*class_cnt = m_class_type_cnt ;
	return m_type_limit;
}

const char * E15_BrokerCtrlHelper::GetName(int pt ,const char * exchange,const char * product,const char * name,const char * id)
{
	if( pt > 0xff )
		return 0;
	if( !m_type_limit[pt & 0xff] )
		return 0;

	const char * name_convert = 0;
	do
	{
		if( !product_ini.SetSection(exchange) )
			break;
		name_convert = product_ini.ReadString(product, 0);
		if( name_convert )
			name = name_convert;
	} while (0);
	

	if( !filter_mode )
		return name;

	//白名单，必须有配置
	return name_convert;
}

E15_MinuteMap * E15_BrokerCtrlHelper::GetMinuteMap(const char * exchange,const char * product)
{
	E15_TreeItem * ti = 0;
	do
	{
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductTime, product);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, exchange);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, ":default:");
	} while (0);
	
	if( !ti )
		return minute_def;
	
	TimeCtrlFlag * tcf = (TimeCtrlFlag*)ti->user_obj;
	ti = res.tree.PeekItem(E15_BrokerCtrl_MinuteMapGroup, tcf->group_name);
	if( !ti)
		return minute_def;
	return (E15_MinuteMap*)ti->user_obj;
}

unsigned int  E15_BrokerCtrlHelper::get_open_time(const char * exchange,const char * product)
{
	E15_TreeItem * ti = 0;
	do
	{
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductTime, product);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, exchange);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, ":default:");
	} while (0);
	
	if( !ti || !ti->user_obj )
		return 210000;

	if( ((TimeCtrlFlag*)ti->user_obj)->flag[21][0] )
		return 210000;
	if( ((TimeCtrlFlag*)ti->user_obj)->flag[9][0] )
		return 90000;
	if( ((TimeCtrlFlag*)ti->user_obj)->flag[9][30] )
		return 93000;

	return 210000;
}

unsigned int  E15_BrokerCtrlHelper::get_close_time(const char * exchange,const char * product)
{
	E15_TreeItem * ti = 0;
	do
	{
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductTime, product);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, exchange);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, ":default:");
	} while (0);
	
	if( !ti || !ti->user_obj )
		return 150000;

	if( ((TimeCtrlFlag*)ti->user_obj)->flag[15][15] )
		return 151500;

	return 150000;
}

unsigned int  E15_BrokerCtrlHelper::get_moning_time(const char * exchange,const char * product)
{
	E15_TreeItem * ti = 0;
	do
	{
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductTime, product);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, exchange);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, ":default:");
	} while (0);

	if( !ti || !ti->user_obj )
		return 90000;

	if( ((TimeCtrlFlag*)ti->user_obj)->flag[9][0] )
		return 90000; //09:00:00
	if( ((TimeCtrlFlag*)ti->user_obj)->flag[9][3] )
		return 93000;
	return 90000;
}

unsigned int  E15_BrokerCtrlHelper::get_night_time(const char * exchange,const char * product)
{
	E15_TreeItem * ti = 0;
	do
	{
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductTime, product);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, exchange);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, ":default:");
	} while (0);
	if( !ti || !ti->user_obj )
		return 230000;

	if( ((TimeCtrlFlag*)ti->user_obj)->flag[2][30] )
		return 23000; //02:30:00
	if( ((TimeCtrlFlag*)ti->user_obj)->flag[1][0] )
		return 10000;
	if( ((TimeCtrlFlag*)ti->user_obj)->flag[23][0] )
		return 230000;
	return 150000; //代表无夜盘
}

int  E15_BrokerCtrlHelper::is_trade_time(const char * exchange,const char * product,unsigned int day,unsigned int ms)
{
	if( debug.trade )
		return 1;

	unsigned int h = ms / 10000000;
	unsigned int m = (ms / 100000) % 100;

	if( h > 24 )
		return 0;
	if( m > 59 )
		return 0;

	if( !debug.login )
	{
		if( trade_day != day )
		{
			trade_day = day;
			trade_week = E15_SystemApi::GetDayWeek(day) - 1;
		}
		if( !login_flag[trade_week].flag[h][m] )
			return 0;
	}

	E15_TreeItem * ti = 0;
	do
	{
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductTime, product);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, exchange);
		if( ti )
			break;
		ti = res.tree.PeekItem(E15_BrokerCtrl_ProductDefault, ":default:");
	} while (0);
	
	if( !ti || !ti->user_obj )
		return def_flag->flag[h][m];

	return ((TimeCtrlFlag*)ti->user_obj)->flag[h][m];
}

int  E15_BrokerCtrlHelper::subscribe_depth(int product_type)
{
	if( subscribe_all )
		return 1;
	if( product_type < 0 )
		return 0;
	if( product_type > 255 )
		return 0;
	return subscribe_flag[product_type];
}

void E15_BrokerCtrlHelper::do_time_item(int type,const char * name,const char * range)
{
	if( !name )
		return ;
	if( !range )
		return ;

	E15_StringArray sa;
	sa.Split(range, '-', 1);
	if( sa.Size() != 2 )
		return ;

	E15_String * s = sa.At(0);
	if( s->Length() < 8 )
		return;
	const char * t1 = s->c_str();
	s = sa.At(1);
	if( s->Length() < 8 )
		return;
	const char * t2 = s->c_str();


	E15_TreeItem * ti = res.tree.GetItem(type, name);
	if( !ti )
		return ;
	if( ti->user_obj )
		return ;

	TimeCtrlItem * tci = new TimeCtrlItem;
	res.item_list->PutTail(tci);
	tci->begin.hour = ((t1[0] - '0') * 10 + (t1[1] - '0'));
	tci->begin.min  = ((t1[3] - '0') * 10 + (t1[4] - '0'));
	tci->begin.sec  = ((t1[6] - '0') * 10 + (t1[7] - '0'));

	tci->end.hour   = ((t2[0] - '0') * 10 + (t2[1] - '0'));
	tci->end.min    = ((t2[3] - '0') * 10 + (t2[4] - '0'));
	tci->end.sec    = ((t2[6] - '0') * 10 + (t2[7] - '0'));

	if( tci->begin.hour > 24 )
		tci->begin.hour = 24;
	if( tci->begin.min > 59 )
		tci->begin.min = 59;

	if( tci->end.hour > 24 )
		tci->end.hour = 24;
	if( tci->end.min > 59 )
		tci->end.min = 59;

	ti->user_obj = tci;
}

inline void update_time_flag(TimeCtrlFlag * flag,TimeCtrlItem * tci)
{
	unsigned int h;
	unsigned int m;
	do
	{
		if( tci->begin.hour > tci->end.hour )
			break ;
		if( tci->begin.hour == tci->end.hour )
		{
			//小时相等,时间只在分钟之间
			for( m = tci->begin.min;m <= tci->end.min; m++ )
			{
				flag->flag[tci->begin.hour][m] = 1;
			}
			break;
		}

		//首先是头一小时的剩余分钟
		for( m = tci->begin.min;m < 60; m++ )
		{
			flag->flag[tci->begin.hour][m] = 1;
		}
		//中间的每一分钟都有效
		for( h=tci->begin.hour + 1; h < tci->end.hour; h++ )
		{
			for( m = 0;m < 60; m++ )
			{
				flag->flag[h][m] = 1;
			}
		}
	//最后1小时的
		for( m = 0;m <= tci->end.min; m++ )
		{
			flag->flag[tci->end.hour][m] = 1;
		}
	}while(0);

}

void E15_BrokerCtrlHelper::do_login_week(const char * week,const char * range)
{
	int w = atoi(week);
	if( w < 1 )
		return ;
	if( w > 7 )
		return ;

	E15_TreeItem * ti;
	E15_StringArray sa;
	sa.Split(range,',',1);

	int cnt = sa.Size();
	for(int i = 0;i < cnt; i++)
	{
		const char * item = sa.At(i)->c_str();
		ti = res.tree.PeekItem(E15_BrokerCtrl_LoginTimeItem, item);
		if( !ti )
			continue;
		if( !ti->user_obj )
			continue ;

		TimeCtrlItem * tci = (TimeCtrlItem *)ti->user_obj;
		update_time_flag(&login_flag[w -1],tci);
	}
}


void E15_BrokerCtrlHelper::do_trade_group(const char * name,const char * range)
{
	E15_TreeItem * ti;
	ti = res.tree.GetItem(E15_BrokerCtrl_TradeTimeGroup, name);
	if( !ti )
		return ;
	if( ti->user_obj )
		return;
	TimeCtrlFlag * tcf = new TimeCtrlFlag;
	tcf->group_name = ti->Path();

	ti->user_obj = tcf;
	res.item_list->PutTail(tcf);

	E15_StringArray sa;
	sa.Split(range, ',',1);
	int cnt = sa.Size();

	for(int i = 0;i < cnt; i++)
	{
		const char * item = sa.At(i)->c_str();
		ti = res.tree.PeekItem(E15_BrokerCtrl_TradeTimeItem, item);
		if( !ti )
			continue;
		if( !ti->user_obj )
			continue ;
		TimeCtrlItem * tci = (TimeCtrlItem *)ti->user_obj;
		update_time_flag(tcf,tci);
	}
}

void E15_BrokerCtrlHelper::SetApiVer(int api_ver)
{
	param.api_ver_index = api_ver;
}

extern "C"
{
	E15_BrokerControl_API	E15_BrokerCtrl * CreateBrokerControl()
	{
		return new E15_BrokerCtrlHelper();
	}
};
