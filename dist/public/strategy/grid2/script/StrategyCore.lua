require("StrategyTrade")

function StrategyLevel:CheckCloseBuyItem(data,helper,trade,stop_profit)
	if trade.info.dir == 0 then
		return 0;
    end

	if helper.data.depth.base.nPrice > trade.info.max_p then
		trade.info.max_p = helper.data.depth.base.nPrice
		trade.info.range_p = trade.info.max_p - trade.info.min_p
	else
		if helper.data.depth.base.nPrice < trade.info.min_p then
			trade.info.min_p = helper.data.depth.base.nPrice
			trade.info.range_p = trade.info.max_p - trade.info.min_p
		end
	end

	trade.info.profit = helper.data.depth.base.nPrice - trade.info.open_price;
	if trade.info.profit > trade.info.top_profit then
		trade.info.top_profit = trade.info.profit;
		trade.info.profit_back = 0;
		trade.info.profit_back_max = 0
	else

		trade.info.profit_back = trade.info.top_profit - trade.info.profit;
		if  trade.info.profit_back > trade.info.profit_back_max then
			trade.info.profit_back_max = trade.info.profit_back
		end
	end

	--止损
	-- if helper.data.depth.base.nPrice < trade.info.raw_stop then
	-- 	return helper.data.depth.base.bid_ask.Bid
	-- end

	if (data.current_k.pbx.pbx6 + data.k_ATR) < trade.info.open_price then
		if helper.data.depth.base.nPrice == trade.info.min_p then
			return helper.data.depth.base.bid_ask.Bid
		end
	end


	if (trade.info.open_price - trade.info.min_p) > data.k_ATR*2 then
		if helper.data.depth.base.nPrice > (data.current_k.pbx.pbx24 - data.k_ATR/4) then
			return helper.data.depth.base.bid_ask.Bid
		end
	end

	if trade.info.max_p > data.current_k.pbx.grey_up then
		if helper.data.depth.base.nPrice < data.current_k.bottom then
			return helper.data.depth.base.bid_ask.Bid
		end
	end

	if trade.info.top_profit > stop_profit*2 then
		if helper.data.depth.base.nPrice < data.current_k.bottom then
			return helper.data.depth.base.bid_ask.Bid
		end
	end
	return 0
end

function StrategyLevel:CheckCloseSellItem(data,helper,trade,stop_profit)
	if trade.info.dir == 0 then
		return 0;
    end

	if helper.data.depth.base.nPrice > trade.info.max_p then
		trade.info.max_p = helper.data.depth.base.nPrice
		trade.info.range_p = trade.info.max_p - trade.info.min_p
	else
		if helper.data.depth.base.nPrice < trade.info.min_p then
			trade.info.min_p = helper.data.depth.base.nPrice
			trade.info.range_p = trade.info.max_p - trade.info.min_p
		end
	end

	trade.info.profit = trade.info.open_price - helper.data.depth.base.nPrice ;
	if trade.info.profit > trade.info.top_profit then
		trade.info.top_profit = trade.info.profit;
		trade.info.profit_back = 0;
		trade.info.profit_back_max = 0
	else
		trade.info.profit_back = trade.info.top_profit - trade.info.profit;
		if  trade.info.profit_back > trade.info.profit_back_max then
			trade.info.profit_back_max = trade.info.profit_back
		end
	end

	--止损
	-- if helper.data.depth.base.nPrice > trade.info.raw_stop then
	-- 	return helper.data.depth.base.bid_ask.Ask
	-- end

	if (data.current_k.pbx.pbx6 ) > (trade.info.open_price + data.k_ATR) then
		if helper.data.depth.base.nPrice == trade.info.max_p then
			return helper.data.depth.base.bid_ask.Ask
		end
	end

	if (trade.info.max_p - trade.info.open_price) > data.k_ATR*2 then
		if (helper.data.depth.base.nPrice + data.k_ATR/4) < data.current_k.pbx.pbx24 then
			return helper.data.depth.base.bid_ask.Bid
		end
	end


	if trade.info.min_p < data.current_k.pbx.grey_down then
		if helper.data.depth.base.nPrice > data.current_k.top then
			return helper.data.depth.base.bid_ask.Ask
		end
	end

	if trade.info.top_profit > stop_profit*2 then
		if helper.data.depth.base.nPrice > data.current_k.top then
			return helper.data.depth.base.bid_ask.Ask
		end
	end
	return 0
end

function StrategyLevel:CheckCloseBuy(data,helper)

	for i=0, trade_max_cnt - 1 do
		local a = 3
		if helper.level[data.index+1].current_k.pbx.direct <= 0 then
			a = 1
		end

		local price = StrategyLevel:CheckCloseBuyItem(data,helper,data.trade.buy[i],helper.level[data.index+1].k_ATR*a );
		if price ~= 0 then
			StrategyLevel:doCloseTradeItem(data,helper,price,data.trade.buy[i])
		end
	end
end

function StrategyLevel:CheckCloseSell(data,helper)
	for i=0, trade_max_cnt - 1 do
		local a = 3
		if helper.level[data.index+1].current_k.pbx.direct >=0  then
			a = 1
		end
		local price = StrategyLevel:CheckCloseSellItem(data,helper,data.trade.sell[i],helper.level[data.index+1].k_ATR*a );
		if price ~= 0 then
			StrategyLevel:doCloseTradeItem(data,helper,price,data.trade.sell[i])
		end
	end
end

function StrategyLevel:CheckOpen(data,helper)
	-- if helper.bundle.ins.info.base.master_flag ~= 1 then
	-- 	return 0;
	-- end
	if data.k_ATR == 0 then
		return
	end

	if helper.data.depth.base.nPrice > (data.current_k.pbx.grey_up + data.k_ATR) then

		if helper.level[data.index+1].current_k.pbx.direct >= 0 then
			return 0
		end

		if data.trade.sell[0].info.dir ~= 0 then
			return 0
		end

		if (data.current_k.pbx.pbx4 + data.current_k.pbx.pbx6) > 2*data.current_k.pbx.grey_up then
			return 0
		end

		if (helper.data.depth.base.nPrice ) < (data.current_k.pbx.grey_up + helper.level[data.index+1].k_ATR/2 ) then
			return 0
		end

		if helper.data.depth.base.nPrice >= helper.level[0].current_k.bottom then
			return 0
		end

		StrategyLevel:doOpenTrade(data,helper,-1,helper.data.depth.base.bid_ask.Bid,0)
		return 1
	end

	if (helper.data.depth.base.nPrice + data.k_ATR/2) < data.current_k.pbx.grey_down then
		if helper.level[data.index+1].current_k.pbx.direct <= 0 then
			return 0
		end

		if data.trade.buy[0].info.dir ~= 0 then
			return 0
		end

		if (data.current_k.pbx.pbx4 + data.current_k.pbx.pbx6) < 2*data.current_k.pbx.grey_down then
			return 0
		end

		if (helper.data.depth.base.nPrice + helper.level[data.index+1].k_ATR/2) > data.current_k.pbx.grey_down then
			return 0
		end

		if helper.data.depth.base.nPrice <= helper.level[0].current_k.top then
			return 0
		end
		StrategyLevel:doOpenTrade(data,helper,1,helper.data.depth.base.bid_ask.Ask,0)
		return 1;
	end
end
