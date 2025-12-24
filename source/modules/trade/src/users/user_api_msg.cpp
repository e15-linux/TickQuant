#include "user_api_msg.h"

UserApiEvent::UserApiEvent()
{
	user = 0;
	ins = 0;
	obj = 0;

	order_price = 0;	//开仓价，
	direct = 0;	//开仓方向
	volume = 0;	//交易量
	mode = 0;	//挂单 or 不成即撤

}
UserApiEvent::~UserApiEvent()
{
	delete obj;
}
