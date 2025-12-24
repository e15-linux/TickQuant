

local hr = glue.data.http;
local dbapi = ffi.cast("E15_db_data*",glue.api.ext.FindPtr(glue,"http_thread_data"))

if hr.session == nil then
    return
end

if hr.session.base.is_login_ok == 0 then
    return;
end

dbapi.api.cmd.Execute(dbapi.cmd,"select name,mode,ip,port from t_trader ",nil);
e15Api.c.ext.o.Reset(glue.cache.resp);
repeat
    if dbapi.api.cmd.HasData(dbapi.cmd) < 1 then
        break;
    end
    e15Api.cxx.ext.o.Reset(dbapi.cache.v1);
    local rc = dbapi.api.cmd.FetchRows(dbapi.cmd,dbapi.cache.v1,100);
    if rc < 1 then
        break;
    end
    for i=1,rc do
        local v = e15Api.c.ext.v.Append(glue.cache.resp);
        local row = e15Api.cxx.ext.v.At(dbapi.cache.v1,i - 1);

        local col = e15Api.cxx.ext.v.At(row,0).v;
        e15Api.c.ext.v.InsertS(v,'station',col);
        col = e15Api.cxx.ext.v.At(row,1).v;
        e15Api.c.ext.v.InsertS(v,'mode',col);
        col = e15Api.cxx.ext.v.At(row,2).v;
        e15Api.c.ext.v.InsertS(v,'ip',col);
        col = e15Api.cxx.ext.v.At(row,2).v;
        e15Api.c.ext.v.InsertS(v,'port',col);
    end
until (false)

hr.api.Header(hr.item,"Content-Type","%s","application/json; charset=utf-8");
hr.api.PrintJson(hr.item,glue.cache.resp,1);