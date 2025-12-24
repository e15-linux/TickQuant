local hr = glue.data.http;

e15Api.c.ext.v.json_decode(glue.cache.req,hr.request.data);

glue.cache.cmd.sender.id = hr.id.id;
glue.cache.cmd.receiver.id = hr.id.id;
glue.cache.cmd.seq = glue.cache.cmd_seq;
glue.cache.cmd_seq = glue.cache.cmd_seq+1;
glue.cache.cmd.isLast = 1;
glue.cache.cmd.status = 0;
glue.cache.cmd.cmd = 5; -- DataServer_Msg_DiaList

glue.cache.cmd.sender.h = hr.session.base.session_ids[14].h;
glue.cache.cmd.sender.l = hr.session.base.session_ids[14].l;

local plugin = e15Api.c.value.api.InsertS(glue.cache.msg,"plugin",nil);
local plugin_data = e15Api.c.value.api.InsertS(plugin,"data",nil);
local plugin_tag = e15Api.c.value.api.InsertS(plugin,"tag",nil);

local dia = e15Api.c.value.api.InsertS(glue.cache.msg,"dia",nil);
local dia_data = e15Api.c.value.api.InsertS(dia,"data",nil);
local dia_tag = e15Api.c.value.api.InsertS(dia,"tag",nil);

local dia_data_map = {};
local dia_tag_map = {};

local data = e15Api.c.value.api.ValueS(glue.cache.req,"data");
if data ~= nil then
    local i = 0;
    local cnt = e15Api.c.value.api.Count(data);
    while i < cnt do
        local di = e15Api.c.value.api.At(data,i,nil);
        if di == nil then
            break;
        end
        local c = e15Api.c.value.api.Count(di);
        if c > 2 then
            local cls = e15Api.c.value.api.At(di,0,nil);
            local cls_str = e15Api.c.ext.v.GetBytes(cls,nil);

            local str = ffi.string(cls_str);

            if str:sub(1,5) == "bear3" then
                e15Api.c.ext.v.SetFmt(plugin_data,cls_str,"%s_%s.dll",str:sub(1,5),str:sub(6));
            else
                e15Api.c.ext.v.SetFmt(plugin_data,cls_str,"%s.dll",cls_str);
            end
            
            local v = dia_data_map[str];

            local output = nil
            if v == nil then
                v = e15Api.c.ext.v.Append(dia_data);
                dia_data_map[str] = v;
                e15Api.c.ext.v.SetFmt(v,"class",cls_str);
                e15Api.c.ext.v.SetFmt(v,"input.class","sys::def");
                output = e15Api.c.value.api.InsertS(v,"output",nil);
            else
                output = e15Api.c.value.api.ValueS(v,"output");
            end
            local item = e15Api.c.ext.v.Append(output);
            local name = e15Api.c.value.api.At(di,1,nil);
            local name_str = e15Api.c.ext.v.GetBytes(name,nil);

            e15Api.c.ext.v.SetFmt(item,"name",name_str);

            local param = e15Api.c.value.api.At(di,2,nil);
            local param_i = e15Api.c.value.api.GetInt(param);
            e15Api.c.ext.v.SetInt(item,"type",param_i);
        end        
        i = i + 1;
    end
end

local tag = e15Api.c.value.api.ValueS(glue.cache.req,"tag");
if tag ~= nil then
    local i = 0;
    local cnt = e15Api.c.value.api.Count(tag);
    while i < cnt do
        local di = e15Api.c.value.api.At(tag,i,nil);
        if di == nil then
            break;
        end
        local c = e15Api.c.value.api.Count(di);
        if c > 3 then
            local cls = e15Api.c.value.api.At(di,1,nil);
            local cls_str = e15Api.c.ext.v.GetBytes(cls,nil);

            local str = ffi.string(cls_str);
            print("debug::",str:sub(1,5) == "bear3","\n");

            if str:sub(1,5) == "bear3" then
                e15Api.c.ext.v.SetFmt(plugin_tag,cls_str,"%s_%s.dll",str:sub(1,5),str:sub(6));
            else
                e15Api.c.ext.v.SetFmt(plugin_tag,cls_str,"%s.dll",cls_str);
            end
            
            local v = dia_tag_map[str];

            local output = nil
            if v == nil then
                v = e15Api.c.ext.v.Append(dia_tag);
                dia_tag_map[str] = v;
                e15Api.c.ext.v.SetFmt(v,"class",cls_str);

                local input = e15Api.c.value.api.At(di,0,nil);
                local input_str = e15Api.c.ext.v.GetBytes(input,nil);

                e15Api.c.ext.v.SetFmt(v,"input.class",input_str);
                output = e15Api.c.value.api.InsertS(v,"output",nil);
            else
                output = e15Api.c.value.api.ValueS(v,"output");
            end
            local item = e15Api.c.ext.v.Append(output);
            local name = e15Api.c.value.api.At(di,2,nil);
            local name_str = e15Api.c.ext.v.GetBytes(name,nil);

            e15Api.c.ext.v.SetFmt(item,"name",name_str);

            local param = e15Api.c.value.api.At(di,3,nil);
            local param_i = e15Api.c.value.api.GetInt(param);
            e15Api.c.ext.v.SetInt(item,"type",param_i);
        end        
        i = i + 1;
    end
end

e15Api.c.value.api.Dump( glue.cache.msg,glue.cache.s);
e15Api.c.value.api.Print(glue.cache.msg);
glue.api.service.s.SelfCall(glue,nil,glue.cache.cmd,glue.cache.s);

