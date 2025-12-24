#include <string.h>

#include "E15_debug.h"

#include "strategy_handler.h"
#include "strategy_evt.h"

unsigned int ConvertTimeStr(const char * str)
{
	unsigned int ret = 0;

	int i;
	for( i=0; i< 8; i++)
	{
		if( str[i] >='0' && str[i] <='9' )
		{
			ret *=10;
			ret += str[i] - '0';
		}
	}
	return ret;
}

void StrategyHandler::InitLimit(const char * plugin_path)
{
	E15_String tc_file;
	E15_Ini tc;
	tc_file.Sprintf("%s/limit.ini",plugin_path);

	if( !tc.Read(tc_file.c_str() ) )
		return ;

	tc.SetSection("time.item");
	E15_TreeItem * ti;
	E15_StringArray sa;
	TradeTimeRangeNode * range;
	const char * data;
	const char * key = tc.GetFirstKey();

	//先处理单个时间区间
	while( key )
	{
		ti = m_tree.GetItem(0, key);
		if( !ti->user_obj )
		{
			range = new TradeTimeRangeNode;
			m_ranges->PutTail(range);

			ti->user_obj = &range->range;

			data = tc.ReadString(key,0);
			if( data )
			{
				sa.Split(data, '-',1);
				if( sa.Size() >1 )
				{
					range->range.begin = ConvertTimeStr(sa.At(0)->c_str()) * 1000;
					range->range.end = ConvertTimeStr(sa.At(1)->c_str() ) * 1000;
				}
				range->range.close = range->range.end;
				if( sa.Size() > 2 )
					range->range.end = ConvertTimeStr(sa.At(2)->c_str() ) * 1000;

			}
		}
		key = tc.GetNextKey();
	}

	//处理时间组合
	E15_TreeItem * gi;
	TradeTimeRangeGroup * group;
	tc.SetSection("time.group");
	key = tc.GetFirstKey();
	int i;
	int cnt;
	while( key )
	{
		do
		{
			data = tc.ReadString(key,0);
			if( !data )
				break;
			sa.Split(data, ',',1);
			cnt = sa.Size();
			if( cnt < 1 )
				break;

			gi = m_tree.GetItem(1, key);//group
			if( gi->user_obj )
				break;
			group = new TradeTimeRangeGroup(gi->Path());
			limit_group->PutTail(group);
			gi->user_obj = group;

			for( i=0; i< cnt; i++)
			{
				ti = m_tree.PeekItem(0,sa.At(i)->c_str() );
				if( ti )
					group->AddRange( (TradeTimeRange*)ti->user_obj);
			}
		}while(0);
		key = tc.GetNextKey();
	}

	//处理产品的独立配置
	E15_TreeItem * pi;
	tc.SetSection("time.product");
	key = tc.GetFirstKey();
	while( key )
	{
		do
		{
			data = tc.ReadString(key,0);
			if( !data )
				break;

			gi = m_tree.PeekItem(1, data );//group
			if( !gi )	//找到group
				break;
			if( !gi->user_obj)
				break;

			pi = m_tree.GetItem(2, key);//product
			pi->user_obj = gi->user_obj;
		}while(0);
		key = tc.GetNextKey();
	}

	tc.SetSection("撤单");
	tc.Read("open_limit",cancel_limit.open_limit);
	tc.Read("force_close",cancel_limit.force_close);

	E15_Debug::Printf(0, "撤单限制：超过%d 不开新仓，超过 %d 全部平仓 \n",cancel_limit.open_limit,cancel_limit.force_close);
}
