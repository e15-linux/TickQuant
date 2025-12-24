var Trade_Msg_StrategeDisplayInfo = 1051;

var Trade_Msg_StrategeDisplayInfo_History = 1052;
var Stock_Msg_DiagramGroup_History = 1053;
var Trade_Msg_StrategeMoneyInfo = 1054;
var Trade_Msg_StrategeMoneyInfo_History = 1055;

var Stock_Msg_StrategyTestFinish = 51;
var Stock_Msg_QryDiagramList = 46;
var Stock_Msg_QryInstrument = 47;
var Stock_Msg_PluginNotifyJson = 42;

var Stock_Msg_DiagramGroup_Realtime = 55;

function e15_trade_info_import(dataView)
{
  var sig = new Object();
  sig.seq = dataView.getUint32(0,true);
  sig.day = dataView.getUint32(4,true);

  sig.dia = {};
  sig.dia.seq = dataView.getUint32(8,true);
  sig.dia.day = dataView.getUint32(12,true);
  sig.dia.id = dataView.getUint64(8,true);

  sig.taskId = {};
  sig.taskId.src = dataView.getUint32(16,true);
  sig.taskId.strategy = dataView.getUint32(20,true);

  sig.taskId.time = dataView.getUint32(24,true);
  sig.taskId.day = dataView.getUint32(28,true);
  sig.taskId.seq = dataView.getUint32(32,true);
  sig.taskId.overweight = dataView.getUint8(36,true);
  sig.taskId.direct = dataView.getUint8(37,true);
  sig.taskId.level = dataView.getUint8(38,true);
  sig.taskId.subpolicy = dataView.getUint8(39,true);
  
  sig.price = dataView.getInt64(40,true)/10000;
  sig.volume = dataView.getUint32(48,true);
  sig.direct = dataView.getInt16(52,true);
  sig.openclose = dataView.getInt16(54,true);
  sig.dia_type = dataView.getInt32(56,true);

  if( sig.dia_type < 1 )
    sig.dia_type = 1;

  return sig;
}

function e15_kline_import(byte_ptr,dataView)
{
  var K = new Object();

  K.id = dataView.getUint64(0,true);
  K.seq = dataView.getUint32(0,true);
  K.day = dataView.getUint32(4,true);
  K.volume = dataView.getUint32(48,true);

  //+64 = kline
  K.od = dataView.getUint32(72,true);
  K.ot = dataView.getUint32(76,true);

  K.open = dataView.getUint64(64,true)/10000;
  K.close = dataView.getUint64(84,true)/10000;
  K.max = dataView.getUint64(104,true)/10000;
  K.min = dataView.getUint64(124,true)/10000;

  K.diff = dataView.getInt64(144,true);
  K.dea = dataView.getInt64(152,true);
  K.bar = dataView.getInt64(160,true);

  if( K.close > K.open )
    K.color = 1;
  else
    K.color = -1;

  return K;
}


function e15_tag_import(dataView)
{
  var T = new Object();

  T.id = dataView.getUint64(0,true);
  T.seq = dataView.getUint32(0,true);
  T.day = dataView.getUint32(4,true);
  T.type = dataView.getInt16(10,true);
  T.value_arr = [];
  T.cnt = dataView.getInt32(94,true);
  T.value = dataView.getInt64(16,true)/10000;
  T.value_arr[0] = T.value;
  if( T.cnt > 1 )
  {
    if( T.cnt > 10 )
      T.cnt = 10;
  }
  var offset = 24;
  for(i=1; i< T.cnt; i++ )
  {
    T.value_arr[i] = dataView.getInt64(offset,true)/10000;
    offset += 8;
  }
  return T;
}

function e15_tri_import(tri,dataView)
{
  tri.left = {};
  tri.right = {};
  tri.middle = {};

  tri.left.id = dataView.getUint64(100,true);
  tri.left.seq = dataView.getUint32(100,true);
  tri.left.day = dataView.getUint32(104,true);
  tri.left.price_max = dataView.getUint64(108,true)/10000;
  tri.left.price_min = dataView.getUint64(116,true)/10000;

  tri.middle.id = dataView.getUint64(140,true);
  tri.middle.seq = dataView.getUint32(140,true);
  tri.middle.day = dataView.getUint32(144,true);
  
  tri.middle.price_max = dataView.getUint64(148,true)/10000;
  tri.middle.price_min = dataView.getUint64(156,true)/10000;

  tri.right.id = dataView.getUint64(180,true);
  tri.right.seq = dataView.getUint32(180,true);
  tri.right.day = dataView.getUint32(184,true);

  tri.right.price_max = dataView.getUint64(188,true)/10000;
  tri.right.price_min = dataView.getUint64(196,true)/10000;
}

function e15_import_trade_uuid(dataView,offset)
{
  var uuid = new Object();

  uuid.user = {};
  uuid.user.src = dataView.getUint32(offset,true);
  offset += 4;
  uuid.user.strategy = dataView.getUint32(offset,true);
  offset += 4;

  uuid.id = {};
  uuid.id.time = dataView.getUint32(offset,true);
  offset += 4;
  uuid.id.date = dataView.getUint32(offset,true);
  offset += 4;

  uuid.trade = {};
  uuid.trade.seq = dataView.getUint32(offset,true);
  offset += 4;
  uuid.trade.overweight = dataView.getUInt8(offset,true);
  offset += 1;
  uuid.trade.direct = dataView.getInt8(offset,true);
  offset += 1;
  uuid.trade.level = dataView.getUInt8(offset,true);
  offset += 1;
  uuid.trade.subpolicy = dataView.getUInt8(offset,true);
  offset += 1;

  return uuid;
}

function e15_dump_trade_uuid(uuid)
{
  var buffer = new ArrayBuffer(24);
  var dataView = new DataView(buffer);

  var offset = 0;
  dataView.setUint32(offset,uuid.user.src,true);
  offset += 4;

  dataView.setUint32(offset,uuid.user.strategy,true);
  offset += 4;

  dataView.setUint32(offset,uuid.id.time,true);
  offset += 4;
  dataView.setUint32(offset,uuid.id.date,true);
  offset += 4;

  dataView.setUint32(offset,uuid.trade.seq,true);
  offset += 4;
  dataView.setUint8(offset,uuid.trade.overweight);
  offset += 1;
  dataView.setUint8(offset, uuid.trade.direct);
  offset += 1;
  dataView.setUint8(offset,uuid.trade.level);
  offset += 1;
  dataView.setUint8(offset,uuid.trade.subpolicy);
  offset += 1;

  return buffer;
}

//uuid->src,uuid->strategy,uuid->date,uuid->time,uuid->level,uuid->seq,uuid->Direct,uuid->overweight,uuid->subpolicy
//0              1            2          3            4          5           6            7            8
function e15_dump_trade_uuid_arr(uuid_arr)
{
  var buffer = new ArrayBuffer(24);
  var dataView = new DataView(buffer);

  var offset = 0;
  dataView.setUint32(offset,uuid_arr[0],true);
  offset += 4;

  dataView.setUint32(offset,uuid_arr[1],true);
  offset += 4;

  dataView.setUint32(offset,uuid_arr[3],true);
  offset += 4;
  dataView.setUint32(offset,uuid_arr[2],true);
  offset += 4;

  dataView.setUint32(offset,uuid_arr[5],true);
  offset += 4;
  dataView.setUint8(offset,uuid_arr[7]);
  offset += 1;
  dataView.setUint8(offset, uuid_arr[6]);
  offset += 1;
  dataView.setUint8(offset,uuid_arr[4]);
  offset += 1;
  dataView.setUint8(offset,uuid_arr[8]);
           
  offset += 1;

  return buffer;
}


function e15_import_trade_trask(s)
{
  var dataView = new DataView(s.buffer);
  var task = new Object();

  var offset = 0;
  task.version = dataView.getUint32(offset,true);
  offset += 4;

  task.uuid = e15_import_trade_uuid(dataView,offset);
  offset += 24;

  task.order_price = dataView.getInt64(offset,true);
  offset += 8;
  task.strategy_price = dataView.getInt64(offset,true);
  offset += 8;
  task.stop_price = dataView.getInt64(offset,true);
  offset += 8;

  task.tick = {};
  task.tick.day = dataView.getUint32(offset,true);
  offset += 4;
  task.tick.time = dataView.getUint32(offset,true);
  offset += 4;

  task.dia = {};
  task.dia.seq = dataView.getUint32(offset,true);
  offset += 4;
  task.dia.day = dataView.getUint32(offset,true);
  offset += 4;

  task.magnification = dataView.getUint32(offset,true);
  offset += 4;
  task.volume = dataView.getUint32(offset,true);
  offset += 4;  
  task.multi = dataView.getUint16(offset,true);
  offset += 2;  
  task.trade_mode = dataView.getInt8(offset,true);
  offset += 1;
  task.Direct = dataView.getInt8(offset,true);
  offset += 1;
  task.reason = dataView.getUint32(offset,true);
  offset += 4;
  task.close_index = dataView.getUint32(offset,true);
  offset += 4;

  task.price_tick = dataView.getInt64(offset,true);
  offset += 8;
  task.Multiple = dataView.getInt64(offset,true);
  offset += 8;

  task.id = {};
  task.id.h = dataView.getUint32(offset,true);
  offset += 4;
  task.id.l = dataView.getUint32(offset,true);
  offset += 4;

  return task;
}

function base64Decode(input){
  rv = window.atob(input);
  rv = escape(rv);
  rv = decodeURIComponent(rv);
  return rv;
}

function padTo2Digits(num)
{
	return num.toString().padStart(2,'0');
}
function padTo3Digits(num)
{
	return num.toString().padStart(3,'0');
}

function render_day(data,type,row)
{
	var s = Math.floor(data / 10000) + '-' + padTo2Digits(Math.floor(data/100)%100) + '-' + padTo2Digits(Math.floor(data%100));
	return s;
}

function render_time(data,type,row)
{
  var day = row[1];
  var d = Math.floor(day / 10000) + '-' + padTo2Digits(Math.floor(day/100)%100) + '-' + padTo2Digits(Math.floor(day%100));
  var s = padTo2Digits(Math.floor(data / 10000000)) + ':'
      + padTo2Digits(Math.floor(data / 100000)%100) + ':'
      + padTo2Digits(Math.floor(data / 1000)%100) + ':'
      + padTo3Digits(Math.floor(data %1000));
  return `${d} ${s}`;
}

function render_day_time(day,time)
{
  var d = Math.floor(day / 10000) + '-' + padTo2Digits(Math.floor(day/100)%100) + '-' + padTo2Digits(Math.floor(day%100));
  var s = padTo2Digits(Math.floor( time / 10000000)) + ':'
    + padTo2Digits(Math.floor(time / 100000)%100) + ':'
    + padTo2Digits(Math.floor(time / 1000)%100);
  // + ':'
          // + padTo3Digits(Math.floor(time %1000));
  return `${d} ${s}`;
}

function render_price(data,type,row)
{
  if( !data )
    return '-';
	if( data < 0 )
		return '-';
	var s = Number(data)/Number(10000);
	return s;
}

function render_direct(data,type,row)
{
	if( data > 0 )
		return '多';
	else
		return '空';
}
