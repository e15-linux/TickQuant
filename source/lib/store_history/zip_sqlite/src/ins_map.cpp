#include <string.h>

#include "E15_tree.h"
#include "E15_file.h"
#include "E15_system.h"
#include "E15_debug.h"
#include "ins_map.h"

#include "E15_db_client.h"
extern E15_DB_Client * (*l_db_Create)();


ProductInfo::ProductInfo()
{
	memset( &info,0,sizeof(info) );
	info.id = "";
	info.exchange = "";
	info.name = "";
	info.price_tick = 1;
	info.Multiple = 1;
	write_db = 0;
	info.magnification = 1;
	info.day_range.day_max = 0;
	info.day_range.day_min = -1;
}

ProductInfo::~ProductInfo()
{

}

InstrumentInfo::InstrumentInfo()
{
	uuid = 0;

	cmd[0] = 0;
	cmd[1] = 0;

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
	zip_k_hour = 0;
	zip_k_min = 0;
}

InstrumentInfo::~InstrumentInfo()
{
	delete cmd[0];
	delete cmd[1];
	delete zip_depth;
	delete zip_k_hour;
	delete zip_k_min;
}

static E15_TreeItem *  Create_InstrumentInfo()
{
	return new InstrumentInfo;
}

E15_TreeItem *  Create_ProductInfo()
{
	return new ProductInfo;
}

int do_close_stmt(InstrumentInfo * ti,int * close_flag)
{
	if( !close_flag  )
	{
		delete ti->cmd[0];
		ti->cmd[0] = 0;

		delete ti->cmd[1];
		ti->cmd[1] = 0;

		return 0;
	}

	if( *close_flag & 0x1 )
	{
		delete ti->cmd[0];
		ti->cmd[0] = 0;
	}
	if( *close_flag & 0x2 )
	{
		delete ti->cmd[1];
		ti->cmd[1] = 0;
	}

	return 0;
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

int do_save_insmap(InstrumentInfo * ti,E15_SqlCmd * cmd )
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

	cmd->Reset();
	return 0;
}


int do_init_save_stmt(InstrumentInfo * ti,CreateMangleParams * p)
{
	delete ti->cmd[p->master_slave];
	ti->cmd[p->master_slave] = 0;

	ti->cmd[p->master_slave] = p->db->CreateCmd();
	ti->cmd[p->master_slave]->SetSqlFmt(p->sql,ti->uuid);

	return 0;
}

int do_save_dia_map(DiaType * obj,DiaType * parent,CreateMangleParams * p)
{
	p->cmd->Reset();

	p->cmd->GetParam(0)->BindString(obj->class_name);
	p->cmd->GetParam(1)->BindString(obj->name);
	p->cmd->GetParam(2)->Bind( (long long)obj->param);
	p->cmd->GetParam(3)->Bind( obj->parent_index);
	p->cmd->GetParam(4)->Bind( obj->type_index);

	p->cmd->ExecuteSql();

	return 0;
}

void do_load_pro_map(const char * dbfile,E15_Tree * mangle )
{
	if( !E15_FileApi::Exist(dbfile))
		return;

	E15_DB_Client * db =  l_db_Create();
	db->Open(dbfile );
	E15_SqlCmd * cmd = db->CreateCmd() ;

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
		p->info.day_range.day_max = 0;
		p->info.day_range.day_min = -1;
	}

	delete cmd;
	delete db;
}

void do_load_ins_map(const char * dbfile,E15_Tree * mangle ,E15_Tree * product,DayRange * dr)
{
	if( !E15_FileApi::Exist(dbfile))
		return;

	E15_DB_Client * db =  l_db_Create();
	db->Open(dbfile );
	E15_SqlCmd * cmd = db->CreateCmd() ;

	cmd->SetSql("SELECT ins_id,mangle,begin_day,end_day,product,OpenDate,ExpireDate FROM ins_map2 ");
	InstrumentInfo *  sql = 0;
	cmd->ExecuteSql();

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

		do
		{
			if( sql->user_obj )
				break;
			sql->info.id = sql->Path();
			sql->info.nick_id = sql->info.id ;
			sql->info.day_max = ed;
			sql->info.day_min = bd;
			sql->uuid = mangle_id;

			sql->info.OpenDate = cmd->GetResult(5)->GetInt();
			sql->info.ExpireDate = cmd->GetResult(6)->GetInt();

			sql->user_obj = sql;//已经有数据了

			if( !pid[0] )
				break;
			sql->update_product = 0;
			sql->product = (ProductInfo*)product->PeekItem(0, pid);

		} while (0);
		if( sql->product )
		{
			if( bd < sql->product->info.day_range.day_min )
				sql->product->info.day_range.day_min = bd;
			if( ed > sql->product->info.day_range.day_max )
				sql->product->info.day_range.day_max = ed;
		}
		if( dr )
		{
			if( bd < dr->day_min )
				dr->day_min = bd;
			if( ed > dr->day_max )
				dr->day_max = ed;
		}
	}
	delete cmd;
	delete db;
}


int do_create_mangle(InstrumentInfo * ti,CreateMangleParams * p )
{
	if( ti->info.ExpireDate < p->day )
		return 0;
		
	p->cmd->SetSqlFmt(p->sql,ti->uuid);
	p->cmd->ExecuteSql();

	return 0;

}

int do_product_qry(ProductInfo * obj,ProductCB * p)
{
	p->f(p->obj,&obj->info);
	p->cnt++;
	return 0;
}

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

InstrumentInfo * do_get_sql_obj(E15_Tree * tree,const char * id,InstrumentInfo * sql)
{
	if( sql )
		return sql;
	
	sql = (InstrumentInfo*)tree->GetItem(0,id,Create_InstrumentInfo);
	return sql;
}
