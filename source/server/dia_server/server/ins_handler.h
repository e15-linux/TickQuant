#ifndef __Instruments_Handler_H
#define __Instruments_Handler_H


#include "E15_zip.h"
#include "E15_value.h"
#include "E15_dispatch.h"
#include "E15_service.h"

#include "dia_base.h"

class Data_Server;

enum DataServer_Msg
{
	DataServer_Msg_InsBegin = 0,
	DataServer_Msg_Product, //product
	DataServer_Msg_Instrument,
	DataServer_Msg_InsFinish,
	DataServer_Msg_InsFinish2,
	DataServer_Msg_DiaConfig,//重新配置数据类型输出（主要用来方便调整测试级别）
	DataServer_Msg_DiaList
};


class MarketInstrumentsHandler : public E15_DispatchHandler
{
public:
	MarketInstrumentsHandler();
	virtual ~MarketInstrumentsHandler();

	virtual long OnMessage(E15_Msg * msg);


private:
	E15_Zip  m_zip;
	E15_ServiceCmd m_cmd;
	E15_Value m_vt;

	E15_String m_item;

	int m_cnt;
};


#endif
