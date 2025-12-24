#include "admin_data.h"
#include "position.h"

class TradeAdminServer;

int json_pos(StrategyPositionItem * task,E15_Value * s);

int do_build_depth_info(E15_TreeItem * obj,E15_Value * s);
int force_build_depth_info(E15_TreeItem * obj,E15_Value * s);


int do_real_notify(AppItem * ue,TradeAdminServer * ser);

int do_reset_notify_price(InstrumentPriceRef * ref,void *);

int fBuildStrategyServerInfoCache( StrategyAdminItem * item,E15_Value * s);


struct PostionProfit
{
	long long settlement;
	long long total;
	long long margin;

	int is_change;
	int force;
};


int do_calc_money(PositionItem * data,PostionProfit * pp);
int do_account_pos_json(PositionItem *data, E15_Value *ss);
