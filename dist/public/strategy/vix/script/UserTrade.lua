function StrategyUser:doOpenTrade(data,helper,dir,price,index)
	local trade = ffi.NULL
	stop_lost = 15*helper.bundle.ins.info.product.price_tick

	if dir > 0 then
		trade = data.trade.buy[index]
		trade.trade.uuid.Direct = 1
		trade.raw_stop =  price - stop_lost
	else
		trade = data.trade.sell[index]
		trade.trade.uuid.Direct = -1
		trade.raw_stop = price + stop_lost
	end
	
	data.seq = data.seq+1

	trade.dir = dir
	trade.top_profit = 0
	trade.profit = 0
	trade.profit_back = 0
	trade.profit_back_max = 0
	trade.open_price = price
	trade.top_value = price
	trade.raw_price = price

	trade.trade.uuid.date = helper.data.depth.base.nTradeDay
	trade.trade.uuid.time = helper.data.depth.base.nTime
	trade.trade.uuid.level = 1
	trade.trade.uuid.overweight = 0

	trade.stop_profit = 20*helper.bundle.ins.info.product.price_tick
	trade.trade.uuid.seq = data.seq
	trade.trade.uuid.strategy = helper.api.strategy_id
	helper.api.user.OpenTask(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price,dir,0,1)
end

function StrategyUser:doChangeBuyOpenPrice(cls,data,helper,price,index)
	trade = data.trade.buy[index]
	helper.api.user.ChangeOpenPrice(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price)
end

function StrategyUser:doChangeSellOpenPrice(cls,data,helper,price,index)
	trade = data.trade.sell[index]
	helper.api.user.ChangeOpenPrice(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price)
end

function StrategyUser:doChangeBuyClosePrice(cls,data,helper,price,index)
	trade = data.trade.buy[index]
	helper.api.user.ChangeClosePrice(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price)
end

function StrategyUser:doChangeSellClosePrice(cls,data,helper,price,index)
	trade = data.trade.sell[index]
	helper.api.user.ChangeClosePrice(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price)
end

function StrategyUser:doCancelOpen(cls,data,helper,trade)
	helper.api.user.CancelOpen(helper.trade.user,helper.bundle.ins,trade.trade.uuid)
end

function StrategyUser:doCloseTradeItem(cls,data,helper,price,trade)
	helper.api.user.CloseTask(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price,0,1) --全部平仓#挂单
end

function StrategyUser:doCloseTrade(cls,data,helper,price,direct,index)
	if direct > 0 then
		StrategyUser:doCloseTradeItem(data,helper,price,data.trade.buy[index])
	else
		StrategyUser:doCloseTradeItem(data,helper,price,data.trade.sell[index])
	end
end