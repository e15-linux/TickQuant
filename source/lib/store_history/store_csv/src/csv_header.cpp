#include "csv_header.h"
#include "stock_data.h"
#include "ins_map.h"

void csv_Tradingday(InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%u,",depth->base->nTradeDay);
}

void csv_InstrumentID(InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%s,",info->info.nick_id);
}

void csv_UpdateTime(InstrumentInfo * info,const MarketDepthFull * depth)
{
	if( info->time_fmt )
		info->csv->Printf("%02d:%02d:%02d.%03d,",
			depth->base->nTime /10000000,
			(depth->base->nTime /100000) % 100,
			(depth->base->nTime /1000) % 100,
			(depth->base->nTime %1000)
		);
	else
		info->csv->Printf("%09d,",depth->base->nTime);

}

void csv_UpdateMillisec(InstrumentInfo * info,const MarketDepthFull * depth)
{

}

#define csv_do_price(price) \
do\
{\
if( info->product )\
{\
	E15_String p;\
	p.FormatPrice(price, info->product->info.magnification, info->product->info.rounded);\
	info->csv->Printf("%s,",p.c_str() );\
	break;\
}\
if( price % 10000 )\
	info->csv->Printf("%.4f,",((double)price) / 10000);\
else\
	info->csv->Printf("%lld,",price/ 10000 );\
}while(0);


void csv_LastPrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->base->nPrice);
}

void csv_OpenPrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->fix->OpenPrice);
}

void csv_ClosePrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->base->nPrice);
}

void csv_HighestPrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->base->dyn.HighestPrice);
}

void csv_LowestPrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->base->dyn.LowestPrice);
}

void csv_Volume (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%lld,",depth->base->iVolume);
}

void csv_OpenInterest (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%u,",depth->base->OpenInterest);
}

void csv_BidPrice1 (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->base->bid_ask.Bid);
}

void csv_BidVolume1 (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%u,",depth->base->bid_ask.BidVolume);
}

void csv_AskPrice1 (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->base->bid_ask.Ask);
}

void csv_AskVolume1 (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%u,",depth->base->bid_ask.AskVolume);
}

void csv_Turnover (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%lld,",depth->base->iTurnover/10000);
}

void csv_UpperLimitPrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->base->dyn.UpperLimitPrice);
}

void csv_LowerLimitPrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->base->dyn.LowerLimitPrice);
}

void csv_AveragePrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%.4f,",((double)depth->base->dyn.AveragePrice) / 10000);
}

void csv_PreSettlementPrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->fix->PreSettlementPrice);
}

void csv_SettlementPrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->fix->SettlementPrice);
}

void csv_PreClosePrice (InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(depth->fix->PreClose);
}

void csv_PreOpenInterest (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%u,",depth->fix->PreOpenInterest);
}

void csv_PreDelta (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%u,",0);
}

void csv_CurrDelta (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%u,",0);
}

void csv_ExchangeID (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%s,",info->product->info.exchange);
}

void csv_ExchangeInstID (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%s,",info->info.nick_id);
}

void csv_ProductID (InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%s,",info->product->info.id);
}

void csv_Multiple(InstrumentInfo * info,const MarketDepthFull * depth)
{
	info->csv->Printf("%u",info->product->info.Multiple);
}

void csv_DeltaPrice(InstrumentInfo * info,const MarketDepthFull * depth)
{
	csv_do_price(info->product->info.price_tick);
}

void csv_Nothing(InstrumentInfo * info,const MarketDepthFull * depth)
{

}


struct header_func_map
{
	const char * name;
	do_csv_write pfunc;
};

const header_func_map l_header_list[] =
{
	{"__xxx__",csv_Nothing},
	{"Tradingday",csv_Tradingday},
	{"InstrumentID",csv_InstrumentID},
	{"UpdateTime",csv_UpdateTime},
	{"UpdateMillisec",csv_UpdateMillisec },
	{"LastPrice",csv_LastPrice },
	{"OpenPrice",csv_OpenPrice },
	{"ClosePrice",csv_ClosePrice },
	{"HighestPrice",csv_HighestPrice },
	{"LowestPrice",csv_LowestPrice },
	{"Volume",csv_Volume },
	{"OpenInterest",csv_OpenInterest },
	{"BidPrice1",csv_BidPrice1 },
	{"BidVolume1",csv_BidVolume1 },
	{"AskPrice1",csv_AskPrice1 },
	{"AskVolume1",csv_AskVolume1 },
	{"Turnover",csv_Turnover },
	{"UpperLimitPrice",csv_UpperLimitPrice },
	{"LowerLimitPrice",csv_LowerLimitPrice },
	{"AveragePrice",csv_AveragePrice },
	{"PreSettlementPrice",csv_PreSettlementPrice },
	{"PreClosePrice",csv_PreClosePrice },
	{"PreOpenInterest",csv_PreOpenInterest },
	{"PreDelta",csv_PreDelta },
	{"CurrDelta",csv_CurrDelta },
	{"ExchangeID",csv_ExchangeID },
	{"ExchangeInstID",csv_ExchangeInstID },
	{"ProductID",csv_ProductID },
	{"Multiple",csv_Multiple },
	{"DeltaPrice",csv_DeltaPrice },
	{"SettlementPrice",csv_SettlementPrice}
};

void InitHeadFunc(E15_Tree * header)
{
	E15_TreeItem * ti;
	int cnt = sizeof(l_header_list) / sizeof(header_func_map);
	for( int i=0; i< cnt; i++ )
	{
		ti = header->GetItem(0, l_header_list[i].name);
		ti->user_obj = (void *)l_header_list[i].pfunc;
	}
}
