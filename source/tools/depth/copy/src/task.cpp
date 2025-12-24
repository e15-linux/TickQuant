#include <string.h>
#include <assert.h>

#include "E15_debug.h"
#include "task.h"


void Delete_ProductInfo(void * o)
{
	delete (ProductInfo*)o;
}

InstrumentTask::InstrumentTask()
{
	map_id = 0;
	owner = 0;
	ins = 0;
	task_ins = 0;
	day_current = 0;
	day_finish = 0; //任务截止日期
	sending = 0; //待发送的数据
	depth_cnt = 0;
	m_ref = 0;
	loader.owner = this;

}

InstrumentTask::~InstrumentTask()
{

}



DepthPushTask::DepthPushTask()
{
	id_cmd = 0;
	seq = 0;
	status = 0;
	day1 = 0;
	day2 = 0;
	depth_cnt = 0;
	m_data = new E15_Queue(0,0);
	m_depth = new E15_Queue(0,0);
	m_sub_map = new E15_Queue(0,0);
	current = 0;
	m_ParalleIndex = 0;
}

DepthPushTask::~DepthPushTask()
{
	delete m_depth;
	delete m_data;
	delete id_cmd;
	delete m_sub_map;
}


InstrumentTask *  DepthPushTask::find_task(const char * id)
{
	InstrumentTask * it = (InstrumentTask * )m_data->Head(0);
	while( it )
	{
		if( strcmp(it->task_ins->nick_id ,id) == 0 )
			return it;
		it = (InstrumentTask * )it->Next();
	}
	return 0;

}
