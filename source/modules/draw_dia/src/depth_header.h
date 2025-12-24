#ifndef __Depth_Header_H
#define __Depth_Header_H

#include "E15_string_array.h"
#include "stock_data.h"
#include "instrument_mgr.h"

typedef void (*do_depth_fmt)(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth);
typedef int (*do_depth_color)(E15_QIF_Instrument * ins,const MarketDepthData2 * depth);

void dia_depth_Nothing(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth);
void InitDiaHeadFunc(E15_Tree * header);



struct header_func_map
{
	const char * name;
	do_depth_fmt pfunc;
	do_depth_color fcolor;
	int (*fsort)(E15_QIF_Instrument * a, E15_QIF_Instrument * b,int desc);
	short	algin;
	int		fix; //0：动态变动，1固定不变，2：交易日固定不变
};

class DiaDepth_HeaderItem : public E15_QueueItem
{
public:
	header_func_map *info;
	//int offset; //开始位置
	int width;
	int update; //是否被更新
	short max_chars; //最大字符数量
	E15_StringArray data;

	int max_width;//该列需要的最大宽度
	int sort_type;
	E15_String name;

};

#endif
