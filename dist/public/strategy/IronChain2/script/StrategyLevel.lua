require("LevelData")

StrategyLevel = {}

require("StrategyCore")
require("StrategyPBX")
require("CPoint")
-- 数据准备，包括ATR，C点等
function StrategyLevel:OnBi(data,di)
	--print("bi ",di.id.day,di.id.seq,"mode:",di.mode)
	if di.tag == nil then
		return;
	end
	--print("bi type:",di.tag._type,"value:",di.tag._value)
	if di.tag._type  > 0 then
		data.bi_up = di.tag._value
	else
		data.bi_down = di.tag._value
	end
end

function StrategyLevel:OnData(data,helper,kdata)
	data.dia_type = helper.data.di.type;

	StrategyLevel:CalcATR(data,helper,kdata)

	local td_node = e15Api.cxx.queue.api.CreateItem(t_IC_KlineItem_size)

	td_node.ki.kline = kdata[0];
	td_node.ki.height = td_node.ki.kline.max_item.price - td_node.ki.kline.min_item.price
	
	if td_node.ki.kline.close_item.price  > td_node.ki.kline.open_item.price then
		td_node.ki.body_top = td_node.ki.kline.close_item.price
		td_node.ki.body_bottom = td_node.ki.kline.open_item.price
		td_node.ki.red_green = 1;
	else
		td_node.ki.body_top = td_node.ki.kline.open_item.price
		td_node.ki.body_bottom = td_node.ki.kline.close_item.price
		td_node.ki.red_green = -1;
	end

	td_node.ki.body_height = td_node.ki.body_top - td_node.ki.body_bottom

	if td_node.ki.body_height == 0 then
		td_node.ki.red_green = 0;
	end

	repeat
		if helper.data.di.attach_tags == nil then
			break
		end
		if e15Api.cxx.queue.api.Count(helper.data.di.attach_tags)  < 4 then
			break;
		end

		local bi = ffi.cast("DiaItem*",e15Api.cxx.queue.api.Tail(helper.data.di.attach_tags) )
		StrategyLevel:OnBi(data,bi)
	until(true)

	StrategyLevel:CheckPBX(data,helper,td_node)

	e15Api.cxx.queue.api.PutTail(data.latest_k_24, td_node )
	data.pre_k2 = data.pre_k;
	data.pre_k = data.current_k;
	data.current_k = td_node;

	data.k_dir = data.current_k.ki.red_green
	if data.pre_k~= nil then
		data.k_dir = data.k_dir + data.pre_k.ki.red_green
	end
	if data.pre_k2~= nil then
		data.k_dir = data.k_dir + data.pre_k2.ki.red_green
	end

	StrategyLevel:CheckKline(data,helper,kdata,td_node)
end

function StrategyLevel:CheckK_List(data,helper)
	local cnt = e15Api.cxx.queue.api.Count(data.latest_k_24)
	if cnt <= 2 then
		return
	end
	StrategyLevel:Update_C_Up(data,helper);
	StrategyLevel:Update_C_Down(data,helper);
	--删除多余的K线
	if cnt <= 24 then
		return;
	end
	local ki = ffi.cast("IC_KlineItemNode *",e15Api.cxx.queue.api.RemoveHead(data.latest_k_24,0))
	e15Api.cxx.ext.o.Delete(ki)
end

function StrategyLevel:CheckKline(data,helper,kdata,td_node)
	StrategyLevel:UpdateBuyByKline(data);
	StrategyLevel:UpdateSellByKline(data);
	StrategyLevel:CheckK_List(data,helper);
end

function StrategyLevel:OnDepth(data,helper)
	repeat
		if data.trade_buy.dir == 0 then
			break;
		end
		local price = StrategyLevel:CheckCloseBuy(data,helper) ;
		if price == 0 then
			break;
		end
		StrategyLevel:doClose(data,helper, price, data.trade_buy.dir);
	until ( true )

	repeat
		if data.trade_sell.dir == 0 then
			break;
		end
		local price = StrategyLevel:CheckCloseSell(data,helper) ;
		if price == 0 then
			break;
		end
		StrategyLevel:doClose(data,helper, price,data.trade_sell.dir);
	until (true)

	if data.down_c.ref_enable ~= 0 then
		if helper.data.depth.base.nPrice <= data.down_c.middle.ki.kline.min_item.price then
			data.down_c.ref_enable = 0
		end
	end
	if data.up_c.ref_enable ~= 0 then
		if helper.data.depth.base.nPrice >= data.up_c.middle.ki.kline.max_item.price then
			data.up_c.ref_enable = 0
		end
	end	
	StrategyLevel:CheckOpen(data,helper);

end

-----------------------------------------------------
--计算K线平均波动，作为波动参考
function StrategyLevel:CalcATR(data,helper,kdata)
	if data.k_close_pre == 0 then
		data.k_close_pre = kdata.min_item.price;
	end

	if data.k_close_pre < kdata.min_item.price then
		data.ll_temp = kdata.max_item.price - data.k_close_pre
	else
		if data.k_close_pre > kdata.max_item.price then
			data.ll_temp = data.k_close_pre - kdata.min_item.price
		else
			data.ll_temp = kdata.max_item.price - kdata.min_item.price
		end
	end
	data.k_close_pre = kdata.close_item.price;
	if data.ll_temp == 0 then
		return
	end
	if data.k_ATR == 0 then
		data.k_ATR = data.ll_temp
		return
	end

	data.k_ATR = (data.k_ATR*22 + data.ll_temp*2) / 24
end

