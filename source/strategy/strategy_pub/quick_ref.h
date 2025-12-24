#include "E15_queue.h"

#include "stock_data.h"

class QuickRef
{
public:
	QuickRef();
	~QuickRef();

public:


	void Reset(int _dir);
	void Update(DiaKline * kline);
	void Update(long long max_item,long long min_item);

	E15_Queue * up;
	E15_Queue * down;

	long long GetReOpenPrice();
	long long GetClosePrice();

private:

	void UpdateBuy(long long max_item,long long min_item);
	void UpdateBuyDown(long long max_item,long long min_item);

	void UpdateSell(long long max_item,long long min_item);
	void UpdateSellUp(long long max_item,long long min_item);

	int dir;

	long long reopen_price;
	long long close_price;
	long long top;
	long long bottom;
};
