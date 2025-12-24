#include "E15_debug.h"
#include "draw_handler.h"
#include "draw_msg.h"

#include "draw_obj.h"
#include "draw_dia.h"
#include "dia_draw.h"
#include "data_mgr.h"
#include "dia_data.h"
#include "draw_config.h"

#include "draw_depth.h"

#include "zip_store_api.h"

#define MAX_ZOOM 10  //最大放大缩小倍数2^MAX_ZOOM
#define SPACEING (2)

E15_Object * do_draw_obj_create(void * p)
{
	DiaDrawObjContainer * image = new DiaDrawObjContainer;
	image->SetType( *(int *)p);
	return image;
}

DrawHandler::DrawHandler()
{
	dominant_update.uuid = 0;
	depth_update.uuid = 0;
	m_share.show_trade_price = 1;
	m_share.callback = 0;
	m_share.config_list = new E15_Queue(0,0);
	show_objs = new E15_Queue(0,0);
	m_cache = Create_E15_InstrumentCache();
	m_draw_objs = new E15_Pool( do_draw_obj_create);
}

DrawHandler::~DrawHandler()
{
	delete m_draw_objs; //ref在show_objs中，所以要先删除，自动脱队列，然后删除show_objs;
	delete show_objs;

	delete m_cache;
	delete m_share.config_list;

}

void DrawHandler::Init(DrawDiaCallback * cb,const char * fn)
{
	m_share.font_face = 0;
	m_share.callback = cb;
	m_share.draw_helper_list = new E15_Queue(0,0);

	m_share.item_width = 9; //界面元素占用屏幕像素的宽度(原始)
	m_share.item_space = 4; //界面元素间距离

	m_font.LoadFont("../ini/font/");
	E15_Ini ini;
	ini.Read(fn);
	do
	{
		ini.SetSection("font");
		const char * font = ini.ReadString("file", 0);
		if( !font )
			break;
		m_share.font_face = m_font.LoadFont(font);
		if( !m_share.font_face )
		{
			E15_Debug::Printf(0,"加载字体文件%s失败\n",font);
			break;
		}
	}while(0);

	do
	{
		if( !ini.SetSection("item_info") )
			break;
		ini.Read("width", m_share.item_width); //界面元素占用屏幕像素的宽度(原始)
		ini.Read("space", m_share.item_space); //界面元素间距离
	}while(0);

	ini.SetSection("trade");
	ini.Read("show_price",m_share.show_trade_price);
	
	InitFonts(&ini,&m_share.font);
	InitColor(&ini,&m_share);
	InitDefaultDrawConfig(&ini,m_share.config_list,&m_share.hash_map,1);
	InitDrawConfig(m_share.config_list,&m_share.hash_map,1);

	DiaDraw_Helper * dh = 0;
	dh = new DiaDraw_Helper;
	dh->draw_callback = draw_callback_Tick;
	m_share.draw_helper_list->PutTail(dh);
	m_share.hash_map.GetItem(0,"tick")->user_obj = dh;

	dh = new DiaDraw_Helper;
	dh->draw_callback = draw_callback_kline;
//	dh->draw_focus = kline_draw_focus_info;

	m_share.draw_helper_list->PutTail(dh);
	m_share.hash_map.GetItem(0,"kline")->user_obj = dh;
	m_share.hash_map.GetItem(0,"brick2")->user_obj = dh;
	m_share.hash_map.GetItem(0,"brickP")->user_obj = dh;
	m_share.hash_map.GetItem(0,"shuttle")->user_obj = dh;
	m_share.hash_map.GetItem(0,"staff")->user_obj = dh;
}

void * Find_Draw_Helper(DrawShareData * share);

long DrawHandler::OnMessage(E15_Msg * msg)
{
	switch(msg->msg)
	{
    case DiaDrawMsg_ResetData:      //旧数据清除（用于重新显示）
		do_ResetData(msg);
		break;
    case DiaDrawMsg_InsMap:         //合约映射
		do_InsMap(msg);
		break;
    case DiaDrawMsg_Depth:          //行情驱动，用于绘制行情列表
		do_Depth(msg);
		break;
    case DiaDrawMsg_DepthZip:          //行情驱动，用于绘制行情列表
		do_DepthZip(msg);
		break;
    case DiaDrawMsg_DepthMinCache:          //行情驱动，用于绘制行情列表
		do_DepthMinCache(msg);
		break;
	case DiaDrawMsg_TradePoint:
		do_TradePoint(msg);
		break;
    case DiaDrawMsg_Dia:
    	do_Dia(msg);
    	break;
	case DiaDrawMsg_MarkInfo:
		do_MarkInfo(msg);
		break;
    case DiaDrawMsg_HistoryLoad:
    	do_HistoryLoad(msg);
    	break;
    case DiaDrawMsg_TimerRefresh: //定时刷新
		do_ReFresh();
		break;
    case DiaDrawMsg_ShowHide:       //显示or隐藏
		do_ShowHide(msg);
		break;
    case DiaDrawMsg_ReSize:      //更改绘图大小
    	do_ReSize(msg);
		break;
    case DiaDrawMsg_CreateDepth:
    	return do_CreateDepth(msg);
    	break;//
    case DiaDrawMsg_ImageCreate:    //创建绘制器
		do_ImageCreate(msg);
		break;

    case DiaDrawMsg_SetDepthHeader:
    	return do_SetDepthHeader(msg);
    	break;//
    case DiaDrawMsg_SetDepthOffset:
    	do_SetDepthOffset(msg);
    	break;//

    case DiaDrawMsg_DepthGroup:
    	do_DepthGroupOp(msg);
    	break;

    case DiaDrawMsg_DepthInsAdd:
    	do_DepthInsAdd(msg);
    	break;//
    case DiaDrawMsg_DepthInsRemove:
    	do_DepthInsRemove(msg);
    	break;//
    case DiaDrawMsg_SetDepthInsPos:
    	break;
    case DiaDrawMsg_SetDepthStatus:
    	do_SetDepthStatus(msg);
		break;

    case DiaDrawMsg_CreateDataControl:     //创建视图
    	do_CreateData(msg);
		break;
    case DiaDrawMsg_BindIns:         //关联合约
		do_BindIns(msg);
		break;
    case DiaDrawMsg_BindData:       //设置数据类型
		do_BindData(msg);
		break;

    case DiaDrawMsg_ImageDel:       //删除绘制器
		do_ImageDel(msg);
		break;

    case DiaDrawMsg_ImageReady:     //把用完的绘图还给系统
		do_SetImage(msg);
		break;
    case DiaDrawMsg_SetImageType:   //设置类型
		do_SetImageType(msg);
    	break;
    case DiaDrawMsg_BindControl:       //关联视图数据
		do_BindControl(msg);
		break;
    case DiaDrawMsg_DiaType:    	//关联图表指标类型
		do_DiaType(msg);
		break;
    case DiaDrawMsg_MouseMove:      //鼠标移动
		do_MouseMove(msg);
		break;
    case DiaDrawMsg_MouseClick:
    	do_MouseClick(msg);
    	break;
    case DiaDrawMsg_FontAdjust:
    	do_FontAdjust(msg);
    	break;
    case DiaDrawMsg_Zoom:           //缩放
		do_Zoom(msg);
		break;
    case DiaDrawMsg_PageUp:         //翻页
    	do_PageUp(msg);
    	break;
    case DiaDrawMsg_PageDown:
		do_PageDown(msg);
		break;
    case DiaDrawMsg_Left:                //光标焦点移动
    	do_Left(msg);
    	break;
    case DiaDrawMsg_Right:
    	do_Right(msg);
    	break;
    case DiaDrawMsg_Up:                //光标焦点移动
    	do_Up(msg);
    	break;
    case DiaDrawMsg_Down:
    	do_Down(msg);
    	break;
	case DiaDrawMsg_Refresh:
		do_Refresh(msg);
		break;
	case DiaDrawMsg_Home:
		do_Home(msg);
		break;
	case DiaDrawMsg_End:
		do_End(msg);
		break;				
    default:
    	break;
	}

	return 0;
}

void dominant_onchange(E15_QIF_Product *pro,E15_ProductDominant * old,void *p)
{
	const char * id_old = "";
	const char * id_new = "";
	if( old->dominant )
		id_old = old->dominant->nick_id;
	if( pro->dominant.dominant )
		id_new = pro->dominant.dominant->nick_id;

	E15_Debug::Printf(0, "%s 主力合约更新 %s --> %s\n",pro->id,id_old,id_new);
	//这里去更新主力合约
	((E15_Pool*)p)->each((int (*)(E15_Object *,void *))image_on_dominant, pro);//param);
}

DiaDrawRef * do_check_draw_disable(DiaDrawObjContainer * c)
{
	if( c->obj_type != 2 )
		return 0;
	if( !c->dia->data )
		return c->ref;
	//return 0;
	if( !c->dia->data->data )
		return c->ref;
	return 0;
}
//定时器刷新绘制
void DrawHandler::do_ReFresh()
{
	int dominant_flag = 0;

	do
	{
		if( dominant_update.uuid == depth_update.uuid )
			break;
		if( depth_update.day > dominant_update.day )
		{
			update_dominat_timer++;
			if( update_dominat_timer < 500 )
				break;//4秒后计算主力
			dominant_flag = 1;
			break;
		}
		if( depth_update.time < 150000000 )
			break;
		if( depth_update.time > 210000000 )
			break;
		update_dominat_timer++;
		if( update_dominat_timer < 30000 )
			break;//确保15:20:00后计算主力
		//可以计算主力了
		dominant_flag = 1;
	}while(0);

	if( dominant_flag )
	{
		update_dominat_timer = 0;
		dominant_update.uuid = depth_update.uuid;
		//开始更新主力
		m_cache->UpdateDominant(dominant_onchange, m_draw_objs); //主力更新后，对应depth绘制的需要调整。
	}
	show_objs->each((int (*)(E15_Object *,void *))do_draw_image, &m_share);//param);
}

void DrawHandler::do_InsMap(E15_Msg * msg)
{
	//这里来处理主力合约计算
	DrawMsgMapIns * evt = (DrawMsgMapIns *)msg->o;
	evt->ret = m_cache->CheckInstrument(evt->src->info->base, evt->src->info->product);
	if( !evt->ret->user_obj )
	{
		InstrumentUserInfo * info = new InstrumentUserInfo;
		evt->ret->SetData(info, E15_CxxObject_Delete);
	}
}

void DrawHandler::do_ResetData(E15_Msg * msg)
{
	E15_QIF_Instrument * ins = m_cache->PeekInstrument(msg->s->c_str());// (E15_QIF_Instrument *)msg->o;
	if( !ins )
		return;
	if( !ins->user_obj )
		return ;
	ins->user_obj->dia_data->Reset();
}

void DrawHandler::do_Depth(E15_Msg * msg)
{
	DrawMsgTickEvt * evt = (DrawMsgTickEvt*)msg->o;
	evt->ins->SetDepth( (MarketDepthData2 *)evt->tick.c_str() );

	depth_update.uuid = evt->ins->depth->base.uuid;
	evt->ins->user_obj->tick_update = 1;
	if( !evt->ins->user_obj->depth_notify )
		return ;
	int flag = 0x1;
	//evt->ins->user_obj->bind_list->each( (int (*)(E15_Object *,void *))do_update_bind_flag, &flag);

	evt->ins->user_obj->depth_notify->each( (int (*)(E15_Object *,void *))do_update_depth_flag, &flag);
}

void DrawHandler::do_DepthZip(E15_Msg * msg)
{
	DrawMsgTickEvt * evt = (DrawMsgTickEvt*)msg->o;
	//获得最后一个tick即可
	E15_String buffer;
	MarketDepthFull depth;
	if( !E15_StockZipHelper::UnzipDepthLast(&m_zip,&depth,evt->zip_buf->c_str(),evt->zip_buf->Length(),&buffer) )
		return ;

	MarketDepthMinuteInfo minute;
	depth.minute = &minute;
	minute.minute = evt->ins->product->Minute(depth.base->nTime);
	evt->ins->SetDepth( &depth );

	depth_update.uuid = depth.base->uuid;
	evt->ins->user_obj->tick_update = 1;
	if( !evt->ins->user_obj->depth_notify )
		return ;
	int flag = 0x1;
	evt->ins->user_obj->depth_notify->each( (int (*)(E15_Object *,void *))do_update_depth_flag, &flag);
}

void DrawHandler::do_DepthMinCache(E15_Msg * msg)
{

}

void DrawHandler::do_TradePoint(E15_Msg * msg)
{
	DrawMsgTradeEvt * evt = (DrawMsgTradeEvt*)msg->o;
	evt->ins->user_obj->dia_data->OnTrade(evt->ins,evt->trade);
	evt->ins->user_obj->dia_update = 1;
	if( !evt->ins->user_obj->dia_notify )
		return ;
	int flag = 0x2;
	evt->ins->user_obj->dia_notify->each( (int (*)(E15_Object *,void *))do_update_dia_flag, &flag);
}

void DrawHandler::do_Dia(E15_Msg * msg)
{
	DrawMsgDiaGroupEvt * evt = (DrawMsgDiaGroupEvt*)msg->o;

	if( !evt->ins->user_obj->dia_data->OnData(evt->dia, evt->history_flag)  )
		return ;
	evt->ins->user_obj->dia_update = 1;
	if( !evt->ins->user_obj->dia_notify )
		return ;
	int flag = 0x2;
	evt->ins->user_obj->dia_notify->each( (int (*)(E15_Object *,void *))do_update_dia_flag, &flag);
}

void DrawHandler::do_MarkInfo(E15_Msg * msg)
{
	DrawMsgMarkInfoEvt * evt = (DrawMsgMarkInfoEvt*)msg->o;
	if( !evt->ins->user_obj->dia_data->OnMarkInfo(evt->ins,&evt->info, evt->json)  )
		return ;

	int flag = 0x2;
	evt->ins->user_obj->dia_notify->each( (int (*)(E15_Object *,void *))do_update_dia_flag, &flag);
}

void DrawHandler::do_HistoryLoad(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	if( image->draw->GetType() != 2 )
		return ;

	DrawMsgDiaGroupEvt * evt = (DrawMsgDiaGroupEvt*)msg->o;
	image->dia->OnHistoryDia(evt->ins,evt->dia,evt->bLast,evt->loader);
}

int DrawHandler::do_CreateDepth(E15_Msg * msg)
{
	int type = 1;
	DrawMsgCreateDepthEvt * evt = (DrawMsgCreateDepthEvt*)msg->o;
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Alloc(&type, msg->receiver);
	if( !image )
		return 0;
	image->SetType(type);
	image->depth->Init(&m_share);
	image->obj_id.id = msg->receiver->id;
	image->depth->image = evt->image;
	image->depth->image->engine->SetFont(m_share.font_face);
	if( evt->headers )
		image->depth->SetDepthHeader(&m_share, evt->headers);
	image->draw->cbdata = evt->cbdata;

	image->ReSize(&m_share,evt->image->buffer->info.w, evt->image->buffer->info.h, evt->image->buffer->info.scale);
	image->ReDraw(&m_share);

	//show_objs->PutTail(image->ref);
	return m_share.font.depth.Size;
}

void DrawHandler::do_ImageCreate(E15_Msg * msg)
{
	int type = 2;
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Alloc(&type, msg->receiver);
	if( !image )
		return ;

	DrawMsgCreateImgEvt * evt = (DrawMsgCreateImgEvt*)msg->o;
	image->SetType(type);
	image->obj_id.id = msg->receiver->id;
	image->dia->image = evt->image;
	image->dia->data = control_by_id(evt->data_id);
	image->dia->control.draw_type = msg->submsg;
	image->draw->cbdata = evt->cbdata;
	image->dia->image->engine->SetFont(m_share.font_face);

	if( image->dia->data )
	{
		image->dia->data->image_list->PutTail(image->data_ref);
		image->dia->control.bind = &image->dia->data->bind;
		image->dia->control.ddc = &image->dia->data->ddc;
		image->dia->control.data = image->dia->data->data;
	}

	image->ReDraw(&m_share);
}


void DrawHandler::do_CreateData(E15_Msg * msg)
{
	int type = 0;
	DrawMsgCreateDataControlEvt * evt = (DrawMsgCreateDataControlEvt*)msg->o;
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Alloc(&type, msg->receiver);
	if( !image )
		return ;
	image->SetType(type);
	DiaDataBindHelper * data = image->data;
	data->bind.dt = evt->dt;
	data->bind.ins = evt->ins;
	image->draw->cbdata = evt->cbdata;
	if( !data->bind.ins )
		return ;
	if( data->bind.dt )
	{
		int index = data->bind.dt->type_index - 1;
		data->data = data->bind.ins->user_obj->dia_data->GetDataGroup(index);
		data->ddc.draw = (DiaDraw_Helper*) Find_Draw_Helper(&m_share,data->bind.dt->class_name);
	}
	data->bind.ins->user_obj->dia_notify->PutTail( image->ref );
}

void DrawHandler::do_ImageDel(E15_Msg * msg)
{
	m_draw_objs->Recycle(msg->receiver);
}

void DrawHandler::do_ShowHide(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	image->view->visible = msg->submsg;
//	E15_Debug::Printf(0,"image->view(%p) visible = %d\n",image->view,msg->submsg);
	if( image->GetType() <= 0 )
		return ;
	if( !image->view->visible )
	{
		image->ref->Remove();
		return ;
	}
	if( !image->CheckDraw(&m_share))
		return ;

	show_objs->PutTail(image->ref);
}

void DrawHandler::do_ReSize(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	image->ReSize(&m_share,(int)msg->sender->h, (int)msg->sender->l, (int)msg->submsg );
	// if( image->ref->Queue())
	// 	return ;

	// if( image->CheckDraw(&m_share))
	// 	return ;

	image->ReDraw(&m_share );

}

void DrawHandler::do_SetImage(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;

	DiaImageBase * pic = (DiaImageBase*)msg->ptr;
	//检查大小是否被更改
	if( !pic )
	{
		image->draw->image = 0;
		return ;
	}

	image->draw->image = pic;
	pic->engine->SetFont(m_share.font_face);
	if( image->ref->Queue())
		return ;

	if( !pic->engine->IsBind())
		return ;

	if( image->CheckDraw(&m_share ))
		return ;

	image->draw->ForceReDraw(&m_share);
}

int DrawHandler::do_SetDepthHeader(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return 0;
	if( image->draw->GetType() != 1 )
		return 0;

	if( image->draw->image )
		do_draw_set_font(&m_share,image->draw->image->engine,m_share.font.depth.Size);
	image->depth->SetDepthHeader(&m_share,msg->v);
	return m_share.font.depth.Size;
}

void DrawHandler::do_SetDepthOffset(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	if( image->draw->GetType() != 1 )
		return ;
	if( !image->depth->group )
		return ;
	image->depth->group->offset = msg->submsg;
}

void DrawHandler::do_DepthGroupOp(E15_Msg * msg)
{
	DiaDrawDepth * depth = depth_by_id(msg->receiver);
	if( !depth )
		return ;

	switch( msg->submsg)
	{
	case 0:
		depth->DelGroup( msg->s->c_str() );
		break;
	case 1:
		depth->AddGroup( &m_share,msg->s->c_str() );
		break;
	case 2:
		depth->SelectGroup(msg->s->c_str() );
		break;
	default:
		break;
	}
}


void DrawHandler::do_DepthInsAdd(E15_Msg * msg)
{
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !c )
		return ;
	if( c->draw->GetType() != 1 )
		return ;
	DiaDrawDepth * depth = c->depth;
	if( !depth )
		return ;
	switch( msg->submsg )
	{
	case 0:
		depth->AddIns(m_cache, msg->sa->At(0)->c_str(), msg->sa->At(1)->c_str() );
		break;
	case 1:
		depth->AddProduct(m_cache, msg->sa->At(0)->c_str(), msg->sa->At(1)->c_str() );
		break;
	case 2:
		depth->AddAllProduct(m_cache, msg->s->c_str() );
		break;
	case 3:
		depth->AddExchangeProduct(m_cache, msg->sa->At(0)->c_str(), msg->sa->At(1)->c_str() );
		break;
	case 4: //自定义套利
		depth->AddArbitrage(m_cache, msg->s->c_str() );
		break;
	}
	if( ! depth->group )
		return ;
/*	if( depth->group->ins_list->Count() == 0)
		return ;*/
	if( c->ref->Queue())
		return ;

	E15_Debug::Printf(0,"add depth to show_objs \n");
	show_objs->PutTail(c->ref);
}

void DrawHandler::do_DepthInsRemove(E15_Msg * msg)
{
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !c )
		return ;
	if( c->draw->GetType() != 1 )
		return ;
	DiaDrawDepth * depth = c->depth;
	if( !depth )
		return ;

	switch( msg->submsg)
	{
	case 0:
		depth->RemoveIns(m_cache, msg->sa->At(0)->c_str(), msg->sa->At(1)->c_str());
		break;
	case 1:
		depth->RemoveProduct(m_cache, msg->sa->At(0)->c_str(), msg->sa->At(1)->c_str());
		break;
	case 2:
		depth->RemoveAll(m_cache,msg->s->c_str());
		break;
	}

	if( !c->ref->Queue())
		return ;
	do
	{
		if( !depth->group )
			break;
		if( depth->group->ins_list->Count() == 0)
			break;
		return ;
	}while(0);
	c->ref->Remove();
}


void DrawHandler::do_SetDepthStatus(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	if( image->draw->GetType() != 1 )
		return ;

	//image->depth->SetStatus(e->index,e->status,e->selected);
}

void DrawHandler::do_SetImageType(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	if( image->draw->GetType() != 2 )
		return ;

	image->dia->control.draw_type = msg->submsg;
	image->view->force = 1;
	image->dia->control.ddc->auto_scroller = 1;

	int cnt = image->dia->control.data->Count();
	image->dia->control.ddc->offset = cnt - (image->dia->control.ddc->max_items >> 1);	
}


void DrawHandler::do_BindIns(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	if( image->draw->GetType() != 0 )
		return ;
	DiaDataBindHelper * bind = image->data;
	if( msg->s->Length() < 1 )
	{
		bind->bind.ins = 0;
		return ;
	}

	E15_QIF_Instrument * ins = m_cache->PeekInstrument(msg->s->c_str() );
	if( !ins )
		return ;
	bind->bind.ins = ins;
	if( bind->bind.dt )
	{
		int index = bind->bind.dt->type_index - 1;
		bind->data = bind->bind.ins->user_obj->dia_data->GetDataGroup(index);
		bind->ddc.draw = (DiaDraw_Helper*) Find_Draw_Helper(&m_share,bind->bind.dt->class_name);
		bind->ddc.auto_scroller = 1;
		E15_Debug::Printf(0,"do_BindIns data=%p\n",bind->data);
	}
	bind->bind.ins->user_obj->dia_notify->PutTail( image->ref );

	DiaDrawRef * ref = (DiaDrawRef * )bind->image_list->Head(0);
	while(ref )
	{
		((DiaDrawObjContainer*)ref->draw)->view->force = 1;
		((DiaDrawObjContainer*)ref->draw)->dia->control.data = bind->data;

		((DiaDrawObjContainer*)ref->draw)->dia->control.ddc->auto_scroller = 1;
		((DiaDrawObjContainer*)ref->draw)->dia->data->ddc.auto_scroller = 1;		

		if( ((DiaDrawObjContainer*)ref->draw)->CheckDraw(&m_share))
			show_objs->PutTail( ((DiaDrawObjContainer*)ref->draw)->ref);
		else
		{
			ref->draw->ReDraw(&m_share );
		}
		ref = (DiaDrawRef * )ref->Next();
	}
}

void DrawHandler::do_BindData(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	if( image->draw->GetType() != 0 )
		return ;

	DiaDataBindHelper * data = image->data;
	data->bind.dt = (DiaType *)msg->o;
	if( !data->bind.ins )
		return ;
	if( data->bind.dt )
	{
		int index = data->bind.dt->type_index - 1;
		data->data = data->bind.ins->user_obj->dia_data->GetDataGroup(index);
		data->ddc.draw = (DiaDraw_Helper*) Find_Draw_Helper(&m_share,data->bind.dt->class_name);
	}
	else
	{
		data->data = 0;
		data->ddc.draw = 0;
	}
	data->ddc.auto_scroller = 1;
	if( !data->CheckDraw(&m_share))
		return ;

	DiaDrawRef * ref = (DiaDrawRef * )data->image_list->Head(0);
	while(ref )
	{
		((DiaDrawObjContainer*)ref->draw)->view->force = 1;//dia->view->force = 1;
		((DiaDrawObjContainer*)ref->draw)->dia->control.data = data->data;
		((DiaDrawObjContainer*)ref->draw)->dia->control.ddc->auto_scroller = 1;
		((DiaDrawObjContainer*)ref->draw)->dia->data->ddc.auto_scroller = 1;

		if( ((DiaDrawObjContainer*)ref->draw)->CheckDraw(&m_share))
			show_objs->PutTail( ((DiaDrawObjContainer*)ref->draw)->ref);
		ref = (DiaDrawRef * )ref->Next();
	}
}


DiaImageHelper * DrawHandler::image_by_id(const E15_Id * id)
{
	if( !id )
		return 0;
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(id);
	if( !c )
		return 0;
	if( c->draw->GetType() != 2 )
		return 0;
	return c->dia;
}

DiaDataBindHelper * DrawHandler::control_by_id(const E15_Id * id)
{
	if( !id )
		return 0;
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(id);
	if( !c )
		return 0;
	if( c->draw->GetType() != 0 )
		return 0;
	return c->data;
}

DiaDrawDepth * DrawHandler::depth_by_id(const E15_Id * id)
{
	if( !id )
		return 0;
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(id);
	if( !c )
		return 0;
	if( c->draw->GetType() != 1 )
		return 0;
	return c->depth;
}

void DrawHandler::do_BindControl(E15_Msg * msg)
{
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !c )
		return;
	if( c->draw->GetType() != 2 )
		return;
	DiaImageHelper * image = c->dia;
	if( !image )
		return ;
	DiaDataBindHelper * data = control_by_id(msg->sender);
	if( !data )
		return ;
	if( image->data == data )
		return ;
	image->control.bind = &data->bind;
	image->control.data = data->data;
	image->control.ddc = &data->ddc;
	data->ddc.auto_scroller =1;

	image->data = data;
	data->image_list->PutTail(c->data_ref);
	image->view->force = 1;

	if( image->CheckDraw(&m_share))
		show_objs->PutTail(c->ref);
	//重新绘制
	image->ReDraw(&m_share);
}


void DrawHandler::do_DiaType(E15_Msg * msg)
{
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !c )
		return ;
	if( c->GetType() == 1 )
		return ;
	E15_Intmap * hash = 0;
	if( c->GetType() == 0 )
		hash = &c->data->tag_list;
	else
		hash = c->dia->dia_list;

	if( msg->submsg < 0 )
	{
		//删除所有
		hash->RemoveAll();
		c->view->force = 1;
		return ;
	}

	DiaType * type = (DiaType * )msg->ptr;
	if( !type )
		return ;

	switch( msg->submsg )
	{
	case 0:
		hash->Remove2(type->parent_index,type->type_index);
		if( hash->Count() > 0 )
			break;
		if( c->draw->GetType() != 2 )
			break;
		c->dia->control.dt_attach = 0;
		break;
	case 1:
		//增加
		hash->SetAt2(type, type->parent_index,type->type_index);
		if( c->draw->GetType() != 2 )
			return;
		if( c->dia->control.dt_attach)
			break;
		c->dia->control.dt_attach = type;
		break;
	case 2:
		//替换
		hash->RemoveAll();
		hash->SetAt2(type, type->parent_index,type->type_index);
		if( c->draw->GetType() != 2 )
			break;
		c->dia->control.dt_attach = type;
//		c->dia->control.ddc->auto_scroller = 1;
		break;
	default:
		break;
	}

}


void DrawHandler::do_MouseMove(E15_Msg * msg)
{
	DiaImageHelper * image = image_by_id(msg->receiver);
	if( !image )
		return ;
	if( !image->control.draw_type )
		return ;
	DrawMsgMouseMoveEvt * evt = (DrawMsgMouseMoveEvt *)msg->ptr;
	if( image->mouse.is_in )
	{
		if( image->mouse.seq > evt->seq )
		{
			if( (image->mouse.seq - evt->seq ) < 0x7000000 )
				return ;
		}
	}
	else
		image->mouse.is_in = 1;
	image->mouse.seq = evt->seq;
	image->view->mouse = image->MouseMove(&m_share,evt->x,evt->y,evt->seq);


}

void DrawHandler::do_MouseClick(E15_Msg * msg)
{
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !c )
		return ;
	DrawMsgMouseClickEvt * e = (DrawMsgMouseClickEvt *)msg->ptr;
	if( !c->MouseClick(&m_share,e->x, e->y,e->button,e->type) )
		return ;
	if( c->ref->Queue())
		return ;

	//强制绘制
	c->ReDraw(&m_share);
}

void DrawHandler::do_FontAdjust(E15_Msg * msg)
{
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !c )
		return ;
	c->FontAdjust(&m_share,msg->submsg);
}

void DrawHandler::do_Zoom(E15_Msg * msg)
{
	DiaImageHelper * image = image_by_id(msg->receiver);
	if( !image )
		return ;
	image->Zoom(&m_share,msg->submsg);
}


void DrawHandler::do_PageUp(E15_Msg * msg)
{
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !c )
		return ;
	c->PageUp(&m_share,msg->submsg);
}

void DrawHandler::do_PageDown(E15_Msg * msg)
{
	DiaDrawObjContainer * c = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !c )
		return ;
	c->PageDown(&m_share,msg->submsg);
}

void DrawHandler::do_Left(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	image->Left(&m_share,msg->submsg);
}

void DrawHandler::do_Right(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	image->Right(&m_share,msg->submsg);
}

void DrawHandler::do_Up(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	image->Up(&m_share);
}

void DrawHandler::do_Down(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	image->Down(&m_share);
}

void DrawHandler::do_Home(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	image->Home(&m_share);
}

void DrawHandler::do_End(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;
	image->End(&m_share);
}


void DrawHandler::do_Refresh(E15_Msg * msg)
{
	DiaDrawObjContainer * image = (DiaDrawObjContainer *)m_draw_objs->Peek(msg->receiver);
	if( !image )
		return ;

	image->view->force = 1;
}

/*
 * cairo_font_face_t *
cairo_ft_font_face_create_for_ft_face (FT_Face face,
                                       int load_flags);
 */
