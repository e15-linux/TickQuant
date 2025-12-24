#include "E15_debug.h"
#include "E15_system.h"

#include "vix.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,-1,1};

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

// int VIX_Period[VIX_Cnt] = 
// {
// 	10,
// 	20,
// 	40,
// 	80,
// 	120
// };

int VIX_Period[VIX_Cnt] = 
{
	10,
	20,
	30,
	40,
	60,
	80,
	100,
	120
};

#define VIX_MaxPeriod VIX_Period[VIX_Cnt -1]

DiaData * VIXHandler::OnData(DiaDriverData * driver)
{
	price_index = price_index % VIX_MaxPeriod;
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
		for( int i=0; i< VIX_MaxPeriod; i++)
		{
			nPrice[i] = driver->data->base._value;
			nMoneyDelta[i] = 0;
		}
		pricePre = driver->data->base._value;
		price_index++;
		is_full++;
		return 0;
	}while (0);

	time_stamp.uuid = driver->data->base.suid.uuid;
	nPrice[price_index] = driver->data->base._value;
	nMoneyDelta[price_index] = (driver->data->base._value - pricePre)*driver->data->base._volume_tick;
	pricePre = driver->data->base._value;
	long long mdelta = nMoneyDelta[price_index];

	price_index++;
	is_full++;
	if( is_full < VIX_MaxPeriod)
		return 0;
	else
		is_full = VIX_MaxPeriod;

	long long sum = 0;
	int dir = 0;
	int dir2 = 0;
	int i;
	for(  i=0 ; i< VIX_Cnt; i++ )
	{
		money_dir_delta[0] = 0;
		MoneyDetalTotal[i] += mdelta;

		int offset = price_index - VIX_Period[i];
		if( offset < 0 )
			offset += VIX_MaxPeriod;

		MoneyDetalTotal[i] -= nMoneyDelta[offset];
		amp_dir[i] = 0;
		amp_val[i] = 0;
		if( driver->data->base._value > nPrice[offset] )
		{
			dir2 += 1;
			amp_dir[i] = 1;
			amp_val[i] = driver->data->base._value - nPrice[offset];
		}
		else if( driver->data->base._value < nPrice[offset] )
		{
			dir2 -= 1;
			amp_dir[i] = -1;
			amp_val[i] = nPrice[offset] - driver->data->base._value ; 
		}
		//if( driver->data->base._value > nPrice[offset] )
		if( MoneyDetalTotal[i] > 0 )
		{
			money_dir[i] = 1;
		}
		//else if( driver->data->base._value < nPrice[offset] )
		else if( MoneyDetalTotal[i] < 0 )
		{
			money_dir[i] = -1;
		}
		else
		{
			money_dir[i] = 0;
		}

		dir += money_dir[i];
	}
	money_dir_delta[0] = money_dir[0];
	for( i=1 ; i< VIX_Cnt; i++ )
	{
		if( money_dir[i] == 0 )
			break;
		if( money_dir[i] != money_dir_delta[i-1])
			break;
		money_dir_delta[i] = money_dir[i];
	}

	if( i < VIX_Cnt / 2)
	{
		return 0;
	}
	int triger = 0;
	int triger2 = 0;

	i++;
	if( i >= VIX_Cnt)
		i = VIX_Cnt -1;
	if( money_dir[0] == 0 )
		return 0;

	
	if( money_dir[0] > 0 )
	{
		if( money_dir[1] <= 0 )
			return 0;
		// if( money_dir[2] <= 0 )
		// 	return 0;

		if( amp_dir[0]  <= 0 )
			return 0;
		if( amp_dir[0]  <= 0 )
			return 0;

		for( i=2; i< VIX_Cnt; i++)
		{
			if( amp_dir[i]  >= 0 )
				return 0;
		}
		triger = 1;
	}
	else
	{
		if( money_dir[1] >= 0 )
			return 0;
		// if( money_dir[2] >= 0 )
		// 	return 0;

		if( amp_dir[0]  >= 0 )
			return 0;
		if( amp_dir[1]  >= 0 )
			return 0;
		for( i=2; i< VIX_Cnt; i++)
		{
			if( amp_dir[i]  <= 0 )
				return 0;
		}
		triger = -1;
	}

	// if( amp_val[VIX_Cnt -1] < 30* driver->ins->product->price_tick)
	// 	return 0;	

	if( triger == m_tag->base._type)
		return 0;
	
	m_tag->base.uuid = driver->data->base.uuid;
	m_tag->base._value = driver->data->base._value;
	m_tag->base._type = triger;
	m_tag->base._state = 2;
	TrigerNotify(driver,m_tag,1);


	return 0;
}


VIXHandler::VIXHandler()
{
	m_tag = new DiaTag();

	m_tag->base.uuid = 0;
	m_tag->base._date = 0;
	m_tag->base._state = 2;
	m_tag->base._value_cnt = 5;

	Reset();
}

VIXHandler::~VIXHandler()
{
	delete m_tag;
}

void VIXHandler::Reset()
{
	m_tag->base.uuid = 0;
	trading_day = 0;
	time_stamp.uuid = 0;
	price_index = 0;
	dir_money = 0;
	dir_amp = 0;

	for( int i=0; i< 5; i++)
	{
		amp_dir[i] = 0;
		amp_val[i] = 0;
		money_dir[i] = 0;
		money_dir_delta[i] = 0;
		MoneyDetalTotal[i] = 0;
	}
	is_full = 0;
	dir_state = 0;
	dir_index = 0;
	pricePre = 0;
}

DiaHandler * CreateDiaHandler()
{
    return new VIXHandler;
}

