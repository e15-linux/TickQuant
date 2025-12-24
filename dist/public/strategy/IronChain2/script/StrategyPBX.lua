
function StrategyLevel:CheckPBX(data,helper,td_kline)
	if helper.data.di.attach_tags == nil then
		return
	end
	local pbx = ffi.cast("DiaItem*",e15Api.cxx.queue.api.Head(helper.data.di.attach_tags,0) )
	td_kline.ki.pbx4 = 0;
	td_kline.ki.pbx6 = 0;
	for i =1,3 do
		if pbx == nil then
			break;
		end
		repeat
			if pbx.type.param == 4 then
				td_kline.ki.pbx4 = pbx.tag._value;
				break;
			end
			if pbx.type.param == 6 then
				td_kline.ki.pbx6 = pbx.tag._value;
				break;
			end
			if pbx.type.param == 24 then
				td_kline.ki.pbx24 = pbx.tag._value;
				break;
			end	
		until(true)
		pbx = ffi.cast("DiaItem*",e15Api.cxx.queue.api.Next(pbx));
	end

	td_kline.ki.day = helper.data.di.id.day;
	td_kline.ki.seq = helper.data.di.id.seq;

	if td_kline.ki.pbx4 > td_kline.ki.pbx6 then
		td_kline.ki.pbx_46_max = td_kline.ki.pbx4
		td_kline.ki.pbx_46_min = td_kline.ki.pbx6
	else
		td_kline.ki.pbx_46_max = td_kline.ki.pbx6
		td_kline.ki.pbx_46_min = td_kline.ki.pbx4
	end

	repeat
		if td_kline.ki.pbx_46_min > td_kline.ki.pbx24 then
			data.pbx_red_index = data.pbx_red_index+1;
			data.pbx_green_index = 0;
			data.pbx_green_lost = 0;
			data.pbx_green_disable = 0;
			td_kline.ki.pbx_diff = td_kline.ki.pbx_46_max - td_kline.ki.pbx24			if (data.current_k.ki.pbx24 + 6*data.k_ATR) < data.current_k.ki.kline.max_item.price then
				data.pbx_red_disable = 1
			end

			break;
		else
			if td_kline.ki.pbx_46_max < td_kline.ki.pbx24 then
				data.pbx_green_index = data.pbx_green_index+1;
				data.pbx_red_index = 0;
				data.pbx_red_lost = 0;
				data.pbx_red_disable = 0;
				td_kline.ki.pbx_diff = td_kline.ki.pbx24 - td_kline.ki.pbx_46_min 

				if (data.current_k.ki.pbx24 ) > (data.current_k.ki.kline.min_item.price+ 6*data.k_ATR) then
					data.pbx_green_disable = 1
				end

				break;
			end
		end
		data.pbx_green_index = 0;
		data.pbx_red_index = 0;
		data.pbx_red_lost = 0;
		data.pbx_green_lost = 0;
		data.pbx_green_disable = 0;
		data.pbx_red_disable = 0;
		td_kline.ki.pbx_diff = td_kline.ki.pbx_46_max - td_kline.ki.pbx_46_min
	until(true)
end
