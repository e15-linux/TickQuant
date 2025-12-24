

local hr = glue.data.http;
local dbapi = ffi.cast("E15_db_data*",glue.api.ext.FindPtr(glue,"http_thread_data"))

function on_connect(msg)

	hr.session.base.session_ids[14].h = hr.id.h;
	hr.session.base.session_ids[14].l = hr.id.l;
end

function on_disconnect(s)
	--请求策略信息，仓位信息
	hr.session.base.session_ids[14].h = 0;
	hr.session.base.session_ids[14].l = 0;
end

function on_data(data)
	print("ws on_data");
end

function on_message(msg)
	print(msg.json.data_len,msg.json.v);
	if msg.json.data_len > 0 then
		hr.api.WriteCmdData(hr.item,msg.cmd,ffi.sizeof("E15_service_cmd"),msg.json.data_ptr,msg.json.data_len);
	else
		e15Api.c.value.api.Print(msg.json.v)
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

	--print(msg.msg_type,msg.msg_ext,ffi.string(glue.data.http.connect.remote_addr),glue.data.http.connect.remote_port);
	repeat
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
