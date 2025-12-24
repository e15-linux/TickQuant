    var connection;
    var keepAlive = false;

    var ws_callback = null;

    function webSockKeepAlive()
    {
      if (keepAlive) {
        //connection.send('ping');
        setTimeout("webSockKeepAlive()", 5000);
	      return;
      }
      $("#ws_status").text("连接中...");
      var wsproto = (location.protocol === 'https:') ? "wss:" : "ws:";
      try
      {
      	connection = new WebSocket(wsproto + "//" + window.location.host + "/ws");
      }
      catch(e )
      {
        setTimeout("webSockKeepAlive()", 5000);
	      return;
      }
      ws_init();
    }
    function ws_init()
    {
      connection.onopen = function () {
        keepAlive = true;
      $("#ws_status").text("在线");
        webSockKeepAlive();
      };

      connection.onclose = function () {
        if( !keepAlive )
        {
                setTimeout("webSockKeepAlive()", 5000);
          return;
        }
        keepAlive = false;
        $("#ws_status").text("断线，等待重联...");
      };

      // Log errors
      connection.onerror = function (error) {
      };

      // Log messages from the server
      connection.onmessage = function (e)
      {
        if ( ws_callback == null )
          return;

        var json = null;
        var cmd = null;

        if(e.data instanceof ArrayBuffer)
        {
          var dataView = new DataView(e.data);
          var parse_obj = new Object();
          parse_obj.offset = 0;
          parse_obj.offset_old = 0;
          parse_obj.len = e.data.byteLength;

          cmd = e15_cmd_import(parse_obj,e.data,dataView);
          json = e15_value_import2(parse_obj,e.data,dataView);
        }
        else
        {
          json = JSON.parse(e.data);
        }
        
        ws_callback(json,cmd);
      };
    }

    function ws_load()
    {
      var wsproto = (location.protocol === 'https:') ? "wss:" : "ws:";
      connection = new WebSocket(wsproto + "//" + window.location.host + "/ws");
      connection.binaryType = 'arraybuffer';
      ws_init();
    }
