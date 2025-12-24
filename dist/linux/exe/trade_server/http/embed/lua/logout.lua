

local hr = glue.data.http;
local dbapi = ffi.cast("E15_db_data*",glue.api.ext.FindPtr(glue,"http_thread_data"))

if hr.session == nil then
    return
end

local function build_err_resp(status,errno,errmsg)
	e15Api.c.ext.o.Reset(glue.cache.resp)
	e15Api.c.ext.v.SetInt(glue.cache.resp,"errno",errno);
	e15Api.c.ext.v.SetFmt(glue.cache.resp,"errmsg","%s",errmsg);
    local magic = e15Api.c.value.api.InsertS(glue.cache.resp,"magic");
    e15Api.c.ext.v.AppendI(magic,hr.session.base.session_int[0]);
    e15Api.c.ext.v.AppendI(magic,hr.session.base.session_int[1]);
end



hr.session.base.is_login_ok = 0;
hr.session.user_role_int = -1;

e15Api.c.ext.o.Reset(hr.session.user_id);
e15Api.c.ext.o.Reset(hr.session.user_pwd);
e15Api.c.ext.o.Reset(hr.session.user_name);
e15Api.c.ext.o.Reset(hr.session.user_mail);
e15Api.c.ext.o.Reset(hr.session.user_department);

hr.session.base.session_int[0] = math.random(1000000000,4000000000);
hr.session.base.session_int[1] = math.random(1000000000,4000000000);
build_err_resp(200,0,"logout ok.")

hr.api.PrintJson(hr.item,glue.cache.resp,0);
hr.api.Finish(hr.item);