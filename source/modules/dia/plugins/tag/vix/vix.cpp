#include "E15_debug.h"
#include "E15_system.h"

#include "vix.h"

#define VIX_Cnt 5

static DiaTypeInfo l_info = {DiaDrawType_Attach1,0,0,3,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

void VIXHandler::ReadIni(E15_Ini * ini)
{
}

void VIXHandler::Init(E15_ContractInfo *ins,DiaType * dt,DiaType * tt,DiaHistoryNeed * history)
{
}

int VIX_Period[VIX_Cnt] = 
{
	10,
	20,
	40,
	80,
	120
};

DiaData * VIXHandler::OnData(DiaDriverData * driver)
{
	price_index = price_index % 120;
	do
	{
		if ( trading_day == driver->data->base._trade_date )
			break;
		if( trading_day != 0 )
		{
			trading_day = driver->data->base._trade_date;
			break;
		}

		trading_day = driver->data->base._trade_date;
		for( int i=0; i< 120; i++)
		{
			nPrice[i] = driver->data->base._value;
		}
		price_index++;
		is_full++;
		return 0;
	}while (0);

	do
	{
		if( time_stamp.uuid == 0 )
		{
			break;
		}
		if( driver->data->base.suid.day == time_stamp.day )
		{
			if( (driver->data->base.suid.time - time_stamp.time) < 10000000 ) //大于1小时
			{
				break;
			}
		}
		//非同一天，或者大于1小时
		long long price_diff = driver->data->base._value - nPrice[price_index];
		if( price_diff < (5*driver->ins->product->price_tick) && (price_diff > -5*driver->ins->product->price_tick) )
			break;
		for( int i=0; i< 120; i++)
		{
			nPrice[i] += price_diff;
		}
		/* code */
	} while (0);

	time_stamp.uuid = driver->data->base.suid.uuid;
	nPrice[price_index] = driver->data->base._value;

	price_index++;
	is_full++;
	if( is_full < 120)
		return 0;
	else
		is_full = 120;

	long long sum = 0;
	for( int i=0 ; i< VIX_Cnt; i++ )
	{
		int offset = price_index - VIX_Period[i];
		if( offset < 0 )
			offset += 120;

		if( driver->data->base._value > nPrice[offset] )
			amplitude[i] = driver->data->base._value - nPrice[offset];
		else
			amplitude[i] = nPrice[offset] - driver->data->base._value ;

		if( ma[i] == 0 )
			ma[i] = amplitude[i];
		else
			ma[i] = (ma[i] * 6 + 2*amplitude[i]) >> 3;

		m_tag->base._value_arr[i] = ma[i]/driver->ins->product->price_tick;
		sum += m_tag->base._value_arr[i] * (i+1);
	}
	
	m_tag->base._value_arr[0] = sum / ((VIX_Cnt+1)*VIX_Cnt/2);
	m_tag->base.uuid = driver->data->base.uuid;
	TrigerNotify(driver,m_tag,1);

	return 0;
}


VIXHandler::VIXHandler()
{
	m_tag = new DiaTag();

	m_tag->base._seq = -1;
	m_tag->base._date = 0;
	m_tag->base._state = 2;
	m_tag->base._value_cnt = 5;

	for( int i=0; i< 10; i++ )
	{

	}

	Reset();
}

VIXHandler::~VIXHandler()
{
	delete m_tag;
}

void VIXHandler::Reset()
{
	trading_day = 0;
	time_stamp.uuid = 0;
	price_index = 0;
	for( int i=0; i< 5; i++)
	{
		amplitude[i] = 0;
		amp_dir[i] = 0;
		ma[i] = 0;
	}
	is_full = 0;
}

DiaHandler * CreateDiaHandler()
{
    return new VIXHandler;
}

