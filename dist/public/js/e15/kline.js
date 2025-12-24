/*
处理K线以及指标的图形显示
*/
var upColor = '#ec0000';
var upBorderColor = '#8A0000';
var downColor = '#00da3c';
var downBorderColor = '#008F28';


var line_color_3 = ['white','white', 'yellow', 'red', '#999', '#999']

function tooltip_formatter(params_list,s,cb)
{
  if( Array.isArray(params_list) )
  {
    var ret = `<table>
    <tr>
    <td colspan="2">${params_list[0].axisValueLabel}</td>
    </tr>`;
    $.each(params_list,function(i,params)
    {
      if( params.seriesName == "macd")
      {
        ret += `<tr style='color:${params.color}'>
          <td ><b>BAR</b></td>
          <td align="right">${params.data[3]}</td>
          </tr>
        ` ;
        ret += `<tr style='color:${line_color_3[0]}'>
          <td ><b>DIFF</b></td>
          <td align="right">${params.data[1]}</td>
          </tr>
        ` ;
        ret += `<tr style='color:${line_color_3[1]}'>
          <td ><b>DEA</b></td>
          <td align="right">${params.data[2]}</td>
          </tr>
        ` ;
      }
      else
      {
        var v = params.data
        if( Array.isArray(params.data))
          v = params.data[1]
        ret += `<tr style='color:${params.color}'>
          <td ><b>${params.seriesName}</b></td>
          <td align="right">${v}</td>
          </tr>
        ` ;
      }
    });
    ret += `</table>`;
    return ret;
  }

  if( params_list.seriesType != "candlestick" )
  {
    var ret = `<table >`;
    if( params_list.seriesName == "pbx:4624")
    {
      ret += `<tr style='color:${line_color_3[1]}'>
      <td ><b >pbx4</b></td>
      <td align="right">${params_list.data[1]}</td>
      </tr>
      <tr style='color:${line_color_3[2]}'>
      <td ><b>pbx6</b></td>
      <td align="right">${params_list.data[2]}</td>
      </tr>
      <tr style='color:${line_color_3[3]}'>
      <td ><b>pbx24</b></td>
      <td align="right">${params_list.data[3]}</td>
      </tr>
      </tr>
      <tr style='color:${line_color_3[5]}'>
      <td ><b>上灰</b></td>
      <td align="right">${params_list.data[5]}</td>
      </tr>
      </tr>
      <tr style='color:${line_color_3[4]}'>
      <td ><b>下灰</b></td>
      <td align="right">${params_list.data[4]}</td>
      </tr>
      ` ;
    }
    else
    {
      var v = params_list.data
      if( Array.isArray(params_list.data))
        v = params_list.data[1]
      ret += `
      <tr style='color:${params_list.color}'>
      <td colspan="2">${params_list.seriesName}</td>
      </tr>
      <tr style='color:${line_color_3[0]}'>
      <td>${params_list.name}:&nbsp;&nbsp;</td>
      <td align="right">${v}</td>
      </tr>`
    }
    ret +=`</table>`;
    return ret;
  }

  var dt = render_day_time(params_list.data[5],params_list.data[6]);
  var ret = `<table style='color:${params_list.color}'>
  <tr>
  <td colspan='2'>${params_list.seriesName}</td>
  </tr>
  <tr>
  <td colspan='2'>${params_list.name}</td>
  </tr>
  <tr>
    <td colspan='2'>${dt}</td>
  </tr>  
  <tr>
    <td>开盘</td>
    <td align="right">${params_list.data[1]}</td>
  </tr>
  <tr>
    <td>收盘</td>
    <td align="right">${params_list.data[2]}</td>
  </tr>
  <tr>
    <td>最高</td>
    <td align="right">${params_list.data[4]}</td>
  </tr>
  <tr>
    <td>最低</td>
    <td align="right">${params_list.data[3]}</td>
  </tr>
  </table>
  `;
  return ret;
}

function E15_Kline(chartDom,cb)
{
  this.series_index ={};
  this.series_index.macd = 0;
  this.series_index.diff = 0;
  this.series_index.dea = 0;
  this.series_index.volume = 0;
  this.series_index.money = 0;
  //数据描述
  this.dia_index = 0;
  this.dia_info = [];
  //tag描述
  this.series_info = [];
  this.trade_info = [];
  this.value = new E15_Value;

  this.option = {};
  this.init(chartDom,cb);
}

E15_Kline.prototype.init = function(view,cb)
{
	this.callback = cb;
  if( this.Chart )
    return;
  this.Chart = echarts.init(view,'dark');
  this.init_option(this.option);
  this.Chart.setOption(this.option);

  window.addEventListener('resize', this.Chart.resize);
  const chartObserver = new ResizeObserver(() => {
    this.Chart.resize();
  });
  chartObserver.observe(view);  
}

E15_Kline.prototype.init_option = function (option)
{
  option.visualMap = [{
    show: false,
    dimension: 2,
    pieces: [{value: 1,color: upColor},{value: -1,color: downColor}]
  }];

  option.darkMode = true;
  option.tooltip = {
    show:true,
    trigger: 'item',
    axisPointer: {type: 'cross'},
    backgroundColor:'#000',
    formatter: tooltip_formatter
  };

  option.grid = [
    {
      left: '5%',
      right: '5%',
      height: '65%'
    },
    {
      tooltip : {trigger: 'axis'},
      left: '5%',
      right: '5%',
      top: '82%',
      height: '15%',
    }
  ];

  option.dataZoom = [
    {
      xAxisIndex: [0, 1],
      type: 'inside',
    },
    {
      show: true,
      xAxisIndex: [0, 1],
      type: 'slider',
      start: 80,
      end: 100,
      top: '75%'
    }
  ];    

  option.legend = {}
  option.xAxis = [
    {
      type: 'category',
      boundaryGap: true,
      axisLine: { onZero: false },
      splitLine: { show: false },
      min: 'dataMin',
      max: 'dataMax'
    },
    {
      type: 'category',
      gridIndex: 1,
      boundaryGap: true,
      axisLine: { onZero: false },
      splitLine: { show: false },
      min: 'dataMin',
      max: 'dataMax'
    }
  ];    

  option.yAxis = [
    {scale: true,splitArea: {show: true}},//主图
    {gridIndex: 1},//量
    {gridIndex: 1},//macd
    {
      axisTick:{show : false},
      gridIndex: 1
    },        
    {//money
      scale: true,
      splitArea: {show: true},
      gridIndex: 0
    },
    {
      scale: true,
      gridIndex: 0,
      type : 'value'
    }
  ];
}

E15_Kline.prototype.init_series_kavg_tri = function(series_item,tag,tid)
{
  if( tag.name.toString() != 'kavg_tri')
    return ;

  var name = tag.name + ':' + tag.param;  
  series_item.name = name;
  series_item.type = 'custom';
  series_item.renderItem = (params, api) =>
  {
    return this.renderTriangle(params,api);
  }
  series_item.data = [];
  series_item.emphasis = {
    lineStyle:{
      lineColor:'#F00',
      lineWidth:6
    }
  };
  series_item.encode = {
    y: [1, 2, 3, 4],
    tooltip: [1,2,3,4]
  };
}

E15_Kline.prototype.init_series_segment = function(series_item,tag,tid)
{
  var name = tag.name + ':' + tag.param;  
  series_item.name = name;
  series_item.type = 'line';
  series_item.smooth = true;
  series_item.data = [];
}

E15_Kline.prototype.init_series_epbx = function(series_item,tag,tid)
{
  if( tag.class.toString() != 'epbx')
    return ;

  var name = tag.name + ':' + tag.param;  
  series_item.name = name;
  series_item.type = 'custom';
  series_item.renderItem = (params, api) =>
  {
    return this.renderEPBX(params,api);
  }
  
  series_item.data = [];
  series_item.custom = [];
  series_item.emphasis = {
    lineStyle:{
      lineColor:'#F00',
      lineWidth:3
    }
  };
  series_item.encode = {
    y: [1,2,3,4,5],
    tooltip: [1,2,3,4,5]
  };
  series_item.itemStyle= {
    normal: {color: 'red'}
  }
}

E15_Kline.prototype.renderEPBX = function(params,api)
{
  var idx = params.dataIndex;
  var tag_Index = this.series_info[this.dia_index][params.seriesIndex].tid;
  var tag = this.dia_info[this.dia_index].tag[tag_Index].data[idx];

  var idx2 = idx + 1;
  if (!this.dia_info[this.dia_index].tag[tag_Index].data[idx2] )
      return null;
  var tag2 = this.dia_info[this.dia_index].tag[tag_Index].data[idx2];

  var children = [];
  var emphasis = {
    style:{
        stroke:'#F00',
        lineWidth:3
    }
  };

  for(i=1; i< 6; i++ )
  {
    var leftP = api.coord([idx2, tag2[i]]);
    var rightP = api.coord([idx, tag[i]]);

    var w = rightP[0] - leftP[0];

    children.push({
      type: 'line',
      smooth : true,
      style:{
        stroke: line_color_3[i],
        lineWidth:2
      },
      emphasis:emphasis,
      shape: {
        x1: leftP[0] - w/2,
        y1: leftP[1],
        x2: rightP[0] - w/2,
        y2: rightP[1]
      }
    });
  }
  return {
    type: 'group',   
    children: children
  };
}

E15_Kline.prototype.renderMACD = function(params, api)
{
  var xValue = params.dataIndex;
  var yValue = api.value(3);
  var highPoint = api.coord([xValue,yValue]);//最大值
  var lowPoint = api.coord([xValue,0]);//最大值
  var halfWidth = api.size([1,0])[0]*0.2 ; //半宽度
  var height = api.size([1,yValue])[1];

  var children = [];
  var barColor = yValue > 0 ? '#F00' : '#0F0';
  var barStyle = api.style({
    stroke: barColor,
    fill: barColor,
    lineWidth:1
  })

  var y = yValue > 0 ? highPoint[1] : lowPoint[1];

  children.push({
    type:'rect',
    style:barStyle,
    shape:{
      x:highPoint[0] - halfWidth,
      y:y,
      width:halfWidth*2,
      height:height
    }
  })

  if( xValue > 0 )
  {
    var line_arr = [
      {
        stroke:line_color_3[1],
        lineWidth:1
      },
      {
        stroke:line_color_3[2],
        lineWidth:1.2
      }
    ];

    //diff and dea
    var tag1 = this.dia_info[this.dia_index].macd[xValue -1];
    var tag2 = this.dia_info[this.dia_index].macd[xValue];

    for( i=1; i< 3 ; i++ )
    {
      var leftP = api.coord([xValue -1, tag1[i]]);
      var rightP = api.coord([xValue, tag2[i]]);
      children.push({
        type: 'line',
        smooth : true,
        style:line_arr[i-1],
        shape: {
          x1: leftP[0],
          y1: leftP[1],
          x2: rightP[0],
          y2: rightP[1]
        }
      });
    }
  }
  return {
    type: 'group',   
    children: children
  };
}

E15_Kline.prototype.renderTriangle = function(params, api)
{
  //标准三角形
  var idx = params.dataIndex;
  var tag_Index = this.series_info[this.dia_index][params.seriesIndex].tid;
  var tag_id = this.dia_info[this.dia_index].categoryId[idx];

  var tag = this.dia_info[this.dia_index].tag[tag_Index].custom[tag_id];

  if( tag == null )
    return null;
  if( tag.length < 3 )
    return null;

  var children = [];
  
  var leftP = api.coord([ this.dia_info[this.dia_index].categoryIndex[tag[0][0]], tag[0][1]] );
  var middleP = api.coord([ this.dia_info[this.dia_index].categoryIndex[tag[1][0]], tag[1][1]]);
  var rightP = api.coord([ this.dia_info[this.dia_index].categoryIndex[tag[2][0]], tag[2][1]]);

  var font_size = api.style().fontSize;
  var ajust_middle = 0;
  var adjust_lr = -font_size;
  
  var color = downColor;//api.visual('color');
  var textColor = api.visual('color');
  if( tag[1][1] > tag[0][1] )
  {
    ajust_middle = -font_size;
    adjust_lr = 0;
    color = upColor;
  }

  var style = {
    stroke:color,
    lineWidth:3
  };
  var emphasis = {
    style:{
        stroke:'#F00',
        lineWidth:6
    }
  };

  children.push({
    type:'group',
    children:[
      {
        type:'text',
        style:{
            fill:textColor,
            text:tag[0][1]
        },
        x: leftP[0],
        y: leftP[1] + adjust_lr
      },
      {
        type:'text',
        style:{
            fill:textColor,
            text:tag[1][1]
        },
        x: middleP[0],
        y: middleP[1] + ajust_middle
      },
      {
        type:'text',
        style:{
            fill:textColor,
            text:tag[2][1]
        },
        x: rightP[0] ,
        y: rightP[1] + adjust_lr
      },        
      {
        type: 'line',
        style:style,
        emphasis:emphasis,          
        shape: {
          x1: leftP[0],
          y1: leftP[1],
          x2: middleP[0],
          y2: middleP[1]
        }
      },
      {
        type: 'line',
        style:style,
        emphasis:emphasis,          
        shape: {
          x1: leftP[0],
          y1: leftP[1],
          x2: rightP[0],
          y2: rightP[1]
        }
      },
      {	
        type: 'line',
        style:style,
        emphasis:emphasis,          
        shape: {
          x1: middleP[0],
          y1: middleP[1],
          x2: rightP[0],
          y2: rightP[1]
        }
      }
    ]
  });

  return {
    type: 'group',   
    children: children
  };
}

E15_Kline.prototype.Clear = function()
{
  //原始图表描述
  //数据描述
  //tag描述
  this.trade_info = [];

  $.each(this.series_info,function(i,s){
    s[0].markPoint.data = [];
  })

  $.each(this.dia_info,function(i,dia)
  {
    dia.categoryData = [];
    dia.categoryIndex = [];
    dia.categoryId = [];

    dia.data = [];
    dia.volume = [];
    dia.macd = [];
    dia.money = [];

    $.each(dia.tag,function(j,tag){
      tag.data = [];
      tag.custom = [];
    });
  });
}

E15_Kline.prototype.renderTri5p = function(params, api)
{
  //由5个参考点组成的三角形区域,5点，6线
  // _1____3______5____________________2_____4________________________
  //  \    /\    /                    /\    /\
  //   \  /  \  /                    /  \  /  \
  //    \/    \/                    /    \/    \
  // ----2-----4-------------------1------3-----5----------------------
  if( tag.length < 5 )
    return null;

  var children = [];
  
  var p1 = api.coord([ this.dia_info[this.dia_index].categoryIndex[tag[0][0]], tag[0][1]]);
  var p2 = api.coord([ this.dia_info[this.dia_index].categoryIndex[tag[1][0]], tag[1][1]]);
  var p3 = api.coord([ this.dia_info[this.dia_index].categoryIndex[tag[2][0]], tag[2][1]]);
  var p4 = api.coord([ this.dia_info[this.dia_index].categoryIndex[tag[3][0]], tag[3][1]]);
  var p5 = api.coord([ this.dia_info[this.dia_index].categoryIndex[tag[4][0]], tag[4][1]]);

  var adjust_24 = -font_size;
  
  var color = api.visual('color');
  var textColor = api.visual('color');
  if(  tag[0][1] > tag[1][1]  )
  {
    adjust_24 = 0;
  }

  var color = api.visual('color');
  var style = {
    stroke:color,
    lineWidth:3
  };
  var emphasis = {
    style:{
        stroke:'#F00',
        lineWidth:6
    }
  };

  children.push({
    type:'group',
    children:[
      {
        type:'text',
        style:{
            fill:textColor,
            text:tag[0][1]
        },
        x: p1[0],
        y: p1[1] + adjust_135
      },
      {
        type:'text',
        style:{
            fill:textColor,
            text:tag[1][1]
        },
        x: p2[0],
        y: p2[1] + adjust_24
      },
      {
        type:'text',
        style:{
            fill:textColor,
            text:tag[2][1]
        },
        x: p3[0] ,
        y: p3[1] + adjust_135
      }, 
      {
        type:'text',
        style:{
            fill:textColor,
            text:tag[1][1]
        },
        x: p4[0],
        y: p4[1] + adjust_24
      },
      {
        type:'text',
        style:{
            fill:textColor,
            text:tag[2][1]
        },
        x: p5[0] ,
        y: p5[1] + adjust_135
      }, 
      {
        type: 'line',
        style:style,
        emphasis:emphasis,          
        shape: {
          x1: p1[0],
          y1: p1[1],
          x2: p5[0],
          y2: p5[1]
        }
      },
      {
        type: 'line',
        style:style,
        emphasis:emphasis,          
        shape: {
          x1: p2[0],
          y1: p2[1],
          x2: p4[0],
          y2: p4[1]
        }
      },
      {	
        type: 'line',
        style:style,
        emphasis:emphasis,
        shape: {
          x1: p1[0],
          y1: p1[1],
          x2: p2[0],
          y2: p2[1]
        }
      },
      {	
        type: 'line',
        style:style,
        emphasis:emphasis,          
        shape: {
          x1: p2[0],
          y1: p2[1],
          x2: p3[0],
          y2: p3[1]
        }
      },
      {	
        type: 'line',
        style:style,
        emphasis:emphasis,          
        shape: {
          x1: p3[0],
          y1: p3[1],
          x2: p4[0],
          y2: p4[1]
        }
      },        
      {	
        type: 'line',
        style:style,
        emphasis:emphasis,          
        shape: {
          x1: p4[0],
          y1: p4[1],
          x2: p5[0],
          y2: p5[1]
        }
      }
    ]
  });

  return {
    type: 'group',   
    children: children
  };    
}


E15_Kline.prototype.show_dia = function()
{
  $.each(this.dia_info,(i,dia) => {
    this.series_info[i][dia.series_index].data = dia.data;

    this.series_info[i][this.series_index.volume].data = dia.volume;
    this.series_info[i][this.series_index.macd].data = dia.macd;
    this.series_info[i][this.series_index.money].data = dia.money;

    $.each(dia.tag,(j,tag) => {
        this.series_info[i][tag.series_index].data = tag.data;
    });
  });

  var opt = {
    visualMap:{seriesIndex:this.series_index.volume},
    legend:{data:this.series_info[this.dia_index].legend},
    series: this.series_info[this.dia_index],
    xAxis:[
      {data : this.dia_info[this.dia_index].categoryData},
      {data : this.dia_info[this.dia_index].categoryData}        
    ]
  };

  this.Chart.setOption(opt);
}

E15_Kline.prototype.ChangeLevel = function(level)
{
  if( this.dia_index == level)
    return;
  this.dia_index = level;
  this.show_dia();
}

E15_Kline.prototype.tag_import_default = function(dia,tag,dataView)
{
//  var i = this.dia_info[dia.di - 1].categoryData.length;
  this.dia_info[dia.pi - 1].tag[dia.di - 1].data.push( tag.value);
}  

E15_Kline.prototype.tag_import_epbx = function(dia,tag,dataView)
{
  var i = this.dia_info[dia.di - 1].categoryData.length;
  var arr = [i,tag.value_arr[0],tag.value_arr[1],tag.value_arr[2],tag.value_arr[3],tag.value_arr[4]];
  //this.dia_info[dia.pi - 1].tag[dia.di - 1].data.push(arr);//tag.value_arr[0]);
  this.dia_info[dia.pi - 1].tag[dia.di - 1].data.push(arr);//tag.value_arr[0]);
}

E15_Kline.prototype.tag_import_kavg_tri = function(dia,tri,dataView)
{
  if( dia.data.byteLength < 204 )
    return;
  e15_tri_import(tri,dataView);
  var x = this.dia_info[dia.pi - 1].categoryIndex[tri.middle.id];
  this.dia_info[dia.pi - 1].tag[dia.di - 1].data[x] = tri.value;
  if( tri.type > 0 )
  {
    this.dia_info[dia.pi - 1].tag[dia.di - 1].custom[tri.id] = [
      [tri.left.id,tri.left.price_min],
      [tri.middle.id,tri.middle.price_max],
      [tri.right.id,tri.right.price_min]
    ];
  }
  else
  {
    this.dia_info[dia.pi - 1].tag[dia.di - 1].custom[tri.id] = [
      [tri.left.id,tri.left.price_max],
      [tri.middle.id,tri.middle.price_min],
      [tri.right.id,tri.right.price_max]
    ];
  }
}

E15_Kline.prototype.tag_import_segment = function(dia,tri,dataView)
{
  //折线段模式的数据
  if( dia.mode == 0 )
  {
    this.dia_info[dia.pi - 1].tag[dia.di - 1].data.pop();  
    return;
  }
  var x = this.dia_info[dia.pi - 1].categoryIndex[tri.id];
  this.dia_info[dia.pi - 1].tag[dia.di - 1].data.push([x,tri.value]);
}

E15_Kline.prototype.onDia = function(dia_json)
{
  var name = null;
  this.series_info = [];
  this.dia_info = [];

  var series_item = {
    name : null,
    type : null,
    data: null,
    tid:0
  };

  var pid = 0;
  var cid = 0;

  //还需要对数据处理做指定
  $.each(dia_json.dia,(k,dia) =>
  {
    series_index = 0;
    pid = k - 1;
    name = dia.class + '(' + dia.param + dia.name + ')';

    if( this.callback && this.callback.dia_item )
    {
      this.callback.dia_item(pid,dia);
    }
  
    series_item = {};
    series_item.name = name;
    series_item.type = 'candlestick';
    series_item.itemStyle = {
        color: upColor,
        color0: downColor,
        borderColor: upBorderColor,
        borderColor0: downBorderColor
    };
    series_item.dimensions = ['date', '开盘', '收盘', '最低', '最高','日期','时间'];
    series_item.encode = {
      y: [1,2, 3, 4],
      tooltip: [1,2, 3, 4, 5 , 6 ]
    };

    series_item.markPoint = {
      label: {
        formatter: function (param) {
          return param != null ? param.name.toString() : '';
        }
      },
      tooltip:{
        formatter: function (param) {
          var s = param != null ? param.name + param.data.tip : ''; 
          return `<b style='color:${param.color}'>${s}</b>`;
        }
      },
      data: []
    };

    series_item.data = [];
    var series_index = 0;

    this.series_info[pid] = new Array();
    this.series_info[pid].push(series_item);
    this.series_info[pid].legend = [];

    this.series_info[pid].legend.push(series_item.name);

    this.dia_info[pid] = new Object();
    this.dia_info[pid]['tag'] = [];
    this.dia_info[pid]['series_index'] = series_index;
    this.dia_info[pid]['']
    series_index++;
    this.dia_info[pid].data = [];
    this.dia_info[pid].volume = [];
    this.dia_info[pid].macd = [];

    this.dia_info[pid].categoryData = [];
    this.dia_info[pid].categoryIndex = [];
    this.dia_info[pid].categoryId = [];

    $.each(dia.tags,(t,tag) =>{
      series_item = {};
      cid = t - 1;
      this.dia_info[pid].tag[cid] = {
        name : tag.name.toString(),
        func : this.tag_import_default
      };

      name = tag.name + tag.param ;
      series_item.name = name;
      series_item.tip_name = name;
      var name_str = tag.name.toString();
      var class_str = tag.class.toString();

      if( name_str == 'kavg_tri')
      {
        this.init_series_kavg_tri(series_item,tag,t);
        this.dia_info[pid].tag[cid].func = this.tag_import_kavg_tri;
      }
      else if( class_str == 'bi' || class_str == 'bear3C' ||  class_str == 'bear3bi')
      {
        this.init_series_segment(series_item,tag,t);
        this.dia_info[pid].tag[cid].func = this.tag_import_segment;
      }
      else if( class_str == 'epbx' )
      {
        this.init_series_epbx(series_item,tag,t);
        this.dia_info[pid].tag[cid].func = this.tag_import_epbx;
      }
      else 
      {
        series_item.tip_name = name_str + ':' + tag.param;;
        if( class_str == 'pbx')
        {
          series_item.name = name_str;
          if (tag.param == 24 )
          {
            series_item.lineStyle = {color:'#F00'};
          }
          else if (tag.param == 6 )
          {
            series_item.lineStyle = {color:'#991'};
          }
          else
          {
            series_item.lineStyle = {color:'#111'};
          }
        }
        else
        {
          series_item.name = name_str + ':' + tag.param;
        }

        series_item.tip_name = name_str + ':' + tag.param;
        series_item.type = 'line';
        series_item.smooth = true;
        series_item.encode = {
          y: [0],
          tooltip: [0]
        };
        series_item.data = [];
      }

      series_item.tid = cid;

      this.series_info[pid].push(series_item);
      this.series_info[pid].legend.push(series_item.name);
      this.dia_info[pid].tag[cid].series_index = series_index;
      series_index++;
      series_item = {};
      this.dia_info[pid].tag[cid].data = [];
      this.dia_info[pid].tag[cid].custom = [];
    });

//----------------------------------------------
    series_item = {};
    series_item.name = 'volume';
    series_item.tip_name = "volume";
    series_item.type = 'bar';
    series_item.gridIndex = 1;
    series_item.xAxisIndex= 1,
    series_item.yAxisIndex= 1,
    series_item.data = [];

    this.series_index.volume = series_index;
    this.series_info[pid].push(series_item);
    series_index++;
    this.series_info[pid].legend.push(series_item.name);
//----------------------------------------------
    series_item = {};
    series_item.name = 'macd';
    series_item.tip_name = "macd";
    series_item.type = 'custom'; //bar
    series_item.gridIndex = 1;
    series_item.xAxisIndex= 1,
    series_item.yAxisIndex= 2,
    series_item.data = [];
    series_item.encode = {
      y: [1,2,3],
      tooltip: [1,2,3]
    };
    series_item.renderItem = (params, api) =>
    {
      return this.renderMACD(params,api);
    }

    this.series_index.macd = series_index;

    this.series_info[pid].push(series_item);
    series_index++;
    this.series_info[pid].legend.push(series_item.name);
// ----------------------------------------------
    series_item = {};
    series_item.name = '收益曲线';
    series_item.tip_name = "盈亏";
    series_item.type = 'line';
    series_item.smooth = 'true';
    series_item.lineStyle = {
      type: [4, 16]
    };
    series_item.gridIndex = 0;
    series_item.xAxisIndex= 0,
    series_item.yAxisIndex= 4,
    series_item.data = [];
    this.series_index.money = series_index;
    this.series_info[pid].push(series_item);

    this.series_info[pid].legend.push(series_item.name);
    series_index++;
  });

  if( this.callback && this.callback.dia_finish )
  {
    this.callback.dia_finish();
  }
}

E15_Kline.prototype.onRealtimeData = function(json)
{
  $.each(json.dia,(i,dia) =>
  {
    var k = null;
    var tri = null;
    var category_new = null;
    var dataView = new DataView(dia.data.buffer);
    if( dia.pi == 0 )
    {
      //K线数据
      if( dia.di > this.dia_info.length )
      {
        return;
      }
      k = e15_kline_import(dia.data,dataView);
      category_new = k.day + ':' + k.seq;
    }
    else
    {
      if( dia.pi > this.dia_info.length )
      {
        return;
      }
      if( dia.di > this.dia_info[dia.pi - 1].tag.length )
      {
        return;
      }
      tri = e15_tag_import(dataView);
    }
    
    var category_latest = this.dia_info[dia.di - 1].categoryData.pop();
    this.dia_info[dia.di - 1].categoryData.push(category_latest);

    if( dia.mode == 1 || category_new != category_latest )
    {//新增
      if( dia.pi == 0 )
      {//K线数据
        var i = this.dia_info[dia.di - 1].categoryData.length;
        this.dia_info[dia.di - 1].categoryData.push( category_new );
        this.dia_info[dia.di - 1].categoryId.push(k.id);
        this.dia_info[dia.di - 1].categoryIndex[k.id] = i;

        this.dia_info[dia.di - 1].data.push([k.open,k.close,k.min,k.max,k.od,k.ot]);
        this.dia_info[dia.di - 1].volume.push([i,k.volume,k.color]);
        this.dia_info[dia.di - 1].macd.push([i,k.diff,k.dea,k.bar]);
      }
      else
      {
        this.dia_info[dia.pi - 1].tag[dia.di - 1].func.call(this,dia,tri,dataView);
      }
    }
    else
    {//修改
      if( dia.pi == 0 )
      {
        var i = this.dia_info[dia.di - 1].categoryData.length;
        var last_k = this.dia_info[dia.di - 1].data.pop();
        this.dia_info[dia.di - 1].data.push([k.open,k.close,k.min,k.max,k.od , k.ot]);
        var last_v = this.dia_info[dia.di - 1].volume.pop();
        this.dia_info[dia.di - 1].volume.push([i,k.volume,k.color]);

        this.dia_info[dia.di - 1].macd.pop();
        this.dia_info[dia.di - 1].macd.push([i,k.diff,k.dea,k.bar]);
      }
      else
      {
        var tri = e15_tag_import(dataView);
        this.dia_info[dia.pi - 1].tag[dia.di - 1].func.call(this,dia,tri,dataView);
      }
    }
  });
}

E15_Kline.prototype.onHistoryData = function(json)
{
  $.each(json,(i,v) =>
  {
    if( v[0] != null )
    {
      var dia_list = this.value.JsonImport(v[0].buffer);
      $.each(dia_list,(j,dia) =>
      {
        var dataView = new DataView(dia.data.buffer);
        
        if( dia.pi == 0 )
        {//K线数据
          if( dia.di > this.dia_info.length )
          {
            return;
          }
          var i = this.dia_info[dia.di - 1].categoryData.length;
          var k = e15_kline_import(dia.data,dataView);
          this.dia_info[dia.di - 1].categoryData.push(k.day+':' +k.seq);
          this.dia_info[dia.di - 1].categoryId.push(k.id);
          this.dia_info[dia.di - 1].categoryIndex[k.id] = i;

          this.dia_info[dia.di - 1].data.push([k.open,k.close,k.min,k.max,k.od , k.ot]);
          this.dia_info[dia.di - 1].volume.push([i,k.volume,k.color]);
          this.dia_info[dia.di - 1].macd.push([i,k.diff,k.dea,k.bar]);
        }
        else
        {//tag数据
          if( dia.pi > this.dia_info.length )
          {
            return;
          }
          if( dia.di > this.dia_info[dia.pi - 1].tag.length )
          {
            return;
          }
          var tri = e15_tag_import(dataView);
          this.dia_info[dia.pi - 1].tag[dia.di - 1].func.call(this,dia,tri,dataView);
        }
      });      
    }
  });
}

E15_Kline.prototype.onHistoryMoney = function(json)
{
  if( this.dia_info.length < 1 )
    return;
  $.each(json,(i,info) => {
    var v = info[3] + info[4];
    var x = this.dia_info[info[1] - 1].categoryIndex[info[2]];
    this.dia_info[info[1] - 1].money.push([x,v]);
  });
}

E15_Kline.prototype.onTradeSignal = function(buffer)
{
  var dataView = new DataView(buffer);
  var trade = e15_trade_info_import(dataView);
  var name = '';
  var color = '#F00';
  if( trade.direct > 0 )
  {
    if( trade.openclose > 0 )
      name = "买开";
    else
      name = "卖平";
  }
  else
  {
    color = '#0F0';
    if( trade.openclose > 0 )
      name = "卖开";
    else
      name = "买平"
  }

  var v = '@' + trade.price+ '@' + trade.day + ':' + trade.seq ;
  this.series_info[trade.dia_type -1][0].markPoint.data.push({
      name:name,
      coord:[trade.dia.day+':' +trade.dia.seq,trade.price],
      value: trade.price,
      tip:v,
      itemStyle: {color: color}
  });
}

E15_Kline.prototype.onHistoryTrade = function(json)
{
  $.each(json,(i,info) => {
    this.onTradeSignal(info[0].buffer);
  });
}

E15_Kline.prototype.onTrade = function(json)
{//买卖点与K线关联,使用markpoint实现
  $.each(json,(i,trade) =>
  {
    this.trade_info[trade.dia_type -1].push([trade.dia_seq,trade.price,trade.direct,trade.open_close,trade.time]);
  });
}

E15_Kline.prototype.on_stock_data = function(json,cmd)
{
  if( !json )
      return;
  switch(cmd.cmd)
  {
    case Stock_Msg_DiagramGroup_Realtime:
      this.onRealtimeData(json);
      this.show_dia();
      break;
    case Trade_Msg_StrategeDisplayInfo: //实时的开平仓信号
        this.onTradeSignal(json.sig.buffer);
        break;    
    case Trade_Msg_StrategeDisplayInfo_History:
      this.onHistoryTrade(json);
      if( cmd.flag.isLast == 0 )
        break;
      this.show_dia();        
      break;   
    case Stock_Msg_DiagramGroup_History:
      this.onHistoryData(json);
      if( cmd.flag.isLast == 0 )
        break;
      this.show_dia();
      break;
    case Stock_Msg_QryDiagramList:
        this.onDia(json);
        break;
    case Trade_Msg_StrategeMoneyInfo: //实时的资金盈利数据
      var v = json.close + json.pos;
      var x = this.dia_info[json.dia - 1].categoryIndex[json.id];
      this.dia_info[json.dia - 1].money.push([x,v]);
      this.show_dia();
      break;
    case Trade_Msg_StrategeMoneyInfo_History:
        this.onHistoryMoney(json);
        if( cmd.flag.isLast == 0 )
          break;
        this.show_dia();          
        break;
    case Stock_Msg_QryInstrument:
        break;
  }
  return false;
}


/*
// 假设已经初始化了 echarts 实例并命为 myChart
 
// 方向键事件监听
document.addEventListener('keydown', function (event) {
    const keyCode = event.keyCode;
    if (keyCode === 37) { // 左方向键
        myChart.dispatchAction({
            type: 'dataZoom',
            direction: 'left'
        });
    } else if (keyCode === 39) { // 右方向键
        myChart.dispatchAction({
            type: 'dataZoom',
            direction: 'right'
        });
    }
});
*/