ffi = require "ffi"
ffi.cdef[[
#pragma pack(1)
typedef struct
{
	union
	{
		struct
		{
			union
			{
				unsigned int seq;
				unsigned int time;//hhmmss
			};
			unsigned int day;
		};
		unsigned long long uuid;
	};
} E15_StockDataUUID;

typedef struct PriceInfo
{
	long long 	value;
	unsigned int 	volume;
}PriceInfo;

typedef struct MarketBidAsk
{
    long long  Bid;//10档买,原始价格*10000
    long long  Ask;//10档卖,原始价格*10000,
    unsigned int  BidVolume;
    unsigned int  AskVolume;
}MarketBidAsk;

typedef struct MarketDepthDyn
{//日内每tick不同
	long long		AveragePrice;	//今日平均价格
	long long		HighestPrice; 	//最高价
	long long		LowestPrice; 	//最低价
	long long		UpperLimitPrice;//涨停板价(对于数字货币是按节计算，日内会改变)
	long long		LowerLimitPrice; //跌停板价(对于数字货币是按节计算，日内会改变)
}MarketDepthDyn;
//一共120个字节，对于国内期货，每分钟最高120个tick(或者易盛高速行情240个tick)，
//压缩后小于4K,
//可以每分钟存放一个压缩后的行情数据组，降低存储空间要求以及提高访问效率
typedef struct MarketDepthBase2
{
	union
	{
		struct
		{
			unsigned int nTime; //'行情时间点 时分秒毫秒 如 093001500,表示09:30:01:500
			unsigned int nActionDay; //业务日期YYYYMMDD 8位数字
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};
	unsigned int nTradeDay;//交易日期,YYYYMMDD 8位数字
	unsigned int tick_volume; //相对成交量,方便后续使用
	long long	     nPrice;//'价格，单位1/10000',即原始价格*10000，避免后续浮点计算
	long long	     iVolume;  //成交总量
	long long	     iTurnover;//成交总金额，原始价格*10000，避免后续浮点计算
	MarketBidAsk bid_ask;
	long long      AveragePrice; //平均价
	unsigned int OpenInterest;		//当前持仓量
	unsigned int price_amplification; //价格放大系数(目前默认为10000)

	MarketDepthDyn dyn;
}MarketDepthBase2;

typedef struct DepthDelta
{
	long long money;
	long long pos;	//持仓变化
	long long vol;	//成交量变化
	int bid;	//主动买量(按ask成交)
	int ask;	//主动卖量(按bid成交)
	int	turnover;	//换手
	int open_close;		//双开 or 双平 (与pos对应)
	struct
	{
		int bid;
		int ask;
	}cancel; //撤单
}DepthDelta;

typedef struct MarketDepthFix
{//日内始终不变
	long long		PreClose; //昨收盘价格
	long long		OpenPrice; //今开盘价
	long long  	PreOpenInterest; //昨持仓量
	long long		PreSettlementPrice;	//昨结算价
	long long		SettlementPrice;	//今天结算价
}MarketDepthFix;

typedef struct MarketDepthData2
{
	MarketDepthBase2 	base;
	MarketDepthFix 		fix;
	//MarketBidAsk		bid_ask[]; //一共n档买卖，第一档买卖放在base中了
}MarketDepthData2;

#pragma pack();
]]

t_depth_size = ffi.sizeof("MarketDepthData2")

local http_req = net_tools.CreateHttpClient(glue);
local subscribe_list = nil

local refresh_token="eyJzaWduX3RpbWUiOiIyMDI1LTA2LTI0IDE3OjI3OjMwIn0=.eyJ1aWQiOiI3ODg0OTA1MzUiLCJ1c2VyIjp7ImFjY291bnQiOiJqanRxbDAwMSIsImF1dGhVc2VySW5mbyI6eyJhcGlGb3JtYWwiOiIxIn0sImNvZGVDU0kiOltdLCJjb2RlWnpBdXRoIjpbXSwiaGFzQUlQcmVkaWN0IjpmYWxzZSwiaGFzQUlUYWxrIjpmYWxzZSwiaGFzQ0lDQyI6ZmFsc2UsImhhc0NTSSI6ZmFsc2UsImhhc0V2ZW50RHJpdmUiOmZhbHNlLCJoYXNGVFNFIjpmYWxzZSwiaGFzRmFzdCI6ZmFsc2UsImhhc0Z1bmRWYWx1YXRpb24iOmZhbHNlLCJoYXNISyI6dHJ1ZSwiaGFzTE1FIjpmYWxzZSwiaGFzTGV2ZWwyIjpmYWxzZSwiaGFzUmVhbENNRSI6ZmFsc2UsImhhc1RyYW5zZmVyIjpmYWxzZSwiaGFzVVMiOmZhbHNlLCJoYXNVU0FJbmRleCI6ZmFsc2UsImhhc1VTREVCVCI6ZmFsc2UsIm1hcmtldEF1dGgiOnsiRENFIjpmYWxzZX0sIm1hcmtldENvZGUiOiIxNjszMjsxNDQ7MTc2OzExMjs4ODs0ODsxMjg7MTY4LTE7MTg0OzIwMDsyMTY7MTA0OzEyMDsxMzY7MjMyOzU2Ozk2OzE2MDs2NDsiLCJtYXhPbkxpbmUiOjEsIm5vRGlzayI6ZmFsc2UsInByb2R1Y3RUeXBlIjoiU1VQRVJDT01NQU5EUFJPRFVDVCIsInJlZnJlc2hUb2tlbkV4cGlyZWRUaW1lIjoiMjAyNS0wNy0xMCAxNTozOToyNSIsInNlc3NzaW9uIjoiM2JmNzgxOGRkOWJjMmYwNzE1MDhlOGFhNjEyZTFkNDYiLCJzaWRJbmZvIjp7fSwidHJhbnNBdXRoIjpmYWxzZSwidWlkIjoiNzg4NDkwNTM1IiwidXNlclR5cGUiOiJPRkZJQ0lBTCIsIndpZmluZExpbWl0TWFwIjp7fX19.5D9254C02582FC905CDB2FE282A12ACA493108B2D6F92ACF56C3B9CB46080410"

local access_token=nil
local req_header = e15Api.c.ext.o.CreateValue();
local qry_depth_params = e15Api.c.ext.o.CreateString();

e15Api.c.value.api.SetSS(req_header,"Content-Type","application/json");
e15Api.c.value.api.SetSS(req_header,"ifindlang","cn");


function GetDepthValue(node,name,type)

	local va = e15Api.c.value.api.ValueS(node,name);
	if va == nil then
		return 0
	end

	local v = e15Api.c.ext.v.At(va,0);
	if v == nil then
		return 0
	end

	local ret = 0
	if type == 2 then
		ret = e15Api.c.value.api.GetDouble(v)
		return ret
	end
	if type == 1 then
		ret = (e15Api.c.value.api.GetDouble(v) + 0.000000000000001)*10000
		return ret
	end
	if type == 3 then
		local s = e15Api.c.value.api.GetString(v);
		ret = e15Api.c.ext.s.DateTime(s);
		return ret
	end
	return 0
end

function on_depth_item(id,node,grp)
	if id == nil then
		return
	end
	if node == nil then
		return
	end

	local item = e15Api.c.value.api.InsertS(grp,id)

	local depth = e15Api.c.value.api.SetSS(item,"depth","");
	local s = e15Api.c.value.api.GetString(depth);
	e15Api.c.str.api.resize(s,t_depth_size,0);

	local depth = ffi.cast("MarketDepthData2*",e15Api.c.str.api.c_str(s));

	depth.base.nPrice = GetDepthValue(node,"latest",1); --,info->depth.base.nPrice

	depth.base.iVolume = GetDepthValue(node,"volume",2); --,info->depth.base.iVolume
	depth.base.iTurnover = GetDepthValue(node,"amount",2); --,info->depth.base.iTurnover

	depth.base.dyn.HighestPrice = GetDepthValue(node,"high",1); --info->depth.base.dyn.HighestPrice
	depth.base.dyn.LowestPrice = GetDepthValue(node,"low",1); --info->depth.base.dyn.LowestPrice
	depth.fix.OpenPrice = GetDepthValue(node,"open",1); --info->depth.fix.OpenPrice
	depth.fix.PreClose = GetDepthValue(node,"preClose",1); --info->depth.fix.PreClose

    --tradeDate,tradeTime,preClose,open,high,low,latest,latestVolume,avgPrice,latestAmount,upperLimit,downLimit,amount,volume,bid1,ask1,bidSize1,askSize1
    depth.base.nActionDay = GetDepthValue(node,"tradeDate",3)
	depth.base.nTradeDay = depth.base.nActionDay
	depth.base.nTime = GetDepthValue(node,"tradeTime",3) * 1000

	depth.base.dyn.AveragePrice = GetDepthValue(node,"avgPrice",1);
	depth.base.dyn.HighestPrice = GetDepthValue(node,"high",1);
	depth.base.dyn.LowestPrice = GetDepthValue(node,"low",1);
	depth.base.dyn.UpperLimitPrice = GetDepthValue(node,"upperLimit",1);
	depth.base.dyn.LowerLimitPrice = GetDepthValue(node,"downLimit",1);

	--bid1,ask1,bidSize1,askSize1
	depth.base.bid_ask.Bid = GetDepthValue(node,"bid1",1);
    depth.base.bid_ask.Ask = GetDepthValue(node,"ask1",1);
    depth.base.bid_ask.BidVolume = GetDepthValue(node,"bidSize1",2);
    depth.base.bid_ask.AskVolume = GetDepthValue(node,"askSize1",2);

	depth.fix.PreSettlementPrice = depth.fix.PreClose
end

function do_parse_depth(json)
	e15Api.c.ext.v.json_decode(glue.cache.resp,json);

	local t = e15Api.c.value.api.ValueS(glue.cache.resp,"tables");
	if t == nil then
		print("get_access_token error")
		return ;
	end
    --e15Api.c.value.api.Print(t,0);
	local cnt = e15Api.c.value.api.Count(t);
	if cnt < 1 then
		return
	end
	local item = nil
	local id = nil;
	local data = nil
	local depth_array = e15Api.c.ext.o.CreateValue();

	local i = 0;
	repeat
		item = e15Api.c.ext.v.At(t,i);
        --e15Api.c.value.api.Print(item,0);
        if item ~= nil then
    		id = e15Api.c.value.api.BytesS(item,"thscode",nil);
	    	data = e15Api.c.value.api.ValueS(item,"table");
		    on_depth_item(id,data,depth_array)
        end
		i = i + 1
	until( i >= cnt)

	--print("do_parse_depth cnt = ",cnt)
    glue.api.service.Dispatch(glue,10000,cnt,depth_array);
end

function qry_depth(msg)
	if subscribe_list == nil then
		return
	end

	http_req.api.Post(http_req,"https://quantapi.51ifind.com/api/v1/real_time_quotation",req_header,qry_depth_params);
	local ptr = e15.WaitSyncCall(glue);

	local resp = ffi.cast(t_http_response_ptr,ptr);
    if resp.status == 200 then
		do_parse_depth(resp.data)
	else 
		print(resp.status);
		e15Api.c.ext.s.Printf(resp.data);
	end
end

function get_access_token(msg)
	--access_token
	e15Api.c.value.api.SetSS(req_header,"refresh_token",refresh_token);
	http_req.api.Get(http_req,"https://quantapi.51ifind.com/api/v1/get_access_token",req_header,nil);
	local ptr = e15.WaitSyncCall(glue);
	local resp = ffi.cast(t_http_response_ptr,ptr);
    if resp.status == 200 then
		e15Api.c.ext.v.json_decode(glue.cache.resp,resp.data);		
--		e15Api.c.value.api.Print(glue.cache.resp,0);

		local data = e15Api.c.value.api.ValueS(glue.cache.resp,"data");
		if data == nil then
			print("get_access_token error")
			return ;
		end

		access_token = e15Api.c.value.api.BytesS(data,"access_token",nil);
		if access_token == nil then
			print("get_access_token error 2")
			return ;
		end
--		print("get_access_token =", ffi.string(access_token))
		e15Api.c.value.api.SetSS(req_header,"access_token",access_token);
	else 
		print(resp.status);
		e15Api.c.ext.s.Printf(resp.data);
	end
--	print("get_access_token 4")
end

function do_http_init(msg)
	get_access_token(msg)
	e15Api.c.value.api.RemoveS(req_header,"refresh_token");
	glue.api.service.Dispatch(glue,10001,1,nil);
end

function do_http_login(msg)
	print("do_http_login $$$$$$$$$$$$")

	glue.api.service.Dispatch(glue,10002,1,nil);
end

function qry_instrument(msg)
    print("qry_instrument ... ")
	e15Api.c.str.api.Sprintf(glue.cache.s,[[
{"reportname":"p03291","functionpara":{"date":"%u","blockname":"001005010","iv_type":"allcontract"},"outputpara":"p03291_f002,p03291_f003"}
]],
	msg.cmd.receiver.id
	);

	http_req.api.Post(http_req,"https://quantapi.51ifind.com/api/v1/data_pool",req_header,glue.cache.s);
	local ptr = e15.WaitSyncCall(glue);

	local resp = ffi.cast(t_http_response_ptr,ptr);
    if resp.status == 200 then
		e15Api.c.ext.v.json_decode(glue.cache.resp,resp.data);
		local t_list = e15Api.c.value.api.ValueS(glue.cache.resp,"tables");
		if t_list == nil then
			return
		end
		local t0 = e15Api.c.ext.v.At(t_list,0);
		if t0 == nil then		
			e15Api.c.value.api.Print(glue.cache.resp,0)
			return
		end

		local t = e15Api.c.value.api.ValueS(t0,"table");
		if t == nil then
			print("qry_instrument err 02");
			return
		end
		local id_list = e15Api.c.value.api.ValueS(t,"p03291_f002");
		local name_list = e15Api.c.value.api.ValueS(t,"p03291_f003");

		if id_list == nil then
			print("qry_instrument err 03");
			return
		end
		if name_list == nil then
			print("qry_instrument err 04");
			return
		end
	
		local cnt = e15Api.c.value.api.Count(id_list) -1;
		if cnt < 0 then
			print("qry_instrument err 05");
			return
		end

		local id = nil
		local name = nil
		local item = nil
		local id_ptr = nil;
		local name_ptr = nil

		local depth_array = e15Api.c.ext.o.CreateValue();
		local i = 0
		repeat
			id = e15Api.c.ext.v.At(id_list,i);
			name = e15Api.c.ext.v.At(name_list,i);

			id_ptr = e15Api.c.value.api.GetBytes(id,nil);
			name_ptr = e15Api.c.value.api.GetBytes(name,nil);

			item = e15Api.c.value.api.InsertS(depth_array,id_ptr)
			e15Api.c.value.api.SetSS(item,"name",name_ptr);
			e15Api.c.value.api.SetSS(item,"ex",id_ptr + 7);
			i = i+1
		until (i>= cnt)

		glue.api.service.Dispatch(glue,10003,cnt,depth_array);

	else 
		print(resp.status);
		e15Api.c.ext.s.Printf(resp.data);
	end
end

----------------------主循环处理-----------------------------
while( true )
do
	e15.WaitMsg(glue);
	local msg = glue.api.msg.GetMsg(glue);
	if msg == nil then
		print("脚本执行完成")
		break;
	end

	repeat
		if msg.msg_ext == 0 then
			qry_depth(msg)
			break;
		end
		if msg.msg_ext == 1 then
			--初始化
			do_http_init(msg)
			break;
		end
		if msg.msg_ext == 2 then
			do_http_login(msg)
			break;
		end
		if msg.msg_ext == 3 then 
			--交易日切换
			get_access_token(msg)
			qry_instrument(msg)
			break;
		end
		if msg.msg_ext == 4 then
			--查合约
			if access_token == nil then
				get_access_token(msg)
			end
			qry_instrument(msg)
			break;
		end
		if msg.msg_ext == 5 then
			--订阅关系
			print("msg.msg_ext = 5")
			e15Api.c.ext.o.Delete(subscribe_list);
			subscribe_list = msg.json.data;
			msg.json.data = nil
			local ins_list = e15Api.c.str.api.c_str(subscribe_list)
--"indicators":"tradeDate,tradeTime,preClose,open,high,low,latest,latestVolume,avgPrice,latestAmount,upperLimit,downLimit,amount,volume,bid1,ask1,bidSize1,askSize1",			
			e15Api.c.str.api.Sprintf(qry_depth_params,[[
				{
				"indicators":"tradeDate,tradeTime,preClose,open,high,low,latest,latestVolume,avgPrice,latestAmount,upperLimit,downLimit,amount,volume,bid1,ask1,bidSize1,askSize1",
				"codes":"%s"
				}
			]],
				ins_list
			);
			--可以启动1次查询
			qry_depth(msg)
			break;
		end
	until(true)
end

print("exit")

e15Api.c.ext.o.Delete(subscribe_list);
e15Api.c.ext.o.Delete(req_header);
net_tools.DeleteHttpClient(http_req)
