#include "E15_debug.h"
#include "E15_system.h"

#include "pbx.h"
#include "dema.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,3,5};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

void EPBXHandler::ReadIni(E15_Ini * ini)
{
	if( !ini->SetSection("pbx") )
		return ;

	long param = 0;
	ini->Read("white",param);
	if( param < 4 )
		param = 4;
	m_item[0]->Init(param);
	
	ini->Read("yellow",param);
	if( param < 6 )
		param = 6;
	m_item[1]->Init(param);

	ini->Read("red",param);
	if( param < 8 )
		param = 8;
	m_item[2]->Init(param);
}

void EPBXHandler::Init(E15_ContractInfo *ins,DiaType * dt,DiaType * tt,DiaHistoryNeed * history)
{
	if( m_item[0]->pbx_param == 0 )
		m_item[0]->Init(4);
	if( m_item[1]->pbx_param == 0 )
		m_item[1]->Init(6);
	if( m_item[2]->pbx_param == 0 )
		m_item[2]->Init(24);
}

DiaData * EPBXHandler::OnData(DiaDriverData * driver)
{
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	if( kline->base._state != 2 )
		return 0;

	int mode = 1;
	m_tag->base.uuid = driver->data->base.uuid;

	m_tag->base._value_arr[0] = m_item[0]->OnClosePrice(driver->data->base._value);
	m_tag->base._value_arr[1] = m_item[1]->OnClosePrice(driver->data->base._value);
	m_tag->base._value_arr[2] = m_item[2]->OnClosePrice(driver->data->base._value);
	m_tag->base._value_arr[3] = m_tag->base._value_arr[2] + kline->kdata.ATR;
	m_tag->base._value_arr[4] = m_tag->base._value_arr[2] - kline->kdata.ATR;

	TrigerNotify(driver,m_tag,mode);

	return 0;
}


EPBXHandler::EPBXHandler()
{
	m_tag = new DiaTag();

	m_tag->base._seq = -1;
	m_tag->base._date = 0;
	m_tag->base._state = 2;
	m_tag->base._value_cnt = 5;
	
	m_item[0] = new EPBX_Item;
	m_item[1] = new EPBX_Item;
	m_item[2] = new EPBX_Item;

}

EPBXHandler::~EPBXHandler()
{
	delete m_tag;
	delete m_item[0];
	delete m_item[1];
	delete m_item[2];
}

void EPBXHandler::Reset()
{
	m_item[0]->Reset();
	m_item[1]->Reset();
	m_item[2]->Reset();
}

DiaHandler * CreateDiaHandler()
{
    return new EPBXHandler;
}

