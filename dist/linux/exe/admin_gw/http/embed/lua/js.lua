
local hr = glue.data.http;

if hr.session == nil then
    return
end

if hr.session.base.is_login_ok == 0 then
    hr.api.Status(hr.item,404);
    return;
end
--print( ffi.string(hr.request.query_string));
if hr.session.base.is_login_ok ~= 0 then
    hr.api.SendContent(hr.item,hr.request.query_string,nil);
end

