require("ffi.LevelData")
StrategyLevel = {}

require("StrategyCore")


--返回0,不需要逐tick回调，返回1,需要逐tick回调
function StrategyLevel:CheckMinBlockInfo(data,helper)
	return true
end

function StrategyLevel:OnMinBlockDepth(data,helper)
	for i=0, helper.data.min_block.items.item_cnt -1  do
		helper.data.depth = helper.api.strategy.DepthAt(helper.data.min_block,i)
		if helper.data.depth ~= nil then
			StrategyLevel:OnDepth(data,helper)
		end
	end
end

function StrategyLevel:OnDepth(data,helper)
	if data.strategy_cache.current_day ~= helper.data.depth.base.nTradeDay then
		data.strategy_cache.pre_day = data.strategy_cache.current_day
		data.strategy_cache.current_day = helper.data.depth.base.nTradeDay
		data.strategy_cache.iVolume = 0
		if data.strategy_cache.pre_day ~= 0 then
			--拷贝最新的1分钟tick到缓冲区
		end

		data.strategy_cache.data_index = 0
	end

	if data.strategy_cache.data_index > 10240*8 then
		return
	end

	if data.strategy_cache.iVolume == helper.data.depth.base.iVolume then
		return; --只有成交的价格才作为计算
	end
	data.strategy_cache.iVolume = helper.data.depth.base.iVolume;

	if data.strategy_cache.nPrice == helper.data.depth.base.nPrice then
		return --成交价未变，不处理
	end
	data.strategy_cache.nPrice = helper.data.depth.base.nPrice

	local idx = data.strategy_cache.data_index
	data.strategy_cache.data_index = data.strategy_cache.data_index + 1

	data.strategy_cache.data[0][idx] = helper.data.depth.base.nPrice
	if data.strategy_cache.data_index < 120 then
		return
	end

	--计算幅度
	data.strategy_cache.amplitude[0] = data.strategy_cache.data[0][idx] - data.strategy_cache.data[0][data.strategy_cache.data_index - 10]
	data.strategy_cache.amplitude[1] = data.strategy_cache.data[0][idx] - data.strategy_cache.data[0][data.strategy_cache.data_index - 20]
	data.strategy_cache.amplitude[2] = data.strategy_cache.data[0][idx] - data.strategy_cache.data[0][data.strategy_cache.data_index - 30]
	data.strategy_cache.amplitude[3] = data.strategy_cache.data[0][idx] - data.strategy_cache.data[0][data.strategy_cache.data_index - 60]
	data.strategy_cache.amplitude[4] = data.strategy_cache.data[0][idx] - data.strategy_cache.data[0][data.strategy_cache.data_index - 120]

	for i=0, 4  do
		data.strategy_cache.amp_dir[i] = 0
		if data.strategy_cache.amplitude[i] > 0 then
			data.strategy_cache.amp_dir[i] = 1
		else 
			if data.strategy_cache.amplitude[i] < 0 then
				data.strategy_cache.amp_dir[i] = -1
				data.strategy_cache.amplitude[i] = - data.strategy_cache.amplitude[i];
			end
		end
	end
	if data.strategy_cache.data_index == 120 then
		data.strategy_cache.ma[0] = data.strategy_cache.amplitude[0]
		data.strategy_cache.ma[1] = data.strategy_cache.amplitude[1]
		data.strategy_cache.ma[2] = data.strategy_cache.amplitude[2]
		data.strategy_cache.ma[3] = data.strategy_cache.amplitude[3]
		data.strategy_cache.ma[4] = data.strategy_cache.amplitude[4]
	else
		for i=0, 4  do
			data.strategy_cache.ma[i] = (data.strategy_cache.ma[i] * 23 + 2*data.strategy_cache.amplitude[i])/25
		end
	end

	-- print(helper.data.depth.base.nActionDay,helper.data.depth.base.nTime,"--",data.strategy_cache.amplitude[0],data.strategy_cache.amplitude[1],data.strategy_cache.amplitude[2],data.strategy_cache.amplitude[3],data.strategy_cache.amplitude[4],
	-- 	data.strategy_cache.amp_dir[0],data.strategy_cache.amp_dir[1],data.strategy_cache.amp_dir[2],data.strategy_cache.amp_dir[3],data.strategy_cache.amp_dir[4],
	-- 	data.strategy_cache.ma[0],data.strategy_cache.ma[1],data.strategy_cache.ma[2],data.strategy_cache.ma[3],data.strategy_cache.ma[4])
	-- print("")
end

