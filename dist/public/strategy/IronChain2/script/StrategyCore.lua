require("StrategyTrade")

function StrategyLevel:CheckCloseBuy(data,helper)
	if data.trade_buy.dir == 0 then
		return 0;
    end

	data.trade_buy.profit = helper.data.depth.base.nPrice - data.trade_buy.raw_price;
	if data.trade_buy.profit > data.trade_buy.top_profit then
		data.trade_buy.top_value = helper.data.depth.base.nPrice;
		data.trade_buy.top_profit = data.trade_buy.profit;
		data.trade_buy.profit_back = 0;
		data.trade_buy.top_right = 0;
		data.trade_buy.profit_back_max = 0
		return 0;
	end

	data.trade_buy.profit_back = data.trade_buy.top_profit - data.trade_buy.profit;
	if  data.trade_buy.profit_back > data.trade_buy.profit_back_max then
		data.trade_buy.profit_back_max = data.trade_buy.profit_back
	end

	if  data.trade_buy.pbx64_break_index >4 then
		return helper.data.depth.base.bid_ask.Ask
	end

	if data.pbx_red_index < 1 then
		return helper.data.depth.base.bid_ask.Ask
	end

	if (helper.data.depth.base.nPrice + data.k_ATR ) < data.current_k.ki.pbx24 then
		return helper.data.depth.base.bid_ask.Ask
	end

	repeat
		if helper.data.depth.base.nPrice >= data.trade_buy.raw_stop then
			break;
		end
		if data.trade_buy.profit > data.k_ATR/2 then
			if helper.data.depth.base.nPrice < data.current_k.ki.pbx_46_max then
				if (helper.data.depth.base.nPrice ) < ((data.current_k.ki.pbx_46_max + data.current_k.ki.pbx24)/2 + 2*data.k_ATR)  then
					break;
				end
			end
			return helper.data.depth.base.bid_ask.Ask;
		end

		if helper.data.depth.base.nPrice > data.current_k.ki.pbx24 then
			break;
		end
		return helper.data.depth.base.bid_ask.Ask; --原始止损
	until(true)

	if data.trade_buy.total_index < 8 then
		if data.trade_buy.profit < data.k_ATR then
			return 0;
		end
	end

	repeat
		if data.trade_buy.profit > data.k_ATR/2 then
			break
		end
		-- if data.current_k.ki.pbx_46_max < data.trade_buy.pbx46_max_open  then
		-- 	break;
		-- end
		return 0
	until(true)

	if helper.data.depth.base.nPrice > data.current_k.ki.kline.min_item.price then
		return 0;
	end

	if helper.data.depth.base.nPrice  >= ((data.trade_buy.top_value + data.current_k.ki.pbx24)/2 )  then
		return 0
	end	

	if helper.data.depth.base.nPrice < data.current_k.ki.pbx_46_max then
		if (helper.data.depth.base.nPrice + helper.bundle.ins.info.product.price_tick)   >= ((data.current_k.ki.pbx_46_max + data.current_k.ki.pbx24)/2 )  then
			return 0
		end
	end

	if data.trade_buy.profit < data.k_ATR*3 then
		if (helper.data.depth.base.nPrice + helper.bundle.ins.info.product.price_tick)  >= ((data.current_k.ki.pbx_46_max + data.current_k.ki.pbx24)/2 )  then
			return 0
		end
	end

	return helper.data.depth.base.bid_ask.Bid;
end

function StrategyLevel:CheckCloseSell(data,helper)
	if data.trade_sell.dir == 0 then
		return 0;
    end
	data.trade_sell.profit = data.trade_sell.raw_price - helper.data.depth.base.nPrice ;

	if data.trade_sell.profit > data.trade_sell.top_profit then
		data.trade_sell.top_value = helper.data.depth.base.nPrice;
		data.trade_sell.top_profit = data.trade_sell.profit;
		data.trade_sell.profit_back = 0;
		data.trade_sell.top_right = 0;
		data.trade_sell.profit_back_max = 0
		return 0;
	end

	data.trade_sell.profit_back = data.trade_sell.top_profit - data.trade_sell.profit;
	if  data.trade_sell.profit_back > data.trade_sell.profit_back_max then
		data.trade_sell.profit_back_max = data.trade_sell.profit_back
	end

	if  data.trade_sell.pbx64_break_index > 4 then
		return helper.data.depth.base.bid_ask.Bid
	end

	if data.pbx_green_index < 1 then
		return helper.data.depth.base.bid_ask.Bid
	end

	if (helper.data.depth.base.nPrice  ) > (data.current_k.ki.pbx24+ data.k_ATR) then
		return helper.data.depth.base.bid_ask.Bid
	end

	repeat
		if helper.data.depth.base.nPrice <= data.trade_sell.raw_stop then
			break;
		end
		if data.trade_sell.profit > data.k_ATR/2 then
			if helper.data.depth.base.nPrice > data.current_k.ki.pbx_46_min then
				if (helper.data.depth.base.nPrice + 2*data.k_ATR) > ((data.current_k.ki.pbx_46_max + data.current_k.ki.pbx24)/2 )  then
					break;
				end
			end			
			return helper.data.depth.base.bid_ask.Bid;
		end

		if helper.data.depth.base.nPrice < data.current_k.ki.pbx24 then
			break;
		end
		return helper.data.depth.base.bid_ask.Ask; --原始止损
	until(true)

	if data.trade_sell.total_index < 8 then
		if data.trade_sell.profit < data.k_ATR then
			return 0;
		end
	end

	repeat
		if data.trade_sell.profit > data.k_ATR/2 then
			break
		end
		-- if data.current_k.ki.pbx_46_max > data.trade_sell.pbx46_max_open  then
		-- 	break;
		-- end
		return 0
	until(true)

	if helper.data.depth.base.nPrice < data.current_k.ki.kline.max_item.price then
		return 0;
	end

	if helper.data.depth.base.nPrice  < ((data.trade_sell.top_value + data.current_k.ki.pbx24)/2 )  then
		return 0;
	end

	if helper.data.depth.base.nPrice > data.current_k.ki.pbx_46_min then
		if (helper.data.depth.base.nPrice ) < ((data.current_k.ki.pbx_46_min + data.current_k.ki.pbx24)/2 + helper.bundle.ins.info.product.price_tick)  then
			return 0;
		end	
	end			

	if data.trade_sell.profit < data.k_ATR*3 then
		if helper.data.depth.base.nPrice < ((data.current_k.ki.pbx_46_min + data.current_k.ki.pbx24)/2 + helper.bundle.ins.info.product.price_tick)  then
			return 0;
		end				
	end

	return helper.data.depth.base.bid_ask.Ask;
end

function StrategyLevel:CheckOpen(data,helper)
	------------------- 检测多仓 -----------------------
	if data.pbx_red_index > 1 then
		if data.trade_buy.dir ~= 0 then
			return 0;
		end
		if strategy.IsDisableOpen(helper.bundle,1,data.index,0) ~= 0 then	
			return 0;--当合约从主力变成非主力后,或者其他原因禁止开仓
		end

		if data.pbx_red_index > 128 then
			return 0;
		end
		if data.down_c.ref_enable == 0 then
			return 0;
		end
		if data.down_c.ref_price == 0 then
			return 0;
		end

		if data.bi_down == 0 then
			return 0
		end
		if data.bi_down > data.down_c.middle.ki.kline.min_item.price then
			return 0;
		end

		--if data.k_dir < 1 then
		if (data.current_k.ki.red_green + data.pre_k.ki.red_green ) < 1 then
			return 0
		end
		-- if data.down_c.k_dir < 1 then
		-- 	return 0
		-- end

		if helper.data.depth.base.nPrice <= data.down_c.ref_price then
			return 0;
		end
		if helper.data.depth.base.nPrice < data.current_k.ki.pbx_46_max then
			return 0;
		end

		if helper.data.depth.base.bid_ask.Ask > (data.down_c.ref_price + 12*helper.bundle.ins.info.product.price_tick) then
			return 0;
		end

		StrategyLevel:doOpen(data,helper,helper.data.depth.base.bid_ask.Ask,1);
		--同一个点，只开1次
		data.down_c.ref_enable = 0;
		return helper.data.depth.base.bid_ask.Ask;
	end
	-------------------------- 检测空仓-----------------------
	if data.pbx_green_index > 1 then
		if StrategyLevel.IsDisableOpen(helper.bundle,-1,data.index,0) ~= 0 then	
			return 0;--当合约从主力变成非主力后,或者其他原因禁止开仓
		end
		if data.trade_sell.dir ~= 0 then
			return 0;
		end
		if data.pbx_green_index > 128 then
			return 0;
		end

		if data.up_c.ref_enable == 0 then
			return 0;
		end
		if data.up_c.ref_price == 0 then
			return 0;
		end

		if data.bi_up == 0 then
			return 0
		end
		if data.bi_up < data.up_c.middle.ki.kline.max_item.price then
			return 0;
		end

		if (data.current_k.ki.red_green + data.pre_k.ki.red_green ) > -1 then
			return 0
		end
		-- if data.up_c.k_dir > -1 then
		-- 	return 0
		-- end		if helper.data.depth.base.nPrice >= data.up_c.ref_price then
			return 0;
		end
		if helper.data.depth.base.nPrice >= data.current_k.ki.pbx_46_min then
			return 0;
		end

		if (helper.data.depth.base.bid_ask.Bid + 12*helper.bundle.ins.info.product.price_tick) < data.up_c.ref_price then
			return 0;
		end

		StrategyLevel:doOpen(data,helper,-helper.data.depth.base.bid_ask.Bid,1);
		data.up_c.ref_enable = 0;
		--data.pbx_green_enable = 0  --需要复位后才能再开仓
		return helper.data.depth.base.bid_ask.Bid;
	end
end

function StrategyLevel:UpdateBuyByKline(data)
	if data.trade_buy.dir == 0 then
		return
	end

	if data.current_k.ki.kline.close_item.price < data.current_k.ki.pbx_46_min then
		data.trade_buy.pbx64_break_index = data.trade_buy.pbx64_break_index + 1;
	else
		data.trade_buy.pbx64_break_index = 0
	end

	data.trade_buy.top_right = data.trade_buy.top_right + 1;
	data.trade_buy.total_index = data.trade_buy.total_index + 1;

	if data.current_k.ki.pbx_46_max > data.trade_buy.pbx46_top then
		data.trade_buy.pbx46_top = data.current_k.ki.pbx_46_max
	end	

	if data.current_k.ki.kline.max_item.price >= data.trade_buy.top_k_value then
		data.trade_buy.top_k_value = data.current_k.ki.kline.max_item.price;
		data.trade_buy.top_right = 0;
	end

	repeat
		if data.trade_buy.profit < 4* data.k_ATR then
			break;
		end
--		print( data.current_k.ki.day,data.current_k.ki.seq, data.trade_buy.profit,data.k_ATR)
		if (data.current_k.ki.kline.min_item.price ) < (data.current_k.ki.pbx_46_min + data.k_ATR*3/2) then
			break;
		end

		if (data.current_k.ki.kline.max_item.price ) > (data.current_k.ki.pbx_46_min + data.k_ATR*5/2) then
			local ref = data.current_k.ki.kline.min_item.price - data.k_ATR
			if ref < data.trade_buy.raw_stop then
				break
			end
			data.trade_buy.raw_stop = ref	
			break;
		end		

		local ref = data.current_k.ki.body_bottom - data.k_ATR
		if ref < data.trade_buy.raw_stop then
			break
		end

		if (data.current_k.ki.kline.max_item.price ) > (data.current_k.ki.pbx24 + data.k_ATR*8) then
			data.trade_buy.raw_stop = ref
			break;
		end		

		ref = data.current_k.ki.pbx_46_min

		-- if (ref + 3*data.k_ATR) > data.trade_buy.top_value then
		-- 	ref = data.trade_buy.top_value - 3*data.k_ATR
		-- end

		if ref < data.trade_buy.raw_stop then
			break
		end

		if (data.current_k.ki.kline.max_item.price ) < (data.current_k.ki.pbx24 + data.k_ATR*5) then
			break;
		end
		if (data.current_k.ki.kline.min_item.price ) < (data.current_k.ki.pbx_46_min + data.k_ATR*3/2) then
			break;
		end
		data.trade_buy.raw_stop = ref
		return
	until(true)	
end

function StrategyLevel:UpdateSellByKline(data)
	if data.trade_sell.dir == 0 then
		return
	end

	if data.current_k.ki.kline.close_item.price > data.current_k.ki.pbx_46_max then
		data.trade_sell.pbx64_break_index = data.trade_sell.pbx64_break_index + 1;
	else
		data.trade_sell.pbx64_break_index = 0
	end

	data.trade_sell.top_right = data.trade_sell.top_right + 1;
	data.trade_sell.total_index = data.trade_sell.total_index + 1;
	
	if data.current_k.ki.pbx_46_min < data.trade_sell.pbx46_top then
		data.trade_sell.pbx46_top = data.current_k.ki.pbx_46_min
	end

	if data.current_k.ki.kline.min_item.price <= data.trade_sell.top_k_value then
		data.trade_sell.top_k_value = data.current_k.ki.kline.min_item.price;
		data.trade_sell.top_right = 0;
	end

	repeat
		if data.trade_sell.profit < 4* data.k_ATR then
			break;
		end
		if (data.current_k.ki.kline.max_item.price + data.k_ATR*3/2) > data.current_k.ki.pbx_46_max then
			break;
		end

		if (data.current_k.ki.kline.min_item.price + data.k_ATR*5/2) < data.current_k.ki.pbx_46_max then
			local ref = data.current_k.ki.kline.max_item.price + data.k_ATR
			if ref > data.trade_sell.raw_stop then
				break
			end
--			print( "001:",data.current_k.ki.day,data.current_k.ki.seq, data.trade_sell.profit,data.k_ATR,ref)
			data.trade_sell.raw_stop = ref
			break;
		end		

		local ref = data.current_k.ki.body_top + data.k_ATR
		if ref > data.trade_sell.raw_stop then
			break
		end

		if (data.current_k.ki.kline.min_item.price + data.k_ATR*8) < data.current_k.ki.pbx24 then
			data.trade_sell.raw_stop = ref
			print( "002:",data.current_k.ki.day,data.current_k.ki.seq, data.trade_sell.profit,data.k_ATR,ref)
			break
		end

		ref = data.current_k.ki.pbx_46_max
		
		-- if ref < data.trade_sell.top_value + 3*data.k_ATR then
		-- 	ref = data.trade_sell.top_value + 3*data.k_ATR
		-- end
		if ref > data.trade_sell.raw_stop then
			break
		end

		if (data.current_k.ki.kline.min_item.price + data.k_ATR*5) > data.current_k.ki.pbx24 then
			break
		end
		if (data.current_k.ki.kline.max_item.price + data.k_ATR*3/2) > data.current_k.ki.pbx_46_max then
			break;
		end
		data.trade_sell.raw_stop = ref
		--print( "003:",data.current_k.ki.day,data.current_k.ki.seq, data.trade_sell.profit,data.k_ATR,ref)
		return
	until(true)
end