#ifndef _Price_Info_H_
#define _Price_Info_H_

#include "E15_queue.h"
#include "E15_tree.h"
#include "E15_map.h"
#include "instrument_mgr.h"

class InstrumentPriceRef : public E15_QueueItem
{
public:
	const char * ins_id;

	E15_QIF_Instrument * ins;
	void Ref(E15_Queue * q);
	void UnRef();
public:
	InstrumentPriceRef();
	virtual ~InstrumentPriceRef();

private:
	int ref_cnt;
};

//合约价格信息
class InstrumentQuoteInfo : public E15_QueueItem
{
public:
	long long price_calc; 		//计算参考价
	long long price_notify; 		//通知参考价

	long long LongMargin;//多头保证金率
	long long ShortMargin;//空头保证金率
	long long Settlement;
	long Multiple;

	InstrumentQuoteInfo();
	virtual ~InstrumentQuoteInfo();

public:
	E15_String      	id;
	E15_String      	name;
	E15_ContractInfo	*info;		//合约信息
	E15_Id				 	m_diagram;

	E15_Queue * m_subscribe; //订阅者列表

public:
	InstrumentPriceRef * ref;
};

class PriceMgr
{
public:
	PriceMgr();
	virtual ~PriceMgr();

	InstrumentQuoteInfo * GetPrice(const char * id);

private:
	E15_Tree 	m_tree;
	E15_Queue *	m_data;
};

#endif
