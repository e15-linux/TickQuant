

local hr = glue.data.http;

if hr.session == nil then
    return
end

print (hr.session,hr.request.data)

if hr.session.base.is_login_ok == 0 then
    return;
end

local ptr = e15Api.c.str.api.c_str(hr.request.data);
local len = e15Api.c.str.api.length(hr.request.data);
print (ptr,len);

if len < 36 then
    return
end

local cmd = ffi.cast("E15_service_cmd*",ptr);

cmd.sender.h = hr.session.base.session_ids[14].h;
cmd.sender.l = hr.session.base.session_ids[14].l;

print(cmd.cmd);
glue.api.service.SelfCall(glue,nil,cmd,ptr + 36,len - 36);