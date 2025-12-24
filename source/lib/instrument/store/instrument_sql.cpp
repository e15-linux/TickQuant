#include <string.h>
#include <unistd.h>

#include "E15_debug.h"
#include "E15_file.h"
#include "E15_ini.h"

#include "instrument_sql.h"
#include "E15_system.h"
#include "E15_string_array.h"

#include "E15_ProductObj.h"
#include "E15_InstrumentObj.h"


//合约表
const char * l_CreateInsMap =
		"CREATE TABLE IF NOT EXISTS T_ImapV2("
		"ins VARCHAR(128) PRIMARY KEY, "
		"mc	integer,"
		"product VARCHAR(32) , "
		"exchange varchar(64) ,"
		"name varchar(128),"
		"mangle int NOT NULL,"
		"price_tick int not null,"
		"multi int not null,"
		"begin_day int not null,"
		"end_day int not null,"
		"LongMargin integer not null,"	 //多头保证金率
		"ShortMargin integer not null,"	//空头保证金率
		"ProductType integer null,"
		"OpenDate integer not null,"
		"ExpireDate integer not null,"
		"magnification integer not null,"
		"sdk_ex_id integer null,"		//sdk对交易所的编码
		"charge_day integer null,"	 //查询日期
		"charge blob null,"
		"Underlying varchar(128)"   //标的物
		");";

const char * l_CreateProductMap =
		"CREATE TABLE IF NOT EXISTS T_PmapV2("
		"product VARCHAR(32) PRIMARY KEY, "
		"exchange varchar(64) ,"
		"name varchar(128),"
		"mangle int NOT NULL,"
		"price_tick int not null,"
		"multi int not null,"
		"begin_day int not null,"
		"end_day int not null,"
		"ProductType integer null,"
		"sdk_ex_id integer null,"		//sdk对交易所的编码
		"magnification integer not null,"
		"open_time integer,"//开盘时间,暂时未用
		"close_time integer,"	//收盘时间
		"moning_open integer,"
		"night_close integer"
		");";

//产品表
const char * l_CreateProductTable =
		"create table  IF NOT EXISTS T_Pv2 "
		"("
		"day integer, "
		"tradingDay integer, "
		"id varchar(32),"
		"iid integer,"
		"price_tick integer,"
		"Multiple integer,"
		"LongMarginRatio integer,"
		"ShortMarginRatio integer,"

		"dyn_charge integer,"
		"fix_charge integer,"

		"dominant varchar(32)," //主力合约
		"minor varchar(32)," //次主力合约

		"unique(day,id)"
		") ";

//合约表
const char * l_CreateInstrumentTable =
		"create table  IF NOT EXISTS T_I "
		"("
		"day integer, "
		"id varchar(32),"
		"iid integer,"
		"product varchar(32),"
		"mc	integer,"
		"actDay integer null,"

		"ClosePrice integer,"
		"PreClosePrice integer,"
		"OpenPrice integer,"
		"HighestPrice integer,"
		"LowestPrice integer,"

		"UpperLimitPrice integer,"
		"LowerLimitPrice integer,"

		"PreOpenInterest integer,"
		"PreSettlementPrice integer,"
		"SettlementPrice integer,"
		"AveragePrice integer,"

		"OpenInterest integer,"//持仓
		"volume integer," //成交量 //收盘后记录

		"LongMargin integer not null,"	 //多头保证金率
		"ShortMargin integer not null,"	//空头保证金率

		"charge blob null," //手续费率

		"unique(day,id)"
		") ";

const char * l_WriteInstrument =
		//"insert into Instrument  values( ?,?,?,  ?,?,?,  ?,?,?,  ?,?,?,  ?,?,? )";
		"insert into T_I  values( ?,?,?,?,?,?,  0,0,0,0,0 ,  0,0,   0,0,0,0,  0,0,?,? ,0)";

E15_InstrumentSql::E15_InstrumentSql()
{
	m_db = 0;

	cmd_WriteInstrument = 0;

	cmd_temp = 0;
}

E15_InstrumentSql::~E15_InstrumentSql()
{
	Write();
	delete cmd_temp;
	delete cmd_WriteInstrument;

	delete m_db;
}

int url_is_file(const char * url)
{
	while( url[0] )
	{
		if( url[0] == '/' )
			return 1;
		if( url[0] == '\\' )
			return 1;
		url++;
	}

	return 0;
}

extern void * (*l_db_Create)();

const char * update_t_imap = "ALTER TABLE T_Imap ADD COLUMN Underlying varchar(128);";

void E15_InstrumentSql::Init(E15_InstrumentCache * cache,const char * path,unsigned int day)
{
	if( !l_db_Create )
		return ;
	m_cache = cache;
	m_db = (E15_DB_Client*)l_db_Create();
	if( !m_db )
		return ;

	E15_String db_file;
	db_file.Sprintf("%s/instrument.db",path);

	m_db->Open(db_file.c_str());
	m_db->SetAutoCommit(0);

	cmd_temp = m_db->CreateCmd();

	//不管原来如何，都尝试添加字段 Underlying
	cmd_temp->SetSql("SELECT name FROM sqlite_master WHERE type='table' AND name=?");
	cmd_temp->GetParam(0)->BindString("T_Imap");
	cmd_temp->ExecuteSql();
	if( cmd_temp->Fetch() )
	{
		cmd_temp->SetSql(update_t_imap);
		cmd_temp->ExecuteSql();
		cmd_temp->SetSql("alter table T_Imap rename to T_ImapV2");
		cmd_temp->ExecuteSql();
	}
	else
	{
		//尝试创建表
		cmd_temp->SetSql(l_CreateInsMap);
		cmd_temp->ExecuteSql();
	}

	cmd_temp->SetSql(l_CreateProductMap);
	cmd_temp->ExecuteSql();

	cmd_temp->SetSql(l_CreateProductTable);
	cmd_temp->ExecuteSql();

	cmd_temp->SetSql(l_CreateInstrumentTable);
	cmd_temp->ExecuteSql();

	cmd_WriteInstrument = m_db->CreateCmd();

	cmd_WriteInstrument->SetSql(l_WriteInstrument);

	//加载历史数据
	Reload(day);
}


int f_load_price(E15_QIF_Instrument * obj,E15_InstrumentSql * sql)
{
	sql->LoadPrice( (MarketDepthData2 *)obj->depth,obj->info->base->id,-1,obj->info->product->price_tick);
	((MarketDepthData2 *)obj->depth)->base.iTurnover = (((MarketDepthData2 *)obj->depth)->base.dyn.AveragePrice * ((MarketDepthData2 *)obj->depth)->base.iVolume)*obj->product->base.Multiple;

	obj->price_ar = obj->depth->base.nPrice;
	if( obj->depth->base.uuid > obj->product->depth_time.uuid )
		obj->product->depth_time.uuid = obj->depth->base.uuid;

	return 0;
}

void E15_InstrumentSql::LoadImap(unsigned int day)
{
	cmd_temp->SetSql("select mc,ins,product,mangle,begin_day,end_day,LongMargin,ShortMargin,OpenDate,ExpireDate,Underlying,charge from T_ImapV2 where ExpireDate >= ? order by product,ExpireDate  ");
	cmd_temp->GetParam(0)->Bind(day);
	cmd_temp->ExecuteSql();

	int index = 0;

	InstrumentBaseInfo info;
	ProductBaseInfo	 pinfo;

	memset(&info,0,sizeof(info));
	memset(&pinfo,0,sizeof(pinfo));

	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;
	
	info.rate = &rate;

	pinfo.id = "";

	E15_QIF_Instrument * data;

	E15_SqlCmd * cmd_product = m_db->CreateCmd();
	const char * pid = "";
	cmd_product->SetSql("select exchange,product,name,sdk_ex_id,ProductType,price_tick,multi,magnification,open_time,close_time,moning_open,night_close from T_PmapV2 where product=?");

	int pIndex;
	while( cmd_temp->Fetch() )
	{
		index = 0;
		
		info.is_virtual = cmd_temp->GetResult(index++)->GetInt();
		if( info.is_virtual )
			continue; //虚拟的主连，不用单独加载

		info.id = cmd_temp->GetResult(index++)->GetString();
		pid = cmd_temp->GetResult(index++)->GetString();
		if( pid[1] !=0 && pid[2] != 0 )
		{
			int debug = 1;
		}

		if( !pinfo.id || strcmp(pid,pinfo.id) != 0)
		{
			cmd_product->Reset();
			cmd_product->GetParam(0)->BindString(pid);
			cmd_product->ExecuteSql();
			if( !cmd_product->Fetch() )
				continue;
			pIndex = 0;
			pinfo.exchange = cmd_product->GetResult(pIndex++)->GetString();
			pinfo.id = cmd_product->GetResult(pIndex++)->GetString();
			pinfo.name = cmd_product->GetResult(pIndex++)->GetString();
			pinfo.sdk_exchange_id = cmd_product->GetResult(pIndex++)->GetInt();
			pinfo.type = (E15_InstrumentType)cmd_product->GetResult(pIndex++)->GetInt();
			pinfo.price_tick = cmd_product->GetResult(pIndex++)->GetInt();
			pinfo.Multiple = cmd_product->GetResult(pIndex++)->GetInt();
			pinfo.magnification = cmd_product->GetResult(pIndex++)->GetInt();

			pinfo.trade_time.open_time = cmd_product->GetResult(pIndex++)->GetInt();
			pinfo.trade_time.close_time = cmd_product->GetResult(pIndex++)->GetInt();
			pinfo.trade_time.moning_open = cmd_product->GetResult(pIndex++)->GetInt();
			pinfo.trade_time.night_close = cmd_product->GetResult(pIndex++)->GetInt();
		}

		//E15_String
		info.name = pinfo.name;

		cmd_temp->GetResult(index++)->GetInt();

		info.begin = cmd_temp->GetResult(index++)->GetInt();
		info.end = cmd_temp->GetResult(index++)->GetInt();

		margin.LongMarginRatio = cmd_temp->GetResult(index++)->GetInt();
		margin.ShortMarginRatio = cmd_temp->GetResult(index++)->GetInt();

		info.OpenDate = cmd_temp->GetResult(index++)->GetInt();
		info.ExpireDate = cmd_temp->GetResult(index++)->GetInt();
		info.UnderlyingInstrID = cmd_temp->GetResult(index++)->GetString();

		data = m_cache->CheckInstrument(&info,&pinfo);
		if( data )
		{
			do
			{
				int charge_len;
				E15_QIF_Charge * pcharge = (E15_QIF_Charge *)cmd_temp->GetResult(index++)->GetBlob(charge_len);
				if( charge_len != sizeof(E15_QIF_Charge) )
					break;
				if( pcharge->day <= data->info->base->rate->charge->day )
					break;

				charge = *pcharge;
				margin.LongMarginRatio  = info.rate->margin->LongMarginRatio;
				margin.ShortMarginRatio = info.rate->margin->ShortMarginRatio;
			}while(0);

			data->update_flag = 0;
			data->product->update_flag = 0;
		}
	}

	delete cmd_product;

	//加载最新价格数据
	m_cache->Each((int (*)(E15_QIF_Instrument * ,void * ))f_load_price, this);

	m_cache->UpdateDominant(0, 0);
//	m_cache->Each((int (*)(E15_QIF_Product * ,void * ))f_load_dominant, this);
}


void E15_InstrumentSql::LoadPrice(MarketDepthData2 * depth,const char * id,unsigned int TradingDay,long long price_tick)
{
	if( TradingDay != (unsigned int)-1 )
	{
		cmd_temp->SetSql( "select day,actDay,iid,ClosePrice,PreClosePrice,OpenPrice,HighestPrice,LowestPrice,UpperLimitPrice,LowerLimitPrice,PreOpenInterest,PreSettlementPrice,SettlementPrice,AveragePrice,OpenInterest,volume,LongMargin,ShortMargin from T_I where day = ? and id= ? ");
		cmd_temp->GetParam(0)->Bind( TradingDay );
		cmd_temp->GetParam(1)->BindString(id);
	}
	else
	{
		cmd_temp->SetSql( "select day,actDay,iid,ClosePrice,PreClosePrice,OpenPrice,HighestPrice,LowestPrice,UpperLimitPrice,LowerLimitPrice,PreOpenInterest,PreSettlementPrice,SettlementPrice,AveragePrice,OpenInterest,volume,LongMargin,ShortMargin from T_I where id= ? order by day desc limit 1");
		cmd_temp->GetParam(0)->BindString(id);
	}
	if( !cmd_temp->Fetch() )
		return;

	int result_index = 0;

	depth->base.nTradeDay = cmd_temp->GetResult(result_index++)->GetInt();
	depth->base.nActionDay = cmd_temp->GetResult(result_index++)->GetInt();
	depth->base.nTime = cmd_temp->GetResult(result_index++)->GetInt();
	depth->base.nPrice = cmd_temp->GetResult(result_index++)->GetInt();
	depth->fix.PreClose = cmd_temp->GetResult(result_index++)->GetInt();
	depth->fix.OpenPrice = cmd_temp->GetResult(result_index++)->GetInt();
	depth->base.dyn.HighestPrice = cmd_temp->GetResult(result_index++)->GetInt();
	depth->base.dyn.LowestPrice = cmd_temp->GetResult(result_index++)->GetInt();
	depth->base.dyn.UpperLimitPrice = cmd_temp->GetResult(result_index++)->GetInt();
	depth->base.dyn.LowerLimitPrice = cmd_temp->GetResult(result_index++)->GetInt();
	depth->fix.PreOpenInterest = cmd_temp->GetResult(result_index++)->GetInt();
	depth->fix.PreSettlementPrice = cmd_temp->GetResult(result_index++)->GetInt();
	depth->fix.SettlementPrice = cmd_temp->GetResult(result_index++)->GetInt();
	depth->base.dyn.AveragePrice = cmd_temp->GetResult(result_index++)->GetInt();

	result_index++;//持仓
	depth->base.iVolume = cmd_temp->GetResult(result_index++)->GetInt();

	depth->base.bid_ask.Bid = depth->base.nPrice;
	depth->base.bid_ask.Ask = depth->base.nPrice + price_tick;
	depth->base.bid_ask.BidVolume = 1;
	depth->base.bid_ask.AskVolume = 1;

}

void E15_InstrumentSql::LoadDominant(const char * id,E15_ProductDominant * dominant)
{
	E15_QIF_Product * data = (E15_QIF_Product *)m_cache->m_data.PeekItem(0, id);
	if( !data )
		return ;

	if( dominant->tradeDay == (unsigned int)-1 )
	{
		cmd_temp->SetSql( "select dominant,minor,tradingDay from T_Pv2 where id= ? order by day desc limit 1");
		cmd_temp->GetParam(0)->BindString(id);
	}
	else
	{
		if( dominant->tradeDay > data->master->info->base->end )
		{
			dominant->tradeDay = data->master->info->base->end;
		}
		else if( dominant->tradeDay < data->master->info->base->begin)
			dominant->tradeDay = data->master->info->base->begin;

		cmd_temp->SetSql( "select dominant,minor,tradingDay from T_Pv2 where day = ? and id= ? ");
		cmd_temp->GetParam(0)->Bind( dominant->tradeDay );
		cmd_temp->GetParam(1)->BindString(id);
	}

	cmd_temp->ExecuteSql();

	dominant->dominant = (E15_QIF_Instrument *)m_cache->PeekInstrument(cmd_temp->GetResult(0)->GetString());
	dominant->minor = (E15_QIF_Instrument *)m_cache->PeekInstrument(cmd_temp->GetResult(1)->GetString());
	dominant->tradeDay = cmd_temp->GetResult(2)->GetInt();
}

void E15_InstrumentSql::Write()
{
	if( !m_db )
		return ;

	m_db->Commit();
}

void E15_InstrumentSql::LoadProduct()
{
	//
}

void E15_InstrumentSql::Reload(unsigned int day)
{
	if( !m_db )
		return ;

	LoadProduct();
	LoadImap(day);//先加载合约，再加载产品，保证主力合约的引用有效
}

E15_QIF_Instrument *E15_InstrumentSql:: WriteInstrument(E15_ContractInfo * ins,unsigned int TradingDay)
{
	E15_QIF_Instrument * data = m_cache->CheckInstrument(ins->base,ins->product);
	if( !data )
		return 0;

	int update_db = 1;
	//data->update_flag;
	if( data->update_flag )
		update_db = 1;
	data->update_flag = 0;

	InstrumentBaseInfo * info = data->InstrumentInfo();

	if( TradingDay < info->begin )
	{
		update_db = 1;
		info->begin = TradingDay;
	}
	if( TradingDay > info->end )
	{
		update_db = 1;
		info->end = TradingDay;
	}

	if( !update_db )
		return data;

	if( !m_db )
		return data;

	int index = 0;
	cmd_temp->SetSql("replace into T_ImapV2 values(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
	cmd_temp->GetParam(index++)->BindString(data->info->base->id);
	cmd_temp->GetParam(index++)->Bind(data->info->base->is_virtual);
	cmd_temp->GetParam(index++)->BindString(data->info->product->id);
	cmd_temp->GetParam(index++)->BindString(data->info->product->exchange);
	//cmd_temp->GetParam(index++)->Bind(data->info->name);
	cmd_temp->GetParam(index++)->BindString(data->product->base.name);

	cmd_temp->GetParam(index++)->Bind(data->uuid.id);
	cmd_temp->GetParam(index++)->Bind(data->product->base.price_tick);
	cmd_temp->GetParam(index++)->Bind((long long)data->product->base.Multiple);
	cmd_temp->GetParam(index++)->Bind(data->info->base->begin);
	cmd_temp->GetParam(index++)->Bind(data->info->base->end);

	cmd_temp->GetParam(index++)->Bind((long long)data->info->base->rate->margin->LongMarginRatio);
	cmd_temp->GetParam(index++)->Bind((long long)data->info->base->rate->margin->ShortMarginRatio);
	cmd_temp->GetParam(index++)->Bind(data->product->base.type);
	cmd_temp->GetParam(index++)->Bind(data->info->base->OpenDate);
	cmd_temp->GetParam(index++)->Bind(data->info->base->ExpireDate);
	cmd_temp->GetParam(index++)->Bind((long long)data->product->base.magnification);
	cmd_temp->GetParam(index++)->Bind((long long)data->product->base.sdk_exchange_id);

	cmd_temp->GetParam(index++)->Bind(data->info->base->rate->charge->day );
	cmd_temp->GetParam(index++)->BindBlob((const char *)&data->info->base->rate->charge,sizeof(data->info->base->rate->charge),0 );
	cmd_temp->GetParam(index++)->BindString(data->info->base->UnderlyingInstrID);


	cmd_temp->ExecuteSql();
	//写入数据库
	return data;
}

/*"LongMargin integer null,"	 //多头保证金率
"ShortMargin integer null,"	//空头保证金率
"charge varchar(128) null"*/

void E15_InstrumentSql::UpdateCharge(const char * ins,const E15_QIF_RateParams * rate)
{
	int index = 0;
	cmd_temp->SetSql("update T_ImapV2 set charge_day=?,LongMargin=?,ShortMargin=?,charge=? where ins = ?");

	cmd_temp->GetParam(index++)->Bind(rate->margin->day);
	cmd_temp->GetParam(index++)->Bind((long long)rate->margin->LongMarginRatio);
	cmd_temp->GetParam(index++)->Bind( (long long )rate->margin->ShortMarginRatio);
	cmd_temp->GetParam(index++)->BindBlob((const char *) &rate->charge,sizeof(E15_QIF_Charge),0);
	cmd_temp->GetParam(index++)->BindString(ins);

	cmd_temp->ExecuteSql();
}

//收盘时 刷新收盘价格，最高最低，成交量,刷新昨收，昨结算，涨跌停等
void E15_InstrumentSql::UpdateInstrument(const char * ins,unsigned int TradingDay,const MarketDepthBase2 * base,const MarketDepthFix * ext)
{
	E15_QIF_Instrument * data = (E15_QIF_Instrument *)m_cache->PeekInstrument(ins);
	if( !data )
		return ;

	if( base != &data->depth->base )
		data->SetDepth(base,ext);
	if( !m_db )
		return ;

	//更新数据库记录
	int index = 0;
	cmd_temp->SetSql("replace into T_I values(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");

	cmd_temp->GetParam(index++)->Bind(TradingDay);
	cmd_temp->GetParam(index++)->BindString(data->info->base->id);
	cmd_temp->GetParam(index++)->Bind(base->nTime);

	cmd_temp->GetParam(index++)->BindString(data->info->product->id);
	cmd_temp->GetParam(index++)->Bind(data->info->base->is_virtual);

	cmd_temp->GetParam(index++)->Bind(base->nActionDay);

	cmd_temp->GetParam(index++)->Bind(base->nPrice);
	cmd_temp->GetParam(index++)->Bind(ext->PreClose);
	cmd_temp->GetParam(index++)->Bind(ext->OpenPrice);
	cmd_temp->GetParam(index++)->Bind(base->dyn.HighestPrice);
	cmd_temp->GetParam(index++)->Bind(base->dyn.LowestPrice);

	cmd_temp->GetParam(index++)->Bind(base->dyn.UpperLimitPrice);
	cmd_temp->GetParam(index++)->Bind(base->dyn.LowerLimitPrice);


	cmd_temp->GetParam(index++)->Bind(ext->PreOpenInterest);
	cmd_temp->GetParam(index++)->Bind(ext->PreSettlementPrice);
	cmd_temp->GetParam(index++)->Bind(ext->SettlementPrice);
	cmd_temp->GetParam(index++)->Bind(base->AveragePrice);

	cmd_temp->GetParam(index++)->Bind(base->OpenInterest);
	cmd_temp->GetParam(index++)->Bind(base->iVolume);

	cmd_temp->GetParam(index++)->Bind((long long)data->info->base->rate->margin->LongMarginRatio);
	cmd_temp->GetParam(index++)->Bind((long long)data->info->base->rate->margin->ShortMarginRatio);

	cmd_temp->GetParam(index++)->BindBlob((char *)&data->info->base->rate->charge,sizeof(data->info->base->rate->charge),0);

	cmd_temp->ExecuteSql();
}

struct ListCallbackParam
{
	void  * callback_obj;
	union
	{
		E15_Product_read fp;
		E15_Instrument_read fi;
	};
	MarketDepthData2 price;
	int cnt;
};

int f_list_instrument(E15_QIF_Instrument * obj,ListCallbackParam * cb)
{
	cb->cnt ++;
	cb->fi( obj,obj->depth,cb->callback_obj);
	return 0;
}

//date ==0 最早日期，date = 0xffffffff,最新日期，其他为特定日期，ins为指定合约，若为NULL,则查询所有合约
int E15_InstrumentSql::ListInstrument(void * callback_obj,E15_Instrument_read pf,unsigned int date,const char * id)//0表示最新日期
{
	int cnt = 0;
	int result_index;

	MarketDepthData2 price;
	E15_QIF_Instrument * ins = 0;
	if( id )
	{
		ins = (E15_QIF_Instrument *)m_cache->PeekInstrument(id);
		if( !ins )
			return 0;

		if( date >= ins->info->base->end )
		{
			pf( ins,ins->depth ,callback_obj);
			return 1;
		}

		if( !m_db )
			return 0;


		price.base.nTradeDay = date;

		if( price.base.nTradeDay <  ins->info->base->begin )
			price.base.nTradeDay = ins->info->base->end;

		//从数据库中读取指定日期的价格
		cmd_temp->SetSql( "select actDay,ClosePrice,PreClosePrice,OpenPrice,HighestPrice,LowestPrice,UpperLimitPrice,LowerLimitPrice,PreOpenInterest,PreSettlementPrice,SettlementPrice,AveragePrice,OpenInterest,volume from T_I where day = ? and id= ? ");
		cmd_temp->GetParam(0)->Bind( price.base.nTradeDay );
		cmd_temp->GetParam(1)->BindString(id);

		if( !cmd_temp->Fetch() )
			return 0;

		result_index = 0;
		price.base.nActionDay = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.nPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.PreClose = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.OpenPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.HighestPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.LowestPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.UpperLimitPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.LowerLimitPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.PreOpenInterest = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.PreSettlementPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.SettlementPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.AveragePrice = cmd_temp->GetResult(result_index++)->GetInt();

		result_index++;//持仓
		price.base.iVolume = cmd_temp->GetResult(result_index++)->GetInt();

		pf( ins,&price ,callback_obj);
		return 1;
	}

	if( date == (unsigned int)-1 )
	{
		ListCallbackParam cb;
		cb.callback_obj = callback_obj;
		cb.fi = pf;
		cb.cnt = 0;

		m_cache->m_data.Each(1, (int (*)(E15_TreeItem * ,void * ))f_list_instrument, &cb);
		return cb.cnt;
	}

	if( !m_db )
		return 0;

	price.base.nTradeDay = date;

	//从数据库中读取指定日期的价格
	cmd_temp->SetSql( "select id,actDay,ClosePrice,PreClosePrice,OpenPrice,HighestPrice,LowestPrice,UpperLimitPrice,LowerLimitPrice,PreOpenInterest,PreSettlementPrice,SettlementPrice,AveragePrice,OpenInterest,volume from T_I where day = ?");
	cmd_temp->GetParam(0)->Bind( price.base.nTradeDay );

	while( cmd_temp->Fetch() )
	{
		result_index = 0;

		ins = (E15_QIF_Instrument  *)m_cache->PeekInstrument(cmd_temp->GetResult(result_index++)->GetString() );
		if( !ins )
			continue;

		price.base.nActionDay = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.nPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.PreClose = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.OpenPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.HighestPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.LowestPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.UpperLimitPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.LowerLimitPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.PreOpenInterest = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.PreSettlementPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.fix.SettlementPrice = cmd_temp->GetResult(result_index++)->GetInt();
		price.base.dyn.AveragePrice = cmd_temp->GetResult(result_index++)->GetInt();

		result_index++;//持仓
		price.base.iVolume = cmd_temp->GetResult(result_index++)->GetInt();

		pf( ins,&price ,callback_obj);
		cnt++;
	}

	return cnt;
}


unsigned int E15_InstrumentSql::GetPreTradingDay(const char * instrument ,unsigned int date )//获得有效数据的前交易日
{
	if( !instrument )
	{
		if( !m_db )
			return 0;

		cmd_temp->SetSql("select day from T_I where day < ? order by day desc limit 1");
		cmd_temp->GetParam(0)->Bind(date);
		cmd_temp->ExecuteSql();
		if( !cmd_temp->Fetch() )
			return 0;

		return cmd_temp->GetResult(0)->GetInt();
	}

	E15_QIF_Instrument * ins = (E15_QIF_Instrument  *)m_cache->PeekInstrument(instrument);
	if( !ins )
		return 0;
	if( date > ins->info->base->end )
		return ins->info->base->end;
	if( date <= ins->info->base->begin )
		return 0;

	if( !m_db )
		return 0;

	cmd_temp->SetSql("select day from T_I where id=? and day < ? order by day desc limit 1");
	cmd_temp->GetParam(0)->BindString(instrument);
	cmd_temp->GetParam(1)->Bind(date);
	cmd_temp->ExecuteSql();
	if( !cmd_temp->Fetch() )
		return 0;

	return cmd_temp->GetResult(0)->GetInt();
}

unsigned int E15_InstrumentSql::GetNextTradingDay(const char * instrument,unsigned int date )
{
	if( !instrument )
	{
		if( !m_db )
			return 0xffffffff;

		cmd_temp->SetSql("select day from T_I where day > ? order limit 1");
		cmd_temp->GetParam(0)->Bind(date);
		cmd_temp->ExecuteSql();
		if( !cmd_temp->Fetch() )
			return 0xffffffff;

		return cmd_temp->GetResult(0)->GetInt();
	}

	E15_QIF_Instrument * ins = (E15_QIF_Instrument  *)m_cache->PeekInstrument(instrument);
	if( !ins )
		return 0;
	if( date > ins->info->base->end )
		return 0xffffffff;
	if( date < ins->info->base->begin )
		return ins->info->base->begin;

	if( !m_db )
		return 0xffffffff;

	cmd_temp->SetSql("select day from T_I where id= ? and day > ? limit 1");
	cmd_temp->GetParam(0)->BindString(instrument);
	cmd_temp->GetParam(1)->Bind(date);

	cmd_temp->ExecuteSql();
	if( !cmd_temp->Fetch() )
		return 0xffffffff;

	return cmd_temp->GetResult(0)->GetInt();
}


E15_QIF_Instrument * E15_InstrumentSql::FindInstrument(const char * id,MarketDepthData2 * price)
{
	E15_QIF_Instrument * ins = m_cache->PeekInstrument( id );
	if( !ins )
		return 0;
	if( !price )
		return ins;

	if( price->base.nTradeDay >= ins->info->base->end )
	{
		*price = *ins->depth;
		return ins;
	}

	if( price->base.nTradeDay < ins->info->base->begin )
		price->base.nTradeDay = ins->info->base->begin;
	//获取指定日期的行情
	if( !m_db )
		return ins;

	//从数据库中读取指定日期的价格
	cmd_temp->SetSql( "select actDay,ClosePrice,PreClosePrice,OpenPrice,HighestPrice,LowestPrice,UpperLimitPrice,LowerLimitPrice,PreOpenInterest,PreSettlementPrice,SettlementPrice,AveragePrice,OpenInterest,volume from T_I where day = ? and id= ? ");
	cmd_temp->GetParam(0)->Bind( price->base.nTradeDay );
	cmd_temp->GetParam(1)->BindString(id);

	if( !cmd_temp->Fetch() )
		return ins;

	int result_index = 0;
	price->base.nActionDay = cmd_temp->GetResult(result_index++)->GetInt();
	price->base.nPrice = cmd_temp->GetResult(result_index++)->GetInt();
	price->fix.PreClose = cmd_temp->GetResult(result_index++)->GetInt();
	price->fix.OpenPrice = cmd_temp->GetResult(result_index++)->GetInt();
	price->base.dyn.HighestPrice = cmd_temp->GetResult(result_index++)->GetInt();
	price->base.dyn.LowestPrice = cmd_temp->GetResult(result_index++)->GetInt();
	price->base.dyn.UpperLimitPrice = cmd_temp->GetResult(result_index++)->GetInt();
	price->base.dyn.LowerLimitPrice = cmd_temp->GetResult(result_index++)->GetInt();
	price->fix.PreOpenInterest = cmd_temp->GetResult(result_index++)->GetInt();
	price->fix.PreSettlementPrice = cmd_temp->GetResult(result_index++)->GetInt();
	price->fix.SettlementPrice = cmd_temp->GetResult(result_index++)->GetInt();
	price->base.dyn.AveragePrice = cmd_temp->GetResult(result_index++)->GetInt();

	result_index++;//持仓
	price->base.iVolume = cmd_temp->GetResult(result_index++)->GetInt();

	return ins;
}

//记录产品信息（用于期货的主力、次主力等用途）
E15_QIF_Product * E15_InstrumentSql::WriteProduct(E15_ContractInfo * ins,unsigned int TradingDay)
{
	E15_QIF_Product * data = m_cache->PeekProduct(ins->product->id);

	do
	{
		if( data->update_flag  )
		{
			//新增加的产品
			data->master->InstrumentInfo()->begin = TradingDay;
			data->master->InstrumentInfo()->end = TradingDay;
			break;
		}

		if( TradingDay < data->master->info->base->begin )
		{
			data->master->InstrumentInfo()->begin = TradingDay;
			break;
		}
		if( TradingDay > data->master->info->base->end )
		{
			data->master->InstrumentInfo()->end = TradingDay;
			break;
		}

		return data;
	}while(0);

	if( !m_db )
		return data;

	int index = 0;
	cmd_temp->SetSql("replace into T_PmapV2 values(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
	cmd_temp->GetParam(index++)->BindString(data->base.id);
	cmd_temp->GetParam(index++)->BindString(data->base.exchange);
	cmd_temp->GetParam(index++)->BindString(data->base.name);
	cmd_temp->GetParam(index++)->Bind(data->uuid.id);
	cmd_temp->GetParam(index++)->Bind((long long)data->base.price_tick);
	cmd_temp->GetParam(index++)->Bind((long long)data->base.Multiple);
	cmd_temp->GetParam(index++)->Bind(data->master->info->base->begin);
	cmd_temp->GetParam(index++)->Bind(data->master->info->base->end);
	cmd_temp->GetParam(index++)->Bind(data->base.type);

	cmd_temp->GetParam(index++)->Bind(data->base.sdk_exchange_id);
	cmd_temp->GetParam(index++)->Bind(data->base.magnification);

	cmd_temp->GetParam(index++)->Bind(data->base.trade_time.open_time);
	cmd_temp->GetParam(index++)->Bind(data->base.trade_time.close_time);
	cmd_temp->GetParam(index++)->Bind(data->base.trade_time.moning_open);
	cmd_temp->GetParam(index++)->Bind(data->base.trade_time.night_close);

	cmd_temp->ExecuteSql();
	//写入数据库
	return data;
}

void E15_InstrumentSql::UpdateProduct(unsigned int tradingDay,E15_StockDataUUID * day_time,const char * product,const char * dominant,const char * minor )
{
	E15_QIF_Product * data = m_cache->PeekProduct(product);
	if( !data )
		return ;

	data->dominant.day_time.uuid = day_time->uuid;

	if( !m_db )
		return ;

	//更新数据库
	int index = 0;
	cmd_temp->SetSql("replace into T_Pv2 values(?,?,?,?,?,?,?,?,?,?,?,? ) ");
	cmd_temp->GetParam(index++)->Bind(day_time->day);
	cmd_temp->GetParam(index++)->Bind(tradingDay);
	cmd_temp->GetParam(index++)->BindString(product);
	cmd_temp->GetParam(index++)->Bind(data->uuid.id);
	cmd_temp->GetParam(index++)->Bind((long long)data->base.price_tick);
	cmd_temp->GetParam(index++)->Bind((long long)data->base.Multiple);
	cmd_temp->GetParam(index++)->Bind((long long)0);
	cmd_temp->GetParam(index++)->Bind((long long)0);
	cmd_temp->GetParam(index++)->Bind((long long)data->master->info->base->rate->charge->open_dyn);
	cmd_temp->GetParam(index++)->Bind((long long)data->master->info->base->rate->charge->open_fix);

	cmd_temp->GetParam(index++)->BindString(dominant);
	cmd_temp->GetParam(index++)->BindString(minor);

	cmd_temp->ExecuteSql();

}


//int (*)(E15_TreeItem *,void *);



int do_list_current(E15_TreeItem * ti,ListCallbackParam * p)
{
	E15_QIF_Product *cb = (E15_QIF_Product *) ti->user_obj;
	p->cnt++;
	p->fp(cb,&cb->dominant,p->callback_obj);
	return 0;
}

int  E15_InstrumentSql::ListProduct(void  * callback_obj,E15_Product_read f,unsigned int TradingDay ,const char * product )
{
	int cnt = 0;
	E15_QIF_Product * data = 0;
	E15_ProductDominant dominant;

	if( product )
	{
		data = m_cache->PeekProduct( product);
		if( !data )
			return cnt;

		if( TradingDay >= data->master->info->base->end )
		{
			TradingDay = data->master->info->base->end;

			f(data,&data->dominant,callback_obj);
			return 1;
		}
		dominant.tradeDay = TradingDay;
		if( !m_db )
			return 0;

		//从数据库中读
		LoadDominant(product,&dominant);

		f(data,&dominant,callback_obj);
		return 1;

	}

	if( TradingDay == (unsigned int)-1 )
	{
		//查看最新的
		ListCallbackParam p;
		p.callback_obj = callback_obj;
		p.fp = f;
		p.cnt = 0;
		m_cache->m_data.Each(0,(int (*)(E15_TreeItem *,void *))do_list_current, &p);

		return p.cnt;
	}

	if( !m_db )
		return 0;
	//从数据库中读
	cmd_temp->SetSql( "select id,dominant,minor,tradingDay from T_Pv2 where day = ? ");
	cmd_temp->GetParam(1)->Bind( TradingDay );

	cmd_temp->ExecuteSql();

	dominant.tradeDay = TradingDay;

	while( cmd_temp->Fetch() )
	{
		data = m_cache->PeekProduct( cmd_temp->GetResult(0)->GetString());
		if( !data )
			continue;

		dominant.dominant = (E15_QIF_Instrument *)m_cache->PeekInstrument(cmd_temp->GetResult(1)->GetString());
		dominant.minor = (E15_QIF_Instrument *)m_cache->PeekInstrument(cmd_temp->GetResult(2)->GetString());
		dominant.tradeDay = cmd_temp->GetResult(3)->GetInt();

		cnt++;
		f(data,&dominant,callback_obj);
	}

	return cnt;
}

E15_QIF_Product *   E15_InstrumentSql::FindProduct(const char * product,E15_ProductDominant * dominant ) //获得指定产品的信息,当dominant不为NULL时，同时返回指定日期的主力合约
{
	E15_QIF_Product * data = m_cache->PeekProduct( product);
	if( !data )
		return 0;

	if ( !dominant )
		return data;

	if( dominant->tradeDay >= data->master->info->base->end )
	{
		dominant->tradeDay = data->dominant.tradeDay;
		dominant->dominant = data->dominant.dominant;
		dominant->minor = data->dominant.minor;
		return data;
	}

	if( !m_db )
		return data;

	LoadDominant(product,dominant);

	return data;
}

extern "C"
{

E15_InstrumentMgr_API	E15_InstrumentStore * Create_E15_InstrumentStore()
{
	return new E15_InstrumentSql;
}

};
