local hr = glue.data.http;

local dbapi = ffi.cast("E15_db_data*",glue.api.ext.FindPtr(glue,"http_thread_data"))

if dbapi == nil then
    return;
end


if hr.session == nil then
    hr.api.SessionBegin(hr.item);
end

local function build_err_resp(status,errno,errmsg)
	e15Api.c.ext.o.Reset(glue.cache.resp)
	e15Api.c.ext.v.SetInt(glue.cache.resp,"errno",errno);
    e15Api.c.ext.v.SetInt(glue.cache.resp,"role",hr.session.user_role_int);
	e15Api.c.ext.v.SetFmt(glue.cache.resp,"errmsg","%s",errmsg);
    local magic = e15Api.c.ext.v.InsertS(glue.cache.resp,"magic",nil);
    e15Api.c.value.api.AppendULong(magic,hr.session.base.session_int[0]);
    e15Api.c.value.api.AppendULong(magic,hr.session.base.session_int[1]);
end

local error_id = -1;
local error_msg = nil;

e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);

local login_ok = false;
local user_ptr = nil;

hr.session.base.is_login_ok = 0;
hr.session.user_role_int = -1;

repeat
    user_ptr = e15Api.c.ext.v.GetBytes(glue.cache.req,"user");
    if user_ptr == nil then
        error_id = -1;
        error_msg = "未指定用户名";
        break;
    end
    e15Api.c.str.api.Sprintf(hr.session.user_id,"%s",user_ptr);

    e15Api.cxx.ext.o.Reset(dbapi.cache.v1)
    e15Api.cxx.ext.o.Reset(dbapi.cache.v2)
    local user_id = ffi.string(user_ptr);
    e15Api.cxx.ext.v.SetString(dbapi.cache.v2,"id","%s",user_ptr)
    
    dbapi.api.cmd.Execute(dbapi.cmd,"select pwd,nick,role,mail,department from  t_users where disable = 0 and id=:id ",dbapi.cache.v2);

    if dbapi.api.cmd.HasData(dbapi.cmd) < 1 then
        error_id = -2;
        error_msg = "用户 " .. user_id .. " 不存在";
        break;
    end

    dbapi.api.cmd.FetchRows(dbapi.cmd,dbapi.cache.v1,1)

    local row = e15Api.cxx.ext.v.At(dbapi.cache.v1,0);

    local pwd = e15Api.cxx.ext.v.At(row,0);
    local pwd_ptr = e15Api.cxx.value.api.GetData(pwd,nil,nil);
    e15Api.c.str.api.Sprintf(hr.session.user_pwd,"%s",pwd_ptr);

    local nick = e15Api.cxx.ext.v.At(row,1);
    e15Api.c.str.api.Sprintf(hr.session.user_name,"%s",e15Api.cxx.value.api.GetData(nick,nil,nil));

    local role = e15Api.cxx.ext.v.At(row,2);
    hr.session.user_role_int = e15Api.cxx.value.api.GetInt(role);

    local mail = e15Api.cxx.ext.v.At(row,3);
    e15Api.c.str.api.Sprintf(hr.session.user_mail,"%s",e15Api.cxx.value.api.GetData(mail,nil,nil));

    local department = e15Api.cxx.ext.v.At(row,4);
    e15Api.c.str.api.Sprintf(hr.session.user_department,"%s",e15Api.cxx.value.api.GetData(department,nil,nil));

    local info_v = e15Api.c.value.api.ValueS(glue.cache.req,"info");
    e15Api.c.ext.v.SetFmt(info_v,"key","%s",pwd_ptr);

    --e15Api.c.value.api.Print(info_v,0)

    e15Api.c.ext.s.AES_Dec(glue.cache.s,info_v);
    --e15Api.c.ext.s.Printf(glue.cache.s);
    
    e15Api.c.ext.o.Reset(glue.cache.req);
    e15Api.c.ext.v.json_decode(glue.cache.req,glue.cache.s);

    --e15Api.c.value.api.Print(glue.cache.req,0)

    local magic1 = e15Api.c.ext.v.GetInt(glue.cache.req,"magic1");
    local magic2 = e15Api.c.ext.v.GetInt(glue.cache.req,"magic2");

    local user = e15Api.c.ext.v.GetString(glue.cache.req,"b");
    if user == nil then
        error_id = -3;
        error_msg = "加密数据错误，未指定 user";
        break;
    end
    if magic1 ~= hr.session.base.session_int[0] then
        error_id = -4;
        error_msg = "加密数据错误,magic[0] 不匹配";
        break;
    end
    if magic2 ~= hr.session.base.session_int[1] then
        error_id = -5;
        error_msg = "加密数据错误,magic[1] 不匹配";
        break;
    end
    local b = ffi.string(e15Api.c.str.api.c_str(user));
    if user_id ~= b then
        error_id = -6;
        error_msg = "加密数据错误,user 不匹配";
        break;
    end
    login_ok = true;
    error_id = -6;
    error_msg = "成功";
until(true)

hr.api.Header(hr.item,"Content-Type","%s","application/json; charset=utf-8");
-- 记录登录事件
e15Api.cxx.ext.o.Reset(dbapi.cache.v2)
e15Api.cxx.ext.v.SetString(dbapi.cache.v2,"id","%s",user_ptr)
e15Api.cxx.ext.v.SetString(dbapi.cache.v2,"ip","%s",hr.connect.remote_addr)
e15Api.cxx.ext.v.SetInt(dbapi.cache.v2,"port",hr.connect.remote_port)
e15Api.cxx.ext.v.SetInt(dbapi.cache.v2,"err",error_id)
e15Api.cxx.ext.v.SetString(dbapi.cache.v2,"msg","%s",error_msg)

dbapi.api.cmd.Execute(dbapi.cmd,"insert into t_login_history values(:id,datetime('now','localtime'),:ip,:port,:err,:msg)",dbapi.cache.v2);
dbapi.api.db.Commit(dbapi.db);

if login_ok then
    print( "auth ok")
    hr.session.base.is_login_ok = 1;
	hr.session.base.session_int[0] = math.random(1000000000,4000000000);
	hr.session.base.session_int[1] = math.random(1000000000,4000000000);
    build_err_resp(200,0,"登陆成功");
else
    print("auth failed")
	hr.session.base.session_int[0] = math.random(1000000000,4000000000);
	hr.session.base.session_int[1] = math.random(1000000000,4000000000);
	build_err_resp(200,-1,"错误的账户名或密码")
end

hr.api.PrintJson(hr.item,glue.cache.resp,0);
hr.api.Finish(hr.item);
