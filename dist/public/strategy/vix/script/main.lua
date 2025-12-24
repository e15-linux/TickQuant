
require("StrategyLevel")
-----------------------------------------------------
StrategyLua = class(
    "StrategyLua",
    StrategyPlugin,
    function (self)
    end
)

function StrategyLua:InitTrade(msg, level )
    level.trade.data = msg.api.strategy.AllocTradeApiData(trade_max_cnt);
    level.trade.dir = 0;

    level.trade.buy = ffi.cast("StrategyPosition**", e15Api.sys.AllocArray(trade_max_cnt,t_StrategyPosition_size ) );
    level.trade.sell = ffi.cast("StrategyPosition**", e15Api.sys.AllocArray(trade_max_cnt,t_StrategyPosition_size ) );

    for i=0, trade_max_cnt - 1 do
        level.trade.buy[i].trade = level.trade.data.buy[i]
        level.trade.sell[i].trade = level.trade.data.sell[i]
    end
end

function StrategyLua:OnInit( msg )
    if msg.bundle.params.ins == nil then
        return 0
    end

    print("初始化合约 ",msg.bundle.ins.info.base.nick_id)

    StrategyLua:DeInit(msg)
    msg.run_data = nil

    msg.run_data = ffi.cast("StrategyRuntimeData*", e15Api.sys.Alloc(ffi.sizeof("StrategyRuntimeData") ) )
    data = msg.run_data

    data.strategy_cache.pre_day = 0
    data.strategy_cache.current_day = 0
    data.strategy_cache.data = ffi.cast("long long**",e15Api.sys.AllocArray(1,8*10240*8) ) --每天最多8万个tick,每个factor大小8字节
    data.strategy_cache.data_index = 0

    data.trade.data = msg.api.strategy.AllocTradeApiData(1)
    data.trade.buy = ffi.cast("StrategyPosition**", e15Api.sys.AllocArray(1,t_StrategyPosition_size ) )
    data.trade.sell = ffi.cast("StrategyPosition**", e15Api.sys.AllocArray(1,t_StrategyPosition_size ) )
    data.trade.buy[0].trade = data.trade.data.buy[0]
    data.trade.sell[0].trade = data.trade.data.sell[0]

    data.trade.dir = 0
    return 1;
end

function StrategyLua:DeInit( msg )
    if msg.run_data == nil then
        return 1
    end
    
    E15_GlueData.e15Api.sys.FreeArray(msg.run_data.strategy_cache.data)
    msg.run_data.strategy_cache.data = nil

    msg.run_data.trade.buy.trade = nil
    msg.run_data.trade.sell.trade = nil
    E15_GlueData.e15Api.sys.Free(msg.run_data.trade._buy)
    msg.run_data.trade.buy = nil
    E15_GlueData.e15Api.sys.Free(msg.run_data.trade.sell)
    msg.run_data.trade.sell = nil

    msg.api.strategy.FreeTradeApiData(msg.run_data.trade.data)
    msg.run_data.trade.data = nil

    msg.run_data.trade.dir = 0

    E15_GlueData.e15Api.sys.Free(msg.run_data)
    msg.run_data = nil
    return 1
end

-----------------------------------------------------
--收到tick行情数据 E15_StrategyMarketData * 
function StrategyLua:OnDepth( msg )
    StrategyLevel:OnDepth(msg.run_data,msg)
    return 1;
end

--收到tick行情数据 E15_StrategyMarketData * 
function StrategyLua:OnMinBlockDepth( msg )
    StrategyLevel:OnMinBlockDepth(msg.run_data,msg)
    return 1;
end

--收到K线/指标数据

StrategyLuaObj = StrategyLua()

print(glue)

while( true )
do
	e15.WaitMsg(glue);
	local msg = glue.api.msg.GetMsg(glue);

	if msg == nil then
		break;
	end
	
	repeat
		if msg.msg_type == 0 then
            if msg.msg_ext == 0 then
                msg.ret = StrategyLua:OnDepth(msg.app_msg);
                break;
            end
            if msg.msg_ext == 2 then
                StrategyLua:OnMinBlockDepth(msg.app_msg);
            end
			break;
		end

		if msg.msg_type == 1 then
			if msg.msg_ext == 0 then
                msg.ret = StrategyLua:OnInit( msg.app_msg )
                print("StrategyLua:OnInit",msg.ret)
                break;
            end
            if msg.msg_ext == 5 then
                msg.ret = StrategyLua:OnInit( msg.app_msg )
                break;
            end
            if msg.msg_ext == 6 then
                msg.ret = StrategyLua:DeInit( msg.app_msg )
                break;
            end

			if msg.msg_ext == 1 then
                -- SetThread
                break;
            end
            if msg.msg_ext == 2 then
                -- OnInsRemove
                break;
            end
            if msg.msg_ext == 3 then
                msg.ret = 1
                break;
            end
            if msg.msg_ext == 4 then
                --Enable
                msg.ret = 1;
                break;
            end

            break;
		end

        --只有以交易插件运行时才有以下消息
        if msg.msg_type == 2 then
            --交易
            break;
        end
        if msg.msg_type == 3 then
            --交易所状态
            break;
        end
        if msg.msg_type == 10 then
            local dir = ffi.string(e15Api.cxx.str.api.c_str(msg.app_msg.s))
            package.loaded["StrategyLevel"] = nil
            package.loaded["StrategyCore"] = nil
            package.loaded["StrategyTrade"] = nil
            require("StrategyLevel")
            break;
        end
	until(true)
end
