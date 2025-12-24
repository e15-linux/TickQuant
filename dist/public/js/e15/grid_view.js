
function grid_pagerFilter(data)
{
	if ($.isArray(data)){    // is array
		data = {
			total: data.length,
			rows: data
		}
	}

	var target = this;
	var dg = $(target);

	var state = dg.data('datagrid');
	var opts = dg.datagrid('options');

	if ( opts.sortName)
	{
		var names = opts.sortName.split(',');
		var orders = opts.sortOrder.split(',');
		state.options.allRows.sort(function(r1,r2){
			var r = 0;
			for(var i=0; i< names.length; i++){
				var sn = names[i];
				var so = orders[i];
				var col = $(target).datagrid('getColumnOption', sn);
				var sortFunc = col.sorter || function(a,b){
					return a==b ? 0 : (a>b?1:-1);
				};
				r = sortFunc(r1[sn], r2[sn]) * (so=='asc'?1:-1);
				if (r != 0){
					return r;
				}
			}
			return r;
		});
	}
	
	var start = (opts.pageNumber-1)*parseInt(opts.pageSize);
	var end = start + parseInt(opts.pageSize);
	if (!state.options.allRows )
	{
		data.rows = [];
		return data;
	}
	data.rows = state.options.allRows.slice(start, end);
	
	return data;
}

function grid_onBeforeLoad(param)
{
	var state = $(this).data('datagrid');
	if( state.options.url )
		state.options.allRows = undefined;
}


function grid_onLoadSuccess(data)
{
	var state = $(this).data('datagrid');
//	state.options.emptyMsg = "无匹配数据";
	do
	{
		if( !data )
		{
			state.options.cur_select = undefined;
			break;
		}
		if( !data.rows )
		{
			state.options.cur_select = undefined;
			break;
		}
		if( state.options.cur_select >= data.rows.length )
		{
			state.options.cur_select = undefined;
		}
	}while(0);

	if( state.options.cur_select != undefined )
	{
		$(this).datagrid("selectRow",state.options.cur_select);
	}
	if ( !state.options.allRows )
		state.options.allRows = data.rows;
	if( state.options.real_callback.onLoadSuccess )
		state.options.real_callback.onLoadSuccess(data);
}

function init_grid_view(view,o,pageSize,pageList)
{
	var option = {};
	$.each(o,function(k,v){
		option[k] = v;
	})

	option.remoteSort = false;
	option.multiSort = true;
	option.rownumbers = true;
    option.singleSelect = true;

	if( pageSize > 0 )
	{
		option.pagination = true;
		option.pageSize = pageSize;
		if( pageList.length > 0 )
			option.pageList = pageList;
		else
			option.pageList = [10,15,20,30,50,100];
		option.loadFilter =  grid_pagerFilter;
	}

	option.real_callback = {
		onSelect:option.onSelect,
		onLoadSuccess:option.onLoadSuccess,
	};

	option.onSelect = grid_onSelect;
	option.onLoadSuccess = grid_onLoadSuccess;
	option.onBeforeLoad = grid_onBeforeLoad;

	option.cur_select = undefined;
	option.allRows = option.data;
	if( !option.allRows)
		option.allRows = [];

	option.plug_type = "grid";

	option.autoSizeColumn = true;
	dg = $(view).datagrid(option);
	var pager = dg.datagrid('getPager');    // get the pager of datagrid
	pager.pagination({
		layout:['list','sep','first','prev','links','next','last','manual','info'],
		onSelectPage:function(pageNum, pageSize){
			var dg_view = $(view).datagrid();
			var state_view = dg_view.data('datagrid');
			var pager_view = dg_view.datagrid('getPager');
			state_view.options.pageNumber = pageNum;
			state_view.options.pageSize = pageSize;
			pager_view.pagination('refresh',{
				pageNumber:pageNum,
				pageSize:pageSize,
				layout:['list','sep','first','prev','links','next','last','manual','info']
			});
			dg_view.datagrid('loadData',state_view.options.allRows);
		}
	});
	if (option.enableCellEditing)
		dg.datagrid('enableCellEditing');
    return dg;
}

function reset_grid_view(view)
{
	var state = $(view).data('datagrid');
	if( !state )
		return false;

	var dg = $(view).datagrid();
	if( dg.datagrid('isFilterEnabled') )
	{
		dg.datagrid('disableFilter')
		dg.datagrid('removeFilterRule');
		dg.datagrid('destroyFilter');
		state.options.filterRules = [];
	}
	dg.datagrid('disableCellEditing');
	return true;
}

function reset_tree_view(view)
{
	var state = $(view).data('treegrid');
	if( !state )
		return false;
	var dg = $(view).treegrid();
	if( dg.treegrid('isFilterEnabled') )
	{
		dg.treegrid('disableFilter')
		dg.datagrid('removeFilterRule');
		dg.datagrid('destroyFilter');
		state.options.filterRules = [];
	}
	dg.treegrid('disableCellEditing');
	return true;
}

function show_grid_view(view,option,pageSize,pageList)
{
	if( !reset_tree_view(view) )
		reset_grid_view(view);

	return init_grid_view(view,option,pageSize,pageList);
}

function update_grid_view(view,data,option,pageSize,pageList)
{
	var state = $(view).data('datagrid');
	if( state )
	{
		state.options.allRows = data;
		if( !state.options.allRows )
			state.options.allRows = [];
		var dg = $(view).datagrid();
		$(view).datagrid("loadData",data);
		return dg;
	};

	option.data = data;
	return init_grid_view(view,option,pageSize,pageList);
}

function grid_onSelect(index,row)
{
    var dg = $(this);
    var state = dg.data('datagrid');

	state.options.cur_select = index;

    if( !state.options.real_callback.onSelect )
        return;
    state.options.real_callback.onSelect(index,row);
	return ;
}

function grid_reject(view){
	var dg = $(view).datagrid('rejectChanges');
}

function grid_accept(view){
	var dg = $(view).datagrid('acceptChanges');
}

function grid_append(dg,row)
{
	dg.datagrid('appendRow',row);
}

function grid_on_removed(dg_view,index)
{
	var state = $(dg_view).data('datagrid');
	do
	{
		if( !state )
			break;
		if( state.options.cur_select == undefined )
			break;
		if( state.options.cur_select < index)
			break;
		if( state.options.cur_select == index)
		{
			state.options.cur_select = undefined;
			break;
		}
		state.options.cur_select = state.options.cur_select - 1;
	}while(0);
}

function grid_removeit(dg_view,can_remove)
{
	var dg = $(dg_view);
    var state = dg.data('datagrid');

	if (state.options.cur_select == undefined){return}
	if( can_remove )
	{
		var row = dg.datagrid('getSelected');
		if( !can_remove(state.options.cur_select,row) )
		{
			return ;
		}
	}
	var sel_row = state.options.cur_select;
	state.options.cur_select = undefined;
	dg.datagrid('cancelEdit', sel_row).datagrid('deleteRow', sel_row);
}

function grid_append(view,row,pos_index)
{
	var dg = $(view);
	if( pos_index === undefined )
	{
		dg.datagrid('appendRow',row);
		return;
	}
	
	dg.datagrid('insertRow',{index:pos_index,row:row});
}

function grid_styler_status(val,row)
{
	if( val == 0 )
		return {class:'icon-cancel'};
	return {class:'icon-ok'};
}

function tree_pagerFilter(data)
{
	if ($.isArray(data)){    // is array
		data = {
			total: data.length,
			rows: data
		}
	}

	var target = this;
	var dg = $(target);

	var state = dg.data('treegrid');
	var opts = dg.treegrid('options');

	if ( opts.sortName)
	{
		var names = opts.sortName.split(',');
		var orders = opts.sortOrder.split(',');
		state.options.allRows.sort(function(r1,r2){
			var r = 0;
			for(var i=0; i< names.length; i++){
				var sn = names[i];
				var so = orders[i];
				var col = $(target).treegrid('getColumnOption', sn);
				var sortFunc = col.sorter || function(a,b){
					return a==b ? 0 : (a>b?1:-1);
				};
				r = sortFunc(r1[sn], r2[sn]) * (so=='asc'?1:-1);
				if (r != 0){
					return r;
				}
			}
			return r;
		});
	}

	var start = (opts.pageNumber-1)*parseInt(opts.pageSize);
	var end = start + parseInt(opts.pageSize);
	if (!state.options.allRows )
	{
		data.rows = [];
		return data;
	}

	data.rows = state.options.allRows.slice(start, end);
	return data;
}


function init_tree_view(view,o,pageSize,pageList)
{
	var option = {};
	$.each(o,function(k,v){
		option[k] = v;
	})

	option.remoteSort = false;
	option.multiSort = true;
	option.rownumbers = true;
    option.singleSelect = true;

	if( pageSize > 0 )
	{
		option.pagination = true;
		option.pageSize = pageSize;
		if( pageList.length > 0 )
			option.pageList = pageList;
		else
		{
//			pageSize = 20;
			option.pageList = [10,15,20,30,50,100];
		}
		option.loadFilter =  tree_pagerFilter;
	}

	option.real_callback = {
		onSelect:option.onSelect,
		onLoadSuccess:option.onLoadSuccess,
	};

	option.onSelect = grid_onSelect;
	option.onLoadSuccess = grid_onLoadSuccess;
	option.onBeforeLoad = grid_onBeforeLoad;

	option.cur_select = undefined;
	option.allRows = option.data;
	option.plug_type = "tree";

	option.autoSizeColumn = true;

	dg = $(view).treegrid(option);
	var pager = dg.treegrid('getPager');    // get the pager of
	
	pager.pagination({
		layout:['list','sep','first','prev','links','next','last','manual','info'],
		onSelectPage:function(pageNum, pageSize2)
		{
			var dg_ui = $(view).treegrid();
			var state = dg_ui.data('treegrid');
			var pager_view = dg_ui.treegrid('getPager');

			state.options.pageNumber = pageNum;
			state.options.pageSize = pageSize2;
			pager_view.pagination('refresh',{
				pageNumber:pageNum,
				pageSize:pageSize2
			});
			dg_ui.treegrid('loadData',state.options.allRows);
		}
	});
	
	if (option.enableCellEditing)
		dg.treegrid('enableCellEditing');

    return dg;
}

function show_tree_view(view,option,pageSize,pageList)
{
	if( !reset_tree_view(view) )
		reset_grid_view(view);

	return init_tree_view(view,option,pageSize,pageList);
}

function update_tree_view(view,option,pageSize,pageList)
{
	var state = $(view).data('treegrid');
	if( state )
	{
		state.options.allRows = option.data;
		var tg = $(view).treegrid();
		$(view).treegrid("loadData",state.options.allRows);
		return tg;
	};
	return init_tree_view(view,option,pageSize,pageList);
}