#include "draw_module.h"
#include "draw_handler.h"
#include "draw_msg.h"

#include "E15_quote_api.h"

DrawDiaModuleHelper::DrawDiaModuleHelper()
{
	dispatch = 0;
	handler = 0;
	callback = 0;
}

DrawDiaModuleHelper::~DrawDiaModuleHelper()
{
	if( dispatch )
	{
		dispatch->Stop();
		delete dispatch;
		dispatch = 0;
	}
	delete handler;
	handler = 0;
}

int DrawDiaModuleHelper::Init(DrawDiaCallback * dcb,const char * ini,double scale)
{
	callback = dcb;
	dispatch = new E15_Dispatch;
	handler = new DrawHandler;
	((DrawHandler*)handler)->Init(dcb, ini);
	return 1;
}

//对旧数据清理，并重置时间序列过滤器，保证没有数据干扰
void DrawDiaModuleHelper::Start()
{
	if( !dispatch )
		return ;
	if( flush_timer.l )
		return ;
	dispatch->Start(handler, "DrawDiaModule");
	//每40毫秒刷新一次界面（对于正常行情，效率不影响，对于高速回放，限制刷新界面频率，降低CPU消耗）
	dispatch->SetTimer(handler, 0, 0, DiaDrawMsg_TimerRefresh, 0, 40, 0, &flush_timer, 0, 0);
}

void DrawDiaModuleHelper::Stop()
{

	if( dispatch )
	{
		dispatch->ClearTimer(&flush_timer);
		dispatch->Stop();
//		delete dispatch;
//		dispatch = 0;
	}
//	delete handler;
//	handler = 0;
}

int DrawDiaModuleHelper::Reset(const char * ins) //数据重置
{
	E15_String * s = new E15_String ;
	s->Strcpy(ins);
	dispatch->PushFirst(0, 0, DiaDrawMsg_ResetData, 0, s, 1);
	return 1;
}

//合约映射
E15_QIF_Instrument * DrawDiaModuleHelper::Attach(E15_QIF_Instrument * ins)
{
	DrawMsgMapIns evt;
	evt.src = ins;
	evt.ret = 0;
	dispatch->SendFirst(0, 0, DiaDrawMsg_InsMap, 0, &evt, 0);
	return evt.ret;
}


void DrawDiaModuleHelper::OnTick(E15_QIF_Instrument * ins,const MarketDepthData2 * tick)
{
	DrawMsgTickEvt * evt = new DrawMsgTickEvt;
	evt->ins = ins;
	evt->tick.Memcpy((const char * )tick, sizeof(MarketDepthData2) );
	dispatch->Post(0, 0, DiaDrawMsg_Depth, 0, evt, 1);
}

void DrawDiaModuleHelper::OnTick(E15_QIF_Instrument * ins,const MarketDepthFull * tick)
{
	DrawMsgTickEvt * evt = new DrawMsgTickEvt;
	evt->ins = ins;
	evt->tick.Memcpy((const char * )tick->base, sizeof(MarketDepthBase2) );
	evt->tick.Memcat((const char * )tick->fix, sizeof(MarketDepthFix) );
	if( tick->bid_ask_cnt > 0 )
		evt->tick.Memcat((const char * )tick->bid_ask, sizeof(MarketBidAsk)*tick->bid_ask_cnt );
	dispatch->Post(0, 0, DiaDrawMsg_Depth, 0, evt, 1);
}
void DrawDiaModuleHelper::OnTick(E15_QIF_Instrument * ins,E15_QIF_DepthData * tick)
{
	DrawMsgTickEvt * evt = new DrawMsgTickEvt;
	evt->ins = ins;
	evt->tick.Memcpy((const char * )tick->depth, sizeof(MarketDepthData2) );
	dispatch->Post(0, 0, DiaDrawMsg_Depth, 0, evt, 1);
}

void DrawDiaModuleHelper::OnTickZip(E15_QIF_Instrument * ins,E15_String *& tick)
{
	DrawMsgTickEvt * evt = new DrawMsgTickEvt;
	evt->ins = ins;
	evt->zip_buf = tick;
	tick = 0;
	dispatch->Post(0, 0, DiaDrawMsg_DepthZip, 0, evt, 1);
}

void DrawDiaModuleHelper::OnTrade(E15_QIF_Instrument * ins,DiaTradeItem *& ti ) //在K线图上绘制买卖点，dia_id = 0,绘制到最新的K线上
{
	DrawMsgTradeEvt * evt = new DrawMsgTradeEvt;
	evt->ins = ins;
	evt->trade = ti;
	ti = 0;

	dispatch->Push(0, 0, DiaDrawMsg_TradePoint, evt->trade->info.dia_type, evt, 1);
}

void DrawDiaModuleHelper::OnDia(E15_QIF_Instrument * ins,DiaItem *& data,int history_flag)
{
	DrawMsgDiaGroupEvt * evt = new DrawMsgDiaGroupEvt;
	evt->ins = ins;
	evt->dia = data;
	data = 0;
	evt->history_flag = history_flag;
	dispatch->Push(0, 0, DiaDrawMsg_Dia, 0, evt, 1);
}

void DrawDiaModuleHelper::OnMarkInfo(E15_QIF_Instrument * ins,DiaMarkInfo * info,E15_Value *& json)
{
	DrawMsgMarkInfoEvt * e = new DrawMsgMarkInfoEvt;
	e->info = *info;
	e->ins = ins;
	e->json = json;
	json = 0;
	
	dispatch->Push(0, 0, DiaDrawMsg_MarkInfo, 0, e, 1);
}

void DrawDiaModuleHelper::OnLoadHistory(const E15_Id * id,E15_QIF_Instrument * ins,DiaItem *& data,int bLast,void * loader)
{
	DrawMsgDiaGroupEvt * evt = new DrawMsgDiaGroupEvt;
	evt->ins = ins;
	evt->dia = data;
	data = 0;
	evt->bLast = bLast;
	evt->loader = loader;
	dispatch->Push(0, id, DiaDrawMsg_HistoryLoad, 0, evt, 1);
}

//行情相关的显示
int  DrawDiaModuleHelper::CreateDepth(void * cbdata,E15_Id * id,DiaImageBase * image,E15_Value * headers)
{
	DrawMsgCreateDepthEvt * evt = new DrawMsgCreateDepthEvt;
	evt->image = image;
	evt->headers = headers;
	evt->cbdata = cbdata;
	return dispatch->SendFirst(0, id, DiaDrawMsg_CreateDepth, 0, evt, 1);
}

void DrawDiaModuleHelper::CreateDia(void * cbdata,E15_Id * id,DiaImageBase * image,const E15_Id * data_id,long type)
{
	DrawMsgCreateImgEvt * evt = new DrawMsgCreateImgEvt;
	evt->image = image;
	evt->data_id = data_id;
	evt->cbdata = cbdata;
	dispatch->SendFirst(0, id, DiaDrawMsg_ImageCreate, type, evt, 1);
}

int  DrawDiaModuleHelper::CreateData(void * cbdata,E15_Id * id,const E15_Id * src_id,E15_QIF_Instrument * ins,DiaType * type )
{
	E15_Id ui_id;
	if( src_id )
		ui_id.id = src_id->id;
	DrawMsgCreateDataControlEvt * e = new DrawMsgCreateDataControlEvt;
	e->ins = ins;
	e->dt = type;
	e->cbdata = cbdata;
	dispatch->SendFirst(&ui_id, id, DiaDrawMsg_CreateDataControl, 0, e, 1);
	return 1;
}

void DrawDiaModuleHelper::DeleteItem(const E15_Id * id)
{
	dispatch->PushFirst(0, id, DiaDrawMsg_ImageDel, 0, 0,0);
}


void DrawDiaModuleHelper::ShowHide(const E15_Id * id,int show_hide)		//显示隐藏,整个view
{
	if( id->id == 0)
		return;
	dispatch->PushFirst(0, id, DiaDrawMsg_ShowHide, show_hide, 0, 0);
}

void DrawDiaModuleHelper::SetImage(const E15_Id * id,DiaImageBase * image)//当DrawDiaCallback::OnDraw()调用后，该缓存暂时不可用，需要上层应用返回给绘制模块，否则不再继续绘制
{
	dispatch->PushFirst(0, id, DiaDrawMsg_ImageReady, 0, (E15_Object *)image, 0);
}

void DrawDiaModuleHelper::SetSize(const E15_Id * id,unsigned int w,unsigned  int h,int scale)
{
	E15_Id s;
	s.h = w;
	s.l = h;
	dispatch->PushFirst(&s, id, DiaDrawMsg_ReSize, scale, 0, 0);
}

int  DrawDiaModuleHelper::SetHeader(const E15_Id * id,E15_Value * vt) //设置标题以及或每列宽度，返回最佳宽度,总宽度,返回每列占用高度
{
	E15_Id depth;
	depth.id = id->id;
	return dispatch->SendFirst( 0, &depth, DiaDrawMsg_SetDepthHeader, 0, vt, 0);
}

void DrawDiaModuleHelper::SetOffset(const E15_Id * depth,int offset) //设置滚动条偏移(左右)
{
	dispatch->PushFirst( 0, depth, DiaDrawMsg_SetDepthOffset, offset, 0, 0);
}

void DrawDiaModuleHelper::AddGroup(const E15_Id * id,const char * group_name ) //行情数据显示作为组管理，每个组管理一个合约/产品列表
{
	E15_String * gn = new E15_String ;
	gn->Strcpy(group_name);
	dispatch->Push( 0, id, DiaDrawMsg_DepthGroup, 1, gn, 1);
}

void DrawDiaModuleHelper::RemoveGroup(const E15_Id * id,const char * group_name)
{
	E15_String * gn = new E15_String ;
	gn->Strcpy(group_name);
	dispatch->Push( 0, id, DiaDrawMsg_DepthGroup, 0, gn, 1);
}

void DrawDiaModuleHelper::SelectGroup(const E15_Id * id,const char * group_name ) //切换当前组
{
	E15_String * gn = new E15_String ;
	gn->Strcpy(group_name);
	dispatch->Push( 0, id, DiaDrawMsg_DepthGroup, 2, gn, 1);
}

void DrawDiaModuleHelper::AddIns(const E15_Id * id,const char * group_name,const char * ins_id) //product =0 作为独立合约设置，=1，作为product的子项加入
{
	E15_StringArray * sa = new E15_StringArray ;
	sa->Add(group_name);
	sa->Add(ins_id);

	dispatch->Push( 0, id, DiaDrawMsg_DepthInsAdd, 0, sa, 1);
}

void DrawDiaModuleHelper::RemoveIns(const E15_Id * id,const char * group_name,const char * ins_id )
{
	E15_StringArray * sa = new E15_StringArray ;
	sa->Add(group_name);
	sa->Add(ins_id);

	dispatch->Push( 0, id, DiaDrawMsg_DepthInsRemove, 0, sa, 1);
}



void DrawDiaModuleHelper::AddProduct(const E15_Id * id,const char * group_name,const char * pid)
{
	E15_StringArray * sa = new E15_StringArray ;
	sa->Add(group_name);
	sa->Add(pid);

	dispatch->Push( 0, id, DiaDrawMsg_DepthInsAdd, 1, sa, 1);
}

void DrawDiaModuleHelper::AddProductAll(const E15_Id * id,const char * group_name)	//所有合约
{
	E15_String * s = new E15_String ;
	s->Strcpy(group_name);

	dispatch->Push( 0, id, DiaDrawMsg_DepthInsAdd, 2, s, 1);
}

void DrawDiaModuleHelper::AddProductByExchange(const E15_Id * id,const char * group_name,const char * exchange_id) //当exchange_id为0，表示所有
{
	E15_StringArray * sa = new E15_StringArray ;
	sa->Add(group_name);
	sa->Add(exchange_id);

	dispatch->Push( 0, id, DiaDrawMsg_DepthInsAdd, 3, sa, 1);
}

void DrawDiaModuleHelper::AddArbitrage(const E15_Id * id,const char * group_name)
{
	E15_String * s = new E15_String ;
	s->Strcpy(group_name);

	dispatch->Push( 0, id, DiaDrawMsg_DepthInsAdd, 4, s, 1);
}

void DrawDiaModuleHelper::RemoveProduct(const E15_Id * id,const char * group_name,const char * product) //删除产品节点
{
	E15_StringArray * sa = new E15_StringArray ;
	sa->Add(group_name);
	sa->Add(product);

	dispatch->Push( 0, id, DiaDrawMsg_DepthInsRemove, 1, sa, 1);
}

void DrawDiaModuleHelper::RemoveAll(const E15_Id * id,const char * group_name)
{
	E15_String * s = new E15_String;
	s->Strcpy( group_name );
	dispatch->Push( 0, id, DiaDrawMsg_DepthInsRemove, 2, s, 1);
}



void DrawDiaModuleHelper::SetItemStatus(const E15_Id * depth,int index,int sub_index,int selected)//0,折叠，1展开，主，2，展开，子
{
	E15_Id offset;
	offset.h = index;
	offset.l = sub_index;

	dispatch->PushFirst( &offset, depth, DiaDrawMsg_SetDepthStatus, selected, 0, 0);
}

void DrawDiaModuleHelper::SetFirstItem(const E15_Id * depth,int index,int sub_index )
{
	E15_Id offset;
	offset.h = index;
	offset.l = sub_index;
	dispatch->PushFirst( &offset, depth, DiaDrawMsg_SetDepthInsPos, 0, 0, 0);
}


void DrawDiaModuleHelper::SetIns(const E15_Id * view_id, const char  * ins)
{
	E15_String * s = new E15_String ;
	s->Strcpy(ins);
	dispatch->PushFirst(0, view_id, DiaDrawMsg_BindIns, 0, s, 1);
}

void DrawDiaModuleHelper::SetData(const E15_Id * view_id,DiaType * type)  	//设置当前使用的数据类型(当前只能使用一个数据）
{
	dispatch->Push(0, view_id, DiaDrawMsg_BindData, 0, (E15_Object *)type, 0);
}


void DrawDiaModuleHelper::SetData(const E15_Id * id, E15_Id * data_id)
{
	dispatch->PushFirst(data_id, id, DiaDrawMsg_BindControl, 0, 0, 0);
}


void DrawDiaModuleHelper::SetImageType(const E15_Id * id,long type)
{
	dispatch->Push(0, id, DiaDrawMsg_SetImageType, type, 0, 0);
}


void DrawDiaModuleHelper::AddDia(const E15_Id * id,DiaType * type,int replace ) //当前绘制的图表类型
{
	if( replace )
		dispatch->Push(0, id, DiaDrawMsg_DiaType, 2, (E15_Object *)type, 0);
	else
		dispatch->Push(0, id, DiaDrawMsg_DiaType, 1, (E15_Object *)type, 0);
}

void DrawDiaModuleHelper::RemoveDia(const E15_Id * id,DiaType * type) //当前绘制的图表类型
{
	dispatch->Push(0, id, DiaDrawMsg_DiaType, 0, (E15_Object *)type, 0);
}

void DrawDiaModuleHelper::RemoveDia(const E15_Id * id)
{
	dispatch->Push(0, id, DiaDrawMsg_DiaType, -1, 0, 0);
}


void DrawDiaModuleHelper::MouseMove(const E15_Id * id,unsigned long seq,long x,long y)
{
	DrawMsgMouseMoveEvt * evt = new DrawMsgMouseMoveEvt;
	evt->seq = seq;
	evt->x = x;
	evt->y = y;
	dispatch->PushFirst(0, id, DiaDrawMsg_MouseMove,0, evt, 1);
}

void DrawDiaModuleHelper::MousePress(const E15_Id * id,MousePressEvt_Button button,MousePressEvt_Type type,long x,long y)
{
	DrawMsgMouseClickEvt * e = new DrawMsgMouseClickEvt;
	e->x = x;
	e->y = y;
	e->button = button;
	e->type = type;
	dispatch->PushFirst(0, id, DiaDrawMsg_MouseClick,0, e, 1);
}

void DrawDiaModuleHelper::FontAdjust( const E15_Id * id,int zoom )
{
	dispatch->Push(0, id, DiaDrawMsg_FontAdjust, zoom, 0, 0);
}

void DrawDiaModuleHelper::Zoom(const E15_Id * id,int zoom)		//视图缩放
{
	dispatch->Push(0, id, DiaDrawMsg_Zoom, zoom, 0, 0);
}

void DrawDiaModuleHelper::PageUp(const E15_Id * id,int cnt)		//向前翻页，默认cnt=0，表示自动计算翻页移动的数据数量
{
	dispatch->Push(0, id, DiaDrawMsg_PageUp, cnt, 0, 0);
}

void DrawDiaModuleHelper::PageDown(const E15_Id * id,int cnt) 			//向后翻页，默认cnt=0，表示自动计算翻页移动的数据数量
{
	dispatch->Push(0, id, DiaDrawMsg_PageDown, cnt, 0, 0);
}

void DrawDiaModuleHelper::Left(const E15_Id * id,int ctrl)		//向前翻页，默认cnt=0，表示自动计算翻页移动的数据数量
{
	dispatch->Push(0, id, DiaDrawMsg_Left, ctrl, 0, 0);
}

void DrawDiaModuleHelper::Right(const E15_Id * id,int ctrl) 			//向后翻页，默认cnt=0，表示自动计算翻页移动的数据数量
{
	dispatch->Push(0, id, DiaDrawMsg_Right, ctrl, 0, 0);
}

void DrawDiaModuleHelper::Up(const E15_Id * id)
{
	dispatch->Push(0, id, DiaDrawMsg_Up, 0, 0, 0);
}

void DrawDiaModuleHelper::Down(const E15_Id * id)
{
	dispatch->Push(0, id, DiaDrawMsg_Down, 0, 0, 0);
}

void DrawDiaModuleHelper::Refresh(const E15_Id * id)
{
	dispatch->Push(0, id, DiaDrawMsg_Refresh, 0, 0, 0);
}

void DrawDiaModuleHelper::Home(const E15_Id * id)  		//移动到第一个item
{
	dispatch->Push(0, id, DiaDrawMsg_Home, 0, 0, 0);
}

void DrawDiaModuleHelper::End(const E15_Id * id) 		//移动到最新的item
{
	dispatch->Push(0, id, DiaDrawMsg_End, 0, 0, 0);
}

E15_dia_draw_API DrawDiaModule * CreateDrawDiaModule()
{
	return new DrawDiaModuleHelper;
}
