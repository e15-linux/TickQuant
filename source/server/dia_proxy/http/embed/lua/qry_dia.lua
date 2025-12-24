local hr = glue.data.http;

e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);

glue.cache.cmd.sender.id = hr.id.id;
glue.cache.cmd.receiver.id = hr.id.id;
glue.cache.cmd.seq = glue.cache.cmd_seq;
glue.cache.cmd_seq = glue.cache.cmd_seq+1;
glue.cache.cmd.isLast = 1;
glue.cache.cmd.status = 0;
glue.cache.cmd.cmd = 46; -- Stock_Msg_QryDiagramList

glue.cache.cmd.sender.h = hr.session.base.session_ids[14].h;
glue.cache.cmd.sender.l = hr.session.base.session_ids[14].l;

glue.api.service.SelfCall(glue,nil,glue.cache.cmd,nil,0);

