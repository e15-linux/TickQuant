var dia_class_config_info = [
	{
		class:"kline",
		title:"K线图",
		dll:"kline.dll",
		name:[
			{id:"sec",name:"秒"},
			{id:"min",name:"分钟"},
			{id:"hour",name:"小时"},
			{id:"day",name:"日"},
			{id:"week",name:"周"},
			{id:"month",name:"月"},
			{id:"year",name:"年"}
		],
		name_map:{}
	},
	{
		class:"brick",
		title:"砖型图",
		dll:"brick.dll",
		name:[
			{id:"tick",name:"tick"},
			{id:"%",name:"%"}
		],
		name_map:{}
	}
]

var dia_class_map = {}
$.each(dia_class_config_info,function(i,dia){
	dia_class_map[dia.class] = dia;
	$.each(dia.name,function(j,n){
		dia.name_map[n.id] = n;
	})
})

var tag_class_config_info = [
	{
		class:"epbx",
		title:"瀑布线",
		dll:"epbx.dll"
	},
	{
		class:"ema",
		title:"均线",
		dll:"kavg.dll"
	},
	{
		class:"boll",
		title:"布林通道",
		dll:"boll.dll"
	},
	{
		class:"rsk",
		title:"RSI",
		dll: "rsi.dll"
	},
	{
		class:"kdj",
		title:"KDJ",
		dll:"kdj.dll"
	},
	{
		class:"cci",
		title:"CCI",
		dll:"cci.dll"
	},
	{
		class:"atr",
		title:"ATR",
		dll:"atr.dll"
	},
	{
		class:"wr",
		title:"WR",
		dll:"wr.dll"
	}
]

var tag_class_map = {};

$.each(tag_class_config_info,function(i,tag){
	tag_class_map[tag.class] = tag;
});


function formatter_dia_class(val,row)
{
	if( dia_class_map[val])
	{
		return dia_class_map[val].title;
	}
	return val;
}

var dia_columns = [
	{field:'ck',width:'auto',checkbox:true},
	{
		field:'class',title:'类型',width:"80px",
		formatter:formatter_dia_class,
		editor:{
			type:'combobox',
			options:
			{
				data:dia_class_config_info,
				valueField: 'class',
				textField: 'title'
			}
		}
	},
	{
		field:'name',title:'名称',width:"80px",
		editor:{
			type:'combobox',
			options:
			{
				data:null,
				valueField: 'name',
				textField: 'name'
			}
		}
	},
	{
		field:'param',title:'参数',width:"60px",
		editor:{
			type:'numberbox',
			options:{precision:0}
		}
	}
];

function formatter_tag_class(val,row)
{
	if( tag_class_map[val])
	{
		return tag_class_map[val].title;
	}
	return val;
}

var tag_columns = [
	{field:'ck',width:'auto',checkbox:true},
	{
		field:'class',title:'类型',width:"80px",
		formatter:formatter_tag_class,
		editor:{
			type:'combobox',
			options:
			{
				data:tag_class_config_info,
				valueField: 'class',
				textField: 'title'
			}
		}
	},
	{
		field:'name',title:'名称',width:"80px",
		editor:{
			type:'textbox',
		}
	},
	{
		field:'param',title:'参数',width:"60px",
		editor:{
			type:'numberbox',
			options:{precision:0}
		}
	},
	{
		field:'parent',title:'主图',width:"80px",
		formatter:formatter_dia_class,
		editor:{
			type:'combobox',
			options:
			{
				data:dia_class_config_info,
				valueField: 'class',
				textField: 'title'
			}
		}
	}
];

var dia_view_opt = {
	data:null,
	columns:[dia_columns],
	enableCellEditing:true,
	onBeforeEdit: function(index, row)
	{
		var e = $(this).datagrid('getColumnOption', "name");
		if( !e )
			return;
		if( !e.editor )
			return;

		if( row.class )
			e.editor.options.data = dia_class_map[row.class.toString()].name;
	},
}

var tag_view_opt = {
	data:null,
	columns:[tag_columns],
	enableCellEditing:true
}

function do_dia_add(view)
{
	grid_append(view,{});
	e15_app_global.dia.data.dirty = true;
}

function do_dia_del(view,cb_func)
{
	grid_removeit(view,cb_func);
	grid_accept(view);
	e15_app_global.dia.data.dirty = true;
}

function build_dia_json()
{
	if (!e15_app_global.dia.data.dirty)
		return false;
	e15_app_global.dia.data.dirty = false;

	e15_app_global.dia.json ={};
	e15_app_global.dia.json.plugin = {};
	e15_app_global.dia.json.plugin.data = {};
	e15_app_global.dia.json.plugin.tag = {};
	e15_app_global.dia.json.dia = {};
	e15_app_global.dia.json.dia.data = [];
	e15_app_global.dia.json.dia.tag = [];

	var class_dia = {};
	var class_tag = {};
	var tag_parent = {};

	var i;

	for ( i = 0; i < e15_app_global.dia.data.length; i++)
	{
		if(e15_app_global.dia.data[i].class === undefined )
			continue;
		if( e15_app_global.dia.data[i].name ===undefined )
			continue;
		if( e15_app_global.dia.data[i].param ===undefined )
			continue;
		if( !dia_class_map[e15_app_global.dia.data[i].class] )
			continue;

		e15_app_global.dia.json.plugin.data[e15_app_global.dia.data[i].class] = dia_class_map[e15_app_global.dia.data[i].class].dll;
		if ( typeof class_dia[e15_app_global.dia.data[i].class] == 'undefined' )
			class_dia[e15_app_global.dia.data[i].class] = [];
		class_dia[e15_app_global.dia.data[i].class].push({"name":e15_app_global.dia.data[i].name.toString(),"type":e15_app_global.dia.data[i].param});
	}
	$.each(class_dia,function(k,dia)
	{
		e15_app_global.dia.json.dia.data.push({"class":k,"input.class": "sys::def","output":dia})
	});

	for (i = 0; i < e15_app_global.dia.tag.length; i++)
	{
		if(e15_app_global.dia.tag[i].class === undefined )
			continue;
		if( e15_app_global.dia.tag[i].name ===undefined )
			continue;
		if( e15_app_global.dia.tag[i].param ===undefined )
			continue;
		if( e15_app_global.dia.tag[i].parent ===undefined )
			continue;

		if( !tag_class_map[e15_app_global.dia.tag[i].class] )
			continue;

		tag_parent[e15_app_global.dia.tag[i].class] = e15_app_global.dia.tag[i].parent;
		e15_app_global.dia.json.plugin.tag[e15_app_global.dia.tag[i].class] = tag_class_map[e15_app_global.dia.tag[i].class].dll;
		if ( typeof class_tag[e15_app_global.dia.tag[i].class] == 'undefined' )
			class_tag[e15_app_global.dia.tag[i].class] = [];
		class_tag[e15_app_global.dia.tag[i].class].push({"name":e15_app_global.dia.tag[i].name.toString(),"type":e15_app_global.dia.tag[i].param});
	}
	$.each(class_tag,function(k,dia)
	{
		e15_app_global.dia.json.dia.tag.push({"class":k,"input.class": tag_parent[k].toString(),"output":dia})
	});
	return true;
}

function dia_json(textbox)
{
	build_dia_json();
	$(textbox).val(JSON.stringify(e15_app_global.dia.json,null,'  '));
}

function dia_set(textbox)
{
	if( build_dia_json() )
	{
		$(textbox).val(JSON.stringify(e15_app_global.dia.json,null,'  '));
	}
	call_request_msg_status("request",{cmd:56},e15_app_global.dia.json); //Stock_Msg_DiaSet
}

function on_dia_item(pid,dia)
{
	e15_app_global.dia.data.push({
		class:dia.class.toString(),
		name:dia.name.toString(),
		param:dia.param,
		label: `${dia.param}  ${dia.name}`,
		value: pid
	});
	do
	{
		if( e15_app_global.dia.tag.length > 0 )
			break;
		if( !dia.tags )
			break;
		if( dia.tags.length < 1 )
			break;
		$.each(dia.tags,function(i,tag){
			e15_app_global.dia.tag.push({
				class:tag.class.toString(),
				name:tag.name.toString(),
				param:tag.param,
				parent:dia.class.toString()
			})
		});
	}while(0);
}

function on_dia_finish()
{
	e15_app_global.dia.data.dirty = true;
	$('#dia_level').combobox({
		onChange: function(newValue,oldValue){
			console.log(`${oldValue} ---> ${newValue}`)
			if( !e15_app_global.myChart )
				return;
			e15_app_global.myChart.ChangeLevel(newValue);
		}
	});
	$('#dia_level').combobox('loadData',e15_app_global.dia.data);
	update_grid_view('#dia_data',e15_app_global.dia.data,dia_view_opt);
	update_grid_view('#dia_tag',e15_app_global.dia.tag,tag_view_opt);
}

var chart_dia_cb = 
{
	dia_item:on_dia_item,
	dia_finish:on_dia_finish
}

function formatDate(dateString) {
    const date = new Date(dateString);
    const year = date.getFullYear();
    const month = date.getMonth() + 1;
    const day = date.getDate();

	console.log(year,month,day);
    return year*10000 + month*100 + day;
}


function ctrl_request(msgid)
{
	if( e15_app_global.dia.data.length < 1 )
	{
		alert("没有获取到有效的图表描述");
		return false;
	}
	var day1 = formatDate($('#day1').val());
	var day2 = formatDate($('#day2').val());
	var ins_id = $('#ins_id').val();
	console.log(day1,day2)
	
	call_request_msg("request",{cmd:msgid,receiver:[day2,day1]},{id_list:[ins_id]});

	return true;
}

function data_ctrl()
{
	if( ctrl_request(19) )
		e15_app_global.myChart.Clear();
	return false;
}

function set_speed()
{
	var speed =parseInt($('#speed').val())
	call_request_msg("request",{cmd:41,status:speed},null);
	return false;
}

function set_range()
{
	var day1 = formatDate($('#day1').val());
	var day2 = formatDate($('#day2').val());
	call_request_msg("request",{cmd:50,status:e15_app_global.strategy.active,receiver:[day2,day1]},null);
	return false;
}

function start_strategy()
{
	if( ctrl_request(39) )
		e15_app_global.myChart.Clear();
	$('#test_proc').html("测试开始");
	return false;
}

function stop_strategy()
{
	ctrl_request(40);
	return false;
}