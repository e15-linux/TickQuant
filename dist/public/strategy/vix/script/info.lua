local info = glue.data.strategy;
-----------------------------------------------------
e15Api.cxx.str.api.Sprintf(info.name,"%s","波动率猎人");
e15Api.cxx.str.api.Sprintf(info.desc,"%s", "在1分钟内监控5,10,15,30,60秒的波动率,找到突变方向")
info.trade_obj_cnt = 2;

local type_cnt = info.api.strategy.TypeCount(info.dia_map,0);
info.level_cnt = 0;
for i=1, type_cnt do
    local dia = info.api.PeekType(info.dia_map,i,0);
    local l = e15Api.cxx.value.api.InsertAt(info.levels ,dia.type_index)
    e15Api.cxx.value.api.SetFmt(l,"%d%s",dia.param, dia.name);
    info.level_cnt = info.level_cnt + 1;
end
