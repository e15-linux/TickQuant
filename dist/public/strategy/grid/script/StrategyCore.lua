require("StrategyTrade")

function StrategyLevel:CheckCloseBuyItem(data,helper,trade,stop_profit)
	if trade.info.dir == 0 then
		return 0;
    end
	trade.info.profit = helper.data.depth.base.nPrice - trade.info.open_price;
	if trade.info.profit > trade.info.top_profit then
		trade.info.top_value = helper.data.depth.base.nPrice;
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
	if helper.data.depth.base.nPrice < trade.info.raw_stop then
		return helper.data.depth.base.bid_ask.Bid
	end
	if helper.data.depth.base.nPrice < (helper.level[data.index+1].current_k.pbx.pbx24 - helper.level[data.index+1].k_ATR/2) then
		return helper.data.depth.base.bid_ask.Bid
	end

	if helper.level[data.index+1].current_k.pbx.direct < 1 then
		-- 反转
		return helper.data.depth.base.bid_ask.Bid
	end

	repeat
		if helper.data.depth.base.nPrice > (helper.level[data.index+1].current_k.pbx.grey_down - helper.level[data.index+1].k_ATR ) then
			break;
		end

		if helper.data.depth.base.nPrice > data.current_k.pbx.grey_down then
			break
		end

		return helper.data.depth.base.bid_ask.Bid;
	until true

	--止赢
	if trade.info.top_profit < stop_profit then
		return 0
	end

	if helper.data.depth.base.nPrice >= helper.level[data.index+1].current_k.bottom then
		return 0
	end

	return helper.data.depth.base.bid_ask.Bid
end

function StrategyLevel:CheckCloseSellItem(data,helper,trade,stop_profit)
	if trade.info.dir == 0 then
		return 0;
    end
	trade.info.profit = trade.info.open_price - helper.data.depth.base.nPrice ;
	if trade.info.profit > trade.info.top_profit then
		trade.info.top_value = helper.data.depth.base.nPrice;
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
	if helper.data.depth.base.nPrice > trade.info.raw_stop then
		return helper.data.depth.base.bid_ask.Ask
	end

	if helper.data.depth.base.nPrice > (helper.level[data.index+1].current_k.pbx.pbx24 + helper.level[data.index+1].k_ATR/2) then
		return helper.data.depth.base.bid_ask.Bid
	end

	if helper.level[data.index+1].current_k.pbx.direct > -1 then
		--反转
		return helper.data.depth.base.bid_ask.Ask;
	end

	repeat
		if helper.data.depth.base.nPrice < (helper.level[data.index+1].current_k.pbx.grey_up + helper.level[data.index+1].k_ATR) then
			break;
		end

		if helper.data.depth.base.nPrice < helper.level[1].current_k.pbx.grey_up then
			break
		end

		return helper.data.depth.base.bid_ask.Ask;
	until true

	if trade.info.top_profit < stop_profit then
		return 0
	end
	if helper.data.depth.base.nPrice <= helper.level[data.index+1].current_k.top then
		return 0
	end
	return helper.data.depth.base.bid_ask.Ask
end

function StrategyLevel:CheckCloseBuy(data,helper)
	for i=0, trade_max_cnt - 1 do
		local price = StrategyLevel:CheckCloseBuyItem(data,helper,data.trade.buy[i],helper.level[data.index+1].k_ATR * 2);
		if price ~= 0 then
			StrategyLevel:doCloseTradeItem(data,helper,price,data.trade.buy[i])
		end
	end
end

function StrategyLevel:CheckCloseSell(data,helper)
	for i=0, trade_max_cnt - 1 do
		local price = StrategyLevel:CheckCloseSellItem(data,helper,data.trade.sell[i],helper.level[data.index+1].k_ATR * 2);
		if price ~= 0 then
			StrategyLevel:doCloseTradeItem(data,helper,price,data.trade.sell[i])
		end
	end
end

function StrategyLevel:CheckOpen(data,helper)
	-- if helper.bundle.ins.info.base.master_flag ~= 1 then
	-- 	return 0;
	-- end

	if helper.level[data.index+1].current_k.pbx.direct == 0 then
		return 0
	end

	local trade_cnt = 0

	if helper.level[data.index+1].current_k.pbx.direct > 0 then
		if data.pbx4_pbx6_dir <= 0 then
			return 0
		end
		if helper.level[data.index+1].pbx4_pbx6_dir <= 0 then
			return 0
		end
		if helper.data.depth.base.nPrice < helper.level[data.index+1].current_k.pbx.pbx24 then
			return 0
		end

		if helper.data.depth.base.nPrice <= helper.level[0].current_k.top then
			return 0
		end
		if helper.data.depth.base.nPrice <= data.current_k.top then
			return 0
		end

		if data.trade.buy[0].info.dir == 0 then
			StrategyLevel:doOpenTrade(data,helper,1,helper.data.depth.base.bid_ask.Ask,0)
			trade_cnt = trade_cnt + 1
		end
		return trade_cnt
	end

	if data.pbx4_pbx6_dir >= 0 then
		return 0
	end
	if helper.level[data.index+1].pbx4_pbx6_dir >= 0 then
		return 0
	end

	-- 只能开空仓
	if helper.data.depth.base.nPrice >= helper.level[0].current_k.bottom then
		return
	end
	if helper.data.depth.base.nPrice >= data.current_k.bottom then
		return 0
	end
	if helper.data.depth.base.nPrice > helper.level[data.index+1].current_k.pbx.pbx24 then
		return 0
	end

	if data.trade.sell[0].info.dir == 0 then
		StrategyLevel:doOpenTrade(data,helper,-1,helper.data.depth.base.bid_ask.Bid,0)
		trade_cnt = trade_cnt + 1
	end

	return trade_cnt
end
