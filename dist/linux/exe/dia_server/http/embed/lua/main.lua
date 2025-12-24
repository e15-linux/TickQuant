
local hr = glue.data.http;

e15Api.c.ext.o.Reset(glue.cache.req);

local fi = e15Api.c.value.api.InsertS(glue.cache.req,"dia_conf",nil);
e15Api.c.ext.v.SetFmt(fi,"file","%s","dia_conf.html");

hr.api.SendContent(hr.item,"main.html",glue.cache.req);

