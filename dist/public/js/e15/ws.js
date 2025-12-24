function E15_WebSocket(url,on_cmd_data,on_status_report)
{
  var ws = new Object();
  ws.cmd_json = new E15_CmdJson;
  ws.url = url;
  ws.Callback  = {
    onData:on_cmd_data,
    onStatusReport:on_status_report
  };

  ws.connection = null;
  ws.keepAlive = false;

  ws.Request = function()
  {
    if( ws.Callback.onStatusReport )
      ws.Callback.onStatusReport(0,"连接中...");
    var wsproto = (location.protocol === 'https:') ? "wss:" : "ws:";
    try
    {
      ws.connection = new WebSocket(wsproto + "//" + window.location.host + `/${ws.url}`);
      ws.connection.binaryType = 'arraybuffer';  
    }
    catch(err)
    {
      console.log(err);
    }
    ws.doConnect();
  }

  ws.doConnect = function ()
  {
    ws.connection.onopen = function ()
    {
      ws.keepAlive = true;
      ws.webSockKeepAlive();
      if( ws.Callback.onStatusReport )
        ws.Callback.onStatusReport(1,"在线");
    };
    ws.connection.onclose = function ()
    {
      if( !ws.keepAlive )
      {
        setTimeout(ws.webSockKeepAlive, 5000);
        return;
      }
      ws.keepAlive = false;
      if( ws.Callback.onStatusReport )
        ws.Callback.onStatusReport(0,"断线，等待重联...");
    };

    // Log errors
    ws.connection.onerror = function (error) {};

    // Log messages from the server
    ws.connection.onmessage = function (e)
    {
      if ( ws.Callback.onData == null )
        return;
      
      var json = null;
      var cmd = null;
    
      if(e.data instanceof ArrayBuffer)
      {
        json = ws.cmd_json.Import(e.data);
        cmd = ws.cmd_json.import.cmd;

      }
      else
      {
        try
        {
          json = JSON.parse(e.data);
        }
        catch(err)
        {
          console.log(err);
          return;
        }
      }
      ws.Callback.onData(json,cmd);
    };
  }

  ws.webSockKeepAlive = function()
  {
     if (ws.keepAlive) {
      //connection.send('ping');
      setTimeout(ws.webSockKeepAlive, 5000);
      return;
    }
    ws.Request();
  }
  ws.Request();
  return ws;
}

