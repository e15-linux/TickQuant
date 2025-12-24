#ifndef __UE_Data_H
#define __UE_Data_H

#include "E15_map.h"
#include "db_callback.h"

class E15_InstrumentCache;

class UE_Datas : public E15_Object
{
public:
    E15_Strmap         subscribe_list; //订阅关系
    E15_DB_Module_ReqBase dbreq;

public:
    UE_Datas();
    ~UE_Datas();


    void Clear(E15_InstrumentCache * cache);

};

#endif