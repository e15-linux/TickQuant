
#include "E15_debug.h"
#include "E15_string_array.h"
#include "E15_system.h"
#include "E15_ini.h"
#include "E15_value.h"

#include "HttpQuoteSpi.h"
#include "HttpQuoteData.h"

#include "E15_script_glue.h"
#include "E15_service.h"

#include "E15_c_app.h"
#include "E15_c_value.h"

extern E15_script_glue_api * g_script_api;
E15_script_share quote_script;

HttpQuoteSpi::HttpQuoteSpi(E15_Dispatch * dp_ptr,E15_QuoteCallback * cb_ptr)
{
    ok_1001 = 0;
    login_delay = 0;
    dp = dp_ptr;
    cb = cb_ptr;
    lua = 0;
    if( g_script_api )
    {
        E15_script_share * share = (E15_script_share*)E15_app->Find("script_share");
        if( share )
        {
            quote_script.service = share->service;
            quote_script.sock = share->sock;
            quote_script.dp = (struct E15_dispatch_  **)dp_ptr->cObj;
            g_script_api->base->Init(&quote_script);

        }
        lua = g_script_api->base->Create("./lua/ffi/");
    }
    m_symbols = new E15_Tree;
    init_info = 0;
    depth_array = new E15_Queue(0,0);
}

HttpQuoteSpi::~HttpQuoteSpi()
{
    if( lua )
        g_script_api->base->Delete(lua);
    delete m_symbols;
    delete depth_array;
}

class ContractInfo : public E15_TreeItem
{
public:
    ContractInfo()
    {
        ins = 0;
        memset(&depth,0,sizeof(depth));
    }
    virtual ~ContractInfo()
    {
        delete ins;
    }
    E15_QIF_InstrumentInfo *ins;
    MarketDepthData2 depth;
};


const char * get_stock_number_id(E15_String * s,const char * id)
{
    const char * ptr = id;
    while( *ptr )
    {
        if( *ptr >= '0' && *ptr <= '9')
            break;
        ptr++;
    }
    s->Reset();
    while ( *ptr )
    {
        if( *ptr < '0' )
            break;
        if( *ptr > '9' )
            break;
        s->Addch(*ptr);
        ptr++;
    }
    return s->c_str();
}


class InstrumentInfoObj : public E15_QIF_InstrumentInfo
{
public:
	InstrumentInfoObj()
	{
		memset(&info,0,sizeof(info) );
		memset(&base,0,sizeof(base) );
		memset(&pro,0,sizeof(pro) );
        memset(&margin,0,sizeof(margin));
        memset(&charge,0,sizeof(charge));
        rate.margin = &margin;
        rate.charge = &charge;

        base.rate = &rate;
		info.base = &base;
		info.product = &pro;

		pro.exchange = e.c_str();
		base.id = i.c_str() ;
		base.name = n.c_str();
		pro.id = p.c_str();
        base.UnderlyingInstrID = base.id;
	}
	virtual ~InstrumentInfoObj() {};
public:
	virtual void Init(const char * exchange,const char * product,const char * id,const char * name,const char * UnderlyingInstrID)
	{
		e.Strcpy(exchange);
		p.Strcpy(product);
		id_sdk.Strcpy(id);
		n.Strcpy(name);

        id_str = get_stock_number_id(&i,id);

		pro.exchange = e.c_str();
		
		pro.name = n.c_str();
		pro.id = p.c_str();
		base.name = pro.name;
        base.UnderlyingInstrID = base.id;
        id_app.Sprintf("%s %s",exchange,id_str);
        base.id = id_app.c_str() ;
	}

	virtual InstrumentBaseInfo * InstrumentInfo()
	{
		return &base;
	}
	virtual ProductBaseInfo * ProductInfo()
	{
		return &pro;
	}

private:
	E15_String e;
	E15_String p;
	E15_String i;
	E15_String n;
	E15_String pn;
    const char * id_str; //dll 内部统一成与交易所无关的纯数字ID
    
	InstrumentBaseInfo base;
	ProductBaseInfo 	pro;

    E15_QIF_RateParams rate;
    E15_QIF_Margin     margin;
    E15_QIF_Charge     charge;

public:
    E15_String id_app; //平台统一内部ID （交易所简拼 数字ID）    
    E15_String id_sdk; //柜台ID
};

E15_TreeItem * Create_ContractInfo()
{
    return new ContractInfo;
}

void HttpQuoteSpi::ReqUserLogin()
{
    if( !init_info )
        return;

    E15_script_msg * msg = g_script_api->msg->CreateMsg();
    msg->msg_type = 0;
    msg->msg_ext = 2;
    //msg->
    E15_value * v = E15_object_Create(E15_value);
    (*v)->SetSS(v,"user",init_info->user);
    (*v)->SetSS(v,"pwd",init_info->pwd);

    g_script_api->msg->SetValue(msg,&v);

    E15_SystemApi::GetDayTime(&msg->cmdcxx->receiver.h,&msg->cmdcxx->receiver.l);
    g_script_api->msg->PushMsg(lua,&msg);
}

struct depth_item_callback
{
    int index ;
    const char * id;
    ContractInfo * info;
    E15_QuoteCallback * cb;
    E15_QIF_InstrumentInfo *ins;
    E15_Queue * depth_array;
    E15_Tree * symbols;
    unsigned int nDay;
    unsigned int nTime;
    E15_String s;
};

int on_http_depth_item(E15_key * k,E15_value *v,depth_item_callback * p)
{
    const char * id = (*k)->GetS(k);
    
    p->id = get_stock_number_id(&p->s,id);//使用纯数字，避免格式问题
    p->info = (ContractInfo*)p->symbols->GetItem(0,p->id,Create_ContractInfo);

    if( !p->info->ins )
    {
        const char * name = (*v)->BytesS(v,"name",0);
        if( !name )
            name = id;
        const char * exchange = (*v)->BytesS(v,"ex",0);
        if( !exchange )
            exchange = "SH";
        p->info->ins = new InstrumentInfoObj;
        p->info->ins->Init(exchange, id, id, name,id);
        p->info->ins->ProductInfo()->price_tick = 100;
        p->info->ins->ProductInfo()->sdk_exchange_id = 1000;
        p->info->ins->ProductInfo()->type = 10;
        p->info->ins->ProductInfo()->Multiple = 100;
        p->info->ins->ProductInfo()->magnification = 10000;
        p->info->ins->InstrumentInfo()->OpenDate = 0;//20000501;
        p->info->ins->InstrumentInfo()->ExpireDate = -1;//30000501;
        p->info->ins->InstrumentInfo()->StartDelivDate = -1;//30000501;
    }

    E15_value * v_depth = (*v)->ValueS(v,"depth");
    if( !v_depth )
        return 0;

    MarketDepthData2 * depth = (MarketDepthData2 *)(*v_depth)->GetBytes(v_depth,0);

    p->ins = p->info->ins;
    p->info->depth.base.nActionDay = p->nDay;
    p->info->depth.base.nTradeDay = p->nDay;
    p->info->depth.base.nTime = p->nTime;

    int change = 1;
    do
    {
        if( p->info->depth.base.nPrice != depth->base.nPrice )
            break;
        if( p->info->depth.base.iVolume != depth->base.iVolume )
            break;
        if( p->info->depth.base.iTurnover != depth->base.iTurnover )
            break;
        if( p->info->depth.base.dyn.HighestPrice != depth->base.dyn.HighestPrice )
            break;
        if( p->info->depth.base.dyn.LowestPrice != depth->base.dyn.LowestPrice )
            break;
        if( p->info->depth.fix.OpenPrice != depth->fix.OpenPrice )
            break;
        if( p->info->depth.fix.PreClose != depth->fix.PreClose )
            break;
        if( p->info->depth.base.bid_ask.Ask != depth->base.bid_ask.Ask)
            break;
        if( p->info->depth.base.bid_ask.Bid != depth->base.bid_ask.Bid)
            break;
        if( p->info->depth.base.bid_ask.AskVolume != depth->base.bid_ask.AskVolume)
            break;
        if( p->info->depth.base.bid_ask.BidVolume != depth->base.bid_ask.BidVolume)
            break;
        change = 0;
    } while (0);
    
    if( !change )
        return 0;

    p->info->depth.base.nPrice = depth->base.nPrice;
    p->info->depth.base.iVolume = depth->base.iVolume;
    p->info->depth.base.iTurnover = depth->base.iTurnover;
    p->info->depth.base.dyn.HighestPrice = depth->base.dyn.HighestPrice;
    p->info->depth.base.dyn.LowestPrice = depth->base.dyn.LowestPrice;
    p->info->depth.fix.OpenPrice = depth->fix.OpenPrice;
    p->info->depth.fix.PreClose = depth->fix.PreClose;
    p->info->depth.fix.PreSettlementPrice = p->info->depth.fix.PreClose;
    p->info->depth.base.bid_ask.Ask = depth->base.bid_ask.Ask;
    p->info->depth.base.bid_ask.Bid = depth->base.bid_ask.Bid;
    p->info->depth.base.bid_ask.AskVolume != depth->base.bid_ask.AskVolume;
    p->info->depth.base.bid_ask.BidVolume != depth->base.bid_ask.BidVolume;
    
    E15_QIF_DepthDataRef * ref = new E15_QIF_DepthDataRef;
    id = ((InstrumentInfoObj*)p->info->ins)->id_app.c_str();
    ref->depth = p->cb->CreateDepthData(id);
    *ref->depth->depth = p->info->depth;
    p->depth_array->PutTail(ref);
    p->index++;

    return 0;
}

int HttpQuoteSpi::OnDepthData(E15_value * v,long offset)
{
    depth_item_callback cbdata;
    cbdata.index = 0;
    cbdata.id = 0;
    cbdata.info = 0;
    cbdata.ins = 0;
    cbdata.depth_array = depth_array;
    cbdata.symbols = m_symbols;
    cbdata.cb = cb;
    cbdata.nDay = m_day;
    cbdata.nTime = m_time;

    (*v)->each(v,(int (*)(E15_key *,E15_value *,void *))on_http_depth_item,&cbdata );

    if( cbdata.index > 0 )
    {
        cb->OnDepthData(depth_array);
        depth_array = new E15_Queue(0,0);
    }

    return 1;
}

int is_quote_time(unsigned int t)
{
    if( t <  92945000 )
        return 0;
    if( t < 113015000 )
        return 1;
    if( t < 125945000 )
        return 0;
    if( t < 150015000 )
        return 1;
    return 0;
}

typedef struct ins_callback_cb
{
    E15_InstrumentCallback * icb;
    E15_QuoteCallback * qcb;
    E15_Queue * depth_array;
}ins_callback_cb;

int return_instrument_list(ContractInfo * info,ins_callback_cb * cb,int isLast)
{
    E15_QIF_InstrumentInfo * ins = cb->icb->CreateInfo();
    const char * id = ((InstrumentInfoObj*)info->ins)->id_app.c_str();

    ins->Init(info->ins->ProductInfo()->exchange, id, id, info->ins->info.product->name,id);
    ins->ProductInfo()->price_tick = 100;
    ins->ProductInfo()->sdk_exchange_id = 1000;
    ins->ProductInfo()->exchange_id = Stock_CN_Stock;
    ins->ProductInfo()->type = E15_InstrumentType_Stock_A;
    ins->ProductInfo()->Multiple = 100;
    ins->ProductInfo()->magnification = 10000;
    ins->InstrumentInfo()->OpenDate = 0;//20000501;
    ins->InstrumentInfo()->ExpireDate = -1;//30000501;
    ins->InstrumentInfo()->StartDelivDate = -1;//30000501;

    cb->icb->OnInstrument(ins);

    E15_QIF_DepthData*depth = cb->qcb->CreateDepthData(id);
    *depth->depth = info->depth;

    E15_QIF_DepthDataRef * ref = new E15_QIF_DepthDataRef;
    ref->depth = depth;
    cb->depth_array->PutTail(ref);

    return 0;
}

struct subscribe_ins_cbdata
{
    E15_string * s;
    int cnt;
};

int rebuild_subscribe_ins(E15_TreeItem * ti,subscribe_ins_cbdata * p,int isLast)
{
    InstrumentInfoObj * ins = (InstrumentInfoObj *)((ContractInfo*)ti->user_obj)->ins;
    const char * id = ins->id_sdk.c_str();
    (*p->s)->Sprintf_append(p->s,"%s,",id);
    p->cnt ++;
    return 0;
}

void HttpQuoteSpi::do_update_subscribe()
{
        //更新订阅列表
    subscribe_ins_cbdata cb;
    E15_string * subscribe_ins = E15_object_Create(E15_string);
    cb.s = subscribe_ins;
    cb.cnt = 0;
    m_symbols->Each(1,(int (*)(E15_TreeItem *,void *,int ))rebuild_subscribe_ins,&cb);

    E15_Debug::Printf(0,"do_update_subscribe cnt = %d\n",cb.cnt);
    (*subscribe_ins)->truncate_tail(subscribe_ins,1);//去除多余的逗号

    E15_script_msg * msg = g_script_api->msg->CreateMsg();
    msg->msg_type = 0;
    msg->msg_ext = 5;
    g_script_api->msg->SetData(msg,&subscribe_ins,0);
    g_script_api->msg->PushMsg(lua,&msg);
}

long HttpQuoteSpi::OnMessage(E15_Msg * msg)
{
    if( msg->type == E15_Msg_Type_Timer)
    {
        //定时调用lua脚本获取行情信息。
        unsigned int day = 0;
        unsigned int t = 0;
        E15_SystemApi::GetDayTime(&day,&t);

        if( E15_SystemApi::GetDayWeek(day) > 5 )
            return 0;

        if( m_day != day )
        {
            E15_script_msg * msg = g_script_api->msg->CreateMsg();
            msg->msg_type = 0;
            msg->msg_ext = 3;
            msg->cmdcxx->receiver.h = day;
            msg->cmdcxx->receiver.l = 0;
            g_script_api->msg->PostMsg(lua,&msg);

            m_day = day; //日期切换，对于某些接口，需要处理
        }

        if( !is_quote_time(t) )
            return 0;

        E15_script_msg * msg = g_script_api->msg->CreateMsg();
        msg->msg_type = 0;
        msg->msg_ext = 0;
        msg->cmdcxx->receiver.h = day;
        msg->cmdcxx->receiver.l = 0;
        g_script_api->msg->PostMsg(lua,&msg);
        return 0;
    }

    switch( msg->msg)
    {
    case 0: //初始化
        init_info = (HttpQuoteInitInfo * )msg->ptr;
        g_script_api->base->Run(lua,init_info->lua_file,(E15_script_runtime_data*)0,(struct E15_dispatch_**)dp->cObj);
        {
            E15_script_msg * msg = g_script_api->msg->CreateMsg();
            msg->msg_type = 0;
            msg->msg_ext = 1;
            E15_SystemApi::GetDayTime(&msg->cmdcxx->receiver.h,&msg->cmdcxx->receiver.l);
            g_script_api->msg->PushMsg(lua,&msg);
        }
        break;
    case 1: //QueryInstrument
        {
            E15_Debug::Printf(0,"QueryInstrument\n",msg->submsg);
            ins_callback_cb cp;
            cp.icb = (E15_InstrumentCallback*)msg->ptr;
            cp.qcb = cb;
            cp.depth_array = depth_array;
            m_symbols->Each( 0,(int (*)(E15_TreeItem *,void *,int ))return_instrument_list,&cp);

            cb->OnDepthData(depth_array);
            depth_array = new E15_Queue(0,0);            

            cp.icb->OnInstrumentFinish(m_day);

            return 1;
        }
        break;
    case 2: //login
        E15_Debug::Printf(0,"2 ok_1001 = %d\n",ok_1001);
        if( ok_1001 )
            ReqUserLogin();
        else
            login_delay = 1;
        break;
    case 3: //订阅
    {
        int i;
        E15_TreeItem * ti;
        E15_TreeItem * ti_ins;
        int change_flag = 0;
        const char ** ins_list = (const char **)msg->ptr;
        E15_String s;
        const char * id;
        for( i=0; i< msg->submsg; i++ )
        {
            if( !ins_list[i])
                continue;
            id = get_stock_number_id(&s,ins_list[i]);
            ti_ins = m_symbols->PeekItem(0,id);
            if( !ti_ins )
                continue;
            ti = m_symbols->GetItem(1,id);
            if( ti->user_obj )
                continue; //已经订阅
            ti->user_obj = ti_ins;
            change_flag = 1;
        }
        if( !change_flag )
            break;
        //订阅关系改变
        do_update_subscribe();
    }
        break;
    case 4://取消订阅
    {
        int i;
        E15_TreeItem * ti;
        int len;
        int change_flag = 0;
        E15_String s;
        const char * id;
        const char ** ins_list = (const char **)msg->ptr;
        for( i=0; i< msg->submsg; i++ )
        {
            if( !ins_list[i])
                continue;
            id = get_stock_number_id(&s,ins_list[i]);
            len = strlen(id);
            ti = m_symbols->RemoveNode(1,id,len);
            if( !ti )
                continue;
            change_flag = 1;
            delete ti;
        }
        if( !change_flag )
            break;
        //更新订阅列表
        do_update_subscribe();
    }
        break;
    case 10000: //获取到的行情数据
        E15_SystemApi::GetDayTime(&m_day,&m_time);
        if( ins_day == 0 )
        {
            cb->OnConnected();
            ins_day = m_day;
        }
        OnDepthData((E15_value *)msg->ptr,msg->submsg);
        break;
    case 10001: //初始化
    {
        ok_1001 = 1;
        //查询合约
        E15_SystemApi::GetDayTime(&m_day,&m_time);
        E15_script_msg * msg = g_script_api->msg->CreateMsg();
        msg->msg_type = 0;
        msg->msg_ext = 4;
        msg->cmdcxx->receiver.h = m_day;
        msg->cmdcxx->receiver.l = 0;
        g_script_api->msg->PushMsg(lua,&msg);
        if( ins_day != 0 )
            cb->OnConnected();

        if( init_info )
            init_info->init_evt.Set();
        if(login_delay)
            ReqUserLogin();
    }
        break;
    case 10002: //登录响应
    {
        E15_SystemApi::GetDayTime(&m_day,&m_time);
        E15_Debug::Printf(0,"1002 %ld %ld \n",m_day,m_time);
        cb->OnLogin(m_day,m_time);
    }
        break;
    case 10003:
        E15_SystemApi::GetDayTime(&m_day,&m_time);
        if( ins_day == 0 )
        {
            cb->OnConnected();
            ins_day = m_day;
        }
        OnDepthData((E15_value *)msg->ptr,msg->submsg);
        break;
    default:
        break;
    }
    return 0;
}