var strategy_ctrl_type = [
	'开仓方向',
	'主力级别',
	'账户自决',
	'默认倍数'
]

var strategy_ctrl_tips = [
	'开仓总控制，当此配置为禁止时，则任何合约都不能开对应的仓',
	'根据合约的主力，次主力属性进行限制；合约级别配置不受此约束',
	'当(品种/合约)头寸未配置时：禁止开仓或者由交易账号配置决定',
	'当(品种/合约)头寸未配置时：策略头寸的倍数，0表示禁止开仓'
]

function fomatter_empty(val,row)
{
	if( val == 0 )
		return "";

	if( row.type != 3)
		return '';
	return val;
}

function empty_val0_or_row0(val,row)
{
	if( val == 0 )
		return "";
	if( row.type == 0 )
		return '';
	return val;
}

function styler_yes_no(val,row)
{
	if( val == 0 )
		return {class:'icon-cancel'};

	do
	{
		if( !row.type )
			break;
		if( row.type != 3 )
			break;
		return ;
	}while(0)

	return {class:'icon-ok'};
}

function fomatter_empty_on_0(val,row)
{
	if( val == 0 )
		return "";
	return val;
}

function styler_no_val0(val,row)
{
	if( val == 0 )
	{
		return {class:'icon-cancel'};
	}
}

function styler_val0_row0(val,row)
{
	if( val == 0 )
	{
		return {class:'icon-cancel'};
	}
	if( row.type == 0 )
	{
		return {class:'icon-ok'};
	}
	return;
}

function fomatter_ctrl_type(val,row)
{
	return strategy_ctrl_type[val];
}

function fomatter_ctrl_tips(val,row)
{
	return strategy_ctrl_tips[row.type];
}

var strategy_ctrl_columns = [
	{field:'type',title:'类型',formatter:fomatter_ctrl_type},
	{field:'label1',title:'',width:80,align:'right'},
	{
		field:'buy',title:'',formatter:fomatter_empty,styler:styler_yes_no ,
		editor:{
			type:'combobox',
			options:
			{
				data:[{id:1,text:'允许'},{id:0,text:'禁止'}],
				valueField:'id',
				textField:'text'
			}
		},
		width:70,align:'center'
	},
	{field:'label2',title:'',width:80,align:'right'},
	{
		field:'sell',title:'',formatter:fomatter_empty,styler:styler_yes_no ,
		editor:{
			type:'combobox',
			options:
			{
				data:[{id:1,text:'允许'},{id:0,text:'禁止'}],
				valueField:'id',
				textField:'text'
			}
		},
		width:70,align:'center'
	},
	{field:'label3',title:'',width:80,align:'right'},
	{
		field:'over',title:'',formatter:fomatter_empty,styler:styler_yes_no ,
		editor:{
			type:'combobox',
			options:
			{
				data:[{id:1,text:'允许'},{id:0,text:'禁止'}],
				valueField:'id',
				textField:'text'
			}
		},
		width:70,align:'center'
	},
	{field:'tips',title:'',width:500,align:'left',formatter:fomatter_ctrl_tips},
]

var strategy_ctrl_view_opt = {
	data:null,
	columns:[strategy_ctrl_columns],
	toolbar:'#strategy_ctrl_tb',
	iconCls: 'icon-edit',
	showHeader:false,
	enableCellEditing:true,
}

var strategy_ctrl_p_columns = [
	{field:'ck',width:'auto',checkbox:true},
	{field:'id',title:'ID',width:100},
	{field:'name',title:'名称',width:100},
	{
		field:'buy',title:'多仓',
		formatter:fomatter_empty_on_0,
		styler:styler_no_val0 ,
		editor:{
			type:'numberspinner',
			options:
			{
				min:0,
			}
		},
		width:70,align:'center'
	},
	{
		field:'sell',title:'空仓',
		formatter:fomatter_empty_on_0,
		styler:styler_no_val0 ,
		editor:{
			type:'numberspinner',
			options:
			{
				min:0,
			}
		},
		width:70,align:'center'
	},
	{
		field:'over',title:'加仓',
		formatter:fomatter_empty_on_0,
		styler:styler_no_val0 ,
		editor:{
			type:'numberspinner',
			options:
			{
				min:0,
			}
		},
		width:70,align:'center'
	}
]

var strategy_ctrl_p_view_opt = {
	iconCls: 'icon-edit',
	data:null,
	columns:[strategy_ctrl_p_columns],
	toolbar:'#strategy_ctrl_p_tb',
	enableCellEditing:true
}

var user_strategy_ctrl_view_opt = {
	data:null,
	columns:[strategy_ctrl_columns],
	onBeforeEdit: function(index, row, field){
		// 根据行数据决定是否修改编辑器
		do
		{
			if (row.type != 3)
				break;
			var e = $(this).datagrid('getColumnOption', "buy");
			e.editor = {
				type:'numberspinner',
				options:
				{
					min:0,
				}
			};
			e = $(this).datagrid('getColumnOption', "sell");
			e.editor = {
				type:'numberspinner',
				options:
				{
					min:0,
				}
			};
			e = $(this).datagrid('getColumnOption', "over");
			e.editor = {
				type:'numberspinner',
				options:
				{
					min:0,
				}
			};
		}while(0);
	},
	toolbar:'#user_strategy_ctrl_tb',
	iconCls: 'icon-edit',
	enableCellEditing:true,
	showHeader:false
}

//------------------------------------------------------------------------
var user_ctrl_p_columns = [
	{field:'ck',width:'auto',checkbox:true},
	{field:'id',title:'ID',width:100},
	{field:'name',title:'名称',width:100},
	{
		field:'buy',title:'多仓',
		formatter:fomatter_empty_on_0,
		styler:styler_no_val0 ,
		editor:{
			type:'numberspinner',
			options:
			{
				min:0,
			}
		},
		width:70,align:'center'
	},
	{
		field:'sell',title:'空仓',
		formatter:fomatter_empty_on_0,
		styler:styler_no_val0 ,
		editor:{
			type:'numberspinner',
			options:
			{
				min:0,
			}
		},
		width:70,align:'center'
	},
	{
		field:'over',title:'加仓',
		formatter:fomatter_empty_on_0,
		styler:styler_no_val0 ,
		editor:{
			type:'numberspinner',
			options:
			{
				min:0,
			}
		},
		width:70,align:'center'
	}
]

var user_ctrl_p_view_opt = {
	iconCls: 'icon-edit',
	data: null,
	columns:[user_ctrl_p_columns],
	toolbar:'#user_ctrl_p_tb',
	enableCellEditing:true
}


function strategy_ctrl_p(view,user)
{
	do
	{
		if( !user )
			break;
		if( e15_app_global.user.active && e15_app_global.user.active.length > 0)
			break;
		$.messager.alert('用户策略开仓配置',"当前未选定用户",'error');
	}while(0);

	var dg = $(view);
	var m = dg.datagrid('getChanges','updated');
	var a = dg.datagrid('getChanges','inserted');
	var d = dg.datagrid('getChanges','deleted');

	var json = {
		id:e15_app_global.strategy.active,
		ctrl:[],
	};

	if( user )
	{
		json.user = e15_app_global.user.active;
	}
	//需要删除的配置
	$.each(d,function(i,v){
		json.ctrl.push({id:v.id.toString()});
	})

	$.each(a,function(i,v){
		json.ctrl.push({id:v.id.toString(),ctrl:{b: parseInt(v.buy),s:parseInt(v.sell),o:parseInt(v.over)}});
	})
	$.each(m,function(i,v){
		json.ctrl.push({id:v.id.toString(),ctrl:{b: parseInt(v.buy),s:parseInt(v.sell),o:parseInt(v.over)}});
	})

	call_request_msg("request",{cmd:1057,status:e15_app_global.strategy.active},json);//19:
 	dg.datagrid('acceptChanges');
}


function strategy_ctrl(view,user) //type= user_ctl | strategy_ctrl
{
	var dg = $(view);
	var m = dg.datagrid('getChanges','updated');
	if( !m )
		return;
	if( m.length < 1 )
		return;

	do
	{
		if( !user )
			break;
		if( e15_app_global.user.active && e15_app_global.user.active.length > 0)
			break;
		$.messager.alert('用户策略开仓配置',"当前未选定用户",'error');
	}while(0);
	
	var json = {
		id:e15_app_global.strategy.active,
		ctrl:{}
	};
	if( user )
	{
		json.user = e15_app_global.user.active;
	}

	$.each(m,function(i,ctrl){
		switch( ctrl.type )
		{
		case 0:
			json.ctrl.m = {b: parseInt(ctrl.buy),s:parseInt(ctrl.sell),o:parseInt(ctrl.over)};
			break;
		case 1:
			json.ctrl.p = {d:parseInt(ctrl.buy),m:parseInt(ctrl.sell),n:parseInt(ctrl.over)};
			break;
		case 2:
		case 3:
			json.ctrl.v = {b:parseInt(ctrl.buy),s:parseInt(ctrl.sell),o:parseInt(ctrl.over)};
			break;
		default:
			return;
		}
	});
	
	call_request_msg("request",{cmd:1056,status:e15_app_global.strategy.active},json);

 	dg.datagrid('acceptChanges');
}

function close_task(user)
{
	//Trade_Msg_StrategyPosClose = 1039
	var pos = undefined; 
	if( user )
	{
		pos = e15_app_global.user.task.selected;
	}
	else
	{
		pos = e15_app_global.strategy.pos.selected;
		e15_app_global.strategy.pos.selected = undefined;
	}
	if( !pos )
	{
		$.messager.alert('平仓',"当前未选仓位",'error');
		return;
	}

	do
	{
		if( !user )
			break;
		if( e15_app_global.user.active && e15_app_global.user.active.length > 0)
			break;
		$.messager.alert('用户平仓',"当前未选定用户",'error');
		return;
	}while(0);

	uuid = e15_dump_trade_uuid_arr(pos.uuid);

	var json = {
		req: E15_build_buffer_ins_val(pos.ins.toString(), uuid)
	};
	
	if( user )
	{
		e15_app_global.user.task.selected = undefined;
		json.user = e15_app_global.user.active;
	}

	call_request_msg("request",{cmd:1039,status:pos.uuid[1],receiver:pos.resid},json);
}

function reopen_task()
{
	//Trade_Msg_StrategyPosReopen = 1040
	var pos = e15_app_global.strategy.pos.selected;
	if( !pos )
	{
		$.messager.alert('补仓',"当前未选仓位",'error');
		return;
	}
	var json = {
		ins:pos.ins.toString(),
		uuid: e15_dump_trade_uuid_arr(pos.uuid)
	};
	call_request_msg("request",{cmd:1040,status:pos.uuid[1],receiver:pos.resid},json);
}

function clear_task(user)
{
	do
	{
		if( !user )
			break;
		if( e15_app_global.user.active && e15_app_global.user.active.length > 0)
			break;
		$.messager.alert('用户清仓',"当前未选定用户",'error');
	}while(0);

	var json = {};
	if( user )
	{
		json.user = e15_app_global.user.active;
	}
	call_request_msg("request",{cmd:1048,status:e15_app_global.strategy.active},json);
}