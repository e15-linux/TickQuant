

local hr = glue.data.http;

hr.api.Header(hr.item,"Content-Type","%s","application/json; charset=utf-8");
e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);

local day = e15Api.c.value.api.ValueS(glue.cache.req,'day')
local v_day1 = e15Api.c.value.api.At(day,0,nil)
local v_day2 = e15Api.c.value.api.At(day,1,nil)

glue.cache.cmd.sender.id = hr.id.id;
glue.cache.cmd.receiver.h = e15Api.c.value.api.GetInt(v_day2);
glue.cache.cmd.receiver.l = e15Api.c.value.api.GetInt(v_day1);

print(glue.cache.cmd.receiver.h,glue.cache.cmd.receiver.l)

glue.cache.cmd.sender.h = hr.session.base.session_ids[14].h;
glue.cache.cmd.sender.l = hr.session.base.session_ids[14].l;

glue.cache.cmd.seq = 0;
glue.cache.cmd.status = glue.cache.cmd.receiver.l;

glue.cache.cmd.isLast = 1;

glue.cache.cmd.cmd = 19; -- Stock_Msg_DiagramHistoryReq

e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);
e15Api.c.value.api.Dump(glue.cache.req,glue.cache.s);

glue.api.service.s.SelfCall(glue,nil,glue.cache.cmd,glue.cache.s);
