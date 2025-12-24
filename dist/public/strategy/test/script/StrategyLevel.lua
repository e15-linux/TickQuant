require("ffi.LevelData")
StrategyLevel = {}

require("StrategyCore")

function StrategyLevel:UpdateKline(data,helper,kdata)
	if kdata[0].ATR > 0 then
		data.k_ATR = kdata[0].ATR;
	end
	data.k_cnt_total = data.k_cnt_total + 1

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
	data.current_k.pbx.pbx4 = pbx.tag._value_arr[0]
	data.current_k.pbx.pbx6 = pbx.tag._value_arr[1]
	data.current_k.pbx.pbx24 = pbx.tag._value_arr[2]
	data.current_k.pbx.grey_up = pbx.tag._value_arr[3]
	data.current_k.pbx.grey_down = pbx.tag._value_arr[4]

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

function StrategyLevel:UpdateBuyTopKline(data,kdata)
	--多仓的情况
	repeat
		if kdata[0].min_item.price < (data.current_k.pbx.pbx24 + data.k_ATR*4 ) then
			break;
		end
		local ref = data.current_k.pbx.pbx6
		if data.current_k.pbx.pbx4 > (data.current_k.pbx.grey_up + data.k_ATR ) then
			if (kdata[0].min_item.price + data.current_k.pbx.grey_up) > 2*data.current_k.pbx.pbx4 then
				ref = data.current_k.pbx.pbx4
			end
		end

		if ref < data.trade.buy[0].info.stop_price then
			break
		end
		-- 最高K线的最小值超过上灰太大
		data.trade.buy[0].info.stop_price = ref
		return
	until ( true )

	repeat
		if data.top_step.status == 0 then
			break;
		end
		if kdata[0].max_item.price < data.top_step.top + data.k_ATR then
			break;
		end
		data.top_step.status = 0
		if data.top_step.bottom <= data.trade.buy[0].info.stop_price then
			break
		end
		data.trade.buy[0].info.stop_price = data.top_step.bottom
	until ( true )

	repeat
		if data.current_k.pbx.pbx6 <= data.trade.buy[0].info.stop_price then
			break;
		end
		if data.trade.buy[0].info.top_profit < 2*data.trade.buy[0].info.stop_profit then
			break;
		end
		if kdata[0].min_item.price < (data.current_k.pbx.grey_up + 3*data.k_ATR) then
			break;
		end
		data.trade.buy[0].info.stop_price = data.current_k.pbx.pbx6
	until ( true )
end

function StrategyLevel:UpdateSellTopKline(data,kdata)
	--空仓的情况
	repeat 
		if (kdata[0].max_item.price + data.k_ATR*4) > data.current_k.pbx.pbx24  then
			break;
		end

		local ref = data.current_k.pbx.pbx6
		if (data.current_k.pbx.pbx4 + data.k_ATR) < data.current_k.pbx.grey_down then
			if (kdata[0].max_item.price + data.current_k.pbx.grey_down) < 2*data.current_k.pbx.pbx4 then
				ref = data.current_k.pbx.pbx4 
			end
		end

		if ref > data.trade.sell[0].info.stop_price then
			break
		end
		-- 最高K线的最小值超过上灰太大
		data.trade.sell[0].info.stop_price = ref
		return
	until ( true )

	repeat
		if data.top_step.status == 0 then
			break;
		end
		if (kdata[0].min_item.price + data.k_ATR) > data.top_step.bottom  then
			break;
		end
		data.top_step.status = 0
		if data.top_step.top >= data.trade.sell[0].info.stop_price then
			break
		end
		data.trade.sell[0].info.stop_price = data.top_step.top
	until ( true )

	repeat
		if data.current_k.pbx.pbx6 >= data.trade.sell[0].info.stop_price then
			break;
		end
		if data.trade.sell[0].info.top_profit < 2*data.trade.sell[0].info.stop_profit then
			break;
		end
		if (kdata[0].max_item.price + 3*data.k_ATR) > data.current_k.pbx.grey_down  then
			break
		end
		data.trade.sell[0].info.stop_price = data.current_k.pbx.pbx6
	until ( true )
end

function StrategyLevel:check_ref(data,ref,kdata)
	if ref.tail == nil then
		local k_node = e15Api.cxx.queue.api.CreateItem(t_KlineItem_size)
		k_node.ki.id.uuid = data.dia_uuid
		k_node.ki.offset = data.k_cnt_total
		k_node.ki.top = kdata[0].max_item.price;
		k_node.ki.bottom = kdata[0].min_item.price;
		k_node.ki.pbx = data.current_k.pbx
		ref.top = k_node.ki.top
		ref.bottom = k_node.ki.bottom
		ref.dir = 0
		StrategyLevel:put_new_k(data,ref,k_node)
		return 0
	end
	
	if kdata[0].max_item.price > ref.top then
		ref.cnt = 0
		return 1
	end
	if kdata[0].min_item.price < ref.bottom then
		ref.cnt = 0
		return -1
	end
	--被包含，处理下最后一个K线，保证后续K线延续方向时，高低范围是连续状态
	-- if kdata[0].max_item.price > ref.tail.ki.top then
	-- 	ref.tail.ki.top = kdata[0].max_item.price
	-- end
	-- if kdata[0].min_item.price < data.ref1.tail.ki.bottom then
	-- 	ref.tail.ki.bottom = kdata[0].min_item.price
	-- end	
	ref.cnt = ref.cnt + 1
	return 0
end

function StrategyLevel:cache_kline(data,kdata,helper)
	if data.ref1.tail == nil then
		local k_node = e15Api.cxx.queue.api.CreateItem(t_KlineItem_size)
		k_node.ki.id.uuid = data.dia_uuid
		k_node.ki.offset = data.k_cnt_total
		k_node.ki.top = kdata[0].max_item.price;
		k_node.ki.bottom = kdata[0].min_item.price;
		k_node.ki.pbx = data.current_k.pbx
		data.ref1.top = k_node.ki.top
		data.ref1.bottom = k_node.ki.bottom
		data.ref1.dir = 0
		data.ref1.deep = 0
		StrategyLevel:put_new_k(data,data.ref1,k_node)

		return 0
	end
	local ret = StrategyLevel:check_ref(data,data.ref1,kdata);
	if ret ~= 0 then
		return ret
	end

	--新K线在参考波动范围内
	data.ref1.cnt = data.ref1.cnt + 1
	if data.ref1.cnt == 5 then
		-- top k 可以作为新的阶段性高低点
		data.top_step.status = 1
		data.top_step.top = data.top_kline.top
		data.top_step.bottom = data.top_kline.bottom
	end

	if data.ref2.tail == nil then
		if kdata[0].max_item.price > data.ref1.tail.ki.top then
			ret = 1
		else
			if kdata[0].min_item.price < data.ref1.tail.ki.bottom then
				ret = -1
			end
		end

		if ret == 0 then
			--print("data.ref2.tail = 0 [",data.ref1.tail.ki.bottom,",",data.ref1.tail.ki.top,"]")
			return 0
		end

		local k = e15Api.cxx.queue.api.CreateItem(t_KlineItem_size)
		k.ki.id.uuid = data.dia_uuid
		k.ki.offset = data.k_cnt_total
		k.ki.top = data.ref1.tail.ki.top;
		k.ki.bottom = data.ref1.tail.ki.bottom;
		k.ki.pbx = data.ref1.tail.ki.pbx;
		data.ref2.dir = ret
		data.ref2.deep = 0
		data.ref2.top = k.ki.top
		data.ref2.bottom = k.ki.bottom

		-- if data.k_id.day == 20230510 and data.k_id.seq >= 570 then
		-- 	print(data.k_id.day,data.k_id.seq,k.ki.bottom,k.ki.top)
		-- end
		StrategyLevel:put_new_k(data,data.ref2,k)
		data.ref2.dir = ret
	else
		--构建反向的范围
		ret = StrategyLevel:check_ref(data,data.ref2,kdata);
	
		if ret == 0 then
			--被包含
			return 0
		end
	end

	--追加最新k线到 ref2;
	local k_node = e15Api.cxx.queue.api.CreateItem(t_KlineItem_size)
	k_node.ki.id.uuid = data.dia_uuid

	k_node.ki.offset = data.k_cnt_total
	k_node.ki.top = kdata[0].max_item.price;
	k_node.ki.bottom = kdata[0].min_item.price;
	k_node.ki.pbx = data.current_k.pbx
	StrategyLevel:put_new_k(data,data.ref2,k_node)
	data.ref2.dir = -data.ref1.dir

	-- local ins = ffi.string(helper.bundle.ins.nick_id)
	--print(ins,"cache_kline ",data.ref2.tail,data.ref2.top,data.ref2.bottom,data.ref2.deep)
--	StrategyLevel:update_range(data,data.ref2)
	StrategyLevel:UpdateMark(data,helper)
	return 0
end

function StrategyLevel:check_tail_up(ref,k)
	while(ref.tail ~= nil )
	do
		if k.ki.bottom > ref.tail.ki.bottom then
			break;
		end
		e15Api.cxx.ext.o.Delete(ref.tail);
		ref.tail = e15Api.cxx.queue.api.Tail(ref.list,0)
	end
end

function StrategyLevel:check_tail_down(ref,k)
	while(ref.tail ~= nil )
	do
		if k.ki.top < ref.tail.ki.top then
			break;
		end
		e15Api.cxx.ext.o.Delete(ref.tail);
		ref.tail = e15Api.cxx.queue.api.Tail(ref.list,0)
	end
end


function StrategyLevel:put_new_k(data,ref,k)
	if k == nil then
		return
	end
	ref.deep = ref.deep + 1
	local h = 0
	if ref.tail ~= nil then
		--检查是否大幅度跳开的情况
		if ref.dir ~= 0 then
			if ref.dir > 0 then
				h = k.ki.bottom - ref.top
			else
				h = ref.bottom - k.ki.top
			end
		end
		if h > 3*data.k_ATR then
			e15Api.cxx.queue.api.RemoveAll(ref.list);
			ref.tail = nil	
		end
		--检查前向包含的情况
		if ref.dir > 0 then
			StrategyLevel:check_tail_up(ref,k)
		else
			StrategyLevel:check_tail_down(ref,k)
		end
	end

	e15Api.cxx.queue.api.PutTail(ref.list, k );
	if ref.tail == nil then	
		ref.head = k;
		ref.tail = k;
		ref.top = k.ki.top
		ref.bottom = k.ki.bottom
		ref.height = k.ki.top - k.ki.bottom
		ref.dir = 0
		ref.deep = 1
		return 
	end

	ref.tail = k;
	if k.ki.top > ref.top then
		ref.top = k.ki.top
	end
	if k.ki.bottom < ref.bottom then
		ref.bottom = k.ki.bottom
	end
	ref.height = ref.top - ref.bottom
end

function StrategyLevel:update_break(data)
	--切换ref
	repeat
		if data.ref2.tail ~= nil then
			break
		end
		if data.ref1.tail == nil then
			break
		end
		StrategyLevel:put_new_k(data,data.ref2,data.ref1.tail)
		data.ref1.tail = nil
	until(true)

	e15Api.cxx.queue.api.RemoveAll(data.ref1.list);
	data.ref1.head = nil
	data.ref1.tail = nil
	data.ref1.top = 0
	data.ref1.bottom = 0
	data.ref1.height = 0
	data.ref1.cnt = 0
	data.ref1.dir = 0

	local ref = data.ref1;
	data.ref1 = data.ref2
	data.ref2 = ref
end

function StrategyLevel:update_range(data,ref_obj)

	local cnt = e15Api.cxx.queue.api.Count(ref_obj.list);
	if cnt <= k_range_size then
		return
	end

--	e15Api.sys.Printf(0,"%ld\n",cnt)
	local ref = nil
	while( cnt > k_range_size )
	do
		ref = e15Api.cxx.queue.api.RemoveHead(ref_obj.list,0)
		e15Api.cxx.ext.o.Delete(ref);
		cnt = cnt - 1
	end

	ref_obj.head = e15Api.cxx.queue.api.Head(ref_obj.list,0)
	ref_obj.top = ref_obj.head.ki.top;
	ref_obj.bottom = ref_obj.head.ki.bottom;

	ref = e15Api.cxx.queue.api.Next(ref_obj.head);
	while (ref ~= nil )
	do
		if ref.ki.top > ref_obj.top then
			ref_obj.top = ref.ki.top;
		end
		if ref.ki.bottom < ref_obj.bottom then
			ref_obj.bottom = ref.ki.bottom;
		end
		ref = e15Api.cxx.queue.api.Next(ref);
	end

	ref_obj.height = ref_obj.top - ref_obj.bottom
end

------主逻辑------
function StrategyLevel:OnData(data,helper,kdata)

	data.dia_type = helper.data.di.type;
	StrategyLevel:UpdateKline(data,helper,kdata) --更新最新K线信息

	--只有1分钟需要处理交易，15分钟和1小时用来判断趋势
	if data.index > 0 then
		return
	end

	local ret = StrategyLevel:cache_kline(data,kdata,helper);
	if ret == 0 then
		--被主蛇吞吃
		return
	end
	if data.ref1.dir == 0 then
		data.ref1.dir = ret
	end
	data.ref1.cnt = 0
	data.top_kline.top = kdata[0].max_item.price
	data.top_kline.bottom = kdata[0].min_item.price
	data.top_kline.pbx = data.current_k.pbx

	if ret == data.ref1.dir then
		--顺势
		if data.trade.dir ~= 0 then
			if data.trade.dir > 0 then
				StrategyLevel:UpdateBuyTopKline(data,kdata)
			else 
				StrategyLevel:UpdateSellTopKline(data,kdata)
			end
		end
		if data.ref2.tail ~= nil then
			--清理ref2
			e15Api.cxx.queue.api.RemoveAll(data.ref2.list);
			data.ref2.head = nil
			data.ref2.tail = nil
			data.ref2.top = 0
			data.ref2.bottom = 0
			data.ref2.height = 0
			data.ref2.cnt = 0
			data.ref2.dir = 0
			data.ref2.deep = 0

			-- local k_node = e15Api.cxx.queue.api.CreateItem(t_KlineItem_size)
			-- k_node.ki.top = kdata[0].max_item.price;
			-- k_node.ki.bottom = kdata[0].min_item.price;
			-- k_node.ki.pbx = data.current_k.pbx
		
			-- --追加新的k线
			-- StrategyLevel:put_new_k(data,data.ref2,k_node)
		end
	else
		--反转
		StrategyLevel:update_break(data)
	end

	local k_node = e15Api.cxx.queue.api.CreateItem(t_KlineItem_size)
	k_node.ki.id.uuid = data.dia_uuid
	k_node.ki.offset = data.k_cnt_total
	k_node.ki.top = kdata[0].max_item.price;
	k_node.ki.bottom = kdata[0].min_item.price;
	k_node.ki.pbx = data.current_k.pbx

	--追加新的k线
	StrategyLevel:put_new_k(data,data.ref1,k_node)

	StrategyLevel:update_range(data,data.ref1)

	StrategyLevel:UpdateMark(data,helper)

end

--返回0,不需要逐tick回调，返回1,需要逐tick回调
function StrategyLevel:CheckMinBlockInfo(data,helper)
	if helper.data.min_block.info.kinfo.data.max_item.price > data.ref1.top then
		return true
	end
	if helper.data.min_block.info.kinfo.data.min_item.price < data.ref1.bottom then
		return true
	end
	if helper.data.min_block.info.kinfo.data.max_item.price > data.ref2.top then
		return true
	end
	if helper.data.min_block.info.kinfo.data.min_item.price < data.ref2.bottom then
		return true
	end
	return false
end

function StrategyLevel:OnMinBlockDepth(data,helper)
	if StrategyLevel:CheckMinBlockInfo(data,helper) == false then
		return
	end
	for i=0, helper.data.min_block.items.item_cnt -1  do
		helper.data.depth = helper.api.strategy.DepthAt(helper.data.min_block,i)
		if helper.data.depth ~= nil then
			StrategyLevel:OnDepth(data,helper)
		end
	end
end

function StrategyLevel:OnDepth(data,helper)
	--检查方向是否发生反转
	if data.ref1.dir > 0 then
		if helper.data.depth.base.nPrice < data.ref1.bottom then
			StrategyLevel:update_break(data)
			StrategyLevel:update_range(data,data.ref1)
			-- local ins = ffi.string(helper.bundle.ins.nick_id)
			-- print(ins,1,data.ref1.dir,data.ref1.top,data.ref1.bottom,data.ref1.tail,data.ref1.deep)
		end
	else 
		if data.ref1.dir < 0 then
			if helper.data.depth.base.nPrice > data.ref1.top then
				StrategyLevel:update_break(data)
				StrategyLevel:update_range(data,data.ref1)
				-- local ins = ffi.string(helper.bundle.ins.nick_id)
				-- print(ins,-1,data.ref1.dir,data.ref1.top,data.ref1.bottom,data.ref1.tail,data.ref1.deep)
			end
		end
	end
	repeat
		if data.trade.dir == 0 then
			break;
		end
		local price = 0;
		if data.trade.dir > 0 then
			price = StrategyLevel:CheckCloseBuyItem(data,helper,data.trade.buy[0]);
			if price == 0 then
				break;
			end
			StrategyLevel:doCloseTradeItem(data,helper,price,data.trade.buy[0])
			data.trade.dir = 0;
		else
			price = StrategyLevel:CheckCloseSellItem(data,helper,data.trade.sell[0]);
			if price == 0 then
				break;
			end
			StrategyLevel:doCloseTradeItem(data,helper,price,data.trade.sell[0])
			data.trade.dir = 0;
		end
	until ( true )

	if data.trade.dir ~= 0 then
		return; --当前持有仓位
	end
	StrategyLevel:CheckOpen(data,helper);
end

-- function FormatPrice(v,price,ins)
-- 	e15Api.ext.v.FmtPrice(v,price,helper.bundle.ins.info.product.magnification,helper.bundle.ins.info.product.rounded)
-- end

function StrategyLevel:UpdateMark(data,helper)
	--更新标记线
	--{msg:"",p:{x:dia_uuid,y:value}}
	if data.ref1.dir == 0 then
		return
	end
	
	if data.ref1.tail == nil then
		return
	end

	data.mark.change = 1
	if data.ref1.head.ki.id.uuid ~= data.mark.info.dia_seq.uuid then
		data.mark.info.mode = 0
		helper.api.strategy.MarkInfoV(helper.bundle,data.mark.info,data.mark.data);	
		data.mark.info.mode = 1
	else
		data.mark.info.mode = 2
	end

	data.mark.info.dia_seq.uuid = data.ref1.head.ki.id.uuid
	if data.ref1.dir > 0 then
		e15Api.cxx.str.api.FormatPrice(data.mark.p1.msg_s,data.ref1.head.ki.bottom,helper.bundle.ins.info.product.magnification,helper.bundle.ins.info.product.rounded)
		e15Api.cxx.value.api.SetInt64(data.mark.p1.color,0x00ff00ff);
		e15Api.cxx.value.api.SetInt64(data.mark.p1.x,0);
		e15Api.cxx.value.api.SetInt64(data.mark.p1.y,data.ref1.head.ki.bottom);

		e15Api.cxx.value.api.SetInt64(data.mark.p2.color,0xff0000ff);
		e15Api.cxx.str.api.FormatPrice(data.mark.p2.msg_s,data.ref1.tail.ki.top,helper.bundle.ins.info.product.magnification,helper.bundle.ins.info.product.rounded)
		e15Api.cxx.value.api.SetInt64(data.mark.p2.x,data.ref1.tail.ki.offset - data.ref1.head.ki.offset);
		e15Api.cxx.value.api.SetInt64(data.mark.p2.y,data.ref1.tail.ki.top);

		if data.ref2.tail ~= nil then
			e15Api.cxx.value.api.SetInt64(data.mark.p3.color,0x00ff00ff);
			e15Api.cxx.value.api.SetInt(data.mark.p3.hide,0)

			e15Api.cxx.str.api.FormatPrice(data.mark.p3.msg_s,data.ref2.tail.ki.bottom,helper.bundle.ins.info.product.magnification,helper.bundle.ins.info.product.rounded)
			e15Api.cxx.value.api.SetInt64(data.mark.p3.x,data.ref2.tail.ki.offset - data.ref1.head.ki.offset);
			e15Api.cxx.value.api.SetInt64(data.mark.p3.y,data.ref2.tail.ki.bottom);
		else
			e15Api.cxx.value.api.SetInt(data.mark.p3.hide,1)
		end
	else
		e15Api.cxx.str.api.FormatPrice(data.mark.p1.msg_s,data.ref1.head.ki.top,helper.bundle.ins.info.product.magnification,helper.bundle.ins.info.product.rounded)
		e15Api.cxx.value.api.SetInt64(data.mark.p1.color,0xff0000ff);
		e15Api.cxx.value.api.SetInt64(data.mark.p1.x,0);
		e15Api.cxx.value.api.SetInt64(data.mark.p1.y,data.ref1.head.ki.top);

		e15Api.cxx.value.api.SetInt64(data.mark.p2.color,0x00ff00ff);
		e15Api.cxx.str.api.FormatPrice(data.mark.p2.msg_s,data.ref1.tail.ki.bottom,helper.bundle.ins.info.product.magnification,helper.bundle.ins.info.product.rounded)
		e15Api.cxx.value.api.SetInt64(data.mark.p2.x,data.ref1.tail.ki.offset- data.ref1.head.ki.offset);
		e15Api.cxx.value.api.SetInt64(data.mark.p2.y,data.ref1.tail.ki.bottom);
		if data.ref2.tail ~= nil then
			e15Api.cxx.value.api.SetInt64(data.mark.p3.color,0xff0000ff);
			e15Api.cxx.value.api.SetInt(data.mark.p3.hide,0)

			e15Api.cxx.str.api.FormatPrice(data.mark.p3.msg_s,data.ref2.tail.ki.top,helper.bundle.ins.info.product.magnification,helper.bundle.ins.info.product.rounded)

			e15Api.cxx.value.api.SetInt64(data.mark.p3.x,data.ref2.tail.ki.offset - data.ref1.head.ki.offset);
			e15Api.cxx.value.api.SetInt64(data.mark.p3.y,data.ref2.tail.ki.top);
		else
			e15Api.cxx.value.api.SetInt(data.mark.p3.hide,1)
		end
	end
end