
function fomatter_pos_strategy(val,row)
{
	return `${row.uuid[1]}:${row.uuid[8]}`;
}

function fomatter_pos_level(val,row)
{
	//return row.uuid[4];
	return e15_app_global.k_level[row.uuid[4]];
}

function fomatter_pos_seq(val,row)
{
	return row.uuid[5];
}

function fomatter_pos_time(val,row)
{
	return render_day_time(row.uuid[2],row.uuid[3]);
}

function fomatter_pos_profit(val,row)
{
	var ins = row.ins;
	row.profit = undefined;
	if( row.v == 0 )
		return "--"
	if( row.c == 0 )
	{
		return "--";
	}

	var s = 0;

	var multi = e15_app_global.instrument.map[ins].M;
	if( row.uuid[6] > 0 )
	{
		s = (BigInt(row.c) - BigInt(row.o)) * BigInt(multi);
	}
	else
	{
		s = ( BigInt(row.o) - BigInt(row.c) ) * BigInt(multi);
	}
	s = BigInt(s)/BigInt(10000);	
	s *= BigInt(row.v);
	row.profit = s;
	return s;
}

function render_pos_dt(uuid)
{
	return render_day_time(uuid[2],uuid[3]);
}

function render_level_k(l)
{
	return e15_app_global.k_level[l-1];
}

function render_level(data,type,row)
{
	var l = parseInt(row[3]);
	return e15_app_global.k_level[l-1];
}

function styler_direct(val,row,index)
{
	if( !row.uuid )
		return 'color:grey;'
	if( row.uuid[6] > 0 )
	{
		return 'color:red;'
	}
	return 'color:green;'
}

function styler_profit(val,row,index)
{
	if( row.profit == undefined )
		return;

	if( row.profit == 0 )
		return ;
	if( row.profit > 0 )
	{
		return 'color:red;'
	}
	return 'color:green;'
}

var strategy_pos_columns = [
	{field:'ck',width:'auto',checkbox:true},
	{field:'ins',title:'合约',width:60,styler:styler_direct},
	// {field:'strategy',title:'策略',formatter:fomatter_pos_strategy,width:50,styler:styler_direct},
	// {field:'K',title:'级别',formatter:fomatter_pos_level,width:40,styler:styler_direct},
	{field:'seq',title:'Seq',formatter:fomatter_pos_seq,width:30,align:'right'},
	{field:'time',title:'时间',formatter:fomatter_pos_time,width:115},
	{field:'p',title:'报单价',formatter:render_price,align:'right',width:60},
	{field:'o',title:'开仓价',formatter:render_price,align:'right',width:60},
	{field:'c',title:'平仓价',formatter:render_price,align:'right',width:60},
	{field:'v',title:'成交量',align:'right',width:45},
	{field:'profit',title:'盈亏',formatter:fomatter_pos_profit,width:60,styler:styler_profit}
];

//result_filter.push({field:v[0],type:'text',options:null,op:['contains','equal','notequal','beginwith','endwith','less','lessorequal','greater','greaterorequal']});
var result_filter = [
	{
		field:'o',
		type:'numberbox',
		options:{precision:4},
		options:null,
		op:['equal','notequal','less','lessorequal','greater','greaterorequal']
	},
	{
		field:'profit',
		type:'numberbox',
		options:{precision:4},
		options:null,
		op:['equal','notequal','less','lessorequal','greater','greaterorequal']
	}
];

function show_pos_view(pos,ui,toolbar,on_select)
{
	e15_app_global.user.task.dirty = false;
	var state = $(ui).data('datagrid');
	if( state )
	{
		state.options.allRows = pos;
		var dg = $(ui).datagrid();
		dg.datagrid("loadData",state.options.allRows);//,state.options.allRows);
		return dg;
	};
	var options = 
	{
		columns:[strategy_pos_columns],
		data:pos,
		toolbar:toolbar,
		onSelect:on_select
	};
	return update_grid_view(ui,pos,options).datagrid('enableFilter',result_filter);
}

function show_pos_view_froce(pos,ui,toolbar,on_select)
{
	e15_app_global.strategy.pos.dirty = false;
	var options = 
	{
		columns:[strategy_pos_columns],
		data:pos,
		toolbar:toolbar,
		onSelect:on_select
	};
	return update_grid_view(ui,pos,options).datagrid('enableFilter',result_filter);
}