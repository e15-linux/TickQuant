#ifndef __Trade_Limit_H
#define __Trade_Limit_H


#ifdef E15_Trade_Limit_export
        #ifndef E15_Trade_Limit_API
                #ifdef WIN32
                        #define E15_Trade_Limit_API __declspec(dllexport)
                #else
                        #define E15_Trade_Limit_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_Trade_Limit_API
                #ifdef WIN32
                        #define E15_Trade_Limit_API __declspec(dllimport)
                #else
                        #define E15_Trade_Limit_API
                #endif
        #endif
#endif

class E15_String;
class E15_Value;
class E15_InstrumentCache;
struct E15_ContractInfo;

struct TradeVolumeParams
{
	const char * instrument;//合约ID
	const char * product;//品种 ID
	int master_flag;	//主力标志
	int direct;		//开仓方向
	int overweight;//加仓标志
	int vol_ref; 	//头寸参考量。当不为0时，作为基准参考，配置为此值倍数关系
	E15_String * errmsg;//错误信息
};

class E15_Trade_Limit_API E15_TradeLimit
{
public:
	E15_TradeLimit(){};
	virtual ~E15_TradeLimit(){};

	virtual int LoadConf(const char * dbfile,unsigned int strategy_id = 0) = 0;//策略信息（名称，描述，级别）,从策略直接发给交易软件
	virtual unsigned int FindStrategy(unsigned int strategy_id) = 0;//查看策略是否已经在配置中，方便决定是否需要新增

public:
	virtual int GetTradeVolume(unsigned int strategy_id,TradeVolumeParams * params ) = 0;

public:

	//设置策略的总开关，买方向，卖方向，
	virtual void SetTradeCtrl (unsigned int strategy_id,int buy,int sell,int over ) = 0; // 当值 < 0,表示保留原值
	// 设置 主力，次主力、其他合约的开仓总开关
	virtual void SetProductCtrl (unsigned int strategy_id,int Dominant,int minor,int other ) = 0; // 当值 < 0,表示保留原值
	// 没有配置合约或品种的情况下，默认开仓量
	virtual void SetDefVolume (unsigned int strategy_id,int buy,int sell,int over ) = 0; // 当值 < 0,表示保留原值

public:
	virtual void ListStrategy(E15_Value * s = 0) = 0;
	virtual void PrintfAll(E15_InstrumentCache * mgr,E15_Value * s = 0) = 0;
	virtual void Printf(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) = 0;

	virtual void PrintfUser(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) = 0;
	virtual void PrintfProduct(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) = 0;
	virtual void PrintfInstrument(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) = 0;
	virtual void PrintfStrategy(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) = 0;

	virtual void Set(unsigned int strategy_id,E15_Value * vt) = 0;
	virtual void Set(unsigned int strategy_id,E15_String * json) = 0;
	virtual void Set(unsigned int strategy_id,const char * json ) = 0;

	virtual void SetStrategy(unsigned int strategy_id,E15_Value * vt) = 0;
	virtual void SetStrategy(unsigned int strategy_id,E15_String * json) = 0;
	virtual void SetStrategy(unsigned int strategy_id,const char * json ) = 0;

	virtual void SetProduct(unsigned int strategy_id,E15_Value * vt) = 0;
	virtual void SetProduct(unsigned int strategy_id,E15_String * json) = 0;
	virtual void SetProduct(unsigned int strategy_id,const char * json ) = 0;

	virtual void SetInstrument(unsigned int strategy_id,E15_Value * vt) = 0;
	virtual void SetInstrument(unsigned int strategy_id,E15_String * json) = 0;
	virtual void SetInstrument(unsigned int strategy_id,const char * json ) = 0;

	virtual void ClearProduct(unsigned int strategy_id) = 0;
	virtual void ClearInstrument(unsigned int strategy_id) = 0;

	//根据类型自动判断品种 or 合约
	virtual void SetItem(unsigned int strategy_id,E15_Value * vt) = 0;
	virtual void SetItem(unsigned int strategy_id,E15_String * json) = 0;
	virtual void SetItem(unsigned int strategy_id,const char * json ) = 0;

};

extern "C"
{
	E15_Trade_Limit_API E15_TradeLimit * Create_E15_TradeLimit();
}

#endif
