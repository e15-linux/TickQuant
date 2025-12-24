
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

-- int mode;//0 删除，1:添加，2,修改
-- unsigned int dia_type; //主图类型
-- E15_StockDataUUID mark_uuid; //标记的唯一id
-- E15_StockDataUUID dia_seq; //对应主图元素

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

        msg.level[i].ref1 = ffi.cast(t_KRange_ptr,  e15Api.sys.Alloc(t_KRange_size) )
        msg.level[i].ref2 = ffi.cast(t_KRange_ptr,  e15Api.sys.Alloc(t_KRange_size) )

        msg.level[i].ref1.list = e15Api.cxx.ext.o.CreateQueue(0);    
        msg.level[i].ref2.list = e15Api.cxx.ext.o.CreateQueue(0);

        msg.level[i].k_ATR = 0;
        msg.level[i].k_cnt_total = 0

        --参考线，用于观察策略运行中的数据整理过程
        msg.level[i].mark.change = 0

        msg.level[i].mark.info.mode = 2
        msg.level[i].mark.info.dia_type = i+1
        msg.level[i].mark.info.mark_uuid.uuid = 0
        msg.level[i].mark.info.dia_seq.uuid = 0

        msg.level[i].mark.data = e15Api.cxx.ext.o.CreateValue();
        --最多有三个点的价格标记
        --最多有3个点组成的2条线段
        local v = e15Api.cxx.value.api.InsertS(msg.level[i].mark.data,"data");

        p = e15Api.cxx.value.api.InsertAt(v,-1);
        msg.level[i].mark.p1.hide = e15Api.cxx.value.api.InsertS(p,"hide");
        msg.level[i].mark.p1.color = e15Api.cxx.value.api.InsertS(p,"color");

        msg.level[i].mark.p1.msg_v = e15Api.cxx.value.api.SetSS(p,"msg","");
        msg.level[i].mark.p1.msg_s = e15Api.cxx.value.api.GetString(msg.level[i].mark.p1.msg_v)

        msg.level[i].mark.p1.x = e15Api.cxx.value.api.InsertS(p,"x");
        msg.level[i].mark.p1.y = e15Api.cxx.value.api.InsertS(p,"y");

        p = e15Api.cxx.value.api.InsertAt(v,-1);
        msg.level[i].mark.p2.hide = e15Api.cxx.value.api.InsertS(p,"hide");
        msg.level[i].mark.p2.color = e15Api.cxx.value.api.InsertS(p,"color");
        msg.level[i].mark.p2.msg_v = e15Api.cxx.value.api.SetSS(p,"msg","");
        msg.level[i].mark.p2.msg_s = e15Api.cxx.value.api.GetString(msg.level[i].mark.p2.msg_v)

        msg.level[i].mark.p2.x = e15Api.cxx.value.api.InsertS(p,"x");
        msg.level[i].mark.p2.y = e15Api.cxx.value.api.InsertS(p,"y");

        p = e15Api.cxx.value.api.InsertAt(v,-1);
        msg.level[i].mark.p3.color = e15Api.cxx.value.api.InsertS(p,"color");
        msg.level[i].mark.p3.hide = e15Api.cxx.value.api.InsertS(p,"hide");
        msg.level[i].mark.p3.msg_v = e15Api.cxx.value.api.SetSS(p,"msg","");
        msg.level[i].mark.p3.msg_s = e15Api.cxx.value.api.GetString(msg.level[i].mark.p3.msg_v)

        msg.level[i].mark.p3.x = e15Api.cxx.value.api.InsertS(p,"x");
        msg.level[i].mark.p3.y = e15Api.cxx.value.api.InsertS(p,"y");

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
        
        msg.level[i].ref1.head = nil;
        msg.level[i].ref1.tail = nil;
        e15Api.cxx.ext.o.Delete(msg.level[i].ref1.list)
        e15Api.cxx.ext.o.Delete(msg.level[i].ref2.list)

        e15Api.cxx.ext.o.Delete(msg.level[i].mark.data)

        e15Api.sys.Free(msg.level[i].ref1)
        e15Api.sys.Free(msg.level[i].ref2)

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
    for i=0, msg.init.level_cnt-1 do
        StrategyLevel:OnDepth(msg.level[i],msg)
    end
    return 1;
end

--收到tick行情数据 E15_StrategyMarketData * 
function StrategyLua:OnMinBlockDepth( msg )
    --print("StrategyLua:OnDepth")
	-- if msg.bundle.ins.info.base.master_flag == 0 then
	-- 	return 0;
	-- end
    for i=0, msg.init.level_cnt-1 do
        StrategyLevel:OnMinBlockDepth(msg.level[i],msg)
    end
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
        if level.ref1.dir == 0 then
            return 0
        end
        --辅助标记线
        if level.mark.change == 0 then
            return 0
        end
        level.mark.change = 0
        -- 生成标记内容并发送
        m.api.strategy.MarkInfoV(m.bundle,level.mark.info,level.mark.data);
    end
    return 1;
end

-- [
--     {
--         color:rgb,
--         type:"line,cycle,path,text",
--         line:{
--              p:{x:offset,y:value},线的起点，或者圆的圆心，或者文字的起点
--              p2:{x:offset,y:value}, //线的终点 当type = line时
--         },
--         cycle:{
--              p:{x:offset,y:value},
--              r:半径
--         },
--         text:{
--              msg:,//当type=text时
--              p:{x:offset,y:value}
--         }
--         path: //多个点连线组成的图像,当type == path时
--         [
--             {
--                 x:offset,
--                 y:value
--             }，
--             。。。。。。
--             {
--                 x:offset,
--                 y:value
--             }
--         ]		
--     }
-- ]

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
