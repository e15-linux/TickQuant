
var global_encoder = new E15_CmdJson();

var e15_app_global = {
	myname:"",
	myChart:null,
	seriesIndex :0,
	dataIndex :0,
	tabs:
	{
		init_ok:false,
		index:-1,
		info:[
			{on_ins_win_close:undefined,on_tab_change:undefined,first:true,on_ws_status:undefined,on_ws_data:undefined},
			{on_ins_win_close:undefined,on_tab_change:undefined,first:true,on_ws_status:undefined,on_ws_data:undefined},
			{on_ins_win_close:undefined,on_tab_change:undefined,first:true,on_ws_status:undefined,on_ws_data:undefined},
			{on_ins_win_close:undefined,on_tab_change:undefined,first:true,on_ws_status:undefined,on_ws_data:undefined},
			{on_ins_win_close:undefined,on_tab_change:undefined,first:true,on_ws_status:undefined,on_ws_data:undefined}
		],
		current:undefined
	},
	ws_status :false,
	strategy:
	{
		map : [],
		list: [],
		list_dirty:true,
		active :null,
		pos:{
			data:[],
			dirty:true,
			selected:null,
			grid:null
		}
	},
	k_level:[],
	depth:
	{
		list :{},
		dirty:true
	},
	user:
	{
		active:null,
		list:[],
		map:{},
		dirty:true,

		pos:{
			data:[],
			dirty:true,
			grid:null
		},
		task:{
			data:[],
			dirty:true,
			selected:null,
			grid:null
		},
		ctrl:{
			dirty :true,
			strategy:[
				{type:0,buy:1,sell:1,over:1,label1:'多仓:',label2:'空仓:',label3:'加仓:'},
				{type:1,buy:1,sell:1,over:0,label1:'主:',label2:'次:',label3:'其他:'},
				{type:3,buy:1,sell:1,over:0,label1:'多仓:',label2:'空仓:',label3:'加仓:'}
			],
			instrument:[]	
		}
	},
	trader:
	{
		list:[],
		map:{},
		dirty:true
	},
	instrument:{
		tree:[],
		dirty:true
	},
	product_list:[],
	dia:{
		ins:null,
		data:[],
		tag:[],
		json:null,
		dirty:true,
		type:-1,
		wait1053:false
	}
};

function call_request_msg(url,cmd,json,on_response)
{
	var buffer = global_encoder.Dump(cmd,json);
	$.ajax({type:"POST",url:url,contentType: 'application/arraybuffer',processData: false,data:buffer,success:on_response});
}
