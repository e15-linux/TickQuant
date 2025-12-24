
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
    if msg.level ~= nil then
        StrategyLua:DeInit(msg);
        msg.level = nil;
    end

    msg.level = ffi.cast("StrategyLevelData**", e15Api.sys.AllocArray(msg.init.level_cnt,ffi.sizeof("StrategyLevelData") ) );
    
    print("StrategyLua:OnInit",msg.init.level_cnt)

    for i=0, msg.init.level_cnt-1 do
        msg.level[i].index = i

        StrategyLua:InitTrade( msg, msg.level[i] )

        msg.level[i].k_ATR = 0;
        msg.level[i].pbx4_pbx6_dir = 0
    end
    return 1;
end

function StrategyLua:DeInit( msg )
    for i=0, msg.init.level_cnt-1 do
        msg.level[i].index = i

        e15Api.sys.FreeArray(msg.level[i].trade.buy,trade_max_cnt)
        e15Api.sys.FreeArray(msg.level[i].trade.sell,trade_max_cnt)
        msg.api.strategy.FreeTradeApiData(msg.level[i].trade.data)
        msg.level[i].trade.data = nil;
        
        msg.level[i].trade.dir = 0;

        e15Api.sys.FreeArray(msg.level,msg.init.level_cnt)
    end
    e15Api.sys.FreeArray(msg.level,msg.init.level_cnt)
    msg.level = nil;
    return 1;
end

-----------------------------------------------------
--收到tick行情数据 E15_StrategyMarketData * 
function StrategyLua:OnDepth( msg )
    --print("StrategyLua:OnDepth")
	-- if msg.bundle.ins.info.base.master_flag == 0 then
	-- 	return 0;
	-- end
    -- 只在 15分钟级别开仓
    -- StrategyLevel:OnDepth(msg.level[0],msg)
    StrategyLevel:OnDepth(msg.level[1],msg)
    return 1;
end

--收到tick行情数据 E15_StrategyMarketData * 
function StrategyLua:OnMinBlockDepth( msg )
    --print("StrategyLua:OnDepth")
	-- if msg.bundle.ins.info.base.master_flag == 0 then
	-- 	return 0;
	-- end
    -- StrategyLevel:OnMinBlockDepth(msg.level[0],msg)
    StrategyLevel:OnMinBlockDepth(msg.level[1],msg)
    return 1;
end

--收到K线/指标数据
function StrategyLua:OnDia( m )
	-- if m.bundle.ins.info.base.master_flag == 0 then
	-- 	return 0;
	-- end
    if m.data.di.type.parent_index == 0 then
        --data，处理K线，PBX
        local level = m.level[m.data.di.type.type_index - 1]
        if level == nil then
            local ins_id = ffi.string(m.bundle.ins.nick_id)
            print(ins_id,m.data.di.type.parent_index,"DiaData 没有初始化级别对象")
            return 0
        end

        level.dia_uuid = m.data.di.data.uuid;
        
        if  m.data.di.data._state ~= 2 then
            --print("Dia 未完成 ",m.di.data._state)
            return 0;
        end
        StrategyLevel:OnData(level,m,m.data.di.kdata)
    end
    return 1;
end

StrategyLuaObj = StrategyLua()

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
            if msg.msg_ext == 1 then
                msg.ret = StrategyLua:OnDia(msg.app_msg);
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
                -- OnDominantChange
                msg.ret = 1
                -- if msg.app_msg.bundle.ins.info.base.master_flag == 1 then
                --     msg.ret = 1; --主力合约，ret = 1表示需要该合约行情
                -- else
                --     for i=0, msg.app_msg.init.level_cnt-1 do
                --         if msg.app_msg.level[i].trade.dir ~= 0 then
                --             --还有持仓
                --             msg.ret = 1;
                --             break;
                --         end
                --     end
                -- end
                --if 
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
            --Enable
            local dir = ffi.string(e15Api.cxx.str.api.c_str(msg.app_msg.s))
            --hotfix_in_dir(dir);
            package.loaded["StrategyLevel"] = nil
            package.loaded["StrategyCore"] = nil
            package.loaded["StrategyTrade"] = nil
            require("StrategyLevel")
            break;
        end
	until(true)
end
