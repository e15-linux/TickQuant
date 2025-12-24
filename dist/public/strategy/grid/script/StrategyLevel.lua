require("ffi.LevelData")
StrategyLevel = {}

require("StrategyCore")

function StrategyLevel:UpdateKline(data,helper,kdata)
	if kdata[0].ATR > 0 then
		data.k_ATR = kdata[0].ATR;
	end

	data.current_k.top = kdata[0].max_item.price
	data.current_k.bottom = kdata[0].min_item.price

	if helper.data.di.attach_tags == nil then
		return
	end
	local pbx = ffi.cast("DiaItem*",e15Api.cxx.queue.api.Head(helper.data.di.attach_tags,0) )

	if pbx == nil then
		return;
	end
	if pbx.tag._value_cnt < 5 then
		return;
	end

	data.last_pbx4_pbx6_diff = data.current_k.pbx.pbx4_pbx6
	data.current_k.pbx.pbx4 = pbx.tag._value_arr[0]
	data.current_k.pbx.pbx6 = pbx.tag._value_arr[1]
	data.current_k.pbx.pbx24 = pbx.tag._value_arr[2]
	data.current_k.pbx.grey_up = pbx.tag._value_arr[3]
	data.current_k.pbx.grey_down = pbx.tag._value_arr[4]

	data.current_k.pbx.pbx4_pbx6 = data.current_k.pbx.pbx4 - data.current_k.pbx.pbx6

	data.pbx4_pbx6_dir = data.current_k.pbx.pbx4_pbx6 - data.last_pbx4_pbx6_diff

	-- if data.index == 1 then
	-- 	print( helper.data.di.id.day,helper.data.di.id.seq, data.pbx4_pbx6_dir,data.current_k.pbx.pbx4_pbx6,data.last_pbx4_pbx6_diff,data.current_k.pbx.pbx4,data.current_k.pbx.pbx6)
	-- end

	data.current_k.pbx.direct = 0
	if data.current_k.pbx.pbx4 > data.current_k.pbx.pbx24 then
		if data.current_k.pbx.pbx6 > data.current_k.pbx.pbx24 then
			data.current_k.pbx.direct = 1
		end
	else
		if data.current_k.pbx.pbx6 < data.current_k.pbx.pbx24 then
			data.current_k.pbx.direct = -1
		end
	end
end


------主逻辑------
function StrategyLevel:OnData(data,helper,kdata)
	data.dia_type = helper.data.di.type;
	StrategyLevel:UpdateKline(data,helper,kdata) --更新最新K线信息
end

--返回0,不需要逐tick回调，返回1,需要逐tick回调
function StrategyLevel:CheckMinBlockInfo(data,helper)
	return true
end

function StrategyLevel:OnMinBlockDepth(data,helper)
	-- if StrategyLevel:CheckMinBlockInfo(data,helper) == false then
	-- 	return
	-- end
	for i=0, helper.data.min_block.items.item_cnt -1  do
		helper.data.depth = helper.api.strategy.DepthAt(helper.data.min_block,i)
		if helper.data.depth ~= nil then
			StrategyLevel:OnDepth(data,helper)
		end
	end
end

function StrategyLevel:OnDepth(data,helper)
	StrategyLevel:CheckCloseBuy(data,helper);
	StrategyLevel:CheckCloseSell(data,helper);
	StrategyLevel:CheckOpen(data,helper);
end

