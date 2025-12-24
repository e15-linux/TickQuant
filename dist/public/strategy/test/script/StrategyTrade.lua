function StrategyLevel:doOpenTrade(data,helper,dir,price,index)
	print("StrategyLevel:doOpenTrade",dir,price)
	local trade = nil
	if dir > 0 then
		trade = data.trade.buy[index];
	else
		trade = data.trade.sell[index];
	end
	if trade.trade.uuid.Direct ~= 0 then
		return
	end
	
	data.seq = data.seq+1;

	trade.info.dir = dir
	trade.info.top_profit = 0;
	trade.info.profit = 0;
	trade.info.profit_back = 0;
	trade.info.profit_back_max = 0;
	trade.info.open_price = price;
	trade.info.stop_price = data.ref1.bottom ;
	trade.info.top_value = price;

	trade.trade.uuid.date = helper.data.depth.base.nTradeDay;
	trade.trade.uuid.time = helper.data.depth.base.nTime;
	trade.trade.uuid.level = data.index;
	trade.trade.uuid.overweight = 0;
	trade.trade.uuid.Direct = dir;
	trade.trade.sig.Direct = dir;
	
	if dir > 0 then
		trade.trade.sig.signal_id.h = 1;
		trade.info.raw_stop =  data.ref1.head.ki.pbx.grey_down
		if trade.info.raw_stop > data.ref1.bottom then
			trade.info.raw_stop = data.ref1.bottom
		end
		trade.info.stop_profit = trade.info.open_price - trade.info.raw_stop
		trade.trade.sig.order_price = price + 20 *helper.bundle.ins.info.product.price_tick;
	else
		trade.trade.sig.signal_id.h = 0;
		trade.info.raw_stop =  data.ref1.head.ki.pbx.grey_up
		if trade.info.raw_stop < data.ref1.top then
			trade.info.raw_stop = data.ref1.top
		end
		trade.info.stop_profit = trade.info.raw_stop - trade.info.open_price
		trade.trade.sig.order_price = price - 20 *helper.bundle.ins.info.product.price_tick;
	end
	trade.trade.sig.strategy_price = price;
	trade.trade.uuid.seq = data.seq;
	
	trade.trade.sig.signal_id.l = trade.trade.uuid.seq;
	trade.trade.sig.stop_price = trade.info.stop_price;
	trade.trade.sig.dia_seq.uuid =  data.dia_uuid;
	trade.trade.sig.tick_seq.uuid = helper.data.depth.base.uuid;
	helper.api.strategy.OpenTask(helper.bundle,  trade.trade , data.dia_type , nil);
end

function StrategyLevel:doCloseTradeItem(data,helper,price,trade)
	if trade.trade.id.l == 0 then
		return;
	end

	trade.info.dir = 0;
	--平仓
	trade.trade.sig.order_price = 0;
	trade.trade.sig.volume = 0;     --//全部平仓
	trade.trade.sig.trade_mode = 2; --//立即对价成交
	trade.trade.sig.strategy_price = price;
	trade.trade.sig.tick_seq.uuid = helper.data.depth.base.uuid;
	trade.trade.sig.dia_seq.uuid = data.dia_uuid;
	trade.trade.uuid.Direct = 0;

	helper.api.strategy.CloseTask(helper.bundle,trade.trade,data.dia_type,nil);
	trade.trade.id.id = 0;
end

function StrategyLevel:doCloseTrade(data,helper,price,direct,index)
	if direct > 0 then
		doCloseTradeItem(data,helper,price,data.trade.buy[index])
	else
		doCloseTradeItem(data,helper,price,data.trade.sell[index])
	end
end
