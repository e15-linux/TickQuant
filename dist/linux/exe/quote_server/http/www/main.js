
var dg_ins = undefined;
var dg_depth = undefined;

function on_tab_change(title,index)
{
	if( index == 1 )
	{
		$('#depth-tools').show();
	}
	else
	{
		$('#depth-tools').hide();
	}
	
	return false;
}

function padTo2Digits(num)
{
	return num.toString().padStart(2,'0');
}
function padTo3Digits(num)
{
	return num.toString().padStart(3,'0');
}

function render_time(data,row)
{
    var day = row[1];
    if( day == 0 )
        return "";
    var d = Math.floor(day / 10000) + '-' + padTo2Digits(Math.floor(day/100)%100) + '-' + padTo2Digits(Math.floor(day%100));
    var s = padTo2Digits(Math.floor(data / 10000000)) + ':'
            + padTo2Digits(Math.floor(data / 100000)%100) + ':'
            + padTo2Digits(Math.floor(data / 1000)%100) + ':'
            + padTo3Digits(Math.floor(data %1000));
    return `${d} ${s}`;
}

function render_price(data)
{
	if( data < 0 )
		return '-';
	var s = Number(data)/Number(10000);
	return s;
}

var depth_view_opt = {
	data:null,
	columns:null,
	rownumbers:true,
	idField: 'f0',
	treeField:'f0',
	emptyMsg : "数据加载中..."
}

var depth_list = [];
var value_op = ['equal','notequal','less','lessorequal','greater','greaterorequal'];

var result_filter = [];

function show_depth(json)
{
	var depth_columns = [];
	result_filter = [];
	for( var i=0; i< json.fields.length; i++)
	{
        depth_columns.push({field:`f${i}`,"title":json.fields[i].toString(),align:'right',width:60});
		if( i > 1 )
		{
			result_filter.push({
				field:`f${i}`,
				type:'numberbox',
				options:{precision:3},
				options:null,
				op:value_op
			});
		}
	}
    depth_columns[1].hidden = true;
    depth_columns[2].hidden = true;
    depth_columns[3].order = 'desc';
    depth_columns[3].sortable = true;
	depth_columns[3].width = 150;
	depth_columns[8].width = 80;

	depth_view_opt.data = [];
	depth_view_opt.columns = [depth_columns];

    depth_list = [];
    $.each(json.depth,function(i,depth){
        var di = {};
        for( var i=0; i< json.fields.length; i++)
        {
            di[`f${i}`] = depth[i];
        }
        di.f3 = render_time(depth[3],depth);
        di.f4 = render_price(depth[4]);
        di.f5 = render_price(depth[5]);
        di.f6 = render_price(depth[6]);
		di.f8 = render_price(depth[8]);

        for( var i=11;i<19;i++)
        {
            di[`f${i}`] = render_price(depth[i]);
        }

        di.f20 = render_price(depth[20]);
        depth_list.push(di);
    })
    depth_view_opt.data = depth_list;
    depth_view_opt.columns = [depth_columns];
	
	$('#ins').hide();
	$('#depth').show();
    show_grid_view('#result_depth',depth_view_opt,30,[10,20,30,50,100]).datagrid('enableFilter',result_filter).datagrid('columnMoving');
}


var subscribe_list = {};


function show_depth2(json)
{
	var di = {};
	for( var i=0; i< json.length; i++)
	{
		di[`f${i}`] = json[i];
	}
	di.f3 = render_time(json[3],json);
	di.f4 = render_price(json[4]);
	di.f5 = render_price(json[5]);
	di.f6 = render_price(json[6]);
	di.f8 = render_price(json[8]);

	for( var i=11;i<19;i++)
	{
		di[`f${i}`] = render_price(json[i]);
	}

	di.f20 = render_price(json[20]);

	depth_list.push(di);

	$('#result_depth').datagrid('loadData',depth_list);
}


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
	{field:"id","title":'品种/合约',width:150,formatter:fomatter_id},
	{field:"type","title":'类型',width:80,formatter:fomatter_type},
	{field:"name","title":'品种名称',width:120},
	{field:"ex","title":'交易所',width:120,formatter:fomatter_exchange},
	{field:"multi","title":'合约乘数',align:'right'},
	{field:"tick","title":'最小变动价',align:'right'},
	{field:"O","title":'上市日期',width:60},
	{field:"E","title":'过期日',width:60},
	{field:"ref","title":'标的物/主力',width:100}
];

var ins_view_opt = {
	data:null,
	columns:[ins_columns],
//    rownumbers:true,
	selectOnCheck:false,
	singleSelect:true,
	idField: 'id',
	treeField:'id',
//    pagination:true,
	emptyMsg : "数据加载中..."
}



function show_ins(json)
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
	$('#depth').hide();
	$('#ins').show();
	
	dg_ins = show_tree_view('#result_ins',ins_view_opt,30,[10,20,30,50,100]);
    dg_ins.datagrid('enableFilter',filter_type);//.datagrid('columnMoving');
}

function on_quote_server_data(json,cmd)
{
	if( !cmd )
		return;
	if( json == null )
		return;
	switch( cmd.cmd )
	{
	case 14:
		show_ins(json);
		break;
	case 1:
	case 10:
	case 11:
	case 12:
	case 13:
	case 15:
	case 16:
		show_depth(json);
		break;
	case 2:
		show_depth2(json);
		break;
	default:
		console.log(cmd,json);
		break;
	}
}

function on_query_response(data)
{
	var req = new E15_CmdJson();
	req.Import(data);

	on_quote_server_data(req.import.json,req.import.cmd);
}


function query_ins()
{
	var day = -1;//$('#quote_day').val();

	var data = {"day":day};
	var str = JSON.stringify(data);
	$.ajax({method:"POST",url:"v2/ins",data: str, xhrFields:{responseType:"arraybuffer"}, success:on_query_response});
	return false;
}

function date_to_int(date)
{
    const year = date.getFullYear();
    const month = date.getMonth() + 1;
    const day = date.getDate();

    return year*10000 + month*100+day;
}

function query_close()
{
	//var day = date_to_int($('#quote_day').datebox("calendar").calendar("options").current);
	var data = {"day":-1};
	var str = JSON.stringify(data);

    if( $('#opt').checkbox('options').checked )
    {
        $.ajax({method:"POST",url:"v2/price",data: str, xhrFields:{responseType:"arraybuffer"}, success:on_query_response});
    }
    else
    {
        $.ajax({method:"POST",url:"v2/fut_price",data: str, xhrFields:{responseType:"arraybuffer"}, success:on_query_response});
    }

	return false;
}

function do_nothing()
{
	return false;
}

function query_depth()
{
	var ins = $('#ins_id').val();

	var day_str = $('#t1').val();
	var date = new Date(day_str)
	var day1 = date.getFullYear() * 10000 + (date.getMonth()+1)* 100 + date.getDate();
	var ss1 =  date.getHours()*10000 + date.getMinutes()*100 + date.getSeconds();
	var t1 = day1*1000000 + ss1;

	day_str = $('#t2').val();
	date = new Date(day_str)
	var day2 = date.getFullYear() * 10000 + (date.getMonth()+1)* 100 + date.getDate();
	var ss2 =  date.getHours()*10000 + date.getMinutes()*100 + date.getSeconds();
	var t2 = day2*1000000 + ss2;

	var data = {
		"ins":ins,
		"begin":t1,
		"end":t2
	};
	var str = JSON.stringify(data);
	console.log(data,str);
	$.ajax({method:"POST",url:"v2/depth",data: str, xhrFields:{responseType:"arraybuffer"}, success:on_query_response});
	return false;
}

//订阅实时行情
function subscribe_depth()
{
	var ins = $('#ins_id').val();
	if( ins.length == 0 )
		return;
	var data = {
		"ins":ins
	};

	if( subscribe_list[ins] )
	{
		data.op = 0;
		subscribe_list[ins] = 0;
	}
	else
	{
		data.op = 1;
		subscribe_list[ins] = 1;
	}

	var str = JSON.stringify(data);
	console.log("subscribe",str);
	$.ajax({method:"POST",url:"v2/subscribe",data: str, xhrFields:{responseType:"arraybuffer"},success:do_nothing});
	return false;
}

function on_ws_status(status,msg)
{
    $("#ws_status").text(msg);
}

$(document).ready(function()
{
	E15_WebSocket("ws",on_quote_server_data,on_ws_status);
});
