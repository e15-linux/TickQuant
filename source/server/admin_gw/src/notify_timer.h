#ifndef __Notify_Timer_H
#define __Notify_Timer_H

#include "E15_timer.h"

class E15_Server;

//用于交易时间同步

class PriceNotifyTimer : public  E15_TimerTriger
{
public:
	PriceNotifyTimer(E15_Server * dp);
	virtual ~PriceNotifyTimer();

	virtual void OnTimer(E15_Timer * timer,E15_TimerInfo * info);
private:
	E15_Server * server;
	E15_Id   id;
	unsigned long long  m_elapse;
};


#endif
