#include "E15_debug.h"
#include "admin_server.h"

#include "stock_msg.h"


int do_on_product(E15_QIF_Product * pro,InstrumentPrice * p)
{
	return 0;
}

int do_on_ins(E15_QIF_Instrument * ins,InstrumentPrice * price)
{
	InstrumentQuoteInfo * pi = price->price.GetPrice(ins->nick_id);
	if( !ins )
		return 0;
	if( !ins->quote_obj )
		ins->quote_obj = pi;
	pi->ref->ins = ins;

	return 0;

}

void TradeAdminServer::do_Quote_Notify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)
{
		//		/行情服务器发送的合约列表或者行情数据
    if( Stock_Msg_InstrumentList == cmd->cmd )
    {
        delete m_instrument;
        m_instrument = data; //本地缓存
        data = 0;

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

        //m_vt.Import(s.c_str(),s.Length() );
        m_ins_json.Import(s.c_str(),s.Length() );

        E15_InstrumentImportCallback cb;
        cb.obj = &m_price;
        cb.on_product = (int (*)(E15_QIF_Product *,void *))do_on_product;
        cb.on_ins = (int (*)(E15_QIF_Instrument *,void *))do_on_ins;
        m_price.cache->Import(&m_ins_json, &cb);

        return;
    }

    if( Stock_Msg_DepthMarket == cmd->cmd )
    {
        OnDepth(info,cmd,data);
        //Stock_Msg_InstrumentList //合约列表
        //根据持仓情况来设定转发
        return ;
    }
}
