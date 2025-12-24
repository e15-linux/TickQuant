local hr = glue.data.http;

e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);

local day = e15Api.c.ext.v.GetInt(glue.cache.req,'day')
if day == nil then
    day = -1;
end

glue.cache.cmd.sender.id = hr.id.id;
glue.cache.cmd.receiver.id = hr.id.id;

local ws = false;
repeat
    if hr.session == nil then
            break;
    end
    if hr.session.base.session_ids[14].id == 0 then
            break;
    end
    ws = true;
    glue.cache.cmd.sender.id = hr.session.base.session_ids[14].id;
until(true)

glue.cache.cmd.seq = glue.cache.cmd_seq;
glue.cache.cmd_seq = glue.cache.cmd_seq+1;
glue.cache.cmd.isLast = 1;
glue.cache.cmd.status = day;
glue.cache.cmd.cmd = 14;

glue.api.service.SelfCall(glue,nil,glue.cache.cmd,nil,0);

--print(ws,glue.cache.cmd.sender.id,glue.cache.cmd.receiver.id);

if ws then
    return
end

hr.api.Header(hr.item,"Content-Type","%s","application/octet-stream");
e15.WaitMsg(glue);
local msg = glue.api.msg.GetMsg(glue);

if msg ~= nil then
    hr.api.WriteJson(hr.item,msg.cmd,ffi.sizeof("E15_service_cmd"),msg.json.v)
end    
