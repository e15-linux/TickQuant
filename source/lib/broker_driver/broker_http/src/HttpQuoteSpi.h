#ifndef __Http_QuoteSpi_H
#define __Http_QuoteSpi_H

#include "E15_quote_api.h"
#include "E15_tree.h"
#include "E15_trade_api.h"
#include "E15_value.h"
#include "E15_log.h"
#include "E15_tree.h"

#include "E15_c_value.h"

#include "E15_dispatch.h"
#include "E15_c_string.h"
#include "HttpQuoteData.h"



class HttpQuoteSpi : public E15_DispatchHandler
{
public:
    HttpQuoteSpi(E15_Dispatch * dp, E15_QuoteCallback * cb);
    virtual ~HttpQuoteSpi();

    long OnMessage(E15_Msg * msg);

private:
    int OnDepthData(E15_value * data,long offset);
    void ReqUserLogin() ;
    int GetDepthValue(E15_Value *v,__int64 &dest,int type);

    E15_Dispatch * dp;
    E15_QuoteCallback * cb;
    struct E15_script_glue * lua;
    E15_Tree * m_symbols;

    unsigned int m_day;
    unsigned int m_time;

    HttpQuoteInitInfo * init_info;

    E15_Queue * depth_array;
    unsigned int ins_day;

    void do_update_subscribe();
    int ok_1001;
    int login_delay;
     
};


#endif //IB_CTP_IBQUOTESPI_H
