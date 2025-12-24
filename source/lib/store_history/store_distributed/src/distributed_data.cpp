#include <string.h>

#include "distributed_data.h"


DBHostInfo::DBHostInfo()
{
	db_name = "";
	store.obj = 0;
	index = 0;
	engine = new E15_StoreEngine;
}

DBHostInfo::~DBHostInfo()
{
	delete engine;
}


DBHostInfoRef::DBHostInfoRef()
{
	day_min = -1;
	day_max = 0;
	db = 0;
}

DBHostInfoRef::~DBHostInfoRef()
{
}

DBGroup::DBGroup(int cnt)
{
	if( cnt < 1 )
		cnt = 1;
	gn = "";
	db_list = new DBHostInfo *[cnt] ;
	g_size = cnt;
	g_cnt = 0;
}

DBGroup::~DBGroup()
{
	delete [] db_list;
}

void DBGroup::AddDB(DBHostInfo * db)
{
	if( g_cnt >= g_size )
		return ;

	db_list[g_cnt] = db;
	g_cnt++;
}


DBHostInfoRef * DBGroup::PeekDB(DistributedInsInfo * ins,unsigned int day)
{
	if( g_cnt < 1 )
		return 0;
	long pos = ins->hash % g_cnt;
	DBHostInfo * db = db_list[pos];

	DBHostInfoRef * ref_head = (DBHostInfoRef *)ins->db_list->Head(0);

	if( ref_head && ref_head->db == db )
	{
		if( ref_head->day_max < day )
			ref_head->day_max = day;
		return ref_head;
	}
	DBHostInfoRef * ref = ref_head;
	while( ref )
	{
		if( ref->db == db )
			break;
		ref = (DBHostInfoRef *)ref->Next();
	}

	if( ref )
	{
		//使用head;找到了，使用最新的那个，避免旧的数据库记录不连续的2段数据
		if( ref_head->day_max < day )
			ref_head->day_max = day;
		return ref_head;
	}

	//没有找到，使用最新的分布数据库
	ref = new DBHostInfoRef;
	ref->db = db;
	ref->day_max = day;
	ref->day_min = day;
	ins->db_list->PutHead(ref);
	return ref;
}


DistributedInsInfo::DistributedInsInfo()
{
	pinfo = 0;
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

	hash = 0;
	db = 0;
	db_list = new E15_Queue(0,0);
}

DistributedInsInfo::~DistributedInsInfo()
{
	delete db_list;
}

DBHostInfoRef * DistributedInsInfo::PeekDB(unsigned int day)
{
	DBHostInfoRef * ref = (DBHostInfoRef *)db_list->Head(0);
	return ref;

/*
	while( ref )
	{
		if( day >=ref->day_min && day <= ref->day_max )
			break;

		ref = (DBHostInfoRef *)ref->Next();
	}

	return ref;
*/

}


DistributedProductInfo::DistributedProductInfo()
{
	memset(&info,0,sizeof(info));
	dg = 0;
}

DistributedProductInfo::~DistributedProductInfo()
{
}

DistributedDiaAlias::DistributedDiaAlias(int cnt)
{
	dt = new DiaType *[cnt+1];
	tt = new DiaType *[cnt+1];

	for( int i=0; i< cnt; i++)
	{
		dt[i] = 0;
		tt[i] = 0;
	}
	dt[cnt] = 0;
	tt[cnt] = 0;


}

DistributedDiaAlias::~DistributedDiaAlias()
{
	delete [] dt;
	delete [] tt;
}
