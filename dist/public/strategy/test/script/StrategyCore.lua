require("StrategyTrade")

function StrategyLevel:CheckCloseBuyItem(data,helper,trade)
	if trade.info.dir == 0 then
		return 0;
    end
	trade.info.profit = helper.data.depth.base.nPrice - trade.info.open_price;
	if trade.info.profit > trade.info.top_profit then
		trade.info.top_value = helper.data.depth.base.nPrice;
		trade.info.top_profit = trade.info.profit;
		trade.info.profit_back = 0;
		trade.info.profit_back_max = 0
		return 0
	end

	trade.info.profit_back = trade.info.top_profit - trade.info.profit;
	if  trade.info.profit_back > trade.info.profit_back_max then
		trade.info.profit_back_max = trade.info.profit_back
	end

	if helper.data.depth.base.nPrice < trade.info.raw_stop then
		return helper.data.depth.base.bid_ask.Bid;
	end

	if helper.data.depth.base.nPrice >= data.ref1.tail.ki.bottom then
		return 0
	end

	if helper.data.depth.base.nPrice >= helper.level[1].current_k.pbx.pbx6 then
		return 0
	end
	if helper.data.depth.base.nPrice >= helper.level[2].current_k.pbx.pbx6 then
		return 0
	end
	-- if helper.level[1].current_k.pbx.pbx6 > helper.level[1].current_k.pbx.pbx24 then
	-- 	return 0
	-- end	

	if trade.info.profit < data.k_ATR/2 then
		return 0;
	end
	-- if helper.data.depth.base.nPrice < trade.info.stop_price then
	-- 	return helper.data.depth.base.bid_ask.Bid;
	-- end

	if data.ref1.deep < k_range_size then
		return 0
	end
	if helper.data.depth.base.nPrice < data.ref1.bottom then
		return helper.data.depth.base.bid_ask.Bid;
	end
	return 0;
end

function StrategyLevel:CheckCloseSellItem(data,helper,trade)
	if trade.info.dir == 0 then
		return 0;
    end
	trade.info.profit = trade.info.open_price - helper.data.depth.base.nPrice ;
	if trade.info.profit > trade.info.top_profit then
		trade.info.top_value = helper.data.depth.base.nPrice;
		trade.info.top_profit = trade.info.profit;
		trade.info.profit_back = 0;
		trade.info.profit_back_max = 0
		return 0
	end
	trade.info.profit_back = trade.info.top_profit - trade.info.profit;
	if  trade.info.profit_back > trade.info.profit_back_max then
		trade.info.profit_back_max = trade.info.profit_back
	end
	if helper.data.depth.base.nPrice > trade.info.raw_stop then
		print("CheckCloseSellItem 0",helper.data.depth.base.nPrice ,trade.info.raw_stop)
		return helper.data.depth.base.bid_ask.Ask;
	end

	if helper.data.depth.base.nPrice <= helper.level[1].current_k.pbx.pbx6 then
		return 0
	end
	if helper.data.depth.base.nPrice <= helper.level[2].current_k.pbx.pbx6 then
		return 0
	end
	-- if helper.level[1].current_k.pbx.pbx6 < helper.level[1].current_k.pbx.pbx24 then
	-- 	return 0
	-- end

	if helper.data.depth.base.nPrice <= data.ref1.tail.ki.top then
		return 0
	end

	if trade.info.profit < data.k_ATR/2 then
		return 0;
	end

	-- if helper.data.depth.base.nPrice > trade.info.stop_price then
	-- 	print("CheckCloseSellItem 1",helper.data.depth.base.nPrice ,trade.info.stop_price)
	-- 	return helper.data.depth.base.bid_ask.Ask;
	-- end

	if data.ref1.deep < k_range_size then
		return 0
	end

	if helper.data.depth.base.nPrice > data.ref1.top then
		print("CheckCloseSellItem 2",helper.data.depth.base.nPrice ,data.ref1.top)
		return helper.data.depth.base.bid_ask.Ask;
	end

	return 0;
end

function StrategyLevel:CheckCloseBuy(data,helper)
	return StrategyLevel:CheckCloseBuyItem(data,helper,data.trade.buy[0]);
end

function StrategyLevel:CheckCloseSell(data,helper)
	return StrategyLevel:CheckCloseSellItem(data,helper,data.trade.sell[0]);
end

function StrategyLevel:CheckOpen(data,helper)
	-- if helper.bundle.ins.info.base.master_flag ~= 1 then
	-- 	return 0;
	-- end

	if data.ref1.deep < k_range_size then
		return 0;
	end;

	if data.ref1.height < ( helper.level[2].k_ATR / 2 ) then
		--print(data.ref1.height,helper.level[2].k_ATR)
		return 0
	end

	if helper.data.depth.base.nPrice > data.ref1.top then
		if helper.level[2].current_k.pbx.direct < 1 then
			return 0
		end
		if helper.data.depth.base.nPrice < (helper.level[1].current_k.pbx.pbx24)  then
			return 0
		end
		if helper.data.depth.base.nPrice > (helper.level[1].current_k.pbx.grey_up + 2*helper.level[2].k_ATR)  then
			return 0
		end
		if helper.data.depth.base.nPrice > (helper.level[2].current_k.pbx.grey_up + 2*helper.level[2].k_ATR)  then
			return 0
		end

		-- if data.current_k.pbx.pbx6 < data.current_k.pbx.pbx24 then
		-- 	return 0
		-- end

		-- if helper.data.depth.base.bid_ask.Ask > (data.current_k.pbx.grey_up + 3*data.k_ATR ) then
		-- 	return 0
		-- end

		StrategyLevel:doOpenTrade(data,helper,1,helper.data.depth.base.bid_ask.Ask,0)
		data.trade.dir = 1;
		return 1
	else
		if helper.level[2].current_k.pbx.direct > -1 then
			return 0
		end
		if helper.data.depth.base.nPrice > (helper.level[1].current_k.pbx.pbx24)  then
			return 0
		end
		if (helper.data.depth.base.nPrice + 2*helper.level[2].k_ATR) < helper.level[1].current_k.pbx.grey_down  then
			return 0
		end	
		if (helper.data.depth.base.nPrice + 2*helper.level[2].k_ATR) < helper.level[2].current_k.pbx.grey_down  then
			return 0
		end	

		if helper.data.depth.base.nPrice >= data.ref1.bottom then
			return 0
		end

		-- if data.current_k.pbx.pbx6 > data.current_k.pbx.pbx24 then
		-- 	return 0
		-- end

		-- if (helper.data.depth.base.bid_ask.Bid + 3*data.k_ATR ) < data.current_k.pbx.grey_down then
		-- 	return 0
		-- end

		StrategyLevel:doOpenTrade(data,helper,-1,helper.data.depth.base.bid_ask.Bid,0)
		data.trade.dir = -1;
		return 1
	end
	return 0
end
