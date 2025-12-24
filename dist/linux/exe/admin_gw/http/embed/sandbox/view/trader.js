function trader_tab_on_ws_status(status,tab_cb)
{
    if( status  )
    {
		update_user_task();
		if( e15_app_global.user.ctrl.dirty )
		{
			e15_app_global.user.ctrl.dirty = false;
			update_grid_view('#user_strategy_ctrl',e15_app_global.user.ctrl.strategy,user_strategy_ctrl_view_opt);
			update_grid_view('#user_ctrl_p',e15_app_global.user.ctrl.instrument,user_ctrl_p_view_opt).datagrid('enableFilter');
		}
    }
}

function trader_tab_on_ws_data(json,cmd,tab_cb)
{
	var ret = true;
	switch(cmd.cmd)
	{
	case 2:
	case 3:
		update_trader_list();
		break;
	case 1025:
		update_user_list();
		break;
	case 28:
		if( !e15_app_global.user.task.grid )
			break;
		$.each(e15_app_global.user.task.data,function(i,pos){
			e15_app_global.user.task.grid.datagrid("refreshRow",i);
		})
		break;
	case 1014:
		e15_app_global.user.ctrl.strategy[0].buy = json.ctrl.m.b;
		e15_app_global.user.ctrl.strategy[0].sell = json.ctrl.m.s;
		e15_app_global.user.ctrl.strategy[0].over = json.ctrl.m.o;
		
		e15_app_global.user.ctrl.strategy[1].buy = json.ctrl.p.d;
		e15_app_global.user.ctrl.strategy[1].sell = json.ctrl.p.m;
		e15_app_global.user.ctrl.strategy[1].over = json.ctrl.p.n;

		e15_app_global.user.ctrl.strategy[2].buy = json.ctrl.v.b;
		e15_app_global.user.ctrl.strategy[2].sell = json.ctrl.v.s;
		e15_app_global.user.ctrl.strategy[2].over = json.ctrl.v.o;

		update_grid_view('#user_strategy_ctrl',e15_app_global.user.ctrl.strategy,user_strategy_ctrl_view_opt);

		e15_app_global.user.ctrl.instrument = format_ctrl_pi(json);
		update_grid_view('#user_ctrl_p',e15_app_global.user.ctrl.instrument,user_ctrl_p_view_opt).datagrid('enableFilter');
		e15_app_global.user.ctrl.dirty = false;
		break;
	case 1015:
		e15_app_global.user.ctrl.strategy[0].buy = json.ctrl.m.b;
		e15_app_global.user.ctrl.strategy[0].sell = json.ctrl.m.s;
		e15_app_global.user.ctrl.strategy[0].over = json.ctrl.m.o;
		
		e15_app_global.user.ctrl.strategy[1].buy = json.ctrl.p.d;
		e15_app_global.user.ctrl.strategy[1].sell = json.ctrl.p.m;
		e15_app_global.user.ctrl.strategy[1].over = json.ctrl.p.n;

		update_grid_view('#user_strategy_ctrl',e15_app_global.user.ctrl.strategy,user_strategy_ctrl_view_opt);

		break;
	
	case 1019: //Trade_Msg_StrategeOpen2
		//有可能是任务开仓发生变化
		var pos_index = -1;
		for( let i=0; i< e15_app_global.user.task.data.length; i++)
		{
			if( !is_same_pos(e15_app_global.user.task.data[i],json))
				continue;
			pos_index = i;
			break;
		}
		if( e15_app_global.user.task.grid )
		{
			if( pos_index >= 0)
			{
				e15_app_global.user.task.grid.datagrid('updateRow',{index: pos_index,row: json});
			}
			else
			{
				e15_app_global.user.task.grid.datagrid('appendRow',json);
			}
			break;
		}
		e15_app_global.user.task.dirty = true;
		if( pos_index >= 0)
		{
			e15_app_global.user.task.data[i] = json;
		}
		else
			e15_app_global.user.task.data.push(json);
		update_user_task();
		break;
	case 1020: //Trade_Msg_StrategeClose2
		var pos_index = -1;
		for( let i=0; i< e15_app_global.user.task.data.length; i++)
		{
			if( !is_same_pos(e15_app_global.user.task.data[i],json))
				continue;
			pos_index = i;
			break;
		}
		if( pos_index < 0)
			break;
		grid_on_removed('#user_task',pos_index);
		if( e15_app_global.user.task.grid )
		{
			e15_app_global.user.task.grid.datagrid('deleteRow', pos_index);
			break;
		}
		e15_app_global.user.task.data.splice(pos_index,1);
		e15_app_global.user.task.dirty = true;
		update_user_task();
		break;
	case 1044:
		if( json )
		{
			e15_app_global.user.task.data = [];
			$.each(json,function(i,info)
			{
				e15_app_global.user.task.data.push(info);
			});
			e15_app_global.user.task.dirty = true;
			update_user_task();
		}
		break;
	case 1047: //用户持仓信息
		update_user_pos();
		break;
	default:
		ret = false;
		break;
	}
	return ret;
}

function trader_on_ins_win_close(row)
{
	var dg = $('#user_ctrl_p');
	grid_append(dg,row);
}

function on_tab_change_2_trader(tab_cb)
{
	if( tab_cb.first )
	{
		tab_cb.on_tab_change = on_tab_change_2_trader;
		tab_cb.on_ws_data = trader_tab_on_ws_data;
		tab_cb.on_ins_win_close = trader_on_ins_win_close;
	}
	update_user_list();
	update_trader_list();
	
	trader_tab_on_ws_status(e15_app_global.ws_status,tab_cb);
}

e15_app_global.on_tab_change = on_tab_change_2_trader;


function fomatter_user_money(val,row)
{
	var ret = row.m1 + row.m2;
	return ret.toFixed(2);
}

var user_columns = 
[
	{field:'ck',width:'auto',checkbox:true},
	{field:'name',title:'用户',width:100},
	{field:'status',title:'状态',width:50,formatter:fomatter_empty,styler:styler_yes_no_user},
	{field:'m0',title:'初始资金',width:100},
	{field:'mn',title:'当前资金',width:100,formatter:fomatter_user_money},
	{field:'station',title:'交易站点',width:100}
];

function on_user_select(index,row)
{
	var user = row.name.toString();
	if( user == e15_app_global.user.active)
		return;

	e15_app_global.user.active = row.name.toString();
	$('#active_user').text(e15_app_global.user.active);
	
	var json = {user:e15_app_global.user.active,strategy:e15_app_global.strategy.active};

	call_request_msg("request",{cmd:30,status:e15_app_global.strategy.active},json);
}

var user_list_view_opt = {
	data:null,
	columns:[user_columns],
	iconCls: 'icon-edit',
	toolbar:'#user_tb',
	onSelect:on_user_select
};

var traderS_columns = [
	{field:'ck',width:'auto',checkbox:true},
	{field:'station',title:'站点名',width:100},
	{field:'cnt',title:'账户数',width:60},
	{field:'ip',title:'IP地址',width:100},
	{field:'port',title:'端口',width:60},
	{field:'status',title:'在线状态'}
];

var tradeS_list_view_opt = {
	data:null,
	columns:[traderS_columns],
	toolbar:'#tradeS_tb'
};

function update_user_list()
{
	if( !e15_app_global.user.dirty )
		return;
	if( e15_app_global.user.list.length == 0 )
		return;
	e15_app_global.user.dirty = false;

	update_grid_view('#user_list',e15_app_global.user.list,user_list_view_opt);
}

var user_pos_columns = [
	{field:'ck',width:'auto',checkbox:true},
	{field:'id',title:'合约',width:100},
	{field:'bv',title:'多仓量',width:60},
	{field:'bp',title:'多仓均价',width:100},
	{field:'sv',title:'空仓量',width:60},
	{field:'sp',title:'空仓均价',width:100},
];

var user_pos_view_opt = {
	data:null,
	columns:[user_pos_columns],
	toolbar:'#user_pos_tb'
};

function update_user_pos()
{
	if( !e15_app_global.user.pos.dirty )
		return;
	e15_app_global.user.pos.dirty = false;
	update_grid_view('#user_pos', e15_app_global.user.pos.data,user_pos_view_opt).datagrid('enableFilter');
}

function on_user_task_selected(index,row)
{
	e15_app_global.user.task.selected = row;
	var dt = render_day_time(row.uuid[2],row.uuid[3]);
	$('#user_selected_pos').text(`${row.ins} ${row.uuid[1]}:${row.uuid[8]}/${row.uuid[4]}/${row.uuid[5]} ${dt}`);
	if( row.dir > 0 )
		$('#user_selected_pos').css('color', 'red');
	else
		$('#user_selected_pos').css('color', 'green');
}

function update_user_task()
{
	if( !e15_app_global.user.task.dirty )
		return;
	e15_app_global.user.task.dirty = false;

	user_pos_view_opt.data = e15_app_global.user.pos.data;

	e15_app_global.user.task.grid = show_pos_view(e15_app_global.user.task.data,'#user_task','#user_task_tb',on_user_task_selected);
}

function update_trader_list()
{
	if( !e15_app_global.trader.dirty )
		return;
	if( e15_app_global.trader.list.length == 0 )
		return;
	e15_app_global.trader.dirty = false;

	update_grid_view('#traderS_list',e15_app_global.trader.list,tradeS_list_view_opt);
}

function styler_yes_no_user(val,row)
{
	if( val > 0 )
		return {class:'icon-ok'};
	return {class:'icon-cancel'};
}

function fomatter_ctrl_info_user(val,row)
{
	if( val > 0 )
		return val;
	return '';
}


function trade_append(dg_view,win)
{
    $(win).window('open');
}

function trade_remove(dg_view,win)
{
}

function check_trade_win_close(win)
{

}