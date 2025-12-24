
function fomatter_type(t,row)
{
	switch( t )
	{
	case 1:
		return "期货";
	case 2:
		return "期权";
	case 6:
		return "个股期权"
	default:
		return t;
	}
	return t;
}

function fomatter_id(t,row)
{
	if( !row.children )
	{
		if( !row.ms )
			return t;
		if( row.ms == 1 )
			return `${t} (主)`
		if( row.ms == 2 )
			return `${t} (次)`
		return t;
	}
	if( row.children.length == 0 )
		return t;
	return `${t}&nbsp;&nbsp;&nbsp;&nbsp;(${row.children.length})`;
}

var exchange_list ={
	'SHFE':[0,'上期所'],
	'DCE':[1,'大商所'],
	'CZCE':[2,'郑商所'],
	'CFFEX':[3,'中金所'],
	'INE':[4,'能源所'],
	'GFEX':[5,'广期所']
};

function fomatter_exchange(ex,row)
{
	if( !exchange_list[ex] )
		return ex;
	return `${ex}&nbsp;&nbsp;&nbsp;&nbsp;(${exchange_list[ex][1]})`;
}

var filter_type =
[
{
	field:'type',
	type:'combobox',
	options:{
		panelHeight:'auto',
		data:[{value:'',text:'全部'},{value:'1',text:'期货'},{value:'2',text:'期权'},{value:'6',text:'个股期权'}],
		onChange:function(value)
		{
			if( dg_ins == undefined )
				return;
			if (value == ''){
				dg_ins.treegrid('removeFilterRule', 'type');
			}
			else
			{
				dg_ins.treegrid('addFilterRule', {
					field: 'type',
					op: 'equal',
					filter_children:false,
					filter_formatter:false,
					value: value
					//fomatter_type(value)
				});
			}
			dg_ins.treegrid('doFilter');
		}
	}
},
{
	field:'ex',
	type:'combobox',
	options:{
		panelHeight:'auto',
		data:[
			{value:'',text:'全部'},
			{value:'SHFE',text:'上期所(SHFE)'},
			{value:'DCE',text:'大商所(DCE)'},
			{value:'CZCE',text:'郑商所(CZCE)'},
			{value:'CFFEX',text:'中金所(CFFEX)'},
			{value:'INE',text:'能源所(INE)'},
			{value:'GFEX',text:'广期所(GFEX)'}
		],
		onChange:function(value)
		{
			if( dg_ins == undefined )
				return;
			if (value == ''){
				dg_ins.treegrid('removeFilterRule', 'ex');
			}
			else
			{
				dg_ins.treegrid('addFilterRule', {
					field: 'ex',
					op: 'equal',
					filter_children:false,
					filter_formatter:false,
					value: value
					//fomatter_type(value)
				});
			}
			dg_ins.treegrid('doFilter');
		}
	}
}
]

var ins_columns = [
	{field:"id","title":'品种/合约',width:120,formatter:fomatter_id},
//	{field:"type","title":'类型',width:80,formatter:fomatter_type},
	{field:"name","title":'品种名称',width:60},
	{field:"ex","title":'交易所',width:100,formatter:fomatter_exchange},
	{field:"multi","title":'合约乘数',align:'right'},
	{field:"tick","title":'变动价',align:'right'},
	{field:"ref","title":'标的物/主力',width:80},
	{field:"O","title":'上市日期',width:60},
	{field:"E","title":'过期日',width:60}	
];

var ins_view_opt = {
	data:null,
	columns:[ins_columns],
//    rownumbers:true,
	selectOnCheck:false,
	singleSelect:true,
	idField: 'id',
	treeField:'id',
	enableFilter:true,
	onSelect: function(row)
	{
		var ins = "";
		if( !row.pid )
		{
			ins = row.ref.toString();
		}
		else
		{
			ins = row.id.toString();
		}

		if( e15_app_global.dia.ins == ins )
		{
			return;
		}

		e15_app_global.dia.ins = ins;

		$('#active_instrument').text(e15_app_global.dia.ins);
		if( !e15_app_global.myChart )
			return;
//		e15_app_global.myChart.Clear();
		e15_app_global.dia.wait1053 = true;
		call_request_msg("request",{cmd:19},{id_list:[e15_app_global.dia.ins]});
	},
	emptyMsg : "数据加载中..."
}

function show_ins(ui,json)
{
	var data = [];

	$.each(json,function(i,p)
	{
		var ref = '--';
		var g = {id:i,name:p.pi.n,ex:p.pi.ex,multi:p.pi.M,tick:p.pi.t/10000,state:"closed",children:[],type:p.pi.pt};
		$.each(p.ins,function(j,ins)
		{
			if( ins.ms == 1 )
				ref = ins.i;
			g.children.push({id:ins.i,pid:ins.p,name:p.pi.n,ex:p.pi.ex,multi:p.pi.M,tick:p.pi.t/10000,O:ins.O,E:ins.E,ref:ins.ui,type:p.pi.pt,ms:ins.ms})
		});
		g.ref = ref;
		data.push(g);
	});

    ins_view_opt.data = data;
	dg_ins = update_tree_view(ui,ins_view_opt,30,[10,20,30,50,100]);
    dg_ins.datagrid('enableFilter',filter_type);//.datagrid('columnMoving');
}

function formatter_parent_node(t,row)
{
	if( !row.children )
		return t;
	if( row.children.length == 0 )
		return t;
	return `${t}&nbsp;&nbsp;&nbsp;&nbsp;(${row.children.length})`;
}

var ins_view_opt_simple = 
{
	data:null,
	idField: 'id',
	treeField:'id',
	selectOnCheck:false,
	singleSelect:true,
	columns:[[
		{field:'id',width:120,title:"ID",formatter:formatter_parent_node},
		{field:'name',width:120,title:"名称"},
	]]
};

function show_instrument_select()
{
	if(e15_app_global.instrument.dirty )
	{
		e15_app_global.instrument.dirty = false;
		ins_view_opt_simple.data = e15_app_global.instrument.tree;
		show_tree_view('#pis_id',ins_view_opt_simple).datagrid('enableFilter');
	}
	$('#instrument_select_win').window('open');
}

function on_ins_list(json)
{
	e15_app_global.instrument.tree = [];
	e15_app_global.product_list = [];
	$.each(exchange_list,function(ex,v)
	{
		e15_app_global.instrument.tree.push({id:ex,name:v[1],children:[],state:"closed",type:0})
	});

	var ins_array = [];

	$.each(json,function(i,p)
	{
		ins_array = [];
		e15_app_global.product_list[p.pi.p.toString()] = p.pi.n.toString();
		$.each(p.ins,function(j,ins)
		{
			ins_array.push({id:ins.i.toString(),name:p.pi.n.toString(),type:2})
		});

		var idx = exchange_list[p.pi.ex.toString()][0];
		e15_app_global.instrument.tree[idx].children.push({id:p.pi.p.toString(),name:p.pi.n.toString(),children:ins_array,state:"closed",type:1});
	});
	e15_app_global.instrument.dirty = true;
	show_ins('#insturment_list',json);
	//show_tree_view('#pis_id',ins_view_opt).datagrid('enableFilter');
}
