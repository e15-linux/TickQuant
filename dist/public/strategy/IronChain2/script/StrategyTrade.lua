function StrategyLevel:doOpen(data,helper,price,type)
	local trade = data.trade_buy;
	
	if price < 0 then
		trade = data.trade_sell;
	end
	
	if trade.dir ~= 0 then
		return;
	end

	trade.top_profit = 0;
	trade.profit = 0;
	trade.profit_back = 0;

	trade.trade[0].uuid.date = helper.data.depth.base.nTradeDay;
	trade.trade[0].uuid.time = helper.data.depth.base.nTime;
	trade.trade[0].uuid.level = data.index;
	trade.trade[0].uuid.overweight = 0;

	trade.top_right = 0;
	trade.total_index = 0;
	trade.profit_back_max = 0;

	if price > 0 then
		trade.pbx46_top = data.current_k.ki.pbx_46_max;
		trade.top_k_value = data.current_k.ki.kline.max_item.price;

		trade.dir = 1;
		trade.trade[0].uuid.Direct = 1;
		trade.open_price = price;
		trade.raw_price = price;

		trade.pbx46_max_open = data.down_c.middle.ki.pbx_46_max;
		
		trade.stop_price = data.bi_down
		--data.down_c.middle.ki.kline.min_item.price;

		if data.down_c.middle.ki.pbx24 < trade.stop_price then
			trade.stop_price = data.down_c.middle.ki.pbx24*2 - data.down_c.middle.ki.kline.min_item.price;
		end
		
		trade.trade[0].sig.Direct = 1;
		trade.trade[0].sig.signal_id.h = 1;
		trade.trade[0].sig.order_price = price + 20 *helper.bundle.ins.info.product.price_tick;
		trade.trade[0].sig.strategy_price = price;

		trade.raw_stop = trade.stop_price - 3*helper.bundle.ins.info.product.price_tick;
		if trade.raw_stop > data.up_c.middle.ki.pbx24 - data.k_ATR then
			trade.raw_stop = data.up_c.middle.ki.pbx24 - data.k_ATR
		end		
	else
		trade.pbx46_top = data.current_k.ki.pbx_46_min;
		trade.top_k_value = data.current_k.ki.kline.min_item.price;

		trade.dir = -1;
		trade.trade[0].uuid.Direct = -1;
		trade.open_price = -price;
		trade.raw_price = -price;
		trade.pbx46_max_open = data.up_c.middle.ki.pbx_46_min;

		--trade.stop_price = data.up_c.middle.ki.kline.max_item.price;
		trade.stop_price = data.bi_up

		if trade.stop_price < data.up_c.middle.ki.pbx24 then
			trade.stop_price = data.up_c.middle.ki.pbx24*2 - data.up_c.middle.ki.kline.max_item.price;
		end

		trade.trade[0].sig.Direct = -1;
		trade.trade[0].sig.signal_id.h = 0;
		trade.trade[0].sig.order_price = -price - 20 *helper.bundle.ins.info.product.price_tick;
		trade.trade[0].sig.strategy_price = -price;

		trade.raw_stop = trade.stop_price + 3*helper.bundle.ins.info.product.price_tick;
		if trade.raw_stop < data.up_c.middle.ki.pbx24 + data.k_ATR then
			trade.raw_stop = data.up_c.middle.ki.pbx24 + data.k_ATR
		end
	end

	trade.pbx64_break_index = 0;
	trade.top_value = trade.open_price;

	trade.trade[0].uuid.seq = data.seq;
	data.seq = data.seq+1;
	trade.trade[0].sig.signal_id.l = trade.trade[0].uuid.seq;
	trade.trade[0].sig.stop_price = trade.stop_price;
	trade.trade[0].sig.dia_seq.uuid =  data.dia_uuid;
	trade.trade[0].sig.tick_seq.uuid = helper.data.depth.base.uuid;
	strategy.OpenTask(helper.bundle,  trade.trade[0] , data.dia_type , nil);
end

function StrategyLevel:doClose(data,helper,price,direct)
	local trade = data.trade_buy;
	if direct < 0 then
		trade = data.trade_sell;
    end

	local profit = 0
	if direct > 0 then
		profit = price - trade.raw_price
		if profit < 0 then
			if data.pbx_red_index > 0 then
				data.pbx_red_lost = data.pbx_red_lost + 1
			end
		end
	else
		profit = trade.raw_price - price ;
		if profit < 0 then
			if data.pbx_green_index > 0 then
				data.pbx_green_lost = data.pbx_green_lost + 1
			end
		end		
	end

	trade.dir = 0;
	trade.raw_price = 0;

	repeat
		--再看原始仓是否真正开仓
		if 0 == trade.trade[0].id.l then
			break;
        end
		--平仓
		trade.trade[0].sig.order_price = 0;
		trade.trade[0].sig.volume = 0;     --//全部平仓
		trade.trade[0].sig.trade_mode = 2; --//立即对价成交
		trade.trade[0].sig.strategy_price = price;
		trade.trade[0].sig.tick_seq.uuid = helper.data.depth.base.uuid;
		trade.trade[0].sig.dia_seq.uuid = data.dia_uuid;

        strategy.CloseTask(helper.bundle,trade.trade[0],data.dia_type,nil);
		trade.trade[0].id.id = 0;

	until(true)
end
