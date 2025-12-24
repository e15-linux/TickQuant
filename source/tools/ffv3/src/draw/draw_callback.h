#ifndef __Draw_Callback_H
#define __Draw_Callback_H

#include "dia_draw.h"


class DrawCallbackHelper : public DrawDiaCallback
{
public:
	virtual void OnMouseInfo(void * cbdata,const E15_String * price,const E15_String * focus,long x,long y);
    virtual DiaImageBase * OnDrawOk(void * cbdata,const E15_Id * id,DiaImageBase * img,DepthDataBind * bind);//返回下一张可用的绘制对象
    virtual DiaImageBase * OnDrawOk(void * cbdata,const E15_Id * id,DiaImageBase * img,DiaDataBind * bind);//返回下一张可用的绘制对象
    virtual void LoadHistory(void * cbdata,const E15_Id * id,E15_QIF_Instrument * ins,DiaType * dt,unsigned long long uuid,int cnt,void * loader);//向前翻页不够了，需要加载更多历史数据
    virtual void OnStop(); //绘图模块退出
public:
    DrawCallbackHelper();
    virtual ~DrawCallbackHelper();
};

#endif
