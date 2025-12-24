#ifndef __Broker_Control_H
#define __Broker_Control_H

#ifdef E15_BrokerControl_export
        #ifndef E15_BrokerControl_API
                #ifdef WIN32
                        #define E15_BrokerControl_API __declspec(dllexport)
                #else
                        #define E15_BrokerControl_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_BrokerControl_API
                #ifdef WIN32
                        #define E15_BrokerControl_API __declspec(dllimport)
                #else
                        #define E15_BrokerControl_API
                #endif
        #endif
#endif

typedef struct E15_BrokerCtrlParam
{
        int api_ver_index;
	unsigned long amplification;         //合约价格默认放大倍数
        unsigned int batch_subscribe_limit; //批量订阅行情的最大限制
	unsigned int depth_deep;       //行情深度，默认1
        char need_auth;                //是否需要app id 认证,仿真环境不需要
	char CheckActionDay;           //检查交易日（仿真环境不检查）
	char BullAndBearPos;           //支持多空持仓？外盘不支持
	char depth_reversible;         //允许行情回转（对于simnow 7*24调试）
        short QryMarginCommissionType;  //保证金和手续费查询方式：0：按合约，1按品种，2：全部
        short QryClassifiedInstrument;  //是否支持分类合约查询，当前ctp默认不支持
}E15_BrokerCtrlParam;


class E15_BrokerControl_API E15_MinuteMap
{
public:
    virtual unsigned int Minute(unsigned int ms) = 0;
    virtual unsigned int Normalization(unsigned int ms) = 0;
    virtual unsigned int ** MapData() = 0;
public:
    E15_MinuteMap(){};
    virtual ~E15_MinuteMap(){};
};


class E15_Value;

class E15_BrokerControl_API E15_BrokerCtrl
{
public:
	const E15_BrokerCtrlParam * info;
        E15_Value * broker;    //柜台信息
	virtual void Init(const char * control_fn,const char * product_fn) = 0;
	//可登录时间
	virtual int  is_login_time(unsigned int day,unsigned int ms) = 0;
	//可交易时间
	virtual int  is_trade_time(const char * exchange,const char * product,unsigned int day,unsigned int ms) = 0;
        virtual int  subscribe_depth(int product_type) = 0;
        virtual unsigned int  get_open_time(const char * exchange,const char * product) = 0;
        virtual unsigned int  get_close_time(const char * exchange,const char * product) = 0;
        virtual unsigned int  get_night_time(const char * exchange,const char * product) = 0;
        virtual unsigned int  get_moning_time(const char * exchange,const char * product) = 0;
        virtual int is_class_type_enable(int class_type) = 0;
        virtual const   char * class_type_limit_info(int * class_cnt = 0) = 0;
        virtual const char * GetName(int pt ,const char * exchange,const char * product,const char * name,const char * id) = 0;
        virtual E15_MinuteMap * GetMinuteMap(const char * exchange,const char * product) = 0;
        virtual void SetApiVer(int api_ver) = 0;
public:
	E15_BrokerCtrl(){};
	virtual ~E15_BrokerCtrl(){};
};

extern "C"
{
	E15_BrokerControl_API	E15_BrokerCtrl * CreateBrokerControl();
};
#endif
