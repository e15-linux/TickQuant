local hr = glue.data.http;

if hr.session == nil then
    return
end

e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);

local status = e15Api.c.ext.v.GetInt(glue.cache.req,'op')

print("subscribe op = ",status,hr.session.base.session_ids[14].h,hr.session.base.session_ids[14].l)

glue.cache.cmd.sender.id = hr.id.id;
glue.cache.cmd.sender.h = hr.session.base.session_ids[14].h;
glue.cache.cmd.sender.l = hr.session.base.session_ids[14].l;

glue.cache.cmd.receiver.id = hr.id.id;

glue.cache.cmd.seq = glue.cache.cmd_seq;
glue.cache.cmd_seq = glue.cache.cmd_seq+1;
glue.cache.cmd.isLast = 1;
glue.cache.cmd.status = status;
glue.cache.cmd.cmd = 10; --QuoteServerMsg_PrintDepth;

glue.api.service.s.SelfCall(glue,nil,glue.cache.cmd,hr.request.data);
