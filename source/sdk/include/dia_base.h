#ifndef __Dia_Base_H
#define __Dia_Base_H

#ifdef E15_dia_base_export
        #ifndef E15_dia_base_API
                #ifdef WIN32
                        #define E15_dia_base_API __declspec(dllexport)
                #else
                        #define E15_dia_base_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_dia_base_API
                #ifdef WIN32
                        #define E15_dia_base_API __declspec(dllimport)
                #else
                        #define E15_dia_base_API
                #endif
        #endif
#endif

#ifdef E15_dia_plugins_export
        #ifndef E15_dia_plugin_API
                #ifdef WIN32
                        #define E15_dia_plugin_API __declspec(dllexport)
                #else
                        #define E15_dia_plugin_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_dia_plugin_API
                #ifdef WIN32
                        #define E15_dia_plugin_API __declspec(dllimport)
                #else
                        #define E15_dia_plugin_API
                #endif
        #endif
#endif

#include "E15_map.h"

#include "E15_queue.h"
#include "E15_thread.h"
#include "E15_string.h"
#include "E15_value.h"
#include "E15_ini.h"

#include "stock_data.h"
#include "instrument_mgr.h"

class DiaTypeRef : public E15_QueueItem
{
public:
	DiaType * dia;
public:
	DiaTypeRef(){dia = 0;};
	virtual ~DiaTypeRef(){};
};

class E15_dia_base_API DiaTag
{
public:
	DiaTagBase  base;

	void Dump(E15_String * buffer) const;//结构对象变成可传输的数据块
	virtual void DumpPrivate(E15_String * buffer) const; //继承对象的数据输出
	virtual void ImportPrivate(const char * pri,long len);
	virtual short IsIndependent() const;

	virtual const char * GetPrivate(long * len) const;

public:
    DiaTag();
    virtual ~DiaTag();

};

//行情数据的基本元素
class E15_dia_base_API DiaData : public E15_QueueItem
{
public:
	DiaDataBase base;
	void Dump(E15_String * buffer) const ;//结构对象变成可传输的数据块
	virtual void DumpPrivate(E15_String * buffer) const;
	virtual void ImportPrivate(const char * pri,long len);
	virtual void Reset();

	virtual const char * GetPrivate(long * len) const ;

public:
	DiaData();
	virtual ~DiaData();

};

typedef struct TradeDisplayInfo
{
	E15_StockDataUUID  datetime;	//日期，时间
	E15_StockDataUUID dia_seq;	//图表的元素ID	
	TradeUUID2  taskId;	//任务编号

	long long 		price;	//价格
	unsigned int	volume;	//量

	short	direct; 		//方向
	short	open_close;//
	unsigned int dia_type;		//图表类型
}TradeDisplayInfo;


class E15_dia_base_API DiaTradeItem : public E15_QueueItem
{
public:
	TradeDisplayInfo info;
	E15_String * tips;	//描述信息
	E15_String * price;	//描述信息
public:

	virtual ~DiaTradeItem();
	DiaTradeItem();

	DiaTradeItem * Dup();
};

class E15_dia_base_API DiaMarkInfoItem : public E15_QueueItem
{
public:
	DiaMarkInfo info;
	E15_Value * mark;

	E15_Value * first_item;
	const char * info_text;
	unsigned long color;
public:

	virtual ~DiaMarkInfoItem();
	DiaMarkInfoItem();

	DiaMarkInfoItem * Dup();
};

class E15_dia_base_API DiaItem : public E15_QueueItem
{
public:
	DiaType * type;
	int mode;

	E15_StockDataUUID id;
	//对于删除操作，不关心具体内容，只需要id即可

	E15_String  * content;
	union
	{
		DiaDataBase * data;
		DiaTagBase 	* tag;
	};

	const char * ext;
	long ext_len;

	E15_Queue * attach_tags;
	E15_Queue * trade; //交易信息列表，DiaTradeItem
	E15_Queue * mark;
public:
	virtual ~DiaItem();
	virtual DiaItem * GetTag(DiaType * tt,long long uuid ) = 0;
	virtual void RemoveTag(unsigned int tag_type) = 0;

	virtual DiaItem * PeekTag(unsigned int tag_type) = 0;

	virtual DiaTradeItem * InsertTrade( DiaTradeItem * t) = 0;
	virtual DiaMarkInfoItem * OnMarkInfo( DiaMarkInfo * info,E15_Value *& v) = 0;
	
	virtual DiaItem * Dup() const = 0 ;

protected:
	DiaItem();

};

class E15_dia_base_API DiaTickData : public DiaData
{
public:
	DiaTickData();
	virtual ~DiaTickData();

	DiaTick tdata;

	DiaTickData * Dup();
	
	virtual void DumpPrivate(E15_String * buffer) const;
	virtual void ImportPrivate(const char * pri,long len);
	
	virtual const char * GetPrivate(long * len) const;
};

class E15_dia_base_API DiaKlineData : public DiaData
{
public:
	DiaKlineData();
	virtual ~DiaKlineData();

	DiaKline kdata;

	DiaKlineData * Dup();
	int CalcContain(DiaKlineData * ,int direct);

	virtual void ImportPrivate(const char * pri,long len);

	virtual void DumpPrivate(E15_String * buffer) const;
	virtual const char * GetPrivate(long * len) const;
};

class E15_DepthMinBlock;
typedef struct DiaDataTrigerDepthInfo
{
	const MarketDepthFull * tickdata;
	const MarketDepthFull * first;
	const E15_DepthMinBlock * min_block;
}DiaDataTrigerDepthInfo;

class E15_dia_base_API DiaDriverData
{
public:
	E15_ContractInfo *ins;
	const DiaData * data;
	DiaType * dt;
	const DiaTag * tag;
	DiaType * tt;
	int mod;
	int history_flag;
	DiaDataTrigerDepthInfo * depth_info;
public:
	DiaDriverData()
	{
		history_flag = 0;
		depth_info = 0;
	}
	virtual ~DiaDriverData(){};
};

class DiaHistory;
class DiaHandlerPrivate;
class E15_DiaBundle;




class E15_dia_base_API  DiaTriger
{
public:
	//history_flag = 0,实时数据，１，历史数据
	virtual void OnInitFinish(E15_DiaBundle * bundle) = 0;

	virtual void Begin(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag = 0) = 0; //新的数据到来，启动单次工作
	virtual void OnData(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,const DiaData * data,int mode,int history_flag) = 0;
	virtual void OnTag(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag) = 0;
	virtual void End(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag = 0) = 0; //单次数据处理完全结束
public:
	DiaTriger(){};
	virtual ~DiaTriger(){};
};

struct DiaHistoryNeed
{
	long data_cnt;//需要多少条data数据
	long bar_cnt;//每个独立数据需要多少条分钟K(tag无须指定该值)
};

struct DiaTypeInfo
{
	DiaDrawType draw_type;
	long long value_max;
	long long value_min;
	int 		rounded;
	int value_cnt;
};

//存放图表处理器对每个合约生成私有的临时数据
class E15_dia_base_API DiaHandler : public E15_QueueItem
{
public:
	void InitSeq(unsigned int day,unsigned int seq);
	unsigned int NextTicks(unsigned int date,unsigned int sec_ms = 0);

	void TrigerNotify(DiaDriverData * driver,const DiaData * data,int mode);
	void TrigerNotify(DiaDriverData * driver,const DiaTag * tag,int mode);

public:
	virtual void Reset();
	//初始化，生成对应的合约数据，通过返回值指定需要多少条driver数据
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history);

	virtual DiaData * OnData(DiaDriverData * driver);
	virtual DiaData * OnTag(DiaDriverData * driver);
	virtual DiaData * OnStatus(DiaDriverData * driver,const TradeStatus * Status);

	//以下数据只有驱动数据原数据为tick的数据处理器才会被调用，tag的只能被动获得历史数据
	virtual DiaData * OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt);
	virtual void ReadIni(E15_Ini * ini);
public:
	DiaHandler();
	virtual ~DiaHandler();

	union
	{
		DiaHandlerPrivate * m_base_data;
		DiaHandlerPrivate * m_pri;
	};
};

class E15_DiaCallback;

class E15_dia_base_API E15_DiaBundle //策略运行时，信号触发，合约与策略对象的关联
{
public:
	E15_QIF_Instrument * ins;
	DiaTriger * triger;
	DiaHistory * history;

#ifdef E15_dia_base_export
private:
#else
public:
#endif
	union
	{
		void * triger_cbdata; //当triger回调时，上层可以用此数据进行关联
		E15_DiaCallback * cbdata;
	};

#ifdef E15_dia_base_export
public:
#else
private:
#endif
	//只在DiaBase库内部使用
	E15_Id id;
	union
	{
		void * data;
		InstrumentDiaInfo * info;
	};

public:
	virtual void SetData(void * data,void (*del_func)(void *)) = 0;
	virtual ~E15_DiaBundle(){};

protected:
	E15_DiaBundle(){};
};

struct StockHistoryData;

class E15_dia_base_API DiaOnHistoryData
{
public:
	//历史数据中默认存储1分钟，1小时和1日的K线，以及10tick的砖,25%%的砖
	virtual void OnHistory(E15_DiaBundle * bundle ,const MarketDepthFull * tickdata) = 0;
	virtual void OnHistory(E15_DiaBundle * bundle ,const DiaKlineData * k,DiaType * dt) = 0;
};

class E15_dia_base_API  DiaHistory
{
public:
	//历史数据中默认只存储以下数据：
	//1、tick
	//2、1分钟K线
	virtual void LoadDepth(DiaOnHistoryData * h,E15_DiaBundle * bundle,E15_StockDataUUID a) = 0;
	virtual void LoadBar(DiaOnHistoryData * h,E15_DiaBundle * bundle,DiaType * dt,long cnt) = 0;
};


class DiaTypeMap;
//class E15_DepthZipApi;

typedef struct DepthMinBlockInfo
{
	union 
	{
		E15_StockDataUUID uid;	//对应的时间/序号
		E15_StockDataUUID minute;	//对应的时间/序号
	};
	DiaKlineInfo 	kinfo;
	MarketDepthFix	fix;
}DepthMinBlockInfo;

typedef struct DepthMinBlockItems
{
	int item_cnt; //包含的基本元素个数（n tick/ n kline）
	MarketDepthBase2 * depth;
}DepthMinBlockItems;


//按K线标准制作的分钟TICK数据集，提高行情回测的效率
class E15_dia_base_API E15_DepthMinBlock : public E15_QueueItem
{
public:
	DepthMinBlockInfo * info;
	DepthMinBlockItems items;
	//1 MarketDepthFix + n * MarketDepthBase2
	E15_String *buffer;
	unsigned int tick_offset;
public:
	E15_DepthMinBlock()
	{
		info = 0;
		items.item_cnt = 0;
		items.depth = 0;
		buffer = 0;
		tick_offset = 0;
	}
	~E15_DepthMinBlock()
	{
		delete buffer;
	}

	MarketDepthFull * At(MarketDepthFull * depth_full,int offset) const
	{
		if( !info )
			return 0;
		if( offset < 0 )
			return 0;
		if( offset >= items.item_cnt )
			return 0;

		depth_full->base = items.depth + offset;
		depth_full->bid_ask = 0;
		depth_full->bid_ask_cnt = 0;
		depth_full->fix = &info->fix;
		if( depth_full->minute )
			depth_full->minute->minute = info->minute.time / 1000;
		return depth_full;
	}
	void AttachBuffer(E15_String *& s,int cnt)
	{
		int len = s->Length();
		if( len < (sizeof(DepthMinBlockInfo) + cnt * sizeof(MarketDepthBase2) ))
			return ;
		buffer = s;
		s = 0;
		const char * ptr = buffer->c_str();
		info = (DepthMinBlockInfo*)ptr;
		items.depth = (MarketDepthBase2 *)(ptr + sizeof(DepthMinBlockInfo));
		items.item_cnt = cnt;
	}
};


class E15_dia_base_API DiaModule //DiaFactory的多线程管理
{
public:
	DiaModule(){};
	virtual ~DiaModule(){};

	//对旧数据清理，并重置时间序列过滤器，保证没有数据干扰
	virtual void Reset(E15_DiaBundle * bundle) = 0;

	virtual int Init(const char * dia_json,int thread_cnt = 0) = 0;//通过服务器发送的json串来生成数据，不用本地配置文件
	virtual int Init(int thread_cnt = 0,const char * path = nullptr,const char * ini = 0) = 0;
	virtual int Init(E15_Value * dia,int thread_cnt =0) = 0;
	virtual void Start() = 0;
	virtual void Stop() = 0;

	virtual E15_String * DiaInfo() = 0;

	virtual void MapDriver(DiaTypeMap * t) = 0; //通过映射关系来提交数据类型,确保效率
	virtual void AddType(DiaTypeMap * t) = 0; //指定输出类型

	virtual void RemoveData(const char * cls_name,const char * name,long param) = 0;
	virtual void RemoveTag(const char * cls_name,const char * name,long param) = 0;

	virtual void InitInstrument(E15_DiaBundle * bundle) = 0; //初始化合约数据
	//原始数据，需要加工
	virtual void OnTick(E15_DiaBundle * bundle,const char * id,const MarketDepthFull * depth,int history_flag = 0) = 0;			//depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData2)
	virtual void OnTick(E15_DiaBundle * bundle,E15_String *& depth,int history_flag = 0) = 0;			//depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData2)
	//如果是第一个历史数据包，底层会对数据做部分旧数据清理，并重置时间序列过滤器
	virtual void OnHistoryBar(E15_DiaBundle * bundle,E15_String *& bar,DiaType *type,int first = 0) = 0;		//历史数据,1分钟，1小时，1日

	virtual void OnZipTick(E15_DiaBundle * bundle,E15_String *& depth,int zipMethod,int history_flag = 1) = 0;			//depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData2)

	//如果是第一个历史数据包，底层会对数据做部分旧数据清理，并重置时间序列过滤器
	virtual void OnZipHistoryBar(E15_DiaBundle * bundle,E15_String *& bar,DiaType *type,int zipMethod,int first = 0) = 0;		//历史数据,1分钟，1小时，1日
	//根据插件的描述来初始化dia的绘制类型
	virtual void InitDrawType(DiaTypeMap * m) = 0;
	virtual void OnInstrumentStatus(E15_DiaBundle * bundle,const char * id,TradeStatus * status) = 0;

	virtual void OnTick(E15_DiaBundle * bundle,const char * id,E15_DepthMinBlock *& depth,int history_flag = 0){}; //depth为1分钟的tick集合，含最高最低开盘收盘信息
};

extern "C"
{
	E15_dia_base_API void InitDiaTypes(DiaTypeMap * dia,const char * path);

	E15_dia_base_API DiaModule * CreateDiaModule();
	E15_dia_base_API DiaItem * CreateDiaItem();
	E15_dia_base_API E15_DiaBundle * CreateDiaBundle();

	E15_dia_plugin_API DiaHandler * CreateDiaHandler();
	E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo();
	E15_dia_base_API void InitDiaByJson(DiaTypeMap * dia,E15_Value * json); //通过json配置来设置类型
	E15_dia_base_API void InitDiaByJsonFile(DiaTypeMap * dia,const char * fn); //通过json配置来设置类型
};


#endif
