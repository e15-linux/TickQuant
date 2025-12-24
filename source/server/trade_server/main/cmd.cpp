#include "E15_console.h"

#include "console_cmd.h"
class E15_StockModuleBundle;

//-u=显示名称,-b=BrokerID -id=账号 -pwd=密码 -api=ctp|ess|bitmex -addr=柜台类型

const char * l_set_strategy_str = R"(
	设置策略描述和级别 ss <策略id>={},例如
	3605={
		ctrl:{
			m:{b:1,s:1,o:1},//总开关
			v:{b:0,s:0,o:0},//未配置品种/合约默认量
			p:{d:1,m:0,n:0},//品种交易配置,d 主力,m次主力,n 其他
		},
		name:"test",
		desc:"策略描述",
		level:{
			3:"5分钟",
			4:"15分钟"
		}
	}
)";

const char * l_set_volume_str = R"(
(品种/合约)开仓量 sp <策略id>=[],例如
	3605=[
		{
			id:"j",
			ctrl:{b:3,s:5,o:2}
		}
	]
)";


void InitCmd(E15_ConsoleApp * app,E15_StockModuleBundle * bundle)
{
	app->AddCmd(bundle,"print_product","pp",PrintDominant,"显示当前产品信息(主力/次主力)");
	app->AddCmd(bundle,"print_instrument","pi",PrintInstrument,"显示合约列表");
	app->AddCmd(bundle,"print_depth","pd",PrintDepth,"获取值定合约的当前最新成交价 print_depth(pd) i1701");
	app->AddCmd(bundle,"print_switch","ps",PrintSwitch,"行情显示总切换开关");
	app->AddCmd(bundle,"plugin_cmd","pcmd",PluginCmd,"传递给插件的命令");

	app->AddCmd(bundle,"enable_product","ep",plugin_EnableOpen,"插件开启产品(合约)的开仓功能");
	app->AddCmd(bundle,"disable_product","dp",plugin_DisableOpen,"插件关闭产品(合约)的开仓功能");

	app->AddCmd(bundle,"enable_user","eu",plugin_EnableUserOpen,"插件开启用户的开仓功能");
	app->AddCmd(bundle,"disable_user","du",plugin_DisableUserOpen,"插件关闭用户的开仓功能");

	app->AddCmd(bundle,"list_user","lu",ListUser,"显示当前管理的用户列表");
	app->AddCmd(bundle,"select_user","su",SelectUser,"选择一个操作用户");
	app->AddCmd(bundle,"add_user","au",AddUser,"添加一个账户 add_user(au) <用户名,用户名...>");
	app->AddCmd(bundle,"login","login",Login,"用户登录 login -name=显示名称 -broker=BrokerID -id=账号 -pwd=密码 -api=ctp|ess|bitmex -addr=柜台类型");
	app->AddCmd(bundle,"restart_trade","rt",Restart,"用户掉线后，强制重新登录(可以修改broke配置文件更改服务器地址)");

	app->AddCmd(bundle,"set_money","sm",SetInitMoney,"设置当前用户的初始资金");
	app->AddCmd(bundle,"info_money","im",PositionInfo,"打印当前用户持仓信息");
	app->AddCmd(bundle,"print_rate","pr",PrintRate,"显示保证金和手续费");

	app->AddCmd(bundle,"buy","b",OpenBuy,"开多仓 open_buy(b) <合约id>,<vol>");
	app->AddCmd(bundle,"sell","s",OpenSell,"开空仓 open_sell(s) <合约id>,<vol>");
	app->AddCmd(bundle,"close_buy","cb",CloseBuy,"平多仓  close_buy(cb) <合约id><,vol>");
	app->AddCmd(bundle,"close_sell","cs",CloseSell,"平空仓  close_sell(cs) <合约id><,vol>");
	app->AddCmd(bundle,"close_all","ca",CloseAll,"清空所有仓位 close_all(ca) <im stampid>");
	app->AddCmd(bundle,"trade_history","th",TradeHistory,"成交记录");

	///
	app->AddCmd(bundle,"list_task","lo",ListTask,"当前交易任务查询 list_task(lt) ");
	app->AddCmd(bundle,"open_task","ro",OpenTask,"用于补仓 ot(ot) -ins=合约id -uuid=src,strategy,date,time,level,seq,Direct,overweight");
	app->AddCmd(bundle,"close_task","ct",CloseTask,"平指定序号的持仓 close_task(ct)  first:end ");
	app->AddCmd(bundle,"remove","rm",RemoveTask,"移除无效的任务(一般是被第三方软件做了平仓处理后无法有效管理的任务） ");

	app->AddCmd(bundle,"print_order","po",PrintOrder,"当前订单(挂单)显示 print_order(po)");
	app->AddCmd(bundle,"cancel_order","co",CancelOrder,"撤销订单 cancel_order(co) <begin index>,<end index>");

	app->AddCmd(bundle,"info_strategy","is",PrintfStrategy,"打印合约总限制信息(info_volume(is) <strategy_id>");
	app->AddCmd(bundle,"info_volume","iv",PrintfVolume,"打印开仓限制信息(info_volume(iv) <strategy_id>");
	app->AddCmd(bundle,"info_product","ip",PrintfProduct,"打印产品开仓限制信息(info_volume(ip) <strategy_id>");
	app->AddCmd(bundle,"info_instrument","ii",PrintfInstrument,"打印特定合约开仓限制信息(info_volume(ii) <strategy_id>");

	app->AddCmd(bundle,"set_strategy","ss",SetStrategy,l_set_strategy_str);
	app->AddCmd(bundle,"set_volume","sv",SetVolume,l_set_volume_str);
	app->AddCmd(bundle,"update_dominant","ud",UpdateDominant,"重新计算主力(当前主力不正确？)");
}
