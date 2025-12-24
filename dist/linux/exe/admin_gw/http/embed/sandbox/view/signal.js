
function signal_tab_on_ws_status(status,tab_cb)
{
    if( status  )
    {
        if( !e15_app_global.myChart )
        {
            var chartDom = document.getElementById('dia_kline');
            e15_app_global.myChart =  new E15_Kline( chartDom,chart_dia_cb );
			// document.addEventListener('keydown', function (event) {
			// 	const keyCode = event.keyCode;
			// 	if (keyCode === 37) { // 左方向键
			// 		var option = e15_app_global.myChart.Chart.getOption();
			// 		console.log(e15_app_global.myChart.Chart,option);
			// 		// var dataIndex = option.series[0]._focus.dataIndex;
			// 		// var dataLength = option.series[0].data.length;

			// 		e15_app_global.dataIndex = e15_app_global.dataIndex -1
			// 		if(e15_app_global.dataIndex < 0 )
			// 			e15_app_global.dataIndex = 0
			// 		console.log("left",e15_app_global.dataIndex)
			// 		e15_app_global.myChart.Chart.dispatchAction({
			// 			type: 'highlight',
			// 			seriesIndex: e15_app_global.seriesIndex,
			// 			dataIndex: e15_app_global.dataIndex
			// 		});
			// 	} else if (keyCode === 39) { // 右方向键
			// 		var option = e15_app_global.myChart.Chart.getOption();
			// 		console.log(e15_app_global.myChart.Chart,option);

			// 		e15_app_global.dataIndex = e15_app_global.dataIndex + 1
			// 		console.log("right",e15_app_global.dataIndex)
			// 		e15_app_global.myChart.Chart.dispatchAction({
			// 			type: 'highlight',
			// 			seriesIndex: e15_app_global.seriesIndex,
			// 			dataIndex: e15_app_global.dataIndex
			// 		});
			// 	}
			// });
        }
    }
}

function signal_do_pos_active(index,row)
{
	e15_app_global.strategy.pos.selected = row;
	var dt = render_day_time(row.uuid[2],row.uuid[3]);

	$('#selected_pos').text(`${row.ins} ${row.uuid[1]}:${row.uuid[8]}/${row.uuid[4]}/${row.uuid[5]} ${dt}`);
	if( row.dir > 0 )
		$('#selected_pos').css('color', 'red');
	else
		$('#selected_pos').css('color', 'green');

	if( e15_app_global.tabs.index != 0 )
		return ;

	if(e15_app_global.dia.ins == row.ins  )
		return;
	if( !e15_app_global.tabs.current )
		return;
	if( !e15_app_global.myChart )
		return;
	e15_app_global.dia.ins = row.ins.toString();
	$('#active_instrument').text(e15_app_global.dia.ins);
	
	e15_app_global.dia.wait1053 = true;
	call_request_msg("request",{cmd:19},{id_list:[e15_app_global.dia.ins]});//19:
}

function signal_tab_on_ws_data(json,cmd,tab_cb)
{
	var ret = true;
	switch(cmd.cmd)
	{
	case 46:
		if( !e15_app_global.myChart)
			break;
		e15_app_global.myChart.on_stock_data(json,cmd);
		break;
	case 1013:
		if( !e15_app_global.strategy.pos.grid )
			e15_app_global.strategy.pos.grid = show_pos_view(e15_app_global.strategy.pos.data,'#strategy_pos','#strategy_pos_tb',signal_do_pos_active);
		break;		
	case 1045: //开仓
		if( e15_app_global.strategy.pos.grid )
		{
			e15_app_global.strategy.pos.grid.datagrid('appendRow',json);
//			e15_app_global.strategy.pos.grid.datagrid('enableFilter',result_filter);
		}
		else
		{
			e15_app_global.strategy.pos.data.push(json);
			e15_app_global.strategy.pos.grid = show_pos_view(e15_app_global.strategy.pos.data,'#strategy_pos','#strategy_pos_tb',signal_do_pos_active);
		}
		break;
	case 1046: //平仓
		var pos_index = -1;
		for( let i=0; i< e15_app_global.strategy.pos.data.length; i++)
		{
			if( !is_same_pos(e15_app_global.strategy.pos.data[i],json))
				continue;
			pos_index = i;
			break;
		}
		if( pos_index < 0)
			break;
		grid_on_removed('#strategy_pos',pos_index);
		if( e15_app_global.strategy.pos.grid )
		{
			e15_app_global.strategy.pos.grid.datagrid('deleteRow',pos_index);
//			e15_app_global.strategy.pos.grid.datagrid('enableFilter',result_filter);
			break;
		}

		e15_app_global.strategy.pos.data.splice(pos_index,1);
		e15_app_global.strategy.pos.dirty = true;
		e15_app_global.strategy.pos.grid = show_pos_view(e15_app_global.strategy.pos.data,'#strategy_pos','#strategy_pos_tb',signal_do_pos_active);
		break;
	case Trade_Msg_StrategeDisplayInfo:
	case Trade_Msg_StrategeDisplayInfo_History:// = 1052;
	case Stock_Msg_DiagramGroup_History:// = 1053;
	case Trade_Msg_StrategeMoneyInfo:
	case Trade_Msg_StrategeMoneyInfo_History:// = 1055;
	case Stock_Msg_DiagramGroup_Realtime:
		if( !e15_app_global.myChart)
			break;
		if( e15_app_global.dia.wait1053 )
		{
			e15_app_global.dia.wait1053 = false;
			e15_app_global.myChart.Clear();
		}
		e15_app_global.myChart.on_stock_data(json,cmd);
		break;
	case 28:
		//刷新盈亏
		e15_app_global.depth.dirty = false;
		if( !e15_app_global.strategy.pos.grid )
			break;
		$.each(e15_app_global.strategy.pos.data,function(i,pos){
			e15_app_global.strategy.pos.grid.datagrid("refreshRow",i);
		})
//		e15_app_global.strategy.pos.grid.datagrid('enableFilter',result_filter);
//		show_pos_view(e15_app_global.strategy.pos.data,'#strategy_pos','#strategy_pos_tb',signal_do_pos_active);
		break;
	default:
		ret = false;
		break;
	}
	return ret;

}
function signal_on_ins_win_close(conf)
{

}

function on_tab_change_2_signal(tab_cb)
{
    if( tab_cb.first )
    {
        tab_cb.on_tab_change = on_tab_change_2_signal;
        tab_cb.on_ws_status = signal_tab_on_ws_status;
        tab_cb.on_ws_data = signal_tab_on_ws_data;
        tab_cb.on_ins_win_close = signal_on_ins_win_close;
    }
	signal_tab_on_ws_status(e15_app_global.ws_status,tab_cb);
	do
	{
		if( e15_app_global.strategy.pos.grid )
			break;
		if( e15_app_global.strategy.pos.data.length < 1 )
			break;
		e15_app_global.strategy.pos.grid = show_pos_view(e15_app_global.strategy.pos.data,'#strategy_pos','#strategy_pos_tb',signal_do_pos_active);
	}while(0)
}

e15_app_global.on_tab_change = on_tab_change_2_signal;
