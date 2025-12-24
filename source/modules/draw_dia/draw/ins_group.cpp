#include "ins_group.h"

DepthDrawGroup::DepthDrawGroup()
{
	ins_list = new E15_Queue(0,0);

	offset = 0;
	cols_offset = 1;
	first_index = 0;
	selected_index = -1;
	m_index_width2 = 0;
	rows_first = 0;
	m_rows_max = 0;

	sort_cols = 0;
	sort_type = 0;
}

DepthDrawGroup::~DepthDrawGroup()
{
	delete ins_list;
}

E15_DepthDrawItem * DepthDrawGroup::PreRow(E15_DepthDrawItem * cur)//前移一个当前行
{
	if( !cur )
		return 0;

	E15_DepthDrawItem * ret = (E15_DepthDrawItem *)cur->Pre();
	if( !ret )
	{
		if( !cur->parent )
			return 0;
		ret = cur->parent ;
		return ret;
	}

	if( !ret->sub_items )
		return ret;//无子节点
	if( ret->expand ==  0 )
		return ret;//非展开模式
	if( ret->sub_items->Count() == 0 )
		return ret;//无子节点

	ret = (E15_DepthDrawItem *)ret->sub_items->Tail(0);

	return ret;
}

E15_DepthDrawItem * DepthDrawGroup::NextRow(E15_DepthDrawItem * cur)//前移一个当前行
{
	if( !cur )
		return 0;

	E15_DepthDrawItem * ret = 0;
	if( cur->sub_items )
	{
		if( cur->expand == 1)
		{
			//展开,当前为主节点，则进入第一个子节点
			ret = (E15_DepthDrawItem *)cur->sub_items->Head(0);
			if( ret )
				return ret ;
		}
		//子节点无有效数据，获取下一个主节点
		ret = (E15_DepthDrawItem *)cur->Next();
		return ret ;
	}

	ret = (E15_DepthDrawItem *)cur->Next();
	if( ret )
		return ret;
	if( !cur->parent)
		return ret;
	ret = (E15_DepthDrawItem *)cur->parent->Next();
	return ret;
}

int DepthDrawGroup::doAddIns(E15_InstrumentCache * cache,E15_QIF_Instrument * ins,E15_DepthDrawItem * ddi )
{
	E15_TreeItem * ti_ins = tree.GetItem(0, ins->nick_id );
	if( ti_ins->user_obj )
		return 0;//已经加入过
	ins_update = 1;
	E15_DepthDrawItem * d2 = new E15_DepthDrawItem;
	d2->ins = ins;//g_modules.draw->Attach(ins);
	ti_ins->user_obj = d2;

	if( !ddi )
	{
		ins_list->PutTail(d2);
		m_rows_max++;
		return 1;
	}

	//作为子项加入视图
	d2->parent = ddi;
	ddi->sub_items->PutTail(d2);

	if( !ddi->master )
	{
		//还没有主力，则作为ddi的别称放入,合约总数无变化
		ddi->master = d2;
		ddi->ins = d2->ins;
		ddi->master->Remove();//主力合约从子队列抽出来
		return 1;
	}
	if( ddi->master == d2)
		return 1;

	if( ddi->expand )
		m_rows_max--;

	if( ins->info->base->master_flag != 1 )
		return 1;
	//把原来的master
	ddi->sub_items->PutHead(ddi->master);
	ddi->ins = d2->ins;
	ddi->master = d2;
	ddi->master->Remove(); //主力合约从子队列抽出来

	return 1;
}

int DepthDrawGroup::AddIns(E15_InstrumentCache * cache,const char * ins_id)
{
	E15_QIF_Instrument * ins = cache->PeekInstrument(ins_id);
	if( !ins )
		return 0;
	return doAddIns(cache,ins,0);
}

int DepthDrawGroup::RemoveIns(E15_InstrumentCache * cache,const char * ins_id)
{
	E15_TreeItem * ti_ins = tree.PeekItem(0, ins_id );
	if( !ti_ins )
		return 0;
	E15_DepthDrawItem * d2 = (E15_DepthDrawItem *)ti_ins->user_obj;
	ti_ins->user_obj = 0;
	tree.Remove(0, ins_id);

	if( d2 == rows_first )
	{
		rows_first = NextRow(d2);
		if( !rows_first )
		{
			rows_first = PreRow(d2);
			if( rows_first )
				first_index--;
		}
	}

	if( !d2->parent )
	{
		m_rows_max--;
		if( d2->expand )
		{
			m_rows_max -= d2->sub_items->Count();
		}
	}
	else
	{
		if( d2->parent->expand )
			m_rows_max--;
	}
	delete d2;
	return 1;
}

int DepthDrawGroup::AddSubIns(E15_InstrumentCache * cache,E15_DepthDrawItem * ddi)
{
	int ret = 0;
	E15_QIF_Instrument * ins = (E15_QIF_Instrument *)ddi->product->instruments->Head(0);
	while( ins )
	{
		ret += doAddIns(cache,ins,ddi);
		ins = (E15_QIF_Instrument *)ins->Next();
	}
	return ret;
}

int DepthDrawGroup::AddProduct(E15_InstrumentCache * cache,const char * id)
{
	E15_QIF_Product * product = cache->PeekProduct(id);
	if( !product )
		return 0;
	return doAddProduct(cache,product);
}


int DepthDrawGroup::doAddProduct(E15_InstrumentCache * cache,E15_QIF_Product * product)
{
	E15_TreeItem * ti = tree.GetItem(1, product->id );
	if( !ti )
		return 0;
	ins_update = 1;
	int ret = 1;
	E15_DepthDrawItem * ddi = 0;
	ddi = (E15_DepthDrawItem *)ti->user_obj;
	if( !ti->user_obj )
	{
		ddi = new E15_DepthDrawItem;
		ddi->sub_items = new E15_Queue(0,0);

		ddi->ins = product->master;
		ti->user_obj = ddi;
		ddi->product = product;
		m_rows_max++;
		ins_list->PutTail(ddi);
		if( !rows_first )
		{
			rows_first = ddi;
			first_index = 0;
		}
	}

	ret += AddSubIns(cache,ddi);
	//处理合约
	return ret;
}

struct GroupAddProduct
{
	DepthDrawGroup * group;
	E15_InstrumentCache * cache;
	E15_ExchangeId exid;
	int product_type;
	int ret;

};

int Group_do_add_product(E15_QIF_Product * product,GroupAddProduct * p)
{
	if( p->exid >= 0  )
	{
		if( product->base.exchange_type != p->exid )
			return 0;
	}
	if( p->product_type >= 0)
	{
		if( product->base.type != p->product_type )
			return 0;
	}
	else
	{
		if( product->base.type == E15_InstrumentType_customizedCombination )
			return 0;
	}
	p->ret += p->group->doAddProduct(p->cache, product);
	return 0;
}

int DepthDrawGroup::AddAllProduct(E15_InstrumentCache * cache)
{
	GroupAddProduct pp;
	pp.group = this;
	pp.cache = cache;
	pp.ret = 0;
	pp.exid = Exchange_UNKNOWN;
	pp.product_type = -1;
	cache->Each( (int (*)(E15_QIF_Product *,void *))Group_do_add_product,&pp);
	return pp.ret;
}

int DepthDrawGroup::AddExchangeProduct(E15_InstrumentCache * cache,const char * exchange)
{
	GroupAddProduct pp;
	pp.group = this;
	pp.cache = cache;
	pp.ret = 0;
	pp.exid = get_exchange_index(exchange);
	if( pp.exid == Exchange_UNKNOWN )
		return 0;
	pp.product_type = -1;
	cache->Each( (int (*)(E15_QIF_Product *,void *))Group_do_add_product,&pp);
	return pp.ret;
}

//

void on_arbitrage_depth(E15_QIF_Instrument * ins,void * obj)
{
	int flag = 0x1;
	ins->user_obj->depth_notify->each( (int (*)(E15_Object *,void *))do_update_depth_flag, &flag);
}


int on_arbitrage_ins(E15_QIF_Instrument * ins,void * obj)
{
	if( !ins->ar_info )
		return 0;
	InstrumentUserInfo * info = new InstrumentUserInfo;
	ins->SetData(info, E15_CxxObject_Delete);
	ins->ar_info->SetCallback(on_arbitrage_depth, obj);
	return 0;
}

int DepthDrawGroup::AddArbitrage(E15_InstrumentCache * cache)
{
	cache->InitArbitrage("../ini/arbitrage.ini", on_arbitrage_ins, this);
	GroupAddProduct pp;
	pp.group = this;
	pp.cache = cache;
	pp.ret = 0;
	pp.exid = Exchange_UNKNOWN;
	pp.product_type = E15_InstrumentType_customizedCombination;
	cache->Each( (int (*)(E15_QIF_Product *,void *))Group_do_add_product,&pp);
	return pp.ret;
}

int DepthDrawGroup::RemoveProduct(E15_InstrumentCache * cache,const char * id)
{
	E15_TreeItem * ti = tree.PeekItem(1, id );
	if( !ti )
		return 0;
	ins_update = 1;
	E15_DepthDrawItem * d2 = (E15_DepthDrawItem *)ti->user_obj;
	ti->user_obj = 0;
	tree.Remove(1, id);

	if( d2 == rows_first )
	{
		rows_first = NextRow(d2);
		if( !rows_first )
		{
			rows_first = PreRow(d2);
			if( rows_first )
				first_index--;
		}
	}
	m_rows_max --;
	if( d2->expand )
		m_rows_max -= d2->sub_items->Count();
	delete d2;
	return 1;
}

int DepthDrawGroup::RemoveAll(E15_InstrumentCache * cache)
{
	rows_first = 0;
	tree.Remove();
	ins_list->RemoveAll();
	m_rows_max = 0;
	ins_update = 1;
	return 1;
}

int depth_sort_func(E15_DepthDrawItem * a,E15_DepthDrawItem * b,DiaDepth_HeaderItem * cols)
{
	int ret = cols->info->fsort(a->ins,b->ins,cols->sort_type);
	return ret;
}

//E15_DepthDrawItem
int depth_sort_sub(E15_DepthDrawItem * ins,DiaDepth_HeaderItem * cols)
{
	ins->sub_items->QSort((int (*)(E15_Object *,E15_Object *,void *))depth_sort_func, cols);
	return 0;
}

void DepthDrawGroup::Sort(DiaDepth_HeaderItem * cols)
{
	ins_list->QSort((int (*)(E15_Object *,E15_Object *,void *))depth_sort_func, cols);
	//排子项目
	ins_list->each( (int (*)(E15_Object *,void *))depth_sort_sub, cols);

	E15_DepthDrawItem * row = (E15_DepthDrawItem *)ins_list->Head(0);
	for( int i=0; i< first_index;i++ )
	{
		row = NextRow(row);
	}
	rows_first = row;
	ins_update = 1;
}

void DepthDrawGroup::OnDominantChange(E15_QIF_Product * p)
{
	E15_TreeItem * ti = tree.PeekItem(1, p->id );
	if( !ti )
		return ;
	if( !ti->user_obj )
		return ;
	E15_TreeItem * ti_ins = tree.PeekItem(0, p->dominant.dominant->nick_id );
	if( !ti_ins )
		return ;//已经加入过
	if( !ti_ins->user_obj )
		return ;

	E15_DepthDrawItem * ddi = (E15_DepthDrawItem *)ti->user_obj;
	if( ddi->master )
	{
		if( ddi->master == (E15_DepthDrawItem *)ti_ins->user_obj )
			return ;
		ddi->sub_items->PutHead(ddi->master);
	}

	((E15_DepthDrawItem *)ti_ins->user_obj)->Remove();
	ins_update = 1;
	ddi->master = (E15_DepthDrawItem *)ti_ins->user_obj;
	ddi->ins = ((E15_DepthDrawItem *)ti_ins->user_obj)->ins ;
}
