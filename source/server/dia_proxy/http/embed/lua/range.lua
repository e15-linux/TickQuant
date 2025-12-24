local hr = glue.data.http;

hr.api.Header(hr.item,"Content-Type","%s","application/json; charset=utf-8");
e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);

local v1 = e15Api.c.value.api.At(glue.cache.req,0,nil)
local day1 = e15Api.c.value.api.GetInt(v1)

local v2 = e15Api.c.value.api.At(glue.cache.req,1,nil)
local day2 = e15Api.c.value.api.GetInt(v2)

print( day1,day2)

glue.cache.cmd.sender.id = hr.id.id;

glue.cache.cmd.receiver.l = day1;
glue.cache.cmd.receiver.h = day2;

glue.cache.cmd.seq = glue.cache.cmd_seq;
glue.cache.cmd_seq = glue.cache.cmd_seq+1;
glue.cache.cmd.isLast = 1;
glue.cache.cmd.status = 0;
glue.cache.cmd.cmd = 50; -- Stock_Msg_StrategyTestRange

glue.api.service.SelfCall(glue,nil,glue.cache.cmd,nil,0);