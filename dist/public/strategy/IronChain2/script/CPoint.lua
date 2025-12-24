function StrategyLevel:Check_Red(data,helper)
	--检查是否符合空头回踩
	if data.pbx_green_index <= 0 then
		return;
	end
	if data.trade_sell.dir ~= 0 then
		return
	end
	if data.up_c.middle.ki.kline.max_item.price < data.up_c.middle.ki.pbx_46_min then
		return
	end

	-- if (data.up_c.middle.ki.kline.max_item.price - data.up_c.middle.ki.body_top) > data.up_c.middle.ki.body_height then
	-- 	return;
	-- end

	repeat
		if data.up_c.left.ki.red_green < 0 then
			break;
		end
		if data.up_c.middle.ki.red_green < 0 then
			break;
		end
		return
	until(true)
	
	if data.up_c.middle.ki.height > 2*data.k_ATR then
		return
	end

	if data.up_c.left.ki.body_top > (data.up_c.middle.ki.pbx24 + 5*helper.bundle.ins.info.product.price_tick) then
		return
	end

	if data.up_c.middle.ki.red_green > 0 then
		if data.up_c.middle.ki.body_top > (data.up_c.middle.ki.pbx24 + helper.bundle.ins.info.product.price_tick) then
			return
		end
	else
		if data.up_c.middle.ki.body_top > (data.up_c.middle.ki.pbx24 + 3*helper.bundle.ins.info.product.price_tick) then
			return
		end
	end

	if data.up_c.middle.ki.pbx_diff > 2*data.k_ATR then
		return;
	end

	if data.up_c.middle.ki.kline.max_item.price > (data.up_c.middle.ki.pbx24 + 2*data.k_ATR) then
		return
	end

	local space_h = data.up_c.middle.ki.pbx24 - data.up_c.middle.ki.kline.max_item.price ;
	local space_l = data.up_c.middle.ki.kline.min_item.price - data.up_c.middle.ki.pbx_46_min;

	repeat
		if space_h < 5* helper.bundle.ins.info.product.price_tick then
			break;
		end
		if space_h < data.k_ATR/4 then
			break;
		end
		if data.up_c.middle.ki.kline.max_item.price  > (data.up_c.middle.ki.pbx_46_min + data.up_c.middle.ki.pbx_diff/3) then
			break;
		end
		return
	until(true)

	if space_h > data.k_ATR then
		return;
	end

	repeat
		if data.up_c.middle.ki.pbx_diff < data.k_ATR/2 then
			break;
		end
		if space_h < 5* helper.bundle.ins.info.product.price_tick then
			break;
		end
		if (space_h * 4) > data.up_c.middle.ki.pbx_diff then
			return
		end
	until(true)

	data.up_c.ref_enable = 1;
	if space_h > helper.bundle.ins.info.product.price_tick then
		return;
	end
	if space_l > helper.bundle.ins.info.product.price_tick then
		return;
	end
	data.up_c.ref_enable = 2
	data.up_c.ref_price = data.up_c.middle.ki.kline.min_item.price

	if data.up_c.middle.ki.body_height * 2 <  data.up_c.middle.ki.height then
		data.up_c.ref_price = data.up_c.middle.ki.body_bottom
	end
end

function StrategyLevel:Check_Green(data,helper)
	--检查是否符合多头回踩
	if data.pbx_red_index == 0 then
		return;
	end
	if data.trade_buy.dir ~= 0 then
		return
	end

	if data.down_c.middle.ki.kline.min_item.price > data.down_c.middle.ki.pbx_46_max then
		return
	end

	-- if (data.down_c.middle.ki.body_bottom - data.down_c.middle.ki.kline.min_item.price ) > data.down_c.middle.ki.body_height then
	-- 	return;
	-- end	

	repeat
		if data.down_c.left.ki.red_green  > 0 then
			break;
		end
		if data.down_c.middle.ki.red_green > 0 then
			break;
		end
		return
	until(true)

	if data.down_c.middle.ki.height > 2*data.k_ATR then
		return
	end
	
	if (data.down_c.left.ki.body_bottom + 5*helper.bundle.ins.info.product.price_tick) < data.down_c.middle.ki.pbx24 then
		return
	end

	if data.down_c.middle.ki.red_green < 0 then
		if (data.down_c.middle.ki.body_bottom + helper.bundle.ins.info.product.price_tick) < data.down_c.middle.ki.pbx24 then
			return
		end
	else
		if (data.down_c.middle.ki.body_bottom + 3*helper.bundle.ins.info.product.price_tick) < data.down_c.middle.ki.pbx24 then
			return
		end
	end

	if data.down_c.middle.ki.pbx_diff > (2*data.k_ATR) then
		return;
	end

	if (data.down_c.middle.ki.kline.min_item.price + 2*data.k_ATR) < data.down_c.middle.ki.pbx24 then
		return
	end

	local space_h = data.down_c.middle.ki.pbx_46_max - data.down_c.middle.ki.kline.max_item.price ;
	local space_l = data.down_c.middle.ki.kline.min_item.price - data.down_c.middle.ki.pbx24;

	repeat
		if space_l < 5* helper.bundle.ins.info.product.price_tick then
			break;
		end
		if space_l < data.k_ATR/4 then
			break;
		end
		if data.down_c.middle.ki.kline.min_item.price < (data.down_c.middle.ki.pbx24 + data.down_c.middle.ki.pbx_diff/3) then
			break;
		end		
		return
	until(true)

	if space_l > data.k_ATR then
		return;
	end

	repeat
		if data.down_c.middle.ki.pbx_diff < data.k_ATR/2 then
			break;
		end
		if space_l < 5* helper.bundle.ins.info.product.price_tick then
			break;
		end
		if (space_l * 4) > data.down_c.middle.ki.pbx_diff then
			return
		end
	until(true)

	data.down_c.ref_enable = 1;
	if space_h > helper.bundle.ins.info.product.price_tick then
		return;
	end
	if space_l > helper.bundle.ins.info.product.price_tick then
		return;
	end
	data.down_c.ref_enable = 2
	data.down_c.ref_price = data.down_c.middle.ki.kline.max_item.price

	if data.down_c.middle.ki.body_height * 2 <  data.down_c.middle.ki.height then
		data.down_c.ref_price = data.down_c.middle.ki.body_top
	end	
end

function StrategyLevel:Update_C_Up(data,helper)
	-- local pflag = 0
	if data.current_k.ki.kline.max_item.price >= data.pre_k.ki.kline.max_item.price then
		data.up_c.middle = data.current_k;
		data.up_c.left = data.pre_k;
		data.up_c.right = nil;
		data.up_c.type = 1;
		data.up_c.ref_enable = 0;
		data.up_c.ref_price = 0;
		data.up_c.index = 0;
		data.up_c.k_dir = data.up_c.middle.ki.red_green + data.up_c.left.ki.red_green
		StrategyLevel:Check_Red(data,helper)
	else
		data.up_c.index = data.up_c.index + 1;
		if data.up_c.index == 1 then
			data.up_c.right = data.current_k
			data.up_c.k_dir = data.up_c.k_dir + data.up_c.right.ki.red_green
		end
	end

	repeat
		if data.up_c.ref_enable == 0 then
			break;
        end
		if data.up_c.index > 8 then	
			break;
		end
		if data.current_k.ki.kline.min_item.price > data.current_k.ki.pbx_46_min then
			break;
		end
		data.ll_temp = data.current_k.ki.kline.min_item.price
		repeat
			if data.current_k.ki.red_green > 0 then
				break
			end
			if data.current_k.ki.body_bottom > data.current_k.ki.pbx_46_min then
				break;
			end
			if (data.current_k.ki.body_bottom ) < (data.current_k.ki.kline.min_item.price+ data.k_ATR/2) then
				break;
			end
			data.ll_temp = data.current_k.ki.body_bottom
		until(true)

		if data.up_c.ref_price == 0 then
			data.up_c.ref_price = data.ll_temp
		end
		if data.up_c.ref_price < data.ll_temp then
			data.up_c.ref_price = data.ll_temp
		end
	until(true)	
end

function StrategyLevel:Update_C_Down(data,helper)
--	local pflag = 0
	if data.current_k.ki.kline.min_item.price <= data.pre_k.ki.kline.min_item.price then
		data.down_c.middle = data.current_k;
		data.down_c.left = data.pre_k;
		data.down_c.right = nil;
		data.down_c.type = -1;
		data.down_c.ref_enable = 0;
		data.down_c.ref_price = 0;
		data.down_c.index = 0;
		data.down_c.k_dir = data.down_c.middle.ki.red_green + data.down_c.left.ki.red_green
		StrategyLevel:Check_Green(data,helper)
	else
		data.down_c.index = data.down_c.index + 1;
		if data.down_c.index == 1 then
			data.down_c.right = data.current_k
			data.down_c.k_dir = data.down_c.k_dir + data.down_c.right.ki.red_green
		end
	end
	repeat
		if data.down_c.ref_enable == 0 then
			break;
        end
		if data.down_c.index > 8 then	
			break;
		end
		if data.current_k.ki.kline.max_item.price < data.current_k.ki.pbx_46_max then
			break;
		end
		data.ll_temp = data.current_k.ki.kline.max_item.price

		repeat
			if data.current_k.ki.red_green < 0 then
				break
			end
			if data.current_k.ki.body_top < data.current_k.ki.pbx_46_max then
				break;
			end
			if (data.current_k.ki.body_top + data.k_ATR/2) > data.current_k.ki.kline.max_item.price then
				break;
			end
			data.ll_temp = data.current_k.ki.body_top
		until(true)

		if data.down_c.ref_price == 0 then
			data.down_c.ref_price = data.ll_temp
		end
		if data.down_c.ref_price > data.ll_temp then
			data.down_c.ref_price = data.ll_temp
		end
	until(true)
end
