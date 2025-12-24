#ifndef __Http_Quote_Data_H
#define __Http_Quote_Data_H

#include "E15_thread.h"

typedef struct HttpQuoteInitInfo
{
    E15_Event init_evt;
    const char * broker_id;
    const char * user;
    const char * pwd;
    const char * addr;
    const char * lua_file;
}HttpQuoteInitInfo;

#endif