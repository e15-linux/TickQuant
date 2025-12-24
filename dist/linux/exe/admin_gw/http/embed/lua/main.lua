
local hr = glue.data.http;

hr.api.SessionBegin(hr.item);
e15Api.c.ext.o.Reset(glue.cache.req);

if hr.session.base.is_login_ok ~= 0 then
	--user_name
	local nick_ptr = e15Api.c.str.api.c_str(hr.session.user_name);
	e15Api.c.ext.v.SetFmt(glue.cache.req,"user_name","%s",nick_ptr);

	local fi = e15Api.c.value.api.InsertS(glue.cache.req,"header");
	e15Api.c.ext.v.SetFmt(fi,"file","%s","view/header.html");

	fi = e15Api.c.value.api.InsertS(glue.cache.req,"dialog_menu");
	e15Api.c.ext.v.SetFmt(fi,"file","%s","view/dialog_menu.html");

	fi = e15Api.c.value.api.InsertS(glue.cache.req,"main_west");
	e15Api.c.ext.v.SetFmt(fi,"file","%s","view/main_west.html");
	local dyna = e15Api.c.value.api.InsertS(fi,"dyna");
	local backtest = e15Api.c.value.api.InsertS(dyna,"backtest");

	e15Api.c.ext.v.SetFmt(backtest,"file","%s","view/backtest.html");	fi = e15Api.c.value.api.InsertS(glue.cache.req,"strategy_conf");
	e15Api.c.ext.v.SetFmt(fi,"file","%s","view/strategy_conf.html");
	
	fi = e15Api.c.value.api.InsertS(glue.cache.req,"trader_info");
	e15Api.c.ext.v.SetFmt(fi,"file","%s","view/trader_info.html");
	
    hr.api.SendContent(hr.item,"main.html",glue.cache.req);
else
	hr.api.Header(hr.item,"Content-Type","%s","application/json; charset=utf-8");
	hr.session.base.session_int[0] = math.random(1000000000,4000000000);
	hr.session.base.session_int[1] = math.random(1000000000,4000000000);
	hr.api.SendContent(hr.item,"login.html",nil);
	
	hr.api.Printf(hr.item,"\n\n%s",
	[[
<script type="text/javascript">
	]]);
	hr.api.Printf(hr.item,"var magic = [%u,%u];\n\n",hr.session.base.session_int[0],hr.session.base.session_int[1]);
	hr.api.SendContent(hr.item,"login.js",nil);
	hr.api.Printf(hr.item,"\n\n%s","</script>");	
end

hr.api.Finish(hr.item);
