local hr = glue.data.http;

hr.api.Header(hr.item,"Content-Type","%s","application/json; charset=utf-8");
e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);

local day = e15Api.c.value.api.ValueS(glue.cache.req,"day")

local v1 = e15Api.c.value.api.At(day,0,nil)
local day1 = e15Api.c.value.api.GetInt(v1)

local v2 = e15Api.c.value.api.At(day,1,nil)
local day2 = e15Api.c.value.api.GetInt(v2)

local id_list = e15Api.c.value.api.ValueS(glue.cache.req,"id_list")
e15Api.c.ext.o.Reset(glue.cache.s)
local ptr = e15Api.c.value.api.Json_encode(id_list,glue.cache.s) + 1;
local len = e15Api.c.str.api.length(glue.cache.s) - 2;

--print( ffi.string(ptr) );

glue.cache.cmd.sender.h = hr.session.base.session_ids[14].h;
glue.cache.cmd.sender.l = hr.session.base.session_ids[14].l;

--glue.cache.cmd.sender.id = hr.id.id;

glue.cache.cmd.receiver.l = day1;
glue.cache.cmd.receiver.h = day2;
glue.cache.cmd.seq = glue.cache.cmd_seq;
glue.cache.cmd_seq = glue.cache.cmd_seq+1;
glue.cache.cmd.isLast = 1;
glue.cache.cmd.status = 0;
glue.cache.cmd.cmd = 39; -- Stock_Msg_StrategyTestStartPush

glue.api.service.SelfCall(glue,nil,glue.cache.cmd,ptr,len);
