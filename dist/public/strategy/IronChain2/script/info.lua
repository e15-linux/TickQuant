

local info = ffi.cast("E15_lua_stratgy_info*",glue.data.http);
-----------------------------------------------------
e15Api.cxx.str.api.Format(info.name,"%s","铁索连环");
e15Api.cxx.str.api.Format(info.desc,"%s", "踩红不破顺势而为，穿红而出气势如虹，多头占线加油干")
info.trade_obj_cnt = 1;

local type_cnt = strategy.TypeCount(info.dia_map,0);
info.level_cnt = 0;

for i=1, type_cnt do
    local dia = strategy.PeekType(info.dia_map,i,0);
    local l = e15Api.cxx.value.api.InsertAt(info.levels ,dia.type_index,nil)
    e15Api.cxx.ext.v.SetString(l,nil,"%d%s",dia.param, dia.name);
    info.level_cnt = info.level_cnt + 1;
end
