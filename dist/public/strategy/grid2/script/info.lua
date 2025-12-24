


local info = glue.data.strategy;
-----------------------------------------------------
e15Api.cxx.str.api.Sprintf(info.name,"%s","贪吃蛇02");

e15Api.cxx.str.api.Sprintf(info.desc,"%s", "在1分钟K线维度,通过5条不重叠的K线确定蛇身长度和走势来确定开仓方向和平仓止损点")

info.trade_obj_cnt = 2;

local type_cnt = info.api.TypeCount(info.dia_map,0);
info.level_cnt = 0;

for i=1, type_cnt do
    local dia = info.api.PeekType(info.dia_map,i,0);
    local l = e15Api.cxx.value.api.InsertAt(info.levels ,dia.type_index)
    e15Api.cxx.value.api.SetFmt(l,"%d%s",dia.param, dia.name);
    info.level_cnt = info.level_cnt + 1;
end
