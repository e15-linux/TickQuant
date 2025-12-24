#ifndef __Strategy_Limit_H
#define __Strategy_Limit_H

#include "E15_tree.h"
#include "E15_value.h"


struct E15_TradeLimitData
{
	int buy;	//多
	int sell;	//空
	int over;	//加仓
	E15_TradeLimitData()
	{
		buy = 0;
		sell = 0;
		over = 0;
	}
};

typedef struct E15_TradeLimitLevelData
{
	E15_TradeLimitData normal;
	E15_TradeLimitData dominant;
	E15_TradeLimitData minor;
}E15_TradeLimitLevelData;


class E15_StrategyLimit : public E15_Object
{
public:
	E15_StrategyLimit();
	virtual ~E15_StrategyLimit();

public:
	unsigned int id;
	E15_Tree  m_data;

	struct
	{
		//方向控制
		struct
		{
			unsigned int buy;	//多的开关
			unsigned int sell;	//空的开关
			unsigned int over;	//加仓开关
		}main;
		//合约级别控制
		struct
		{
			unsigned int dominat; //主力
			unsigned int minor;	  //次主力
			unsigned int normal;	  //非主力
		}product;
		//当合约或品种都未配置时，全局数量,一般策略全为1,交易为0（即交易必须显式配置）
		struct
		{
			unsigned int buy;	//多仓默认量
			unsigned int sell;	//空仓默认量
			unsigned int over;	//加仓默认量
		}volume;		
	}ctrl; //总控制开关

	E15_String m_name;	//名称
	E15_String m_desc;	//描述
};

int open_disable(E15_TradeLimitData * limit);

E15_Object * Create_StrategyLimit(void *);


#endif
