
var tab_content_view=[
	{
		id:'#dia_kline',
		on_change:on_tab_change_2_signal
	},
	{
		id:'#strategy_config',
		on_change:on_tab_change_2_strategy
	},
	{
		id:'#trade_info',
		on_change:on_tab_change_2_trader
	},
	{
		id:'#instrument_info',
		on_change:null
	},
	{
		id:'#backtest',
		on_change:null
	}
]

function check_pis_window_close(win)
{
	$(win).window('close');

	if( !e15_app_global.tabs.current  )
		return;
	if( !e15_app_global.tabs.current.on_ins_win_close )
		return;

	var ins = $('#pis_id').treegrid('getSelected');
	if( !ins )
		return ;
	if( !ins._parentId )
		return;
	
	var b = $('#pis_buy').numberspinner('getValue');
	var s = $('#pis_sell').numberspinner('getValue');
	var o = $('#pis_over').numberspinner('getValue');

	var conf = {
		id:ins.id,
		name:ins.name,
		type:ins.type,
		buy:b,
		sell:s,
		over:o
	}

	e15_app_global.tabs.current.on_ins_win_close(conf);
}
function check_logout(data)
{
	magic = data.magic;
	$('body').load('main');
}
function user_menuHandler(item)
{
	if( item.name == "logout")
	{
		$.ajax({method:"POST",url:"logout",data: null, success:check_logout});
		return;
	}
	if( item.name == "changepwd")
	{
		console.log('do changepwd ...');
		return;
	}
}

function on_tab_change(title,index)
{
	var tab_pos = index;
	if( index == 3 )
		tab_pos = 0;
	else if( index == 4 )
		tab_pos = 0;

	e15_app_global.tabs.index = index;
	e15_app_global.tabs.current = e15_app_global.tabs.info[index];
	if( tab_content_view[index].on_change )
		tab_content_view[index].on_change(e15_app_global.tabs.current);
	$('#tabs_content').tabs().tabs('select',tab_pos);
	if( tab_pos == 0 )
	{
		$('#header_dia').show();
		$('#header_config').hide();
	}
	else
	{
		$('#header_dia').hide();
		$('#header_config').show();
	}
	return false;
}

function ctrl_accept(){
	// var dt = $(this);
	// if (endEditing()){
	// 	dt.datagrid('acceptChanges');
	// }
}

function is_same_pos(a,b)
{
	if( a.ins.toString() != b.ins.toString() )
		return false;
	var i;
	for( i= 0; i< 9;i++)
	{
		if( a.uuid[i] != b.uuid[i]  )
			return false;
	}
	return true;
}

function get_ins_product( ins)
{
	return ins.match(/\D+/)[0];
}

function format_ctrl_pi(json)
{
	var ctrl_pi = [];
	if( json.ctrl_p )
	{
		$.each(json.ctrl_p,function(i,item){
			var id = item.id.toString();
			var name = e15_app_global.product_list[id];
			ctrl_pi.push({id:id,name:name,buy:item.ctrl.b,sell:item.ctrl.s,over:item.ctrl.o});
		});
	}
	if( json.ctrl_i )
	{
		$.each(json.ctrl_i,function(i,item){
			var id = item.id.toString();
			var pid = id.match(/\D+/)[0];
			var name = e15_app_global.product_list[pid];
			ctrl_pi.push({id:id,name:name,buy:item.ctrl.b,sell:item.ctrl.s,over:item.ctrl.o});
		});
	}
	return ctrl_pi;
}

function default_ws_data_handler(json,cmd)
{
	var ret = true;
	switch(cmd.cmd)
	{
	case 0://user name
		e15_app_global.myname = json.username.toString();
		break;
	case 1:
		on_ins_list(json);
		break;
	case 2:
		e15_app_global.trader.map = {};
		e15_app_global.trader.list = [];

		$.each(json,function(i,t){
			var id = t.station.toString();
			var ip = null;
			if( t.ip )
				ip = t.ip.toString();
			e15_app_global.trader.map[id] = {station:id,ip:ip,port:t.port,mode:t.mode,status:0};
			e15_app_global.trader.list.push(e15_app_global.trader.map[id]);
		})
		e15_app_global.trader.dirty = true;
		break;
	case 3:
		$.each(json,function(id,t){
			if(e15_app_global.trader.map[id])
			{
				e15_app_global.trader.map[id].ip = t.ip.toString();
				e15_app_global.trader.map[id].port = t.port;
				if( t.port > 0 )
					e15_app_global.trader.map[id].status = 1;
				else
					e15_app_global.trader.map[id].status = 0;
			}
		});
		e15_app_global.trader.dirty = true;
		break;
	case 28:
		$.each(json.depth,function(i,info)
		{
			var ins = info[0].toString();
			e15_app_global.depth.list[ins] = [info[1],info[2]];
			
		});
		e15_app_global.depth.dirty = true;	
		break;		
	case 32://策略列表
		$.each(json,function(i,info)
		{
			$.each(info.detail.level,function(i,level)
			{
				e15_app_global.k_level.push(level.toString());
			});
			var ctrl_pi = format_ctrl_pi(info.detail);

			var strategy_item = {
				id:info.detail.id,
				name:info.detail.name.toString(),
				level:info.detail.level,
				desc:info.detail.desc.toString(),
				sn:`${info.detail.id}:${info.detail.name}`,
				ctrl:[
					{type:0,buy:info.detail.ctrl.m.b,sell:info.detail.ctrl.m.s,over:info.detail.ctrl.m.o,label1:'多仓:',label2:'空仓:',label3:'加仓:'},
					{type:1,buy:info.detail.ctrl.p.d,sell:info.detail.ctrl.p.m,over:info.detail.ctrl.p.n,label1:'主力:',label2:'次主力:',label3:'其他:'},
					{type:2,buy:info.detail.ctrl.v.b,sell:info.detail.ctrl.v.s,over:info.detail.ctrl.v.o,label1:'多仓:',label2:'空仓:',label3:'加仓:'}
				],
				ctrl_pi:ctrl_pi
			};

			if( !e15_app_global.strategy.map[info.detail.id] )
			{
				strategy_item.index = 0;
				if( e15_app_global.strategy.list )
					strategy_item.index = e15_app_global.strategy.list.length
				e15_app_global.strategy.list.push(strategy_item);
				e15_app_global.strategy.map[info.detail.id] = strategy_item;
			}
			else
			{
				var index = e15_app_global.strategy.map[info.detail.id].index;
				strategy_item.index = index;
				e15_app_global.strategy.map[info.detail.id] = strategy_item;
				e15_app_global.strategy.list[index] = strategy_item;
			}
		});
		e15_app_global.strategy.list_dirty = true;
		break;
	case Stock_Msg_StrategyTestFinish:
		if( cmd.flag.isLast != 0 )
			$('#test_proc').html("测试完毕！！" + json.errmsg );
		else
		{
			var index = cmd.seq + 1
			$('#test_proc').html("测试进度" + index + "/" + cmd.status + "---" + json.errmsg );
		}
		break;
	case 1013:
		e15_app_global.strategy.pos.data = [];
		$.each(json,function(i,info)
		{
			e15_app_global.strategy.pos.data.push(info);
		});
		e15_app_global.strategy.pos.dirty = true;

		break;
	case 1014:
		e15_app_global.user.ctrl.dirty = true;
		break;
	case 1025:
		$.each(json,function(i,info){
			e15_app_global.user.map[info.name.toString()] = info;
		});

		e15_app_global.user.list = json;
		e15_app_global.user.dirty = true;
		break;
	case 1044:
		break;
	case 1047:
		e15_app_global.user.pos.data = [];
		$.each(json,function(i,pos){
			var bv = 0;
			var bp = 0;
			var sv = 0;
			var sp = 0;
			if( pos.b )
			{
				bv = pos.b.v;
			}
			if( pos.s )
			{
				sv = pos.s.v;
			}
			if( (bv + sv) == 0)
				return;
			if( bv == 0)
			{
				bv = '--';
				bp = '--';
			}
			else
			{
				bp = pos.b.o / 10000;
			}
			if( sv == 0)
			{
				sv = '--';
				sp = '--';
			}
			else
			{
				sp = pos.s.o / 10000;
			}
			e15_app_global.user.pos.data.push({id:pos.id.toString(),bv:bv,bp:bp,sv:sv,sp:sp});
		});

		e15_app_global.user.pos.dirty = true;
		break;
	default:
		ret = false;
		break;
	}
	return ret;
}

function on_ws_cmd_data(json,cmd)
{
	var h = default_ws_data_handler(json,cmd);
	var h2 = false;
	$.each(e15_app_global.tabs.info,function(i,tab){
		if( !tab )
			return ;
		if( !tab.on_ws_data )
			return;
		h2 |= tab.on_ws_data(json,cmd,tab);
	});

	// if( h || h2 )
	// 	return;
}

function on_ws_status(status,msg)
{
	if( status > 0 )
	{
		e15_app_global.ws_status = true;
		if( !e15_app_global.tabs.init_ok)
		{
			$.each(tab_content_view,function(index,cb){
				var tab = e15_app_global.tabs.info[index];
				if( cb.on_change)
					cb.on_change(tab);
				tab.first = false;
			});
			e15_app_global.tabs.init_ok = true;
		}
	}
	else
	{
		e15_app_global.ws_status = false;
	}
	if( !e15_app_global.tabs.current )
		return;
	if( !e15_app_global.tabs.current.on_ws_status )
		return;
	e15_app_global.tabs.current.on_ws_status(status,e15_app_global.tabs.current);
}

$(document).ready(function()
{
	E15_WebSocket("ws",on_ws_cmd_data,on_ws_status);
});