#include <string.h>
#include "depth_header.h"
#include "stock_data.h"

#define dia_depth_check(s,depth)\
do\
{\
	if( depth->base.uuid != 0 )\
		break;\
	s->Strcpy("----",4);\
	return ;\
}while(0)\

#define dia_sort_check(a,b,desc)\
do\
{\
	if( a->depth->base.uuid != 0 && b->depth->base.uuid !=0)\
		break;\
	if( a->depth->base.uuid > b->depth->base.uuid )\
		return -1;\
	if( a->depth->base.uuid < b->depth->base.uuid ) \
		return 1;\
	int x = strcmp(a->nick_id,b->nick_id);\
	return x*desc;\
	return 0;\
}while(0)\

void dia_depth_Tradingday(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%u-%02u-%02u",depth->base.nTradeDay/10000,(depth->base.nTradeDay/100)%100,depth->base.nTradeDay%100);
}

void dia_depth_InstrumentID(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	s->Sprintf("%s",ins->nick_id);
}

int sort_depth_InstrumentID(E15_QIF_Instrument * a, E15_QIF_Instrument * b,int desc)
{
	dia_sort_check(a,b,desc);
	if( a->product != b->product )
	{
		int x = strcmp(a->nick_id,b->nick_id);
		if( x > 0 )
			return desc;
		if( x < 0 )
			return -desc;
		return 0;
	}

	if( a->info->base->ExpireDate > b->info->base->ExpireDate)
		return desc;
	if( a->info->base->ExpireDate < b->info->base->ExpireDate)
		return -desc;
	return 0;
}

void dia_depth_Name(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	s->Sprintf("%s",ins->info->product->name);
}



void dia_depth_UpdateTime(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%02d:%02d:%02d.%03d",
			depth->base.nTime /10000000,
			(depth->base.nTime /100000) % 100,
			(depth->base.nTime /1000) % 100,
			(depth->base.nTime %1000)
		);
}


#define dia_depth_do_price(depth,price) \
do\
{\
	if( depth->base.uuid == 0 )\
	{\
		s->Strcpy("----",4);\
		break;\
	}\
	if( ins->info->product )\
	{\
		s->FormatPrice(price, ins->info->product->magnification, ins->info->product->rounded);\
		break;\
	}\
	if( price % 10000 )\
		s->Sprintf("%.4f",((double)price) / 10000);\
	else\
	s->Sprintf("%lld",price/ 10000 );\
}while(0);


void dia_depth_LastPrice (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->base.nPrice);
}

int color_depth_LastPrice(E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	return depth->base.nPrice - ins->pre_tick->base.nPrice;
}

int sort_depth_LastPrice (E15_QIF_Instrument * a,E15_QIF_Instrument * b,int desc)
{
	dia_sort_check(a,b,desc);
	if( a->depth->base.nPrice == b->depth->base.nPrice )
		return 0;
	if( a->depth->base.nPrice > b->depth->base.nPrice )
		return desc;
	return -desc;
//	return desc*(a->depth->base.nPrice - b->depth->base.nPrice);
}

void dia_depth_OpenPrice (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->fix.OpenPrice);
}

int color_depth_OpenPrice (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	return depth->fix.OpenPrice - ins->pre_tick->fix.PreSettlementPrice;
}


void dia_depth_HighestPrice (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->base.dyn.HighestPrice);
}

int color_depth_HighestPrice (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	return depth->base.dyn.HighestPrice - ins->pre_tick->fix.PreSettlementPrice;
}

void dia_depth_LowestPrice (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->base.dyn.LowestPrice);
}

int color_depth_LowestPrice (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	return depth->base.dyn.LowestPrice - ins->pre_tick->fix.PreSettlementPrice;
}

void dia_depth_Volume (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%lld",depth->base.iVolume);
}

int sort_depth_Volume (E15_QIF_Instrument * a,E15_QIF_Instrument * b,int desc)
{
	dia_sort_check(a,b,desc);
	if( a->depth->base.iVolume == b->depth->base.iVolume )
		return 0;
	if( a->depth->base.iVolume > b->depth->base.iVolume )
		return desc;
	return -desc;
}

void dia_depth_OpenInterest (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%u",depth->base.OpenInterest);
}

int sort_depth_OpenInterest (E15_QIF_Instrument * a,E15_QIF_Instrument * b,int desc)
{
	dia_sort_check(a,b,desc);
	if( a->depth->base.OpenInterest == b->depth->base.OpenInterest )
		return 0;
	if( a->depth->base.OpenInterest > b->depth->base.OpenInterest )
		return desc;
	return -desc;
}

void dia_depth_BidPrice1 (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->base.bid_ask.Bid);
}

int color_depth_BidPrice1 (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	return depth->base.bid_ask.Bid - ins->pre_tick->base.bid_ask.Bid;

}

void dia_depth_BidVolume1 (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%u",depth->base.bid_ask.BidVolume);
}

int color_depth_BidVolume1 (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	return depth->base.bid_ask.BidVolume - ins->pre_tick->base.bid_ask.BidVolume;
}

void dia_depth_AskPrice1 (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->base.bid_ask.Ask);
}

int color_depth_AskPrice1 (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	return depth->base.bid_ask.Ask - ins->pre_tick->base.bid_ask.Ask;
}

void dia_depth_AskVolume1 (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%u",depth->base.bid_ask.AskVolume);
}

int color_depth_AskVolume1 (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	return depth->base.bid_ask.AskVolume - ins->pre_tick->base.bid_ask.AskVolume;
}

void dia_depth_Turnover (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%lld",depth->base.iTurnover/10000);
}

void dia_depth_UpperLimitPrice (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->base.dyn.UpperLimitPrice);
}

int color_depth_UpperLimitPrice (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	return 1;
}

void dia_depth_LowerLimitPrice (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->base.dyn.LowerLimitPrice);
}

int color_depth_LowerLimitPrice (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	return -1;
}


void dia_depth_AveragePrice (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%.4f",((double)depth->base.dyn.AveragePrice) / 10000);
}

void dia_depth_PreSettlementPrice (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->fix.PreSettlementPrice);
}

void dia_depth_PreClosePrice (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,depth->fix.PreClose);
}

void dia_depth_PreOpenInterest (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%u",depth->fix.PreOpenInterest);
}


void dia_depth_ExchangeID (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	s->Sprintf("%s",ins->info->product->exchange);
}


void dia_depth_ProductID (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	s->Sprintf("%s",ins->product->id);
}

void dia_depth_Multiple(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	s->Sprintf("%u",ins->info->product->Multiple);
}

void dia_depth_DeltaPrice(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	if( !depth )
		depth = ins->depth;
	dia_depth_do_price(depth,ins->info->product->price_tick);
}

void  dia_depth_DeltaPrice1 (E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)//{"涨跌幅",
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	if( depth->fix.PreSettlementPrice == 0 )
	{
		s->Sprintf("----");
		return;
	}

	double x = (depth->base.nPrice - depth->fix.PreSettlementPrice)*100;
	x /= depth->fix.PreSettlementPrice;
	s->Sprintf("%.2f",x);
}


int sort_depth_DeltaPrice1 (E15_QIF_Instrument * a,E15_QIF_Instrument * b,int desc)
{
	dia_sort_check(a,b,desc);
	double x = (a->depth->base.nPrice - a->depth->fix.PreSettlementPrice)*100;
	x /= a->depth->fix.PreSettlementPrice;

	double y = (b->depth->base.nPrice - b->depth->fix.PreSettlementPrice)*100;
	y /= b->depth->fix.PreSettlementPrice;
	if( x > y )
		return desc;
	if( x < y )
		return -desc;
	return 0;
}

int color_depth_DeltaPrice (E15_QIF_Instrument * ins,const MarketDepthData2 * depth)//{"涨跌幅",
{
	if( !depth )
		depth = ins->depth;
	if( depth->fix.PreSettlementPrice == 0 )
		return 0;

	return depth->base.nPrice - depth->fix.PreSettlementPrice;
}


int sort_depth_DeltaPrice2 (E15_QIF_Instrument * a,E15_QIF_Instrument * b,int desc)
{
	dia_sort_check(a,b,desc);
	long long x = a->depth->base.nPrice - a->depth->fix.PreSettlementPrice;
	long long y = b->depth->base.nPrice - b->depth->fix.PreSettlementPrice;
	if( x > y)
		return desc;
	if( x < y )
		return -desc;
	return 0;
}

void dia_depth_DeltaPrice2(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"涨跌值",
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);

	long long x = depth->base.nPrice - depth->fix.PreSettlementPrice;

	dia_depth_do_price(depth,x);
}
//相对变化
void dia_depth_DeltaPos(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"增减仓",
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	long long x = (long long)depth->base.OpenInterest - depth->fix.PreOpenInterest;
	s->Sprintf("%lld",x);
	//s->Sprintf("%lld",ins->delta->pos);
}

int color_depth_DeltaPos(E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"增减仓",
{
	if( !depth )
		depth = ins->depth;
	long long x = (long long)depth->base.OpenInterest - depth->fix.PreOpenInterest;
	return x;
}

int sort_depth_DeltaPos(E15_QIF_Instrument * a , E15_QIF_Instrument * b,int desc) //{"增减仓",
{
	dia_sort_check(a,b,desc);
	long long x = (long long)a->depth->base.OpenInterest - a->depth->fix.PreOpenInterest;
	long long y = (long long)b->depth->base.OpenInterest - b->depth->fix.PreOpenInterest;
	if( x > y )
		return desc;
	if( x < y )
		return -desc;
	return 0;
}


void dia_depth_DeltaBid(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"买成交",
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%d",ins->delta->bid);
}

int color_depth_DeltaBid(E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"买成交",
{
	return ins->delta->bid;
}

void dia_depth_DeltaAsk(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"卖成交",
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%d",ins->delta->ask);
}

int color_depth_DeltaAsk(E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"卖成交",
{
	return ins->delta->ask;
}


void dia_depth_DeltaChange(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"换手量",
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%d",ins->delta->turnover);
}

int color_depth_DeltaChange(E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"换手量",
{
	return ins->delta->turnover;

}


void dia_depth_DeltaOpen(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"双开",
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%d",ins->delta->open_close);
}

int color_depth_DeltaOpen(E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"双开",
{
	return ins->delta->open_close;
}

void dia_depth_DeltaBidCancel(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"买撤",
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%d",ins->delta->cancel.bid);
}

int color_depth_DeltaBidCancel(E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"买撤",
{
	return ins->delta->cancel.bid;
}

void dia_depth_DeltaAskCancel(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"卖撤",
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%d",ins->delta->cancel.ask);
}

int color_depth_DeltaAskCancel(E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //{"卖撤",
{
	return ins->delta->cancel.ask;
}

void dia_depth_TickVol(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //现手
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%d",depth->base.tick_volume);
}

int color_depth_TickVol(E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //现手
{
	if( !depth )
		depth = ins->depth;
	return depth->base.tick_volume - ins->pre_tick->base.tick_volume;
}

//仓差
void dia_depth_TickPos(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //仓差
{
	if( !depth )
		depth = ins->depth;
	dia_depth_check(s,depth);
	s->Sprintf("%d",ins->delta->pos);
}

int color_depth_TickPos(E15_QIF_Instrument * ins,const MarketDepthData2 * depth) //仓差
{
	return ins->delta->pos;
}

void dia_depth_Nothing(E15_String * s,E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{

}

int depth_color_def(E15_QIF_Instrument * ins,const MarketDepthData2 * depth)
{
	return 0;
}


const header_func_map l_header_list[] =
{
	{"__xxx__",dia_depth_Nothing,depth_color_def,0,0,1},
	{"交易所",dia_depth_ExchangeID,depth_color_def,0,0,1},
	{"产品",dia_depth_ProductID,depth_color_def,0,0,1},
	{"乘数",dia_depth_Multiple,depth_color_def,0,1,2 },
	{"阶梯价",dia_depth_DeltaPrice,depth_color_def,0,1,2 },
	{"合约",dia_depth_InstrumentID,depth_color_def,sort_depth_InstrumentID,1,1},
	{"交易日",dia_depth_Tradingday,depth_color_def,0,0,2},
	{"时间",dia_depth_UpdateTime,depth_color_def,0,-1,0},
	{"最新价",dia_depth_LastPrice,color_depth_LastPrice,sort_depth_LastPrice,1,0},
	{"开盘价",dia_depth_OpenPrice ,color_depth_OpenPrice,0,1,2 },
	{"收盘价",dia_depth_LastPrice ,color_depth_LastPrice,sort_depth_LastPrice,1,0 },
	{"最高价",dia_depth_HighestPrice ,color_depth_HighestPrice,0,1,0},
	{"最低价",dia_depth_LowestPrice,color_depth_LowestPrice,0,1,0 },
	{"成交量",dia_depth_Volume ,depth_color_def,sort_depth_Volume,1,0 },
	{"持仓量",dia_depth_OpenInterest ,depth_color_def,sort_depth_OpenInterest,1,0},
	{"买1价",dia_depth_BidPrice1,color_depth_BidPrice1,0,1,0},
	{"买1量",dia_depth_BidVolume1 ,color_depth_BidVolume1,0,1,0},
	{"卖1价",dia_depth_AskPrice1,color_depth_AskPrice1,0,1,0 },
	{"卖1量",dia_depth_AskVolume1,color_depth_AskVolume1,0,1,0 },
	{"成交额",dia_depth_Turnover,depth_color_def,0,1,0},
	{"涨停价",dia_depth_UpperLimitPrice,color_depth_UpperLimitPrice,0,1,2 },
	{"跌停价",dia_depth_LowerLimitPrice,color_depth_LowerLimitPrice,0,1,2  },
	{"均价",dia_depth_AveragePrice,depth_color_def,0,1,0 },
	{"昨结价",dia_depth_PreSettlementPrice,depth_color_def,0,1,2},
	{"昨收盘",dia_depth_PreClosePrice,depth_color_def,0,1,2 },
	{"昨持仓",dia_depth_PreOpenInterest ,depth_color_def,0,1,2 },
	{"涨跌幅",dia_depth_DeltaPrice1,color_depth_DeltaPrice,sort_depth_DeltaPrice1,1,0},
	{"涨跌值",dia_depth_DeltaPrice2,color_depth_DeltaPrice,sort_depth_DeltaPrice2,1,0 },
	//相对变化
	{"现手",dia_depth_TickVol,color_depth_TickVol,0,1,0 },
	{"增减仓",dia_depth_DeltaPos,color_depth_DeltaPos,sort_depth_DeltaPos,1,0 },
	{"仓差",dia_depth_TickPos,color_depth_TickPos,0,1,0 },
	{"主买",dia_depth_DeltaBid,color_depth_DeltaBid,0,1,0  },
	{"主卖",dia_depth_DeltaAsk,color_depth_DeltaAsk,0,1,0  },
	{"换手",dia_depth_DeltaChange,color_depth_DeltaChange,0,1,0  },
	{"双开",dia_depth_DeltaOpen,color_depth_DeltaOpen,0,1,0 },
	{"买撤",dia_depth_DeltaBidCancel,color_depth_DeltaBidCancel,0,1,0  },
	{"卖撤",dia_depth_DeltaAskCancel,color_depth_DeltaAskCancel,0,1,0 },
	{"名称",dia_depth_Name,depth_color_def,0,0,1 },

};

void InitDiaHeadFunc(E15_Tree * header)
{
	E15_TreeItem * ti;
	int cnt = sizeof(l_header_list) / sizeof(header_func_map);
	for( int i=0; i< cnt; i++ )
	{
		ti = header->GetItem(0, l_header_list[i].name);
		ti->user_obj = (void *)&l_header_list[i];
	}
}
