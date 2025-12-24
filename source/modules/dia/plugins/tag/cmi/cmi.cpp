#include "E15_debug.h"

#include "cmi.h"

static DiaTypeInfo l_info = {DiaDrawType_Attach2,100,0,3,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

void CMI_Handler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	ref_size = self->param;
	if( ref_size < 5 )
		ref_size = 5;
}

DiaData * CMI_Handler::OnData(DiaDriverData * driver)
{
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	E15_CMI_Ref * ref = new E15_CMI_Ref;
	ref->value = kline->base._value;
	ref->top = kline->kdata.max_item.price;
	ref->bottom = kline->kdata.min_item.price;


	ref = OnRef(ref,0);
	delete ref;

	int mode = 1;
	if( m_tag.base.uuid == driver->data->base.uuid )
		mode = 2;//修改
	m_tag.base.uuid = kline->base.uuid;
	m_tag.base._state = 2;
	m_tag.base._type= 0;
	m_tag.base._value = range.cmi;

	TrigerNotify(driver,&m_tag,mode);
	return 0;

}

E15_CMI_Ref * CMI_Handler::OnRef(E15_CMI_Ref * ref,int index)
{
	E15_CMI_Ref * ret = 0;
	if( range.cache->Count() == 0 )
	{
		range.top = ref->top;
		range.bottom = ref->bottom;
		range.height_sum = ref->top - ref->bottom;
		range.cmi = 100;
		range.cache->PutTail(ref);
		return ret;
	}

	if( ref->top > range.top )
		range.top = ref->top;
	if( ref->bottom < range.bottom )
		range.bottom = ref->bottom;

	range.height_sum += ref->top - ref->bottom;
	range.cache->PutTail(ref);

	do
	{
		if( range.cache->Count() <= ref_size )
			break;
		int update_range_flag = 0;
		ret = (E15_CMI_Ref *)range.cache->RemoveHead(0);
		if( ret->top >= range.top )
			update_range_flag = 1;
		else if( ret->bottom <= range.bottom )
			update_range_flag = 1;

		range.height_sum -= (ret->top - ret->bottom);

		if( !update_range_flag )
			break;

		ref = (E15_CMI_Ref *)range.cache->Head(0);
		range.top = ref->top;
		range.bottom = ref->bottom;

		ref = (E15_CMI_Ref *)ref->Next();


		while( ref )
		{
			if( ref->top > range.top )
				range.top = ref->top;
			if( ref->bottom < range.bottom )
				range.bottom = ref->bottom;
			ref = (E15_CMI_Ref *)ref->Next();
		}
	}while(0);

	long long h = range.top - range.bottom;

	if( range.height_sum >  0 )
		range.cmi = h*100 /  range.height_sum;

	return ret;
}


CMI_Handler::CMI_Handler()
{
	range.cache = new E15_Queue(0,0);
	range.top = 0;
	range.bottom = 0;
	range.height_sum = 0;
	range.cmi = 0;

	ref_size = 5;

}

CMI_Handler::~CMI_Handler()
{
	delete range.cache;
}

void CMI_Handler::Reset()
{
	range.cache->Clear();
	range.top = 0;
	range.bottom = 0;
	range.height_sum = 0;
	range.cmi = 0;
}

DiaHandler * CreateDiaHandler()
{
    return new CMI_Handler;
}

