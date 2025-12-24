#ifndef __Draw_H
#define __Draw_H

#include "E15_dispatch.h"
#include "dia_draw.h"


class DrawDiaModuleHelper : public DrawDiaModule
{
public:
	DrawDiaModuleHelper();
	virtual ~DrawDiaModuleHelper();

	virtual int Init(DrawDiaCallback * dcb,const char * ini,double scale = 1.0) ;
	//对旧数据清理，并重置时间序列过滤器，保证没有数据干扰
	virtual void Start() ;
	virtual void Stop() ;

	virtual int Reset(const char * ins) ; //数据重置
	//合约映射
	virtual E15_QIF_Instrument * Attach(E15_QIF_Instrument * ins) ;

	//为了效率，ins是map出来后的对象
	virtual void OnTick(E15_QIF_Instrument * ins,const MarketDepthData2 * tick) ;
	virtual void OnTick(E15_QIF_Instrument * ins,const MarketDepthFull * tick) ;
	virtual void OnTick(E15_QIF_Instrument * ins,E15_QIF_DepthData * tick) ;

	virtual void OnTickZip(E15_QIF_Instrument * ins,E15_String *& tick) ;

	virtual void OnTrade(E15_QIF_Instrument * ins,DiaTradeItem *& ti ) ;
	virtual void OnDia(E15_QIF_Instrument * ins,DiaItem *& data,int history_flag);
	virtual void OnMarkInfo(E15_QIF_Instrument * ins,DiaMarkInfo * info,E15_Value *& json);

	virtual void OnLoadHistory(const E15_Id * id,E15_QIF_Instrument * ins,DiaItem *& data,int bLast,void * loader);

	virtual int  CreateDepth(void * cbdata,E15_Id * id,DiaImageBase * image,E15_Value * headers);		//创建depth的图像
	virtual void CreateDia(void * cbdata,E15_Id * id,DiaImageBase * image,const E15_Id * data_id,long type = Dia_Type_Dia );			//创建图表的图像
	virtual int  CreateData(void * cbdata,E15_Id * id,const E15_Id * src_id,E15_QIF_Instrument * ins = 0,DiaType * type = 0);	//数据管理

	virtual void DeleteItem(const E15_Id * id);

	virtual void ShowHide(const E15_Id * id,int show_hide) ; 		//显示隐藏,
	virtual void SetImage(const E15_Id * id,DiaImageBase * image);
	virtual void SetSize(const E15_Id * id,unsigned int w,unsigned  int h,int scale);
	//行情相关的显示
	virtual int  SetHeader(const E15_Id * id,E15_Value * vt) ;//设置标题以及或每列宽度，返回最佳宽度,总宽度,返回每列占用高度
	virtual void SetOffset(const E15_Id * id,int offset) ; //设置滚动条偏移(左右)

	virtual void AddGroup(const E15_Id * id,const char * group_name ) ; //行情数据显示作为组管理，每个组管理一个合约/产品列表
	virtual void RemoveGroup(const E15_Id * id,const char * group_name) ;
	virtual void SelectGroup(const E15_Id * id,const char * group_name ); //切换当前组

	virtual void AddIns(const E15_Id * id,const char * group_name,const char * ins);
	virtual void RemoveIns(const E15_Id * id,const char * group_name,const char * ins ) ;

	virtual void AddArbitrage(const E15_Id * id,const char * group_name);
	virtual void AddProduct(const E15_Id * id,const char * group_name,const char * pid);
	virtual void AddProductAll(const E15_Id * id,const char * group_name);	//所有合约
	virtual void AddProductByExchange(const E15_Id * id,const char * group_name,const char * exchange_id); //当exchange_id为0，表示所有
	virtual void RemoveProduct(const E15_Id * id,const char * group_name,const char * ins_product); //删除产品节点
	virtual void RemoveAll(const E15_Id * id,const char * group_name);

	virtual void SetItemStatus(const E15_Id * depth,int index,int sub_index,int selected = 0);
	virtual void SetFirstItem(const E15_Id * depth,int index,int sub_index = -1);
	//图表显示管理
	//一组视图，该视图使用同一个数据源管理
	virtual void SetIns(const E15_Id * id, const char * ins);
	virtual void SetData(const E15_Id * id,DiaType * type); 	//设置当前使用的数据类型(当前只能使用一个数据）

	virtual void SetData(const E15_Id * id, E15_Id * data_id);
	virtual void SetImageType(const E15_Id * id,long type) ;

	virtual void AddDia(const E15_Id * id,DiaType * type,int replace = 0);//当前绘制的图表类型
	virtual void RemoveDia(const E15_Id * id,DiaType * type);//当前绘制的图表类型
	virtual void RemoveDia(const E15_Id * id);
	//鼠标/键盘操控缩放和翻页以及焦点移动
	virtual void MouseMove(const E15_Id * id,unsigned long seq,long x,long y) ;
	virtual void MousePress(const E15_Id * id,MousePressEvt_Button button,MousePressEvt_Type type,long x,long y);
	virtual void FontAdjust( const E15_Id * id,int zoom = 0);

	virtual void Zoom(const E15_Id * id,int zoom = 0);		//视图缩放,zoom= 0，恢复成原始，> 0,放大一级，-1缩小一级
	virtual void PageUp(const E15_Id * id,int cnt = 0); 		//向前翻页，默认cnt=0，表示自动计算翻页移动的数据数量
	virtual void PageDown(const E15_Id * id,int cnt = 0);					//向后翻页，默认cnt=0，表示自动计算翻页移动的数据数量
	virtual void Left(const E15_Id * id,int ); 		//向前翻页，默认cnt=0，表示自动计算翻页移动的数据数量
	virtual void Right(const E15_Id * id,int);					//向后翻页，默认cnt=0，表示自动计算翻页移动的数据数量
	virtual void Up(const E15_Id * id); 		//向前翻页，默认cnt=0，表示自动计算翻页移动的数据数量
	virtual void Down(const E15_Id * id);					//向后翻页，默认cnt=0，表示自动计算翻页移动的数据数量
	virtual void Refresh(const E15_Id * id); //强制刷新
	virtual void Home(const E15_Id * id) ; 		//移动到第一个item
	virtual void End(const E15_Id * id) ;		//移动到最新的item
	
private:
	E15_Dispatch  * dispatch;
	E15_DispatchHandler * handler;
	DrawDiaCallback * callback;
	E15_Id 	flush_timer;//刷新界面的定时器

};


#endif
