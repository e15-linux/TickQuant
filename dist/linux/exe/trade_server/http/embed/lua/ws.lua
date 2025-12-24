

local hr = glue.data.http;
local dbapi = ffi.cast("E15_db_data*",glue.api.ext.FindPtr(glue,"http_thread_data"))

function notify_trader_list()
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

	glue.cache.cmd.cmd = 2;
	hr.api.WriteJson(hr.item,glue.cache.cmd,ffi.sizeof("E15_service_cmd"),glue.cache.resp);
end

function service_handler_qry_dia()
	glue.cache.cmd.sender.id = hr.id.id;
	glue.cache.cmd.receiver.id = hr.id.id;
	glue.cache.cmd.seq = glue.cache.cmd_seq;
	glue.cache.cmd_seq = glue.cache.cmd_seq+1;
	glue.cache.cmd.isLast = 1;
	glue.cache.cmd.status = 0;
	glue.cache.cmd.cmd = 46; -- Stock_Msg_QryDiagramList

	glue.api.service.SelfCall(glue,nil,glue.cache.cmd,nil,0);
end

function service_handler_ws_online()
	--请求策略信息，仓位信息
	glue.cache.cmd.sender.id = hr.id.id;
	glue.cache.cmd.receiver.id = hr.id.id;
	glue.cache.cmd.seq = glue.cache.cmd_seq;
	glue.cache.cmd_seq = glue.cache.cmd_seq+1;
	glue.cache.cmd.isLast = 1;
	glue.cache.cmd.status = 0; --掉线后，取消订阅
	glue.cache.cmd.cmd = 100;
	print(glue.api.service)
	glue.api.service.SelfCall(glue,nil,glue.cache.cmd,nil,0);
end

function on_connect(msg)
	if hr.session.base.is_login_ok == 0 then
		return;
	end
	hr.session.base.session_ids[14].h = hr.id.h;
	hr.session.base.session_ids[14].l = hr.id.l;
	--session的第14个id作为ws的标识
	service_handler_ws_online();
	service_handler_qry_dia();
	notify_trader_list();
end

function on_disconnect(s)
	--请求策略信息，仓位信息
	glue.cache.cmd.sender.id = hr.id.id;
	glue.cache.cmd.receiver.id = hr.id.id;
	glue.cache.cmd.seq = glue.cache.cmd_seq;
	glue.cache.cmd_seq = glue.cache.cmd_seq+1;
	glue.cache.cmd.cmd = 101;
	glue.api.service.SelfCall(glue,nil,glue.cache.cmd,nil,0);
	hr.session.base.session_ids[14].h = 0;
	hr.session.base.session_ids[14].l = 0;
end

function on_data(data)
	print("ws on_data");
end

function on_message(msg)
	if hr.session.base.is_login_ok == 0 then
		return;
	end	

	if msg.json.data_len > 0 then
		hr.api.WriteCmdData(hr.item,msg.cmd,ffi.sizeof("E15_service_cmd"),msg.json.data_ptr,msg.json.data_len);
	else
		hr.api.WriteJson(hr.item,msg.cmd,ffi.sizeof("E15_service_cmd"),msg.json.v);
	end
end

while( true )
do
	e15.WaitMsg(glue);
	local msg = glue.api.msg.GetMsg(glue);
	if msg == nil then
		break;
	end

	print(msg.msg_type,msg.msg_ext,ffi.string(glue.data.http.connect.remote_addr),glue.data.http.connect.remote_port);
	repeat
		if hr.session.base.is_login_ok == 0 then
			break;
		end
		if msg.msg_type == 1 then
			on_message(msg)
			break;
		end
		if msg.msg_type ~= 5 then
			break;
		end
		if msg.msg_ext == 0 then
			--断线
			on_disconnect(msg)
			break;
		end
		if msg.msg_ext == 1 then
			on_connect(msg)
			break;
		end
		if msg.msg_ext == 2 then
			on_data(msg);
		end
	until(true)

end
