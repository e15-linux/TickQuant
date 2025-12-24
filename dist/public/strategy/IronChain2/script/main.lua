

require("StrategyLevel")

-----------------------------------------------------
StrategyLua = class(
    "StrategyLua",
    StrategyPlugin,
    function (self)
    end
)

function StrategyLua:OnInit( msg )
    if msg.level ~= nil then
        StrategyLua:DeInit(msg);
        msg.level = nil;
    end

    msg.level = ffi.cast("StrategyLevelData**", e15Api.sys.AllocArray(msg.init.level_cnt,ffi.sizeof("StrategyLevelData") ) );
    
    for i=0, msg.init.level_cnt-1 do
        msg.level[i].index = i+1
        msg.level[i].trade_buy =  ffi.cast(t_StrategyPosition_ptr,e15Api.sys.Alloc(ffi.sizeof("StrategyPosition")) )
        msg.level[i].trade_sell = ffi.cast(t_StrategyPosition_ptr,e15Api.sys.Alloc(ffi.sizeof("StrategyPosition")) )

        msg.level[i].trade_buy.trade = msg.api.strategy.AllocTradeApiData(1);
        msg.level[i].trade_sell.trade = msg.api.strategy.AllocTradeApiData(1);

        msg.level[i].latest_k_24 = e15Api.cxx.ext.o.CreateQueue(0);
        msg.level[i].k_ATR = 0;
        msg.level[i].up_c.type = 0;
        msg.level[i].up_c.left = nil;
        msg.level[i].up_c.middle = nil;
        msg.level[i].up_c.right = nil;
        msg.level[i].up_c.ref_enable = 0
        msg.level[i].k_close_pre = 0

        msg.level[i].down_c.type = 0;
        msg.level[i].down_c.left = nil;
        msg.level[i].down_c.middle = nil;
        msg.level[i].down_c.right = nil;    
        msg.level[i].down_c.ref_enable = 0

        msg.level[i].current_k = nil;
        msg.level[i].pre_k = nil;
        msg.level[i].pre_k2 = nil;

        msg.level[i].bi_down = 0
        msg.level[i].bi_up = 0

        msg.level[i].pbx_red_index = 0
        msg.level[i].pbx_green_index = 0

        msg.level[i].pbx_red_lost = 0
        msg.level[i].pbx_green_lost = 0
        
        msg.level[i].pbx_red_disable = 0
        msg.level[i].pbx_green_disable = 0
    end
    return 1;
end

function StrategyLua:DeInit( msg )
    for i=0, msg.init.level_cnt-1 do
        msg.level[i].index = i+1
        
        e15Api.cxx.ext.o.Delete(msg.level[i].latest_k_24)
        msg.level[i].latest_k_24 = nil;
        msg.api.strategy.FreeTradeApiData(msg.level[i].trade_buy.trade)
        msg.level[i].trade_buy.trade = nil;
        msg.api.strategy.FreeTradeApiData(msg.level[i].trade_sell.trade)
        msg.level[i].trade_sell.trade = nil;
        e15Api.sys.Free(msg.level[i].trade_buy)
        msg.level[i].trade_buy = nil;
        e15Api.sys.Free(msg.level[i].trade_sell)
        msg.level[i].trade_sell = nil;

    end
    e15Api.sys.FreeArray(msg.level,msg.init.level_cnt)
    msg.level = nil;
    return 1;
end

-----------------------------------------------------
--收到tick行情数据 E15_StrategyMarketData * 
function StrategyLua:OnDepth( msg )
    for i=0, msg.init.level_cnt-1 do
        StrategyLevel:OnDepth(msg.level[i],msg)
    end
    return 1;
end

--收到K线/指标数据
function StrategyLua:OnDia( m )
    if m.data.di.type.parent_index ~= 0 then
        -- 单独的tag只有笔
        --tag 
        local level = m.level[m.data.di.type.parent_index - 1]
        if level == nil then
            local ins_id = ffi.string(m.bundle.ins.nick_id)
            print(ins_id,m.data.di.type.parent_index,"DiaTag 没有初始化级别对象")
            return 0
        end
        StrategyLevel:OnBi(level,m.data.di)
    else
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

        local kdata = ffi.cast("DiaKline*", m.data.di.ext);
        StrategyLevel:OnData(level,m,kdata)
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

    local strategy_msg = ffi.cast("lua_Strategy_Msg*",msg.app_msg)
	
	repeat
		if msg.msg_type == 0 then
            if msg.msg_ext == 0 then
                --depth
                msg.ret = StrategyLua:OnDepth(strategy_msg);
                break;
            end
            msg.ret = StrategyLua:OnDia(strategy_msg);
			break;
		end

		if msg.msg_type == 1 then
			if msg.msg_ext == 0 then
                msg.ret = StrategyLua:OnInit( strategy_msg )
                break;
            end
            if msg.msg_ext == 5 then
                msg.ret = StrategyLua:OnInit( strategy_msg )
                break;
            end
            if msg.msg_ext == 6 then
                msg.ret = StrategyLua:DeInit( strategy_msg )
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
                break;
            end
            if msg.msg_ext == 4 then
                --Enable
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
	until(true)
end
