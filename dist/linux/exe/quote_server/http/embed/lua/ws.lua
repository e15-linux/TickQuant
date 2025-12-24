

local hr = glue.data.http;

function on_connect(msg)
	--session的第14个id作为ws的标识
	--hr.api.SessionBegin(hr.item);
	hr.session.base.session_ids[14].h = hr.id.h;
	hr.session.base.session_ids[14].l = hr.id.l;
	print("ws on_connect",hr.session.base.session_ids[14].id);
end

function on_disconnect(s)
	glue.cache.cmd.sender.id = hr.id.id;
	glue.cache.cmd.receiver.id = hr.id.id;
	glue.cache.cmd.seq = glue.cache.cmd_seq;
	glue.cache.cmd_seq = glue.cache.cmd_seq+1;
	glue.cache.cmd.isLast = 1;
	glue.cache.cmd.status = 0; --掉线后，取消订阅
	glue.cache.cmd.cmd = 8;
	glue.api.service.SelfCall(glue,nil,glue.cache.cmd,nil,0);
	hr.session.base.session_ids[14].h = 0;
	hr.session.base.session_ids[14].l = 0;
end

function on_data(data)
	print("ws on_data");
end

function on_message(msg)
	hr.api.WriteJson(hr.item,msg.cmd,ffi.sizeof("E15_service_cmd"),msg.json.v);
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
