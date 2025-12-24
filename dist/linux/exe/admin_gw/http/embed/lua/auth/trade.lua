

local hr = glue.data.http;
local dbapi = ffi.cast("E15_db_data*",glue.api.ext.FindPtr(glue,"http_thread_data"))

local user_ptr = nil;

e15Api.c.ext.o.Reset(glue.cache.resp)
local resp = glue.cache.resp

repeat
    e15Api.cxx.ext.o.Reset(dbapi.cache.v1)
    e15Api.cxx.ext.o.Reset(dbapi.cache.v2)

    local user_ptr = e15Api.c.str.api.c_str(hr.request.data);
    e15Api.cxx.ext.v.SetString(dbapi.cache.v2,"id","%s",user_ptr)
    dbapi.api.cmd.Execute(dbapi.cmd,"select name,pwd,role,ip,port from  t_trader where mode = 0 and name=:id ",dbapi.cache.v2);

    if dbapi.api.cmd.HasData(dbapi.cmd) < 1 then
        local user_id = ffi.string(user_ptr);
        error_id = -2;
        error_msg = "用户 " .. user_id .. " 不存在";
        break;
    end

    dbapi.api.cmd.FetchRows(dbapi.cmd,dbapi.cache.v1,1)
    local row = e15Api.cxx.ext.v.At(dbapi.cache.v1,0);

    local col = e15Api.cxx.ext.v.At(row,0).v;
    e15Api.c.ext.v.InsertS(resp,'uuid',col);
    col = e15Api.cxx.ext.v.At(row,1).v;
    local pwd = e15Api.c.ext.v.GetString(col,nil);

    local md5_v = e15Api.c.value.api.FmtSS(resp,'pwd','');
    local md5 = e15Api.c.value.api.GetString(md5_v)
    e15Api.c.ext.s.MD5(md5,pwd);

    col = e15Api.cxx.ext.v.At(row,2).v;
    e15Api.c.ext.v.InsertS(resp,'role',col);
    col = e15Api.cxx.ext.v.At(row,3).v;
    e15Api.c.ext.v.InsertS(resp,'ip',col);
    col = e15Api.cxx.ext.v.At(row,4).v;
    e15Api.c.ext.v.InsertS(resp,'port',col);

until(true)

e15Api.cxx.value.api.Print(dbapi.cache.v2,0);

hr.api.Header(hr.item,"Content-Type","%s","application/json; charset=utf-8");

hr.api.PrintJson(hr.item,resp,1);
hr.api.Finish(hr.item);