#include "E15_debug.h"
#include "E15_system.h"

#include "E15_http_embed.h"
#include "admin_server.h"

#include "stock_msg.h"

extern unsigned int g_dia_day ;
extern E15_HttpEmbed * g_http;

struct DiagramCallbackInfo
{
	InstrumentQuoteInfo * ins;
	E15_Value  * dia_finish;
	int cnt;
};

//int (*pf)(E15_Object *,void *,int isLast)
int notify_dia_2_ue(AppRef *ref,E15_Value *v,int isLast)
{
	if (ref->ue->is_web )
	{
		E15_ServiceCmd cmd;
		cmd.cmd = Stock_Msg_DiagramDataRealtime;
		cmd.receiver.id = ref->ue->id.id;
		E15_Value * t = new E15_Value;
		*t = *v;
		g_http->SelfData(&cmd,t);
		return 0;
	}
	return 0;
}

int client_handler_diagram_item(E15_Key * key,E15_Value * info,DiagramCallbackInfo * cb)
{
	unsigned int parent_index = info->BaseS("pi");
	unsigned int type_index = info->BaseS("di");

	E15_Value * v = info->ValueS("data");
	if( !v )
		return 0;

	E15_String * s = info->ValueS("data")->GetString();
	unsigned int len = s->Length();
	const char * ptr = s->c_str();

	if( parent_index == (unsigned int)0) //这个是数据
	{
		if( len < sizeof(DiaDataBase) )
			return 0;
		DiaDataBase * base = (DiaDataBase*)ptr;
		if( base->_state != 2 )
			return 0;
		cb->dia_finish->InsertAt(-1)->SetRef(info);
		cb->cnt++;
		return 0;
	}

	//目前tag一定是完成状态,且跟随主数据
	cb->dia_finish->InsertAt(-1)->SetRef(info);
	cb->cnt++;
	return 0;
}

int do_on_product(E15_QIF_Product * pro,InstrumentPrice * p);
int do_on_ins(E15_QIF_Instrument * ins,InstrumentPrice * price);

void TradeAdminServer::do_Dia_Notify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& json)
{
    E15_Id id;
    id.l = 0;
    id.h = 0x1; //给所有客户端节点广播

	switch( cmd->cmd )
	{
    case Stock_Msg_InstrumentList:
    {
		if( quote_net.id != 0 )
			break;
		if( history_net.id != 0 )
			break;

        delete m_instrument;
        m_instrument = json; //本地缓存
        json = 0;

        //转发给app;
        E15_Id id;
        id.l = 0;
        id.h = 1; //只给客户端广播
        Notify(&id,cmd,m_instrument,1);

        E15_String s;
        if( cmd->zipType != unzip_method )
        {
            unzip_method = cmd->zipType;
            m_unzip.Method(unzip_method);
        }
        m_unzip.unzip_start(&s);
        m_unzip.unzip(m_instrument->c_str(),m_instrument->Length() );
        m_unzip.unzip_end();

        m_ins_json.Import(s.c_str(),s.Length() );

        E15_InstrumentImportCallback cb;
        cb.obj = &m_price;
        cb.on_product = (int (*)(E15_QIF_Product *,void *))do_on_product;
        cb.on_ins = (int (*)(E15_QIF_Instrument *,void *))do_on_ins;
        m_price.cache->Import(&m_ins_json, &cb);
        return;
    }
        break;     
	case Stock_Msg_DiagramInfo://指标描述信息
		if( m_desc.Count() == 0 ){
            m_desc.Import(json->c_str(),json->Length());
        }

		m_diagram_info.Memcpy(json->c_str(),json->Length());
		diagram_info_zip_method = cmd->zipType;
		dia_json.Reset();
		//if( dia_json.Length() == 0 )
		{

			E15_Value v;
			E15_Value * dia = v.InsertS("dia");
			dia->Import(json->c_str(),json->Length());
			v.Dump(&dia_json);

			cmd->cmd = Stock_Msg_DiaConfig;
			cmd->status = 0;
			Notify(&id,cmd,dia_json.c_str(),dia_json.Length());			
		}
		return;
	case Stock_Msg_StrategyTestFinish:
		NofityAllApp(cmd,json->c_str(),json->Length());
		return;
	default:
		break; //纯转发
	}

	const char * data_ptr = 0;
	const char * ins_id = 0;
	int data_len = Decode_InstrumentPreData(json->c_str(),json->Length(),&ins_id,&data_ptr);

    E15_QIF_Instrument * stock = m_price.cache->PeekInstrument(ins_id );
	if( !stock )
	{
		E15_Debug::Printf(0,"002 cmd->cmd = %d ,%s\n",cmd->cmd,ins_id);
		return ;
	}
	if( !stock->user_obj )
	{
		E15_Debug::Printf(0,"001 cmd->cmd = %d ,%s\n",cmd->cmd,ins_id);
		return;
	}
	InstrumentQuoteInfo * ins = (InstrumentQuoteInfo *)stock->user_obj;

	do
	{
		//缓存已完成的图表数据
		if( Stock_Msg_DiagramGroup != cmd->cmd )
			break;

		m_unzip.Method(2);
		m_unzip_buffer.Reset();
		m_unzip.unzip_start(&m_unzip_buffer);

		m_unzip.unzip(data_ptr,data_len);
		m_unzip.unzip_end();
		//
		m_vt.Import(m_unzip_buffer.c_str(),m_unzip_buffer.Length());

		E15_Value * dia =  m_vt.ValueS("dia");
		if( !dia )
			break;
		//获取时间戳
		E15_Value * v = m_vt.ValueS("depth");
		if( !v )
			break ;
		E15_String * s = v->GetString();
		if( !s )
			break ;
		if( s->Length() < (sizeof(MarketDepthBase2) + sizeof(MarketDepthFix)) )
			break ;
		
		const char * ptr = s->c_str();
		if( ((MarketDepthBase2*)ptr)->nActionDay > g_dia_day)
			g_dia_day = ((MarketDepthBase2*)ptr)->nActionDay;

		stock->SetDepth((MarketDepthData2*)ptr);

		dia_finish.Reset();
		DiagramCallbackInfo cb;
		cb.ins = ins;
		cb.dia_finish = &dia_finish;
		cb.cnt = 0;
		//数据准备
		dia->each((int (*)(E15_Key * key,E15_Value * info,void *) )client_handler_diagram_item, &cb );
		if( cb.cnt < 1 )
			break;

		//需要写缓存数据库了
		E15_Value * json_input = new E15_Value;
		json_input->SetSS("ins",ins_id);
		json_input->SetSI("day",((MarketDepthBase2*)ptr)->nActionDay);
		json_input->SetSI("nTime",((MarketDepthBase2*)ptr)->nTime);
		E15_String  *history_json = json_input->SetSS("dia","")->GetString();
		dia_finish.Dump(history_json);

		dbreq.json_input = json_input;
		dbreq.templateid = 101; //写dia数据
		dbreq.json_input_need_del = 1;
		db_module->Request(0,&dbreq,0,0,0);
		dbreq.json_input_need_del = 0;
	}while(0);

	do
	{
		/* code */
		if( cmd->status != 0 )
			break;//历史数据，不直接转发，避免高速回测引起性能问题
		if( Stock_Msg_DiagramGroup != cmd->cmd )
			break;
		//推送给当前订阅者
		stock->quote_obj->m_subscribe->each( (int (*)(E15_Object *,void *,int ))notify_dia_2_ue,&m_vt);
	} while (0);
}

int TradeAdminServer::HandleReqHistory(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json,E15_HttpEmbed * http )
{
	//先判断是否已经订阅了所有数据
    AppItem * ue = FindWeb(&cmd->sender);
    if ( !ue )
	{
        return 0;
	}
	int c;
	E15_Value * v;
	E15_StringArray * sa = 0;

	E15_Value vt;
	vt.Import(json->c_str(),json->Length() );
	v = vt.ValueS("id_list");
	if( !v )
	{
		E15_Debug::Printf(0,"HandleReqHistory error, not find id_list, req data len=%d\n",json->Length());
		vt.Print();
		return -1;
	}
	sa = v->GetStringArray();
	if( !sa )
		return -1;
	c = sa->Size();
	if( c == 0 )
	{
		E15_Debug::Printf(0,"HandleReqHistory error, 没指定合约\n");
		vt.Print();
		return -1;
	}

	int i;
	E15_String * s;

    E15_QIF_Instrument * data;

	for( i=0; i<c; i++ )
	{
		s = sa->At(i);

		data = m_price.cache->PeekInstrument(s->c_str() );
		if( !data )
			continue;
		if( !data->data )
			continue;

		data->quote_obj->m_subscribe->PutTail(ue->ref_dia);

		unsigned int toDay = 0;
		//从历史库中加载数据发送给客户端
		if( cmd->receiver.id == 0 )
		{
			toDay = g_dia_day;
			if( toDay > 20000101 )
			{
				for( int i=0; i< 60; i++ )
				{
					toDay = E15_SystemApi::PreDate(toDay);
				}
			}
			if( toDay < cmd->seq )
				toDay = cmd->seq;
		}
		else
		{
			toDay = cmd->receiver.l;
		}
		E15_Debug::Printf(0,"%s %u\n",data->nick_id,toDay);
		DBCallbackResponse * resp_dia = new DBCallbackResponse;
		resp_dia->http = http;
		resp_dia->req_user.id  = info->base->id.id;
		resp_dia->cmd.zipType = 2;
		resp_dia->cmd.cmd = Stock_Msg_DiagramGroup_History;
		resp_dia->cmd.receiver.id = cmd->sender.id;
		resp_dia->json_input.SetSI("day",toDay);
		resp_dia->json_input.SetSS("ins",data->nick_id);  
		resp_dia->ins_id = data->nick_id; //对于for 循环，此处有问题，fuck
		ue->dbreq.templateid = 201; //加载数据
		ue->dbreq.json_input = &resp_dia->json_input;
		db_module->Request(resp_dia,&ue->dbreq,0,0,0);


		DBCallbackResponse * resp_signal = new DBCallbackResponse;
		resp_signal->http = http;
		resp_signal->req_user.id  = info->base->id.id;
		resp_signal->cmd.zipType = 2;
		resp_signal->cmd.cmd = Trade_Msg_StrategeDisplayInfo_History;
		resp_signal->cmd.receiver.id = cmd->sender.id;
		resp_signal->json_input.SetSI("day",toDay);
		resp_signal->json_input.SetSS("ins",data->nick_id);  
		resp_signal->ins_id = data->nick_id; //对于for 循环，此处有问题，fuck
		ue->dbreq.templateid = 202; //加载信号
		ue->dbreq.json_input = &resp_signal->json_input;
		db_module->Request(resp_signal,&ue->dbreq,0,0,0);


		DBCallbackResponse * resp_money = new DBCallbackResponse;
		resp_money->http = http;
		resp_money->req_user.id  = info->base->id.id;
		resp_money->cmd.zipType = 2;
		resp_money->cmd.cmd = Trade_Msg_StrategeMoneyInfo_History;
		resp_money->cmd.receiver.id = cmd->sender.id;
		resp_money->json_input.SetSI("day",toDay);
		resp_money->json_input.SetSS("ins",data->nick_id);  
		resp_money->ins_id = data->nick_id; //对于for 循环，此处有问题，fuck
		ue->dbreq.templateid = 204; //加载资金
		ue->dbreq.json_input = &resp_money->json_input;
		db_module->Request(resp_money,&ue->dbreq,0,0,0);

		DBCallbackResponse * resp_mark = new DBCallbackResponse;
		resp_mark->http = http;
		resp_mark->req_user.id  = info->base->id.id;
		resp_mark->cmd.zipType = 2;
		resp_mark->cmd.cmd = Trade_Msg_StrategeMarkInfo_History;
		resp_mark->cmd.receiver.id = cmd->sender.id;
		resp_mark->json_input.SetSI("day",toDay);
		resp_mark->json_input.SetSS("ins",data->nick_id);  
		resp_mark->ins_id = data->nick_id; //对于for 循环，此处有问题，fuck
		ue->dbreq.templateid = 503; //加载mark信息
		ue->dbreq.json_input = &resp_mark->json_input;
		db_module->Request(resp_mark,&ue->dbreq,0,0,0);
	}
	return c;
}
