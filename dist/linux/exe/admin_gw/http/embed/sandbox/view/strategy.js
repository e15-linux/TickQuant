function strategy_tab_on_ws_data(json,cmd,tab_cb)
{
	var ret = true;
	switch(cmd.cmd)
	{
	case 32:
		strategy_list_view(e15_app_global.strategy.list);
		e15_app_global.strategy.list_dirty = false;

		$('#strategy_select').combobox('loadData', e15_app_global.strategy.list);
		if( e15_app_global.strategy.list.length > 0 )
		{
			$('#strategy_select').combobox('select',e15_app_global.strategy.list[0].id);
		}		
		break;
	case 1025:
		break;
	default:
		ret = false;
		break;
	}
	return ret;
}

function strategy_on_ins_win_close(row)
{
	var dg = $('#strategy_ctrl_pi');
	grid_append(dg,row);
}

function on_tab_change_2_strategy(tab_cb)
{
	if( tab_cb.first )
	{
		tab_cb.on_tab_change = on_tab_change_2_strategy;
		tab_cb.on_ws_data = strategy_tab_on_ws_data;
		tab_cb.on_ins_win_close = strategy_on_ins_win_close;
	}

	if(e15_app_global.strategy.list.length > 0 && e15_app_global.strategy.list_dirty )
	{
		e15_app_global.strategy.list_dirty = false;
		strategy_list_view(e15_app_global.strategy.list);
	}
}

e15_app_global.on_tab_change = on_tab_change_2_strategy;

function strategy_close(ins,id,uuid)
{
	console.log(ins,id,uuid);
}

function strategy_reopen(ins,id,uuid)
{
	console.log(ins,id,uuid);
}

function fomatter_strategy_level(level_list,row)
{
	var ret = `<div><ul class="easyui-datalist" lines="true">`;
	$.each(level_list,function(i,level)
	{
		ret += `<li value="${i}">${level}</li>`;		
	});
	ret += "</ul></div>";
	return ret;
}

var strategy_info_columns = [
	{field:'ck',width:'auto',checkbox:true},
	{field:'id',title:'ID'},
	{field:'name',title:'名称'},
	{field:'level',title:'级别',formatter:fomatter_strategy_level},
	{field:'desc',title:'描述'}
];

function strategy_list_view(strategy_list)
{
	var options = 
	{
		columns:[strategy_info_columns],
		data:strategy_list,
		onSelect:function(index,row){
			$('#active_strategy').text(row.id);

			e15_app_global.strategy.active = row.id;

			update_grid_view('#strategy_ctrl',row.ctrl,strategy_ctrl_view_opt);
			update_grid_view('#strategy_ctrl_pi',row.ctrl_pi,strategy_ctrl_p_view_opt).datagrid('enableFilter');
		}
	};
	var dg = update_grid_view('#strategy_list',strategy_list,options);
	if( strategy_list.length > 0 )
		dg.datagrid('selectRow',0);
}

function pos_equal(ins,info,data)
{
	if( data[1] != info[6])
		return false;//方向
	if( data[2] != info[1] )
		return false;
	if( data[3] != info[4] )
		return false;
	if( data[4] != info[5])
		return false;
	if( data[0] != ins )
		return false;
	return true;
}

