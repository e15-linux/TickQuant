
local hr = glue.data.http;

if hr.session == nil then
    return
end

if hr.session.base.is_login_ok == 0 then
    return;
end

local page_url = nil;
local type = tonumber(ffi.string(hr.request.query_string));

local tab_url = {"view/signal.htm","view/strategy.htm","view/trader.htm"}
if type > 3 then
    hr.api.Status(hr.item,404);
    return;
end

hr.api.Printf(hr.item,"%s",
[[
    <script type="text/javascript" charset="utf8" src="/$efg$/js/jquery/plugins/easyui/jquery.easyui.min.js"></script>
    <script type="text/javascript" charset="utf8" src="/$efg$/js/jquery/plugins/easyui/datagrid-cellediting.js"></script>
    <script type="text/javascript" charset="utf8" src="/$efg$/js/jquery/plugins/easyui/datagrid-detailview.js"></script>
    <script type="text/javascript" charset="utf8" src="/$efg$/js/jquery/plugins/easyui/datagrid-filter.js"></script>
    <script type="text/javascript" charset="utf8" src="/$efg$/js/jquery/plugins/easyui/columns-ext.js"></script>
    <script type="text/javascript" charset="utf8" src="/$efg$/js/jquery/plugins/easyui/datagrid-export.js"></script>
]]
);

hr.api.SendContent(hr.item, tab_url[type] ,nil );
