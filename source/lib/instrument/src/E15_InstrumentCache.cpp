#include <string.h>

#include "E15_system.h"
#include "E15_debug.h"


#include "instrument_mgr.h"
#include "E15_InstrumentObj.h"
#include "E15_ProductObj.h"
#include "E15_InstrumentCache.h"

E15_InstrumentCacheObj::E15_InstrumentCacheObj()
{
	m_product = new E15_Queue(0,0);
	m_expired = new E15_Queue(0,0);
	memset(m_type_limit,0,sizeof(m_type_limit) );
	int i;
	for( i=0; i< 256; i++)
		m_type_limit[i] =  1;
	filter_mode = 0;
	nick_id = 0;

	uuid_seq.instrument = 0;
	uuid_seq.product = 0;

}


E15_InstrumentCacheObj::~E15_InstrumentCacheObj()
{
	delete m_product;
	delete m_expired;
}

void E15_InstrumentCacheObj::Init(const char * ini_file)
{
	if( !ini_file )
		return ;

	if( ini.Read(ini_file) < 0 )
		return ;

	int i;

	int type_index;

	if( ini.SetSection("types") )
	{
		for( i=0; i< 256; i++)
			m_type_limit[i] =  0;

		const char * key = ini.GetFirstKey();
		while( key )
		{
			type_index = -1;
			ini.Read(key,type_index);

			if( type_index >= 0 )
			{
				type_index &= 0xff;
				m_type_limit[type_index] = 1;
			}
			key = ini.GetNextKey();
		}
	}

	m_type_limit[E15_InstrumentType_customizedCombination] = 1;
	ini.SetSection("filter");
	ini.Read("mode",filter_mode);
	ini.Read("nick_id",nick_id);

}

E15_QIF_Instrument * E15_InstrumentCacheObj::PeekInstrument(const char * id)
{
	if( !id )
		return 0;
	E15_TreeItem * ti = m_data.PeekItem(2, id);
	if (ti )
		return (E15_QIF_Instrument *)ti->user_obj;

	return 0;
}

E15_QIF_Product * E15_InstrumentCacheObj::PeekProduct(const char * id)
{
	E15_TreeItem * ti = m_data.PeekItem(0, id);
	if( !ti )
		return 0;
	return (E15_QIF_Product *)ti->user_obj;
}

static void CopyInfo(const InstrumentBaseInfo * info,InstrumentBaseInfo * dst)
{
	*dst->rate = *info->rate;

	if( info->day_min != 0  && info->day_min < dst->begin )
		dst->begin = info->begin;
	if( info->end > dst->end )
		dst->end = info->end;


	dst->OpenDate = info->OpenDate;
	if( info->ExpireDate > dst->ExpireDate )
		dst->ExpireDate = info->ExpireDate;

	if( info->StartDelivDate > dst->StartDelivDate )
		dst->StartDelivDate = info->StartDelivDate;

	dst->master_flag = info->master_flag;
	dst->is_virtual = info->is_virtual;
	dst->order_limit = info->MaxLimitOrderVolume;

}

int E15_InstrumentCacheObj::Discard(const InstrumentBaseInfo * info,const ProductBaseInfo * product)
{
	if( product->type > 0xff )
		return 1;
	if( !m_type_limit[product->type & 0xff] )
		return 1;

	if( !product->id )
		return 1;
	if( !product->exchange )
		return 1;
	if( !info->id )
		return 1;

	if( !filter_mode )
		return 0;

	//白名单，必须有配置
	if( !ini.SetSection(product->exchange) )
		return 1;
	if( ini.ReadString(product->id, 0) )
		return 0;
	return 1;
}

const char * E15_InstrumentCacheObj::GetProductName(const ProductBaseInfo * pinfo,int force)
{
	if( !force )
	{
		if( pinfo->type > 0xff )
			return 0;
		if( !m_type_limit[pinfo->type & 0xff] )
			return 0;
	}

	if( !pinfo->exchange )
		return 0;
	if( !pinfo->id )
		return 0;
	if( pinfo->Multiple == 0 )
		return 0;
	if( pinfo->magnification == 0 )
		return 0;

	if( filter_mode )
	{
		//白名单，必须有配置
		if( !ini.SetSection(pinfo->exchange) )
			return 0;
		return ini.ReadString(pinfo->id, 0);
	}
	//默认以交易所查询名称为准
	const char * name = pinfo->name;
	if( !ini.SetSection(pinfo->exchange) )
		return name;
	return ini.ReadString(pinfo->id, name);
}

E15_QIF_Product * E15_InstrumentCacheObj::InitProduct(const ProductBaseInfo * pinfo )
{
	return doInitProduct(pinfo,0);
}


void update_ins_name(const InstrumentBaseInfo * info,E15_QIF_InstrumentObj * ins,E15_QIF_ProductObj * product)
{
	if( product->base.type_e == E15_InstrumentType_Options )
		ins->name_str.Strcpy(info->name);
	else
		ins->name_str.Strcpy(product->base.name);
	do
	{
		if( FUTURE_CN_CZCE == product->base.exchange_type )
		{
			if( info->ExpireDate == (unsigned int)-1 )
				break;
			if( info->ExpireDate == 0 )
				break;
			ins->name_str.Append("-%04d",(info->ExpireDate / 100 )%10000);
			break;
		}
		if( product->base.exchange_type >= FUTURE_CN_CFFEX && product->base.exchange_type <  STOCK_CN_SH )
		{
			ins->name_str.Addch('-');
			ins->name_str.Strcat(info->id + strlen(product->base.id),4);
			break;
		}
		do
		{
			if( product->base.type_e > E15_InstrumentType_Max )
				break;
			if( info->ExpireDate == (unsigned int)-1 )
				break;
			if( info->ExpireDate == 0 )
				break;
			ins->name_str.Append("-%04d",(info->ExpireDate / 100 )%10000);
		}while(0);
	}while(0);
}

E15_QIF_Product * E15_InstrumentCacheObj::doInitProduct(const ProductBaseInfo * pinfo,int force)
{
	E15_QIF_ProductObj * product = 0;

	E15_TreeItem * ti = m_data.GetItem(0, pinfo->id);
	if( ti->user_obj )
	{
		product = (E15_QIF_ProductObj *)ti->user_obj;
		product->base.trade_time = pinfo->trade_time;
		if( pinfo->minutes_map )
			product->base.minutes_map = pinfo->minutes_map;
		return product;
	}

	const char * name = GetProductName(pinfo,force);
	if( !name )
		return 0;

	product = new E15_QIF_ProductObj;
	uuid_seq.product++;
	product->uuid.h = 0;
	product->uuid.l = uuid_seq.product;

	product->id = ti->Path();
	product->base.id = product->id;

	product->base.exchange_type = get_exchange_index(pinfo->exchange);
	product->name_str.Strcpy(name);

	product->base.name = product->name_str.c_str();

	product->exchange_str.Strcpy(pinfo->exchange);
	product->base.exchange = product->exchange_str.c_str();
	product->base.rounded = E15_SystemApi::CalcPriceRound(pinfo->price_tick, pinfo->magnification);
	product->base.status = 1;	//连续交易
	product->base.type = pinfo->type;

	product->sdk_exchange_ext.Strcpy(pinfo->sdk_exchange_info);
	product->base.sdk_exchange_info = product->sdk_exchange_ext.c_str();
	product->base.sdk_exchange_id = pinfo->sdk_exchange_id;

	product->base.Multiple = pinfo->Multiple;
	product->base.price_tick = pinfo->price_tick;
	product->base.magnification = pinfo->magnification;

	product->base.trade_time = pinfo->trade_time;
	product->base.day_range = pinfo->day_range;
	if( pinfo->minutes_map )
		product->base.minutes_map = pinfo->minutes_map;

	TradeTimeInfo * tt = &product->base.trade_time;

//	E15_Debug::Printf(0,"%s:%s 交易时间=[%06u:%06u][%06u:%06u]\n",product->base.id,product->base.name, tt->open_time,tt->night_close,tt->moning_open,tt->close_time);
	E15_Debug::Log(0,"%s:%s 交易时间=[%06u:%06u][%06u:%06u]\n",product->base.id,product->base.name,tt->open_time,tt->night_close,tt->moning_open,tt->close_time);

	product->update_flag = 1;
	m_product->PutTail(product);

	ti->user_obj = product;

	product->base.is_trading = 1; //默认为可交易状态，即使判断错误，也不影响交易（无行情驱动，除非在即将可交易时(可登录但无法交易)手动发起交易）
	product->base.close_today_flag = 0;
	do
	{
		if( product->base.exchange_id == FUTURE_CN_SHFE)
		{
			product->base.close_today_flag = 1;
			break;
		}
		if( product->base.exchange_id == FUTURE_CN_INE)
		{
			product->base.close_today_flag = 1;
			break;
		}
	}while(0);

	//创建一个虚拟的主连
	product->base.nick_exchange = product->base.exchange;

	E15_String mc;
	if( nick_id )
	{
		ini.SetSection("filter.nick");
		product->base.nick_exchange = ini.ReadString(product->base.exchange, product->base.exchange);
		mc.Sprintf("%s %s 主连",product->base.nick_exchange,pinfo->id);
	}
	else
		mc.Sprintf("%s主连",pinfo->id);

	ti = m_data.GetItem(1, mc.c_str() );

	E15_QIF_InstrumentObj * master = new E15_QIF_InstrumentObj;
	ti->user_obj = master;
	
	master->uuid.h = product->uuid.l;
	master->uuid.l = uuid_seq.instrument++;

	product->master = master;

	master->baseinfo.id = ti->Path();
	master->info->product = &product->base;

	master->product = product;

	master->name_str.Strcpy(product->base.name);
	master->name_str.Append("主连");
	master->baseinfo.name = master->name_str.c_str();

	master->baseinfo.master_flag =  E15_InstrumentMasterFlag_nothing;
	master->update_flag = 1;
	master->baseinfo.is_virtual = 1;

	master->nick_id = master->info->base->id;
	ti = m_data.GetItem(2, master->nick_id);
	ti->user_obj = master;

	master->info->hash  = E15_Key::HashString(master->nick_id,0);

	master->nick_id = master->baseinfo.id;
	master->baseinfo.nick_id = master->nick_id;
	master->baseinfo.day_max = product->base.day_range.day_max;
	master->baseinfo.day_min = product->base.day_range.day_min;
	master->pid = product->base.id;
	return product;
}

E15_QIF_Instrument * E15_InstrumentCacheObj::CheckInstrument(const InstrumentBaseInfo * info,const ProductBaseInfo * product )
{
	return doCheckInstrument(info,product,0);
}

E15_QIF_Instrument * E15_InstrumentCacheObj::doCheckInstrument(const InstrumentBaseInfo * info,const ProductBaseInfo * pinfo,int force )
{
	E15_QIF_ProductObj * product = (E15_QIF_ProductObj *)doInitProduct(pinfo,force);
	if( !product )
		return 0;

	E15_TreeItem * ti = m_data.GetItem(1, info->id);

	if( ti->user_obj )
	{
		E15_QIF_InstrumentObj * ret = (E15_QIF_InstrumentObj *)ti->user_obj;
		do
		{
			if( ret->info->base->OpenDate != info->OpenDate )
				break;
			if( ret->info->base->ExpireDate != info->ExpireDate )
				break;
			if( product->base.Multiple != pinfo->Multiple )
				break;
			if( product->base.price_tick != pinfo->price_tick )
				break;
			return ret;
		}while(0);

		ret->update_flag = 1;
		update_flag = 1 ;
		if( info->OpenDate > ret->info->base->OpenDate )
			ret->baseinfo.OpenDate = info->OpenDate ;
		if( info->ExpireDate > ret->info->base->ExpireDate )
			ret->baseinfo.ExpireDate = info->ExpireDate ;
		product->base.Multiple = pinfo->Multiple;
		product->base.price_tick = pinfo->price_tick;
		//合约信息发生了改变，通知上层进行调整
		update_ins_name(info,ret,product);
		ret->baseinfo.name = ret->name_str.c_str();

		return ret;
	}

	update_flag  = 1 ;

	E15_QIF_InstrumentObj * ins = new E15_QIF_InstrumentObj;
	ins->uuid.h = product->uuid.l;
	ins->uuid.l = uuid_seq.instrument++;

	ins->hash = E15_Key::HashString(info->id);
	ti->user_obj = ins;
	ins->id_str.Strcpy(info->id);

	ins->id = ins->id_str.c_str();
	ins->baseinfo.id = ins->id;

	product->instruments->PutTail(ins);

	ins->product = product;
	ins->info_data.product = &product->base;

	update_ins_name(info,ins,product);

	ins->baseinfo.name = ins->name_str.c_str();

	CopyInfo(info,&ins->baseinfo);

	ins->update_flag = 1;
	ins->first_create = 1;

	ins->nick_id = ins->info->base->id;
	if( pinfo->type == E15_InstrumentType_Stock_A )
	{
		product->dominant.dominant = ins;
	}
	else
	{
		if( info->master_flag == 1 )
			product->dominant.dominant = ins;
		else if( info->master_flag == 2 )
			product->dominant.minor = ins;
	}
	ti = m_data.GetItem(2, ins->info->base->id);
	ti->user_obj = ins;

	if( nick_id )
	{
		ins->nick = new E15_String ;
		ins->nick->Sprintf("%s %s",product->base.nick_exchange,pinfo->id);

		do
		{
			if( pinfo->type_e > E15_InstrumentType_Max )
				break;
			if( info->ExpireDate == 0 )
				break;
			if( info->ExpireDate == (unsigned int)-1 )
				break;
			ins->nick->Append(" %u",(info->ExpireDate/100) % 10000);
		}while(0);

		ins->nick_id = ins->nick->c_str();
		ti = m_data.GetItem(2, ins->nick_id);
		ti->user_obj = ins;
	}
	ins->info->hash = E15_Key::HashString(ins->nick_id,0);
	ins->baseinfo.nick_id = ins->nick_id;
	ins->pid = product->base.id;

	ins->baseinfo.UnderlyingInstrID = "";
	if( info->UnderlyingInstrID && info->UnderlyingInstrID[0] )
	{
		if( !ins->UnderlyingInstrID )
			ins->UnderlyingInstrID = new E15_String;

		ins->UnderlyingInstrID->Strcpy(info->UnderlyingInstrID);
		ins->baseinfo.UnderlyingInstrID = ins->UnderlyingInstrID->c_str();
	}

	return ins;
}

static int _Cmp_Product(E15_QIF_Product * a, E15_QIF_Product * b, void * p)
{
	return strcmp(a->base.id, b->base.id);
}

static int _Cmp_Instrument(E15_QIF_Instrument * a, E15_QIF_Instrument * b, void * p)
{
	do
	{
		if( !a->info->base->ExpireDate )
			break;
		if( !b->info->base->ExpireDate )
			break;

		return (long)a->info->base->ExpireDate - (long)b->info->base->ExpireDate ;
	}while(0);

	return strcmp(a->nick_id,b->nick_id);
}

E15_Queue *  E15_InstrumentCacheObj::ReSort(unsigned int trading_day) //重新排序，把过期的
{
	m_expired->RemoveAll();
	E15_QIF_Product * product = 0;
	m_product->QSort((int (*)(E15_Object *, E15_Object *, void *))_Cmp_Product, 0);

	product = (E15_QIF_Product *)m_product->Head(0);
	while(product)
	{
		product->instruments->QSort( (int (*)(E15_Object * ,E15_Object * ,void *))_Cmp_Instrument ,0);
		//删除过期合约
		if( !trading_day )
			RemoveExpiredIns(product->instruments,trading_day);
		product = (E15_QIF_Product *)product->Next();
	}

	return m_expired;
}

void E15_InstrumentCacheObj::RemoveExpiredIns(E15_Queue * q,unsigned int trading_day)
{
	E15_QIF_Instrument * item = (E15_QIF_Instrument*)q->Head(0);
	while( item )
	{
		if( item->info->base->ExpireDate >= trading_day )
			break;

		m_expired->PutTail(item);
		m_data.Remove(1, item->info->base->id);
		if( nick_id )
			m_data.Remove(2, item->nick_id);
		item = (E15_QIF_Instrument*)q->Head(0);
	}

	int index = 0;
	item = (E15_QIF_Instrument*)q->Head(0);
	while( item )
	{
		item->index_in_prodoct = index++;
		item = (E15_QIF_Instrument*)item->Next();
	}
}

struct each_params
{
	union
	{
		int (*i_func)(E15_QIF_Instrument * ins,void * obj);
		int (*p_func)(E15_QIF_Product * ins,void * obj);
	};
	void * obj;
};


int ef_i(E15_TreeItem * obj,each_params * cp)
{
	return cp->i_func((E15_QIF_Instrument *)obj->user_obj,cp->obj);

}

/*
int ef_p(E15_TreeItem * obj,each_params * cp)
{
	return cp->p_func( (E15_QIF_Product * )obj->user_obj,cp->obj);
}
*/

void E15_InstrumentCacheObj::Each( int (*f)(E15_QIF_Instrument * ins,void * obj),void * obj )
{
	each_params ep;
	ep.i_func = f;
	ep.obj = obj;

	m_data.Each(1,(int (*)(E15_TreeItem *,void *))ef_i, &ep);
}

void E15_InstrumentCacheObj::Each( int (*f)(E15_QIF_Product * p,void * obj),void * obj )
{
/*
	each_params ep;
	ep.p_func = f;
	ep.obj = obj;

*/
	m_product->each((int (*)(E15_Object *,void * ))f, obj);
//	m_data.Each(0,(int (*)(E15_TreeItem *,void *))ef_p, &ep);
}

void E15_InstrumentCacheObj::DumpArbitrage(E15_Value * t)
{
	E15_QIF_Product * p = (E15_QIF_Product*)m_product->Head(0);
	while( p )
	{
		if( p->base.type_e == E15_InstrumentType_customizedCombination )
			Dump(t,p,0);
		p = (E15_QIF_Product*)p->Next();
	}
}

int is_filer_p(E15_QIF_Product * p,E15_InstrumentImportCallback * filter)
{
	if( !filter )
		return 0;
	if( !filter->on_product )
		return 0;
	return filter->on_product(p,filter->obj);
}

void E15_InstrumentCacheObj::Dump(E15_Value * t,E15_InstrumentImportCallback * filter )
{
	m_dump_cnt = 0;
	E15_QIF_Product * p = (E15_QIF_Product*)m_product->Head(0);
	while( p )
	{
		do
		{
			if( p->base.type_e == E15_InstrumentType_customizedCombination )
				break;
			if( is_filer_p(p,filter))
				break;
			Dump(t,p,filter);
		}while(0);
		p = (E15_QIF_Product*)p->Next();
	}
}

int is_filer_ins(E15_QIF_Instrument * ins,E15_InstrumentImportCallback * filter)
{
	if( !filter )
		return 0;
	if( !filter->on_ins )
		return 0;
	return filter->on_ins(ins,filter->obj);
}

void E15_InstrumentCacheObj::Dump(E15_Value * t,E15_QIF_Product * p,E15_InstrumentImportCallback * filter)
{
	do
	{
		if( p->base.exchange_type < FUTURE_CN_CFFEX )
			break;
		if( p->base.exchange_type >= FUTURE_HK_ )
			break;
		//国内不限制订阅数量的接口
		E15_QIF_Instrument * ins = (E15_QIF_Instrument *)p->instruments->Head(0);
		while( ins )
		{
			if( !is_filer_ins(ins,filter) )
				Dump(t,ins);

			ins = (E15_QIF_Instrument *)ins->Next();
		}
		return;
	}while(0);

	//外盘，限制数量
	E15_QIF_Instrument * ins = (E15_QIF_Instrument *)p->instruments->Head(0);

	for( int i=0; i< 3; i++ )
	{
		if( !ins )
			break;
		Dump(t,ins);
		ins = (E15_QIF_Instrument *)ins->Next();
	}

}

void E15_InstrumentCacheObj::Dump(E15_Value * ins_list,E15_QIF_Instrument * data)
{
	E15_Value * product = data->product->Dump(ins_list);
	data->Dump(product);

	m_dump_cnt++;
}

struct import_params
{
	E15_InstrumentCacheObj * cache;

	ProductBaseInfo  product;
	InstrumentBaseInfo ins;

	E15_QIF_Product * pobj;

	E15_InstrumentImportCallback * cb;
};


int instrument_list_each(E15_Key * key,E15_Value *info,import_params * p)
{
	p->cache->Import(p->pobj,key->GetS(),info,p);
	return 0;
}

int product_list_each(E15_Key * key,E15_Value *info,import_params * p)
{
	E15_Value * vt;
	const char * pid = key->GetS();
	E15_QIF_Product * product= p->cache->PeekProduct(pid);
	if( !product )
	{
		vt = info->ValueS("pi");
		if( !vt )
			return 0;

		p->product.id = pid;
		p->product.name = vt->BytesS("n",0);
		p->product.exchange = vt->BytesS("ex",0);

		p->product.market = (E15_ExchangeId)vt->BaseS("et");
	    p->product.price_tick = vt->BaseS("t");
	    p->product.Multiple = vt->BaseS("M");

	    p->product.type = (E15_InstrumentType)vt->BaseS("pt");

	    p->product.magnification  = vt->BaseS("m");
		p->product.rounded = vt->BaseS("r");

		p->product.trade_time.open_time = vt->BaseS("to");
		p->product.trade_time.close_time = vt->BaseS("tc");
		p->product.trade_time.moning_open = vt->BaseS("tm");
		p->product.trade_time.night_close = vt->BaseS("tn");


		p->product.sdk_exchange_info = 0;

		product = p->cache->InitProduct(&p->product);

		if( !product )
		{
			E15_Debug::Printf(0, "InitProduct %s/%d ret nul,  \n",pid,p->product.type);
			vt->Print();
			return 0;
		}
		if( p->cb && p->cb->on_product )
		{
			p->cb->on_product(product,p->cb->obj);
			p->cb->new_product_cnt++;
		}
	}

	p->pobj = product;

	vt = info->ValueS("ins");
	if( !vt )
		return 0;

	//第2层为合约
	vt->each( (int (*)(E15_Key *,E15_Value *,void *))instrument_list_each,p);

	return 0;
}

E15_QIF_Instrument * E15_InstrumentCacheObj::Import(E15_QIF_Product * product,const char * id,E15_Value * info,import_params * p)
{
	if( !info )
		return 0;
	if( info->BaseS("v") )
		return 0;
	if( strstr(id,"主连") )
		return 0;
	p->ins.is_virtual = info->BaseS("v");
	if( p->ins.is_virtual )
		return 0;

	p->ins.id = id;
    p->ins.master_flag = (E15_InstrumentMasterFlag)info->BaseS("ms");
	p->ins.OpenDate = info->BaseS("O");
	p->ins.ExpireDate = info->BaseS("E");
	p->ins.is_virtual = info->BaseS("v");
	p->ins.name = "";
	p->ins.nick_id = id;
	p->ins.UnderlyingInstrID = info->BytesS("ui",0);

	E15_QIF_InstrumentObj * ins = (E15_QIF_InstrumentObj*)p->cache->doCheckInstrument(&p->ins,&product->base,1);

	if( !ins )
		return ins;
	if( !p->cb )
		return ins;
	if(! p->cb->on_ins )
		return ins;

	if( ins->first_create )
	{
		p->cb->on_ins(ins,p->cb->obj);
		p->cb->new_ins_cnt++;
	}
	ins->first_create = 0;
	return ins;
}

E15_QIF_Product * E15_InstrumentCacheObj::ImportProduct(const char * pid,E15_Value * vt)
{
	E15_QIF_Product * ret= PeekProduct(pid);
	if( ret )
		return ret;

	ProductBaseInfo  product;

	product.id = pid;
	product.name = vt->BytesS("n",0);
	product.exchange = vt->BytesS("ex",0);

	product.market = (E15_ExchangeId)vt->BaseS("et");
    product.price_tick = vt->BaseS("t");
    product.Multiple = vt->BaseS("M");

    product.type = (E15_InstrumentType)vt->BaseS("pt");

    product.magnification  = vt->BaseS("m");
	product.rounded = vt->BaseS("r");

	product.trade_time.open_time = vt->BaseS("to");
	product.trade_time.close_time = vt->BaseS("tc");
	product.trade_time.moning_open = vt->BaseS("tm");
	product.trade_time.night_close = vt->BaseS("tn");

	product.sdk_exchange_id = 0;
	product.sdk_exchange_info = 0;
	product.minutes_map = 0;
	ret = InitProduct(&product);

	return ret;
}

E15_QIF_Instrument * E15_InstrumentCacheObj::Import(E15_QIF_Product * product,const char * id,E15_Value * info)
{
	import_params ip;

	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;       
	
	ip.cache = this;
	ip.cb = 0;
	memset(&ip.product,0,sizeof(ip.product));
	memset(&ip.ins,0,sizeof(ip.ins));
	ip.ins.rate = &rate;
	return Import(product,id,info,&ip);

}

void E15_InstrumentCacheObj::Import(E15_Value * t ,E15_InstrumentImportCallback * cb )
{
	import_params ip;
	ip.cache = this;
	ip.cb = cb;
	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;

	memset(&ip.product,0,sizeof(ip.product));
	memset(&ip.ins,0,sizeof(ip.ins));
	ip.ins.rate = &rate;
	//第一层为product
	t->each( (int (*)(E15_Key *,E15_Value *,void *))product_list_each, &ip);
	ReSort(0);
}

void PrintProduct(E15_QIF_Product * p)
{
	const char * m = "------";
	const char * s = "------";

	E15_String tick;
	tick.FormatPrice( p->base.price_tick , p->base.magnification, p->base.rounded );

	if( p->base.type_e == E15_InstrumentType_customizedCombination )
	{
		//自定义套利
		E15_Debug::PrintfNT(0, "%8s tick=%10s,乘数=%8u %s\n",p->base.id,tick.c_str(),p->base.Multiple,p->base.name);
		return ;
	}

	if( p->base.exchange_type >=FUTURE_CN_CFFEX &&  p->base.exchange_type < STOCK_CN_SH  )
	{
		if( p->dominant.dominant )
			m = p->dominant.dominant->nick_id;
		if( p->dominant.minor )
			s = p->dominant.minor->nick_id;
		E15_Debug::PrintfNT(0, "%4s tick=%5s,乘数=%5u,主力=%6s,次=%6s %s\n",
			p->base.id,tick.c_str(),p->base.Multiple,m,s,p->base.name);
	}
	else
	{
		if( p->dominant.dominant )
			m = p->dominant.dominant->nick_id;
		if( p->dominant.minor )
			s = p->dominant.minor->nick_id;

		E15_Debug::PrintfNT(0, "%6s tick=%10s,乘数=%8u,主力=\"%15s\" %s\n",
			p->base.id,tick.c_str(),p->base.Multiple,m,p->base.name);
	}
}

void E15_InstrumentCacheObj::PrintDominant()
{
	E15_QIF_Product * product = (E15_QIF_Product *)m_product->Head(0);
	while( product )
	{
		PrintProduct(product);
		product = (E15_QIF_Product *)product->Next();
	}
}


void doPrintInstrument(E15_QIF_Product * p)
{
	E15_QIF_Instrument * ins = (E15_QIF_Instrument *) p->instruments->Head(0);
	if( p->base.exchange_type <= FUTURE_HK_ && p->base.exchange_type != Exchange_UNKNOWN )
	{
		while (ins)
		{
			if( p->base.type_e == E15_InstrumentType_Futures )//E15_InstrumentType_customizedCombination )
			{
				E15_Debug::PrintfNT(0, "id=%6s,过期日=%u name=%s\n",ins->nick_id,ins->info->base->ExpireDate,ins->info->base->name);
				
			}
			else
				E15_Debug::PrintfNT(0, "id=%16s name=%s 最新价=%lld\n",ins->nick_id,p->base.name,ins->depth->base.nPrice);
				
			ins = (E15_QIF_Instrument*) ins->Next();
		}
		return ;
	}

	int cnt = 0;
	while (ins)
	{
		if( ins->info->product->type_e == E15_InstrumentType_customizedCombination )
		{
			E15_Debug::PrintfNT(0, "id=%16s name=%s\n",ins->nick_id,p->base.name);
		}
		else
			E15_Debug::PrintfNT(0, "id=%20s,过期日=%u name=%s\n",ins->nick_id,ins->info->base->ExpireDate,p->base.name);
		cnt++;
		if( cnt > 2 )
			return ;
		ins = (E15_QIF_Instrument*) ins->Next();
	}
}


void E15_InstrumentCacheObj::PrintInstrument()
{
	E15_QIF_Product * product = (E15_QIF_Product *)m_product->Head(0);
	while( product )
	{
		doPrintInstrument(product);
		product = (E15_QIF_Product *)product->Next();
	}
}

int do_E15_Instrument_Compare(E15_QIF_Instrument * ins1, E15_QIF_Instrument * ins2,void * param);
int E15_InstrumentCacheObj::UpdateDominant(void (*onchange)(E15_QIF_Product * ,E15_ProductDominant * old,void * p),void * params,int force)
{
	if( m_product->Count() == 0 )
		return 0;

	int is_change = 0;
	E15_Queue * sort_q = new E15_Queue(0,0);
	E15_QIF_Product * product = (E15_QIF_Product *)m_product->Head(0);

	CalcMasterSlaveAssistData assist;
	assist.Compare = do_E15_Instrument_Compare;
	assist.onchange = onchange;
	assist.params = params;
	assist.sort_q = sort_q;
	assist.force = force;

	while(product )
	{
		//只有行情时间比主力计算时间大的情况才需要重新计算
//		if( product->depth_time.uuid  > product->dominant.day_time.uuid )
			is_change |= CalcMasterSlave(product,&assist);
		product = (E15_QIF_Product * )product->Next();
	}
	delete sort_q;

	if( !is_change )
		return is_change;
	return is_change ;
}

int E15_InstrumentCacheObj::CalcMasterSlave(E15_QIF_Product * product,CalcMasterSlaveAssistData * assist)
{
	if( product->depth_time.uuid == 0 )
		return 0 ;//还没有任何行情数据，不能判断主次

	// do
	// {
	// 	if( product->dominant.tradeDay == 0)
	// 		break;
	// 	//非盘中行情
	// 	if( product->depth_time.time < 152000000 )
	// 		break;
	// 	if( product->depth_time.time > 210000000 )
	// 		break;
	// } while (0);

	do
	{
		if( assist->force )
			break;
		if( product->dominant.tradeDay == 0 )
			break;
		if( product->dominant.tradeDay != product->depth_trade_day )
			break;
		return 0;
	} while (0);
	
	assist->sort_q->RemoveAll();

	// int debug = 0;
	// if( product->id[0] == 'y' && product->id[1] == 0 )
	// {
	// 	E15_Debug::Printf(0,"%s %u ,depth_time=[%u:%u] \n",product->id,product->depth_trade_day,product->depth_time.day,product->depth_time.time);
	// 	debug = 1;
	// }

	int c2 = 0;
	E15_QIF_InstrumentObj * ins = (E15_QIF_InstrumentObj *) product->instruments->Head(0);
	while (ins)
	{
		do
		{
			// if( debug )
			// 	E15_Debug::Printf(0,"%s %u %lld %u \n",ins->nick_id,ins->depth->base.nTradeDay,ins->depth->base.iVolume,ins->depth->base.OpenInterest);
			if( ins->baseinfo.ExpireDate <= product->depth_trade_day )
				break;
			c2 ++;
			if( ins->depth->base.nTradeDay != product->depth_trade_day )
				break;
			if( ins->depth->base.OpenInterest == 0 )
				break;

			//收到当前交易日行情
			E15_QIF_InstrumentRef * ref = new E15_QIF_InstrumentRef ;
			ref->ins = ins;
			assist->sort_q->PutTail(ref);
		} while (0);

		ins = (E15_QIF_InstrumentObj*) ins->Next();
	}

	do
	{
		/* code */
//		int c2 = product->instruments->Count();
		if( product->depth_cnt > c2*2 )
			break;
		int c1 = assist->sort_q->Count();
		if( c1 * 3  > c2*2 )
			break; //百分之60的合约收到行情
		return 0;
	} while (0);

	//重新计算，则把旧标识置空
	if ( product->dominant.dominant )
		((E15_QIF_InstrumentObj*)product->dominant.dominant)->baseinfo.master_flag = E15_InstrumentMasterFlag_nothing;
	if ( product->dominant.minor )
		((E15_QIF_InstrumentObj*)product->dominant.minor)->baseinfo.master_flag = E15_InstrumentMasterFlag_nothing;

	E15_QIF_InstrumentRef * master_ref = 0;
	E15_QIF_InstrumentRef * slave_ref = 0;

	E15_QIF_InstrumentObj * master = 0;
	E15_QIF_InstrumentObj * slave = 0;


	do
	{	//次主力
		//排序，确定主力合约
		assist->sort_q->QSort((E15_Queue_Compare)Call_Instrument_Compare,assist);

		master_ref = (E15_QIF_InstrumentRef *)assist->sort_q->Head(0);
		if( !master_ref )
			break;
		slave_ref = E15_Instrument_GetSlave(master_ref);
	}while(0);

	do
	{
		if( !master_ref )
		{
			product->dominant.dominant = 0;
			product->dominant.minor = 0;
			break;
		}
		product->dominant.day_time.uuid = product->depth_time.uuid;
		product->dominant.tradeDay = product->depth_trade_day;
		master = (E15_QIF_InstrumentObj*)master_ref->ins;

		if( !slave_ref )
		{
			product->dominant.minor = 0;
		}
		else
		{
			slave = (E15_QIF_InstrumentObj*)slave_ref->ins;
		}

		// if( !product->dominant.dominant )
		// 	break;
		// if( product->dominant.dominant->info->base->ExpireDate > master_ref->ins->info->base->ExpireDate )
		// {
		// 	//master 不变
		// 	//主力合约变回老合约（发生在合约切换不稳定时间段）,则以新合约为准
		// 	master_ref->ins = product->dominant.dominant;
		// 	master = (E15_QIF_InstrumentObj*)product->dominant.dominant;

		// 	break;
		// }
	}while(0);


	int is_change = 0;

	if( slave == master )
		slave = 0;

	if( product->dominant.dominant != master )
		is_change = 1;
	if( product->dominant.minor != slave )
		is_change = 1;

	if( master )
		master->baseinfo.master_flag = E15_InstrumentMasterFlag_master;
	if( slave )
		slave->baseinfo.master_flag = E15_InstrumentMasterFlag_slave;

	E15_ProductDominant old;
	old.dominant = product->dominant.dominant;
	old.minor = product->dominant.minor;

	product->dominant.dominant = master;
	product->dominant.minor = slave;

	if( !is_change )
		return 0;

	if( !assist->onchange )
		return 1;

	assist->onchange(product,&old,assist->params);

	return 1; //发生改变
}


void E15_InstrumentCacheObj::RemoveAll()
{
	m_data.Remove();
}

void E15_InstrumentCacheObj::RemoveInstrument(const char * id)
{
	m_data.Remove(1,id);
}

void E15_InstrumentCacheObj::RemoveProduct(const char * id)
{
	m_data.Remove(0,id);
}


void E15_InstrumentCacheObj::InitArbitrage(const char * arbitrage,int (*f)(E15_QIF_Instrument * ins,void * obj),void * callback_obj)
{
	E15_Ini ar;
	ar.Read(arbitrage);

	InitArbitragePP(&ar,f,callback_obj);
	InitArbitrageP(&ar,f,callback_obj);
	InitArbitragePM(&ar,f,callback_obj);
}


E15_QIF_Instrument * scByMonth(E15_QIF_Product * p,unsigned int mm)
{
	unsigned int mmm;
	E15_QIF_Instrument * ret;
	ret = (E15_QIF_Instrument *)p->instruments->Head(0);
	while(ret )
	{
		mmm = ((ret->info->base->ExpireDate/100) % 100) + 1;
		if( mmm > 12 )
			mmm = 1;

		if( mmm == mm )
			return ret;
		ret = (E15_QIF_Instrument *)ret->Next();
	}
	return ret;
}


E15_QIF_Instrument * InsByMonth(E15_QIF_Product * p,unsigned int mm)
{
	if( strcmp(p->base.id,"sc") == 0 )
		return scByMonth(p,mm);

	E15_QIF_Instrument * ret;
	ret = (E15_QIF_Instrument *)p->instruments->Head(0);
	while(ret )
	{
		if( ((ret->info->base->ExpireDate/100) % 100 ) == mm )
			return ret;
		ret = (E15_QIF_Instrument *)ret->Next();
	}
	return ret;
}

void E15_InstrumentCacheObj::InitArbitragePP_Item(E15_Ini * ar,int (*f)(E15_QIF_Instrument * ins,void * obj),void * callback_obj)
{
	const char * a;
	const char * b;
	const char * m;
	const char * vol;

	a = ar->ReadString("a", 0);
	if( !a )
		return ;
	E15_QIF_Product * pa = PeekProduct(a);
	if( !pa )
		return ;

	E15_StringArray ma;
	E15_String temp_m;
	m = ar->ReadString("m", 0);
	if( !m )	//没有指定，默认为主力
	{
		unsigned int day = 0;
		E15_SystemApi::GetDayTime(&day,0);

		pa->instruments->QSort( (int (*)(E15_Object * ,E15_Object * ,void *))_Cmp_Instrument ,0);
		E15_QIF_Instrument * it = (E15_QIF_Instrument *)pa->instruments->Head(0);
		while( it )
		{
			if( (it->info->base->ExpireDate / 100 ) >= (day / 100 ) )
				break;
			it = (E15_QIF_Instrument *)it->Next();
		}

		int cnt = 0;
		while( it )
		{
			temp_m.Append("%d,",(it->info->base->ExpireDate / 100 ) % 100);
			it = (E15_QIF_Instrument *)it->Next();
			cnt++;
			if( cnt > 2 )
				break;
		}
		temp_m.truncate_tail(1);
		m = temp_m.c_str();
	}
	ma.Split(m, ',',1);
	if( ma.Size() < 1 )
		return ;

	b = ar->ReadString("b", 0);
	if( !b )
		return ;
	E15_QIF_Product * pb = PeekProduct(b);
	if( !pb )
		return ;

	vol = ar->ReadString("vol", "1:1");

	E15_StringArray va;
	va.Split(vol, ':',1);
	if( va.Size() < 2 )
		return ;

	int vol_a = va.At(0)->ToInt();
	int vol_b = va.At(1)->ToInt();

	if( vol_a < 1 )
		return ;
	if( vol_b < 1 )
		return ;

	E15_String iid;
	E15_String pid;
	E15_String pn;


	struct
	{
		InstrumentBaseInfo base;
		ProductBaseInfo product;
	}ttf;


	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;

	ttf.base.rate = &rate;
	ttf.product = pa->base;
	ttf.product.exchange = "_self_ar_";
	pid.Sprintf(":%s&%s:",pa->base.id,pb->base.id);
	ttf.product.id = pid.c_str();
	pn.Sprintf("%s:%s",pa->base.name,pb->base.name);

	
	ttf.product.name = pn.c_str();
	ttf.product.type = E15_InstrumentType_customizedCombination;

	unsigned int i;
	E15_QIF_Instrument * ia;
	E15_QIF_Instrument * ib;

	E15_QIF_Instrument * ix;//套利

	E15_String temp;

	int year;
	for( i=0; i< ma.Size(); i++)
	{
		unsigned int mm = ma.At(i)->ToInt();
		ia = InsByMonth(pa,mm);
		if( !ia )
			continue;
		ib = InsByMonth(pb,mm);
		if( !ib )
			continue;

		ttf.base = *ia->info->base;

		year = (ia->info->base->ExpireDate/10000)%100;
		iid.Sprintf("%s%u%02d",pid.c_str(),year,mm);
		ttf.base.id = iid.c_str();
		ttf.base.UnderlyingInstrID = "";
		ix = CheckInstrument(&ttf.base,&ttf.product);
		if( ix && !ix->ar_info )
		{
			E15_QIF_Arbitrage * ar = Create_E15_QIF_Arbitrage();
			ar->Init(ix,ia,ib);
			ar->vol_a = vol_a;
			ar->vol_b = vol_b;

			if( f )
				f(ix,callback_obj);
		}
	}

}

void E15_InstrumentCacheObj::InitArbitragePP(E15_Ini * ar,int (*f)(E15_QIF_Instrument * ins,void * obj),void * callback_obj)
{
	if( !ar->SetSection("P:P") )
		return ;
	int i;
	int cnt = ar->GetChildSectionCount("item");
	for( i=0;i<cnt;i++)
	{
		ar->ToChildSection("item", i);
		InitArbitragePP_Item(ar,f,callback_obj);
		ar->ToParentSection();
	}

}

void E15_InstrumentCacheObj::InitArbitrageP(E15_Ini * ar,int (*f)(E15_QIF_Instrument * ins,void * obj),void * callback_obj)
{
	if( !ar->SetSection("P:") )
		return ;

	int cnt = ar->GetKVCount();
	if( cnt < 1 )
		return ;

	int diff;

	const char * pid = ar->GetFirstKey();
	while( pid )
	{
		diff = 0;
		ar->Read(pid, diff);
		InitArbitrageP_Item(pid,diff,f,callback_obj);
		pid = ar->GetNextKey();
	}
}

void E15_InstrumentCacheObj::InitArbitrageP_Item(const char * id,int diff,int (*f)(E15_QIF_Instrument * ins,void * obj),void * callback_obj)
{
	if( 0 == diff )
		return ;
	E15_QIF_Product * p = PeekProduct(id);
	if( !p )
		return ;
	//按过期日排序
	p->instruments->QSort( (int (*)(E15_Object * ,E15_Object * ,void *))_Cmp_Instrument ,0);

	unsigned int day = 0;
	E15_SystemApi::GetDayTime(&day,0);

	E15_QIF_Instrument * ia = (E15_QIF_Instrument *)p->instruments->Head(0);
	while( ia )
	{
		if( (ia->info->base->ExpireDate / 100 ) >= (day / 100 ) )
			break;
		ia = (E15_QIF_Instrument *)ia->Next();
	}

	if( !ia )
		return ;

	E15_QIF_Instrument * ib = ia ;
	int i;
	for( i=0; i< diff; i++)
	{
		ib = (E15_QIF_Instrument *)ib->Next();
		if( !ib )
			break;
	}

	if( !ib )
		return ;

	//ia --> ib 为一对套利合约
	E15_String iid;
	E15_String pid;
	E15_String pn;

	struct
	{
		InstrumentBaseInfo base;
		ProductBaseInfo product;
	}ttf;

	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;

	ttf.base.rate = &rate;
	ttf.product = p->base;
	ttf.product.exchange = "_self_ar_";
	pid.Sprintf(":%s:",p->base.id);
	ttf.product.id = pid.c_str();

	pn.Sprintf("%s逐月套",p->base.name);
	ttf.product.type_e =E15_InstrumentType_customizedCombination;

	ttf.product.name = pn.c_str();
	E15_QIF_Instrument * ix;//套利

	int pid_len = strlen(p->base.id);
	iid.Sprintf("%s%s-%s",pid.c_str(),ia->nick_id + pid_len,ib->nick_id + pid_len);

	ttf.base = *ia->info->base;
	ttf.base.id = iid.c_str();
	ttf.base.UnderlyingInstrID = "";
	ix = CheckInstrument(&ttf.base,&ttf.product);
	if( ix && !ix->ar_info )
	{
		E15_QIF_Arbitrage * ar = Create_E15_QIF_Arbitrage();
		ar->Init(ix,ia,ib);
		if( f )
			f(ix,callback_obj);
	}

	ia = ib ;
	for( i=0; i< diff; i++)
	{
		ib = (E15_QIF_Instrument *)ib->Next();
		if( !ib )
			break;
	}

	if( !ib )
		return ;

	iid.Sprintf("%s%s-%s",pid.c_str(),ia->nick_id + pid_len,ib->nick_id + pid_len);
	ttf.base.id = iid.c_str();
	ttf.base.UnderlyingInstrID = "";
	ix = CheckInstrument(&ttf.base,&ttf.product);
	if( !ix )
		return ;
	if( ix->ar_info )
		return ;
	E15_QIF_Arbitrage * ar = Create_E15_QIF_Arbitrage();
	ar->Init(ix,ia,ib);
	if( f )
		f(ix,callback_obj);
}

void E15_InstrumentCacheObj::InitArbitragePM(E15_Ini * ar,int (*f)(E15_QIF_Instrument * ins,void * obj),void * callback_obj)
{
	if( !ar->SetSection("P:M") )
		return ;

	int cnt = ar->GetKVCount();
	if( cnt < 1 )
		return ;

	const char * m;

	const char * pid = ar->GetFirstKey();
	while( pid )
	{
		m = ar->ReadString(pid, 0);
		if( m )
			InitArbitragePM_Item(pid,m,f,callback_obj);
		pid = ar->GetNextKey();
	}
}

void E15_InstrumentCacheObj::InitArbitragePM_Item(const char * id,const char * ml,int (*f)(E15_QIF_Instrument * ins,void * obj),void * callback_obj)
{
	E15_QIF_Product * p = PeekProduct(id);
	if( !p )
		return ;

	E15_StringArray sa;
	sa.Split(ml, ',' , 1);

	int cnt = sa.Size();
	if( cnt < 2 )
		return ;

	int m1 = sa.At(0)->ToInt();
	int i;
	int m2;
	E15_QIF_Instrument * ia;
	E15_QIF_Instrument * ib;

	ia = InsByMonth(p,m1);

	for ( i=1; i< cnt; i ++ )
	{
		m2 = sa.At(i)->ToInt();
		ib = InsByMonth(p,m2);

		InitArbitragePM_ItemOnce(p,ia,ib,f,callback_obj);

		ia = ib;
	}

	ib = InsByMonth(p,m1);
	InitArbitragePM_ItemOnce(p,ia,ib,f,callback_obj);
}

void E15_InstrumentCacheObj::InitArbitragePM_ItemOnce(E15_QIF_Product * p,E15_QIF_Instrument * ia,E15_QIF_Instrument * ib,int (*f)(E15_QIF_Instrument * ins,void * obj),void * callback_obj)
{
	if( !ia )
		return ;
	if( !ib )
		return ;

	E15_String iid;
	E15_String pid;
	E15_String pn;
	struct
	{
		InstrumentBaseInfo base;
		ProductBaseInfo product;
	}ttf;

	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;
	
	ttf.base.rate = &rate;
	ttf.product = ia->product->base;
	ttf.base = *ia->info->base;
	ttf.product.exchange = "_self_ar_";
	pid.Sprintf(":%s:",p->base.id);
	ttf.product.id = pid.c_str();
	pn.Sprintf("%s 套利",p->base.name);
	ttf.product.type_e = E15_InstrumentType_customizedCombination;
	ttf.product.name = pn.c_str();

	int pid_len = strlen(p->base.id);
	iid.Sprintf("%s%s-%s",pid.c_str(),ia->nick_id + pid_len,ib->nick_id + pid_len);
	ttf.base.id = iid.c_str();
	ttf.base.UnderlyingInstrID = "";
	E15_QIF_Instrument * ix = CheckInstrument(&ttf.base,&ttf.product);
	if( !ix )
		return ;
	if( ix->ar_info )
		return ;
	E15_QIF_Arbitrage * ar = Create_E15_QIF_Arbitrage();
	ar->Init(ix,ia,ib);
	if( f )
		f(ix,callback_obj);
}
