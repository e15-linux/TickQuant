#ifndef __ui_H
#define __ui_H

#include "E15_dispatch.h"
//#include "StockDataCache.h"


enum E15_UI_Message
{
	E15_UI_Message_InstrumentList = 0, //合约列表更新
	E15_UI_Message_DepthDrawOk ,    //深度行情
	E15_UI_Message_DiaDrawOk,
	E15_UI_Message_MouseInfo,
	E15_UI_Message_Printf,
	E15_UI_Message_DiagramInfo,
	E15_UI_Message_DiaConfigOk,
	E15_UI_Message_AutoExpandIns,
	E15_UI_Message_UpdateTestButton,
	E15_UI_Message_UpdatePauseButton,
	E15_UI_Message_TestFinish,
	E15_UI_Message_PosView,

};

void E15_UI_Start();
void E15_UI_Stop();


#endif
