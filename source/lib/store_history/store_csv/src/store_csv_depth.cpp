#include <string.h>

#include "E15_debug.h"
#include "store_csv.h"
#include "E15_system.h"
#include "E15_file.h"

#include "ins_map.h"
#include "stock_data.h"

#include "csv_header.h"

typedef void (*do_csv_write)(InstrumentInfo * info,const MarketDepthFull * depth);

DepthStore_CSV::DepthStore_CSV(int readonly)
{
	m_out.sql = 0;
	m_out.m_csv_item = 0;
	m_out.m_out_cnt = 0;
	csv = 0;
	time_fmt = 0;

	InitHeadFunc(&m_header);
}

DepthStore_CSV::~DepthStore_CSV()
{
	delete[] m_out.m_csv_item;
	delete csv;
}

void DepthStore_CSV::Init(E15_Ini * ini,int market,const char * market_name )
{
	//输出目录，文件格式
	if( !ini->SetSection("csv") )
		return;

	const char * mp = ini->ReadString("main_dir", 0);
	if( !mp || mp[0] == 0  )
		return ;
	m_main_dir = mp;

	const char * file_p_ins = ini->ReadString("file_per_ins", "yes");
	if( strcmp(file_p_ins,"yes") != 0 )
	{
		csv = new E15_Stream;
		E15_String fn;
		fn.Sprintf("%s/tick.csv",m_main_dir.c_str());
		int h = E15_FileApi::Open(fn.c_str(), E15_F_READWRITE | E15_F_CREATE | E15_F_APPEND|E15_F_BIN, 00644);
		csv->Attach(h);
	}

	ini->Read("time_fmt", time_fmt);

	const char * header_json = ini->ReadString("header","../ini/csv.json");

	csv_header.Load_JsonFile(header_json);
	csv_header.Print();

	m_out.m_out_cnt = csv_header.Count();

	E15_TreeItem * ti;
	const char * name ;
	m_out.m_csv_item = new CsvWriteItem[m_out.m_out_cnt +1];
	m_out.m_csv_item[m_out.m_out_cnt].csv_write_val = csv_Nothing;
	m_out.m_csv_item[m_out.m_out_cnt].def_val = 0;

	E15_Value * col = 0;
	E15_Value * val = 0;

	for(int i=0; i < m_out.m_out_cnt;i++)
	{
		m_out.m_csv_item[i].csv_write_val = csv_Nothing;
		m_out.m_csv_item[i].def_val = 0;

		col = csv_header.At(i,0);
		name = col->BytesS("key",0);
		if( !name )
			name = col->BytesS("ref",0);
		if( !name )
			continue;

		ti = m_header.PeekItem(0,name);
		if( !ti )
		{
			val = col->ValueS("val");
			if( !val )
				continue;
			m_out.m_csv_item[i].def_val = val->GetBytes(0);
			if( !m_out.m_csv_item[i].def_val )
				m_out.m_csv_item[i].def_val = "";
			//使用默认值
			continue;
		}
		m_out.m_csv_item[i].csv_write_val = (do_csv_write)ti->user_obj;
		//
	}
}

void DepthStore_CSV::Init(int market , const char * ini_file ,const char * market_name )
{
	if( !ini_file )
		return;
	E15_Ini ini;
	ini.Read(ini_file);
	Init(&ini,market);
}

InstrumentInfo * DepthStore_CSV::GetTickSql(E15_QIF_Instrument * ins,unsigned int day,InstrumentInfo * sql)
{
	if( !sql )
	{
		sql = (InstrumentInfo*)m_mangle.GetItem(0,ins->nick_id,Create_InstrumentInfo);

	}
	if( !sql->user_obj ) //新创建的对象
	{
		sql->user_obj = sql;
		sql->uuid = m_mangle.Count();
		sql->info.id = sql->Path();
		sql->info.nick_id = sql->info.id;
		sql->info.OpenDate = ins->info->base->OpenDate;
		sql->time_fmt = time_fmt;
		if( !csv )
		{
			sql->csv_obj = new E15_Stream;
			E15_String fn;
			fn.Sprintf("%s/%s/%s.csv",m_main_dir.c_str(),ins->product->id,ins->nick_id);
			int h = E15_FileApi::Open(fn.c_str(), E15_F_READWRITE | E15_F_CREATE | E15_F_APPEND, 00644);
			sql->csv_obj->Attach(h);
			sql->csv = sql->csv_obj;
		}
		else
		{
			sql->csv = csv;
		}
	}
	if( !sql->product )
	{
		sql->product = (ProductInfo*)m_product.GetItem(0, ins->product->base.id,Create_ProductInfo);
		if( !sql->product->user_obj )
		{
			sql->product->user_obj = sql->product;
			sql->product->info.id = sql->product->Path();
			sql->product->exch_buf.Strcpy(ins->product->base.exchange);
			sql->product->name_buf.Strcpy(ins->product->base.name);
			sql->product->info.name = sql->product->name_buf.c_str();
			sql->product->info.exchange = sql->product->exch_buf.c_str();
			sql->product->info.nick_exchange = sql->product->info.exchange;

			sql->product->info.magnification = ins->info->product->magnification;
			sql->product->info.price_tick = ins->info->product->price_tick;
			sql->product->info.Multiple = ins->info->product->Multiple;
			sql->product->info.type = ins->product->base.type;
			sql->product->info.rounded = ins->product->base.rounded;
			sql->product->info.close_today_flag = ins->product->base.close_today_flag;
		}
	}

	return sql;
}

int DepthStore_CSV_on_unzip_depth(const char *ins_id,const MarketDepthFull * depth,CsvWriteInfo * o)
{
	//depth->minute->minute = o->sql->ins->product->Minute(depth->base->nTime);
	for( int i=0; i< o->m_out_cnt; i++)
	{
		if( o->m_csv_item[i].def_val )
		{
			o->sql->csv->Printf("%s,",o->m_csv_item[i].def_val);
			continue;
		}
		o->m_csv_item[i].csv_write_val(o->sql,depth);
	}
	o->sql->csv->Printf("\n");
	return 0;
}

void * DepthStore_CSV::SaveDepth(E15_QIF_Instrument * ins,const MarketDepthFull * depth,void * store_obj)
{
	if( !m_out.m_csv_item )
		return 0;
	if( depth->base->nActionDay == 0 )
		return store_obj;
	m_out.sql = GetTickSql(ins,depth->base->nActionDay,(InstrumentInfo *)store_obj);
	DepthStore_CSV_on_unzip_depth(ins->nick_id,depth,&m_out);
	//真正写入
	return m_out.sql;
}



void * DepthStore_CSV::SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s,const E15_String * k,void * store_obj)
{
	if( !m_out.m_csv_item )
		return 0;
	if( uid->day == 0 )
		return store_obj;
	m_out.sql = GetTickSql(ins,uid->day,(InstrumentInfo *)store_obj);
	if( !m_out.sql )
		return m_out.sql;

	E15_StockZipHelper::UnzipDepth(&m_out,(on_unzip_depth)DepthStore_CSV_on_unzip_depth,s->c_str(),s->Length());
	//真正写入
	return m_out.sql;
}

//Each(unsigned int type,int (*f)(E15_TreeItem * obj,void * param), void * param) const

int do_csv_flush(E15_TreeItem * obj,void * param)
{
	((InstrumentInfo*)obj)->csv->Flush();
	return 0;
}

void DepthStore_CSV::Flush(int force_all )
{
	if( csv )
	{
		csv->Flush();
		return ;
	}

	m_mangle.Each(0,do_csv_flush,0);

}

void DepthStore_CSV::SetZipMethod(const char * method )
{
}

E15_Stock_History_API E15_DepthStore * Create_E15_DepthStore(int readonly)
{
	return new DepthStore_CSV(readonly);
}
