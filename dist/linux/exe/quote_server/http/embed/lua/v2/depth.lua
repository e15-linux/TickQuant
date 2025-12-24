local hr = glue.data.http;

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
glue.cache.cmd.status = 0;
glue.cache.cmd.cmd = 13; -- 49

glue.api.service.s.SelfCall(glue,nil,glue.cache.cmd,hr.request.data);

if ws then
    return;
end

hr.api.Header(hr.item,"Content-Type","%s","application/octet-stream");
e15.WaitMsg(glue);
local msg = glue.api.msg.GetMsg(glue);

if msg ~= nil then
    hr.api.WriteJson(hr.item,msg.cmd,ffi.sizeof("E15_service_cmd"),msg.json.v)
end

