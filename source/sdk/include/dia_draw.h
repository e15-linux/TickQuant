#ifndef __Dia_Draw_H
#define __Dia_Draw_H

#ifdef E15_dia_draw_export
        #ifndef E15_dia_draw_API
                #ifdef WIN32
                        #define E15_dia_draw_API __declspec(dllexport)
                #else
                        #define E15_dia_draw_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_dia_draw_API
                #ifdef WIN32
                        #define E15_dia_draw_API __declspec(dllimport)
                #else
                        #define E15_dia_draw_API
                #endif
        #endif
#endif


#include "E15_value.h"
#include "E15_queue.h"

#include "dia_base.h"
#include "DiaTypeMap.h"

const long Dia_Type_Title	= 0x1;	//视图名称（合约id/数据类型/放大系数）
const long Dia_Type_Price	= 0x2;	//tick的实时变动（买卖/最新/最高最低等）
const long Dia_Type_Focus	= 0x4;	//鼠标所在元素的详细信息
const long Dia_Type_Dia 	= 0x100;//主图数据/指标/买卖等
const long Dia_Type_Attach	= 0x200;//附图数据
//以下几个指标被内置在数据中了，所以单独设置一个类型
const long Dia_Type_MACD	= 0x10; //MACD指标
const long Dia_Type_Volume	= 0x20; //交易量
const long Dia_Type_OpenInterest = 0x40; //持仓量

class E15_dia_draw_API DiaImageInfo
{
public:
	union
	{
		long w;
		long width;
	};
	union
	{
		long h;
		long height;
	};
	int scale;
	int is_change(int w,int h,int scale);

	DiaImageInfo & operator = (const DiaImageInfo & data);
    friend E15_dia_draw_API int operator == (const DiaImageInfo &,const DiaImageInfo &);
	friend E15_dia_draw_API int operator != (const DiaImageInfo &,const DiaImageInfo &);

public:
	DiaImageInfo();
	~DiaImageInfo();
};

class E15_dia_draw_API DiaImageBuffer
{
public:
	DiaImageInfo info;
	int iLineStride;
	unsigned char *pData;

	int is_change(int w,int h,int scale);

public:
	DiaImageBuffer();
	virtual ~DiaImageBuffer();
};

struct DrawEngineBgColor
{
	double r;
	double g;
	double b;
	double a;
};

class E15_dia_draw_API DiaDrawEngine : public E15_QueueItem
{
public:
	DiaDrawEngine(){};
	virtual ~DiaDrawEngine(){};

public:
	virtual void ClearBackground(double r,double g,double b,double a) = 0;
	virtual void Bind(DiaImageBuffer * buffer) = 0;
	virtual void UnBind() = 0;
	virtual void Flush() = 0;
	virtual unsigned int  ClearIndex() = 0; //主要用来判断背景是否清除
	virtual void Copy(DiaDrawEngine * src) = 0;
	virtual void Copy(DiaDrawEngine * src,int x,int y) = 0;
	virtual int IsBind() = 0; //是否绑定了绘制空间
	virtual DrawEngineBgColor * BgColor() = 0;
	virtual void SetFont(void * font) = 0;
};

class E15_dia_draw_API DiaImageBase
{
public:
	DiaImageBase(){buffer = 0;owner = 0;engine = 0;};
	virtual ~DiaImageBase(){};

	virtual void DrawBegin() = 0;	//用于对象更新标志
	virtual void DrawFinish() = 0;		//用于对象更新标志

	virtual int ReSize(int w,int h,int scale) = 0; //engine->UnBind(),... ,engine->Bind(buffer);

public:
	DiaImageBuffer * buffer;
	void * 			 owner;
	E15_Id			 id;//图片本身的id,上层应用快速定位用
public:
	DiaDrawEngine * engine;	//绘图引擎
};

struct DiaDataBind
{
	E15_Id src_id;
	E15_QIF_Instrument * ins; //对应的合约
	DiaType * dt;				//当前使用的数据
	E15_Intmap *tags;			//当前显示的tag
};

struct DepthDataBind
{
	E15_QIF_Instrument ** ins;
	int ins_cnt;//合约数量
	//列数量和列宽
	int cols_cnt;
	int cols_width_auto[128];
};

class DiaDrawRef;



class E15_dia_draw_API DrawDiaCallback
{
public:
	virtual void OnMouseInfo(void * cbdata,const E15_String * price,const E15_String * focus,long x,long y) = 0;
	virtual DiaImageBase * OnDrawOk(void * cbdata,const E15_Id * id,DiaImageBase * img,DepthDataBind * bind) = 0;//返回下一张可用的绘制对象
	virtual DiaImageBase * OnDrawOk(void * cbdata,const E15_Id * id,DiaImageBase * img,DiaDataBind * bind) = 0;//返回下一张可用的绘制对象
	virtual void LoadHistory(void * cbdata,const E15_Id * id,E15_QIF_Instrument * ins,DiaType * dt,unsigned long long uuid,int cnt,void * owner = 0) = 0;//需要加载更多历史数据,cnt > 0,后向加载，cnt < 0 前向加载
	virtual void OnStop(){}; //绘图模块退出
public:
    DrawDiaCallback(){};
    virtual ~DrawDiaCallback(){};
};

enum MousePressEvt_Button
{
	DrawModuleMouse_Unknown = 0,
	DrawModuleMouse_Left,
	DrawModuleMouse_Middle,
	DrawModuleMouse_Right
};

enum MousePressEvt_Type
{
	DrawModuleMouse_1Click = 0,
	DrawModuleMouse_2Click,
	DrawModuleMouse_3Click,
	DrawModuleMouse_Release
};


class E15_dia_draw_API DrawDiaModule //图表绘制模块
{
public:
	DrawDiaModule(){};
	virtual ~DrawDiaModule(){};
	//必须首先调用Init
	virtual int Init(DrawDiaCallback * dcb,const char * ini,double scale = 1.0) = 0;
	//对旧数据清理，并重置时间序列过滤器，保证没有数据干扰
	virtual void Start() = 0;
	virtual void Stop() = 0;

	virtual int Reset(const char  * ins) = 0; //数据重置
	//合约映射
	virtual E15_QIF_Instrument * Attach(E15_QIF_Instrument * ins) = 0;

	//{//以下函数为了效率，ins是map出来后的对象
	virtual void OnTick(E15_QIF_Instrument * ins,const MarketDepthData2 * tick) = 0;
	virtual void OnTick(E15_QIF_Instrument * ins,const MarketDepthFull * tick) = 0;
	virtual void OnTick(E15_QIF_Instrument * ins,E15_QIF_DepthData * tick) = 0;

	virtual void OnTickZip(E15_QIF_Instrument * ins,E15_String *& tick) = 0;

	virtual void OnTrade(E15_QIF_Instrument * ins,DiaTradeItem *& ti ) = 0; //在K线图上绘制买卖点，dia_id = 0,绘制到最新的K线上
	virtual void OnDia(E15_QIF_Instrument * ins,DiaItem *& data,int history_flag) = 0;
	virtual void OnMarkInfo(E15_QIF_Instrument * ins,DiaMarkInfo * info,E15_Value *& json) = 0;

	virtual void OnLoadHistory(const E15_Id * id,E15_QIF_Instrument * ins,DiaItem *& data,int bLast,void * loader) = 0;

	virtual int  CreateDepth(void * cbdata,E15_Id * id,DiaImageBase * image,E15_Value * headers) = 0;		//创建depth的图像
	virtual void CreateDia(void * cbdata,E15_Id * id,DiaImageBase * image,const E15_Id * data_id,long type) = 0;			//创建图表的图像
	virtual int  CreateData(void * cbdata,E15_Id * id,const E15_Id * src_id = 0,E15_QIF_Instrument * ins = 0,DiaType * type = 0) = 0;	//数据管理

	virtual void DeleteItem(const E15_Id * id) = 0;

	virtual void ShowHide(const E15_Id * id,int show_hide) = 0; 		//显示隐藏（控制绘制开关，减少cpu消耗）
	virtual void SetImage(const E15_Id * id,DiaImageBase * image) = 0;
	virtual void SetSize(const E15_Id * id,unsigned int w,unsigned  int h,int scale) = 0;
	//行情相关的显示
	virtual int  SetHeader(const E15_Id * id,E15_Value * vt) = 0 ;//设置标题以及或每列宽度，返回最佳宽度,总宽度,返回每列占用高度
	virtual void SetOffset(const E15_Id * id,int offset) = 0 ; //设置滚动条偏移(左右)

	virtual void AddGroup(const E15_Id * id,const char * group_name ) = 0; //行情数据显示作为组管理，每个组管理一个合约/产品列表
	virtual void RemoveGroup(const E15_Id * id,const char * group_name) = 0;
	virtual void SelectGroup(const E15_Id * id,const char * group_name ) = 0; //切换当前组

	virtual void AddIns(const E15_Id * id,const char * group,const char * ins) = 0; //
	virtual void RemoveIns(const E15_Id * id,const char * group,const char * ins ) = 0;

	virtual void AddArbitrage(const E15_Id * id,const char * group_name) = 0;//添加所有自定义套利
	//简化上层调用
	virtual void AddProductAll(const E15_Id * id,const char * group_name) = 0;	//所有合约
	virtual void AddProductByExchange(const E15_Id * id,const char * group_name,const char * exchange_id) = 0; //当exchange_id为0，表示所有
	virtual void AddProduct(const E15_Id * id,const char * group,const char * ins) = 0;
	virtual void RemoveProduct(const E15_Id * id,const char * group,const char * ins_product) = 0; //删除产品节点

	//删除组内所有合约列表
	virtual void RemoveAll(const E15_Id * id,const char * group) = 0;

	virtual void SetItemStatus(const E15_Id * depth,int index,int status,int selected = 0) = 0;//0,折叠，1展开，主，2，展开，子
	virtual void SetFirstItem(const E15_Id * depth,int index,int sub_index = -1) = 0; //设置第一个显示的合约序号（depth在队列中的位置）
	//图表显示管理
	//一组视图，该视图使用同一个数据源管理
	virtual void SetIns(const E15_Id * id, const char * ins_id) = 0;
	virtual void SetData(const E15_Id * id,DiaType * type) = 0; 	//设置当前使用的数据类型(当前只能使用一个数据）
	//Dia绘制控制

	//设置绘制关联的数据类型，只能选择1个数据，该数据是否需要绘制（主图绘制，附图不绘制）
	virtual void SetData(const E15_Id * id, E15_Id * data_id) = 0;
	virtual void SetImageType(const E15_Id * id,long type) = 0;

	virtual void AddDia(const E15_Id * id,DiaType * type,int replace = 0) = 0;//当前绘制的图表类型 //当replace为不为0时，先删除旧的类型。
	virtual void RemoveDia(const E15_Id * id,DiaType * type) = 0;//当前绘制的图表类型
	virtual void RemoveDia(const E15_Id * id) = 0; //删除所有附加数据，只保留主图

	virtual void MouseMove(const E15_Id * id,unsigned long seq,long x,long y) = 0;//
	virtual void MousePress(const E15_Id * id,MousePressEvt_Button button,MousePressEvt_Type type,long x,long y) = 0;//

	virtual void FontAdjust( const E15_Id * id,int zoom = 0) = 0;//调整字体大小，> 0 增大一级，<0 所小一级， 0 恢复默认
	virtual void Zoom(const E15_Id * id,int zoom = 0) = 0;		//视图缩放,zoom= 0，恢复成原始，> 0,放大一级，-1缩小一级

	virtual void PageUp(const E15_Id * id,int cnt = 0) = 0; 		//向前翻页，默认cnt=0，表示自动计算翻页移动的数据数量
	virtual void PageDown(const E15_Id * id,int cnt = 0) = 0;					//向后翻页，默认cnt=0，表示自动计算翻页移动的数据数量
	virtual void Left(const E15_Id * id,int mask_k = 0) = 0; 		//左移动 mask : ctrl = 1,alt = 2,shit = 3
	virtual void Right(const E15_Id * id,int mask_k = 0) = 0;		//向右移动 mask : ctrl = 1,alt = 2,shit = 3

	virtual void Up(const E15_Id * id) = 0; 	//向上选择一个item
	virtual void Down(const E15_Id * id) = 0;	//向下选择一个item
	virtual void Home(const E15_Id * id) = 0; 		//移动到第一个item
	virtual void End(const E15_Id * id) = 0;		//移动到最新的item

	virtual void Refresh(const E15_Id * id) = 0; //强制刷新
};

extern "C"
{
	E15_dia_draw_API DrawDiaModule * CreateDrawDiaModule();
	E15_dia_draw_API DiaDrawEngine * CreateDrawEngine();
};


#endif
