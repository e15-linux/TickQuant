
#include "price_info.h"
#include "E15_map.h"

InstrumentPriceRef::InstrumentPriceRef()
{
	ins_id = "";
	ref_cnt = 0;
	ins = 0;

}

InstrumentPriceRef::~InstrumentPriceRef()
{
}

void InstrumentPriceRef::Ref(E15_Queue * q)
{
	ref_cnt++;
	if( !q )
		return ;
	if( ref_cnt == 1 )
		q->PutTail(this);
}

void InstrumentPriceRef::UnRef()
{
	if( ref_cnt <= 0 )
		return ;
	ref_cnt--;
	if( ref_cnt <= 0 )
	{
		this->Remove();
	}
}

InstrumentQuoteInfo::InstrumentQuoteInfo()
{
	price_calc = 0; 	//最新价格
	price_notify = 0; 	//最新价格
	LongMargin = 0;//多头保证金率
	ShortMargin = 0;//空头保证金率
	Settlement = 0;
	Multiple = 1;
	ref = new InstrumentPriceRef;

	m_subscribe = new E15_Queue(0,0);
    info = 0;
}

InstrumentQuoteInfo::~InstrumentQuoteInfo()
{
	delete ref;
	delete m_subscribe;
}

PriceMgr::PriceMgr()
{
	m_data = new E15_Queue(0,0);
}

PriceMgr::~PriceMgr()
{
	delete m_data;
}

InstrumentQuoteInfo * PriceMgr::GetPrice(const char * code)
{
	E15_TreeItem * ti = m_tree.GetItem(0, code);
	if( ti->user_obj )
		return (InstrumentQuoteInfo *)ti->user_obj;
	ti->user_obj = new InstrumentQuoteInfo();
	((InstrumentQuoteInfo *)ti->user_obj)->ref->ins_id = ti->Path();

	m_data->PutTail((InstrumentQuoteInfo *)ti->user_obj);
	return (InstrumentQuoteInfo *)ti->user_obj;
}


