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


var dia_data_list = [];
var dia_tag_list = [];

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

function do_dia_add(view){

	grid_append(view,{});

	// var editIndex = $(view).datagrid('getRows').length-1;
    // $(view).datagrid('selectRow', editIndex).datagrid('beginEdit', editIndex);
}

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
    showFooter: true,
	enableCellEditing:true
}

function do_dia_del(view,cb_func)
{
	grid_removeit(view,cb_func);
	grid_accept(view);
}

function on_dia_data(dia_json,cmd)
{
	dia_data_list = [];
	dia_tag_list = [];	

	var is_first = 1;
    $.each(dia_json,function(k,dia)
    {
		dia.class = dia.class.toString();
		dia.name = dia.name.toString();
		dia_data_list.push( dia );
		if( is_first == 1 )
		{
			$.each(dia.tags,function(t,tag){
                tag.parent= dia.class;
				tag.class = tag.class.toString();
				tag.name = tag.name.toString();
				dia_tag_list.push(tag)
			});
		}
		is_first = 0;
    });

    dia_data_list.total = dia_data_list.length;

	update_grid_view('#dia_data',dia_data_list,dia_view_opt);
	update_grid_view('#dia_tag',dia_tag_list,tag_view_opt);
}

function dia_json(textbox)
{
	var dia_json_data ={};
	dia_json_data.plugin = {};
	dia_json_data.plugin.data = {};
	dia_json_data.plugin.tag = {};
	dia_json_data.dia = {};
	dia_json_data.dia.data = [];
	dia_json_data.dia.tag = [];

	var class_dia = {};
	var class_tag = {};
	var tag_parent = {};

	var i;

	for ( i = 0; i < dia_data_list.length; i++)
	{
		dia_json_data.plugin.data[dia_data_list[i].class] = dia_class_map[dia_data_list[i].class].dll;
		if ( typeof class_dia[dia_data_list[i].class] == 'undefined' )
			class_dia[dia_data_list[i].class] = [];
		class_dia[dia_data_list[i].class].push({"name":dia_data_list[i].name.toString(),"type":dia_data_list[i].param});
	}
	$.each(class_dia,function(k,dia)
	{
		dia_json_data.dia.data.push({"class":k,"input.class": "sys::def","output":dia})
	});

	for (i = 0; i < dia_tag_list.length; i++)
	{
		tag_parent[dia_tag_list[i].class] = dia_tag_list[i].parent;
		dia_json_data.plugin.tag[dia_tag_list[i].class] = tag_class_map[dia_tag_list[i].class].dll;
		if ( typeof class_tag[dia_tag_list[i].class] == 'undefined' )
			class_tag[dia_tag_list[i].class] = [];
		class_tag[dia_tag_list[i].class].push({"name":dia_tag_list[i].name.toString(),"type":dia_tag_list[i].param});
	}
	$.each(class_tag,function(k,dia)
	{
		dia_json_data.dia.tag.push({"class":k,"input.class": tag_parent[k].toString(),"output":dia})
	});

	$(textbox).val(JSON.stringify(dia_json_data,null,'  '));
}

function dia_set(textbox)
{
	var json = $(textbox).val();
	if( json.length < 2 )
	{
		dia_json();
	}

	json = {
		data:dia_data_list,
		tag:dia_tag_list
	};

	$.ajax({type:"POST",url:"set_dia",data:JSON.stringify(json),contentType:"application/json"});
}

//获取当前的图表信息
function on_ws_status(status,msg)
{
    $('#ws_status').text(msg);
	if( status == 0 )
        return;

    $.ajax({type:"POST",url:"qry_dia",contentType:"application/json"});
}

$(document).ready(function()
{
	E15_WebSocket("ws",on_dia_data,on_ws_status);
});