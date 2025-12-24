require("public")

StrategyPlugin = class(
    "StrategyPlugin",
    nil,
    function (self)
        self.level_cnt = 0;
    end
)-----------------------------------------------------
--收到tick行情数据 E15_StrategyMarketData * 
function StrategyPlugin:OnDepth(ptr)
    local m = ffi.cast("E15_StrategyMarketData*",ptr)
    print(ffi.string(m.bundle.ins.nick_id), m.depth.base.nActionDay,m.depth.base.nTime,m.depth.base.nPrice)
end

--收到K线/指标数据
function StrategyPlugin:OnDia(ptr)
--    local m = ffi.cast("E15_StrategyMarketData*",ptr)
end

-----------------------------------------------------
--当合约过期被删除时 E15_StrategyBundle * bundle
function StrategyPlugin:OnInsRemove(ptr)
    print("StrategyPlugin:OnInsRemove")
--    local bundle = ffi.cast("E15_StrategyBundle*",ptr)
    return 0;
end

--指定合约主力切换时
function StrategyPlugin:OnDominantChange(ptr)
    print("StrategyPlugin:OnDominantChange")
    local bundle = ffi.cast("E15_StrategyBundle*",ptr)
    return 1;
end

--是否允许合约使用本策略 E15_StrategyDominant * 
function StrategyPlugin:Enable(ptr)
    print("StrategyPlugin:Enable")
    local data = ffi.cast("E15_StrategyDominant*",ptr) 
    return 1;
end

--合约初始化 E15_StrategyInitInfo * info
function StrategyPlugin:OnInit(ptr)
    print("!!!!!!!!!!!!!!!! StrategyPlugin:OnInit")
    local info = ffi.cast("E15_StrategyInitInfo *",ptr);
    print( "StrategyPlugin:OnInit ", ffi.string(info.bundle.ins.nick_id) );
    return 1;
end

function StrategyPlugin:OnReInit(ptr)
    local info = ffi.cast("E15_StrategyInitInfo *",ptr);
    print( "StrategyPlugin:OnReInit ", ffi.string(info.bundle.ins.nick_id) );
    return 1;
end
--合约释放 E15_StrategyBundle * bundle
function StrategyPlugin:DeInit( ptr)
    --local info = ffi.cast("E15_StrategyInitInfo *",ptr);
    return 1;
end

-----------------------------------------------------
--用户命令接口，E15_String * s 
function StrategyPlugin:Cmd(ptr)
--    local s = ffi.cast("E15_String *",ptr);
--  local str = e15Api.cxx.api.c_str(s);
--    ffi.C.printf("StrategyPlugin:Cmd(%s)\n",str);
    return 0;
end

--指定合约的线程hash值，用来同步线程，
function StrategyPlugin:SetThread(ptr)
    return 0;
end

-----------------------------------------------------

--以下接口，当有账户配置时才有用，暂时未实现

--登录成功（当有账户绑定时）
function StrategyPlugin:OnLoginOk()
    return ;
end

--撤单
function StrategyPlugin:OnCancel()
    return ;
end

--持仓信息变更
function StrategyPlugin:OnPositionChange()
    return 0;
end

--开仓失败
function StrategyPlugin:OnOpenFailed()
    return 1;
end

--开仓成交
function StrategyPlugin:OnOpenTrade()
    return 1;
end

--平仓成交
function StrategyPlugin:OnCloseFailed()
    return 1;
end

--开仓完成
function StrategyPlugin:OnOpenFinish()
    return 1;
end

--任务完成
function StrategyPlugin:OnTaskFinish()
    return 1;
end

--开盘
function StrategyPlugin:OnOpenQuotation()
    return 1;
end

--收盘
function StrategyPlugin:OnCloseQuotation()
    return 1;
end

--交易所时间
function StrategyPlugin:OnExchangerTime()
    return 1;
end

--交易所时间同步定时器
function StrategyPlugin:OnSyncTimer()
    return 1;
end

--高速定时器驱动
function StrategyPlugin:OnHighSpeedDriver()
    return 1;
end

return StrategyPlugin
