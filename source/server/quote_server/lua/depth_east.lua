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

function on_depth_item(k,node,grp)
	local id = e15Api.c.value.api.BytesS(node,"f12",nil);
	local name = e15Api.c.value.api.BytesS(node,"f14",nil);
	local ex = e15Api.c.value.api.BaseS(node,"f13");
	--print("f13 = ",ex)

	local item = e15Api.c.value.api.InsertS(grp,id)
	e15Api.c.value.api.SetSS(item,"name",name);
	--print( ffi.string(id),ffi.string(name), id[0] )
	if ex == 0 then
		--print( ffi.string(id),ffi.string(name), id[0] )
		e15Api.c.value.api.SetSS(item,"ex","SZ");
		if id[0] == 48 or id[0] == 51 then 
			e15Api.c.value.api.SetSS(item,"ex","SZ");
		else
			e15Api.c.value.api.SetSS(item,"ex","BJ");
--			print("BJ" , ffi.string(id),ffi.string(name))
		end
	else
		--目前区分不了北交,可根据数字头来看，上证都为6,北交4,8等都有
		e15Api.c.value.api.SetSS(item,"ex","SH");
	end

	local depth = e15Api.c.value.api.SetSS(item,"depth","");
	local s = e15Api.c.value.api.GetString(depth);
	e15Api.c.str.api.resize(s,t_depth_size,0);

	local depth = ffi.cast("MarketDepthData2*",e15Api.c.str.api.c_str(s));

	depth.base.nPrice = GetDepthValue(node,"f2",1); --,info->depth.base.nPrice
	depth.base.iVolume = GetDepthValue(node,"f5",2); --,info->depth.base.iVolume
	depth.base.iTurnover = GetDepthValue(node,"f6",1); --,info->depth.base.iTurnover

	depth.base.dyn.HighestPrice = GetDepthValue(node,"f15",1); --info->depth.base.dyn.HighestPrice
	depth.base.dyn.LowestPrice = GetDepthValue(node,"f16",1); --info->depth.base.dyn.LowestPrice
	
	depth.base.bid_ask.Bid = GetDepthValue(node,"f31",1);
	depth.base.bid_ask.Ask = GetDepthValue(node,"f32",1);

	local vol = GetDepthValue(node,"f30",2)
	if vol < 0 then
		vol = math.random()*100
	end
	local dbl1 = math.random() + 0.5 
	local dbl2 = math.random() + 0.5 
	depth.base.bid_ask.BidVolume = vol * dbl1 + 1
	depth.base.bid_ask.AskVolume = vol * dbl2 + 1
	
	depth.fix.OpenPrice = GetDepthValue(node,"f17",1); --info->depth.fix.OpenPrice
	depth.fix.PreClose = GetDepthValue(node,"f18",1); --info->depth.fix.PreClose
	
	depth.fix.PreSettlementPrice = depth.fix.PreClose
end

local params_east = 
[[
	{
		cb: "jQuery37103840904073796021_17404602726442",
		pn: 1,
		pz: 20,
		np: 1,
		fltt: 1,
		invt: 2,
		fs: "m:10",
		fields: "f2,f5,f6,f12,f13,f14,f15,f16,f17,f18,f30,f31,f32",
		fid: "f3",
		po: 1,
		dect: 1,
		ut: "fa5fd1943c7b386f172d6893dbfba10b",
		wbp2u: "|0|0|0|web"
	}
]]

local params_array = {
	stock={
		fltt=2,
		fs="m:0+t:6,m:0+t:80,m:1+t:2,m:1+t:23,m:0+t:81+s:2048"
	},
	etf_sh={
		fltt=1,
		fs="m:10"
	},
	etf_sz={
		fltt=1,
		fs="m:12"
	}
}

function do_init_http_params(params,page_index,page_size,id)
	e15Api.c.value.api.Json_decode(glue.cache.req,params_east,#params_east);
	e15Api.c.value.api.SetSI(glue.cache.req,"pn",page_index);
	e15Api.c.value.api.SetSI(glue.cache.req,"pz",page_size);

	e15Api.c.value.api.SetSI(glue.cache.req,"fltt",params.fltt);
	e15Api.c.value.api.SetSS(glue.cache.req,"fs",params.fs);
	e15Api.c.value.api.SetSI(glue.cache.req,"_",id);

	e15Api.c.str.api.Strcpy(glue.cache.s,"http://push2.eastmoney.com/api/qt/clist/get?");
	e15Api.c.value.api.toUrl(glue.cache.req,glue.cache.s);
end

function try_http_req_once(msg,params,depth_array)
	local total_cnt = -9;
	local resp_cnt = 0;
	local page_index = 1

	repeat
		--目前服务器限制了返回数量 为200条
		do_init_http_params(params,page_index,200,msg.cmd.receiver.id)
		page_index = page_index + 1

		url = e15Api.c.str.api.c_str(glue.cache.s);
		http_req.api.Get(http_req,url,nil,nil);
		ptr = e15.WaitSyncCall(glue);
	
		local resp = ffi.cast(t_http_response_ptr,ptr);
		if resp.status ~= 200 then
			print(resp.status);
			e15Api.c.ext.s.Printf(resp.data);
			break;
		end

		local ptr = e15Api.c.str.api.c_str(resp.data) + 42
		local len = e15Api.c.str.api.length(resp.data)
		len = len - 42
	
		e15Api.c.value.api.Json_decode(glue.cache.resp,ptr,len);
	
		local data = e15Api.c.value.api.ValueS(glue.cache.resp,"data");
		if data == nil then
			break;
		end
	
		--e15Api.c.value.api.Print(data,0)
		total_cnt = e15Api.c.value.api.BaseS(data,"total");
		--print("total_cnt=",total_cnt)
		local diff = e15Api.c.value.api.ValueS(data,"diff");
		if diff == nil then
			break;
		end

		local cnt = value_Each(e15Api,diff,on_depth_item,depth_array)
		if cnt < 1 then
			break
		end
		resp_cnt = resp_cnt + cnt
	until(resp_cnt >= total_cnt)

	--print("resp_cnt = ",resp_cnt , "total_cnt=",total_cnt)
	return resp_cnt;
end

function try_http_req(msg,resp_msg_id)
	local cnt = 0
	local depth_array = e15Api.c.ext.o.CreateValue();
	for key, params in pairs(params_array) do
		cnt = cnt + try_http_req_once(msg,params,depth_array)
	end

	print("cnt =",cnt)

	if cnt < 1 then
		e15Api.c.ext.o.Delete(depth_array)
		return
	end

	glue.api.service.Dispatch(glue,resp_msg_id,cnt,depth_array);
end


function do_http_init(msg)
	glue.api.service.Dispatch(glue,10001,1,nil);
end

function do_http_login(msg)
	glue.api.service.Dispatch(glue,10002,1,nil);
end

function do_tradingDay(msg)
	--
end

function GetDepthValue(node,name,type)

	local v = e15Api.c.value.api.ValueS(node,name);
	if v == nil then
		return 0
	end

	local ret = 0
	if type == 2 then
		ret = e15Api.c.value.api.GetInt64(v)
		return ret
	end
	if type == 1 then
		ret = (e15Api.c.value.api.GetDouble(v) + 0.000000000000001)*10000
		return ret
	end
	-- if type == 3 then
	-- 	ret = e15Api.c.value.api.GetInt(v)
	-- 	return ret
	-- end
	return 0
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
			try_http_req(msg,10000)
			break;
		end
		if msg.msg_ext == 1 then
			--初始化
			math.randomseed(os.time())
			do_http_init(msg)
			break;
		end
		if msg.msg_ext == 2 then
			do_http_login(msg)
			break;
		end
		if msg.msg_ext == 3 then
			do_tradingDay(msg)
			break;
		end
		if msg.msg_ext == 4 then
			--查合约
			try_http_req(msg,10003)
			break;
		end
		if msg.msg_ext == 5 then
			--订阅关系
			break;
		end
	until(true)
end

net_tools.DeleteHttpClient(http_req)
