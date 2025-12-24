#include <string.h>

#include "E15_tree.h"
#include "E15_file.h"
#include "E15_debug.h"
#include "E15_system.h"
#include "ins_map.h"

#include "E15_db_client.h"
#include "E15_pool.h"

ProductInfo::ProductInfo()
{
	memset( &info,0,sizeof(info) );
	info.id = "";
	info.exchange = "";
	info.name = "";
	info.price_tick = 1;
	info.Multiple = 1;
	info.magnification = 1;

	write_db = 0;
	info.day_range.day_min = -1;
	info.day_range.day_max = 0;
}

ProductInfo::~ProductInfo()
{

}

InstrumentInfo::InstrumentInfo()
{
	uuid = 0;
	product = 0;

	update_product = 1;

	memset(&info,0,sizeof(info));
	// E15_QIF_RateParams rate;
	// E15_QIF_Margin     margin;
	// E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;

	info.day_min = -1;
	info.rate = &rate;
	update_day = 0;

	zip_depth = 0;
	zip_k_min = 0;
	zip_k_hour = 0;
}

InstrumentInfo::~InstrumentInfo()
{
	delete zip_depth;
	delete zip_k_min;
	delete zip_k_hour;
}

static E15_TreeItem *  Create_InstrumentInfo()
{
	return new InstrumentInfo;
}

E15_TreeItem *  Create_ProductInfo()
{
	return new ProductInfo;
}
/*
"CREATE TABLE IF NOT EXISTS T_Pmap("
"product VARCHAR(32) PRIMARY KEY, "
"exchange varchar(64) ,"
"name varchar(128),"
"mangle int NOT NULL,"
"price_tick int not null,"
"multi int not null,"
"begin_day int not null,"
"end_day int not null,"
"ProductType integer null"
");";*/

void do_load_pro_map(E15_SqlCmd * cmd,E15_Tree * mangle )
{
	if( !cmd )
		return ;
	if( !cmd->SetSql("SELECT product,exchange,name,mangle,price_tick,multi,ProductType FROM T_Pmap ") )
		return ;
	ProductInfo *  p = 0;
	cmd->ExecuteSql();
	while ( cmd->Fetch() )
	{
		const char *id = cmd->GetResult(0)->GetString();
		p = (ProductInfo *)mangle->GetItem(0,id, Create_ProductInfo);
		if( p->user_obj )
			continue;
		const char *ex = cmd->GetResult(1)->GetString();
		const char *na = cmd->GetResult(2)->GetString();
		p->info.id = p->Path();
		p->user_obj = p;
		p->write_db = 1;
		p->exch_buf.Strcpy(ex);
		p->name_buf.Strcpy(na);

		p->info.name = p->name_buf.c_str();
		p->info.exchange = p->exch_buf.c_str();
		p->info.nick_exchange = p->info.exchange;
		p->info.magnification = cmd->GetResult(3)->GetInt();
		p->info.price_tick = cmd->GetResult(4)->GetInt();
		p->info.Multiple = cmd->GetResult(5)->GetInt();
		p->info.type = cmd->GetResult(6)->GetInt();
	}
	cmd->Reset();
}

/*
	"exchange varchar(32) null,"
	"product varchar(32) null,"
	"OpenDate int null,"
	"ExpireDate int null"
 */

void update_ins_date(InstrumentInfo *  sql,E15_SqlCmd * cmd)
{
	if( !cmd )
		return ;
	if( !cmd->SetSql("SELECT end_day FROM ins_map2 where ins_id = ?") )
		return ;
	cmd->GetParam(0)->BindString(sql->info.nick_id);
	cmd->ExecuteSql();
	while ( cmd->Fetch() )
	{
		unsigned ed = cmd->GetResult(0)->GetInt();
		if( ed > sql->info.day_max )
			sql->info.day_max = ed;
		if( sql->info.ExpireDate < sql->info.day_max )
			sql->info.ExpireDate = sql->info.day_max;
	}
}

void do_load_ins_map(E15_SqlCmd * cmd,E15_Tree * mangle ,E15_Tree * product, E15_Pool * m_mangle_by_uuid )
{
	if( !cmd )
		return ;
	if( !cmd->SetSql("SELECT ins_id,mangle,begin_day,end_day,product,OpenDate,ExpireDate FROM ins_map2 ") )
		return ;
	InstrumentInfo *  sql = 0;
	cmd->ExecuteSql();

	E15_Id rid;

	const char * pid;

	while ( cmd->Fetch() )
	{
		const char *ins_id = cmd->GetResult(0)->GetString();
		unsigned int mangle_id = cmd->GetResult(1)->GetInt();
		unsigned bd = cmd->GetResult(2)->GetInt();
		unsigned ed = cmd->GetResult(3)->GetInt();

		pid = cmd->GetResult(4)->GetString();

		sql = (InstrumentInfo*)mangle->GetItem(0,ins_id, Create_InstrumentInfo);
		E15_SystemApi::GetDayTime(&sql->update_day, 0);
		if( sql->user_obj )
			continue;
		sql->info.id = sql->Path();
		sql->info.nick_id = sql->info.id;

		sql->info.day_max = ed;
		sql->info.day_min = bd;
		sql->uuid = mangle_id;


		sql->info.OpenDate = cmd->GetResult(5)->GetInt();
		sql->info.ExpireDate = cmd->GetResult(6)->GetInt();

		if( sql->info.ExpireDate < sql->info.day_max )
			sql->info.ExpireDate = sql->info.day_max;
		sql->user_obj = sql;//已经有数据了

		sql->update_product = 1; //默认需要更新

		do
		{
			if( !pid[0] )
				break;
			sql->product = (ProductInfo*)product->PeekItem(0, pid);
			if( !sql->product)
				break;
			sql->update_product = 0;
			if( ed > sql->product->info.day_range.day_max )
				sql->product->info.day_range.day_max = ed;
			if( bd < sql->product->info.day_range.day_min )
				sql->product->info.day_range.day_min = bd;
		}while(0);

//		E15_Debug::PrintfNT(0,"%s(%u) [%u,%u]\n",ins_id,mangle_id,bd,ed);
		if( m_mangle_by_uuid)
		{
			InstrumentById *p = (InstrumentById *)m_mangle_by_uuid->Alloc(mangle_id,0,&rid);
			if( p )
			{
				p->info = sql;
				p->ins_id = sql->Path();
			}
		}
	}
}

E15_Object * Create_InstrumentById(void * p)
{
	return new InstrumentById;
}

int do_QueryInstrument(InstrumentInfo * ti,CreateQueryParams * p)
{
	p->cnt ++;
	ProductBaseInfo * pi = 0;
	if( ti->product )
		pi = &ti->product->info;
	return p->OnInstrument(p->obj,&ti->info,pi,ti->uuid);
}

int do_QueryDiaType(DiaType * dt,CreateQueryParams * p)
{
	p->cnt ++;
	return p->OnDiaType(p->obj,p->market,dt);
}


int do_save_insmap(InstrumentInfo * ti, E15_SqlCmd * cmd )
{
	const char * ins_id = ti->Path();

	cmd->GetParam(0)->BindString(ins_id);
	cmd->GetParam(1)->Bind(ti->uuid);
	cmd->GetParam(2)->Bind(ti->info.day_min);
	cmd->GetParam(3)->Bind(ti->info.day_max);

	if( ti->product )
	{
		cmd->GetParam(4)->BindString(ti->product->info.exchange);
		cmd->GetParam(5)->BindString(ti->product->info.id);
	}
	else
	{
		cmd->GetParam(4)->BindString("");
		cmd->GetParam(5)->BindString("");
	}

	cmd->GetParam(6)->Bind(ti->info.OpenDate);
	cmd->GetParam(7)->Bind(ti->info.ExpireDate);

	cmd->ExecuteSql();

	return 0;
}

int do_save_productmap(ProductInfo * product, E15_SqlCmd * cmd )
{
	int index = 0;
	cmd->SetSql("replace into T_Pmap values(?,?,?,?,?,?,?,?,?)");
	cmd->GetParam(index++)->BindString(product->info.id);
	cmd->GetParam(index++)->BindString(product->info.exchange);
	cmd->GetParam(index++)->BindString(product->info.name);
	cmd->GetParam(index++)->Bind(product->info.magnification);
	cmd->GetParam(index++)->Bind(product->info.price_tick);
	cmd->GetParam(index++)->Bind(product->info.Multiple);
	cmd->GetParam(index++)->Bind(0);
	cmd->GetParam(index++)->Bind(0);
	cmd->GetParam(index++)->Bind(product->info.type);

	cmd->ExecuteSql();
	cmd->Reset();
	product->write_db = 1;

	return 0;
}

int do_save_dia_map(DiaType * dt,DiaType *parent,E15_SqlCmd * cmd)
{
	cmd->GetParam(0)->BindString(dt->class_name);
	cmd->GetParam(1)->BindString(dt->name);
	cmd->GetParam(2)->Bind((long long)dt->param);
	cmd->GetParam(3)->Bind(dt->parent_index);
	cmd->GetParam(4)->Bind(dt->type_index);

	cmd->ExecuteSql();

	return 0;
}


int do_product_qry(ProductInfo * obj,ProductCB * p)
{
	p->f(p->obj,&obj->info);
	p->cnt++;
	return 0;
}


InstrumentInfo * do_get_sql_obj(E15_Tree * tree,const char * id,InstrumentInfo * sql)
{
	if( sql )
		return sql;
	
	sql = (InstrumentInfo*)tree->GetItem(0,id,Create_InstrumentInfo);
	return sql;
}
