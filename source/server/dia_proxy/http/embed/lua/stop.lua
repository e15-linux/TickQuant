local hr = glue.data.http;

hr.api.Header(hr.item,"Content-Type","%s","application/json; charset=utf-8");
e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);

local speed = e15Api.c.ext.v.GetInt(glue.cache.req,'speed')

glue.cache.cmd.sender.id = hr.id.id;
glue.cache.cmd.receiver.id = hr.id.id;
glue.cache.cmd.seq = glue.cache.cmd_seq;
glue.cache.cmd_seq = glue.cache.cmd_seq+1;
glue.cache.cmd.isLast = 1;
glue.cache.cmd.status = speed;
glue.cache.cmd.cmd = 40; -- Stock_Msg_StrategyTestStopPush

glue.api.service.SelfCall(glue,nil,glue.cache.cmd,nil,0);
