#include "E15_queue.h"
#include "broker_ctrl.h"

class  E15_MinuteMap_Helper : public E15_MinuteMap
{
public:
    virtual unsigned int Minute(unsigned int ms) ;
    virtual unsigned int Normalization(unsigned int ms) ;
    virtual unsigned int ** MapData();
    void SetHour(unsigned int hour,unsigned int * minutes_data);
public:
    E15_MinuteMap_Helper();
	virtual ~E15_MinuteMap_Helper();
private:
    unsigned int * minutes_map[24];
};

class MimuteMapItem : public E15_QueueItem
{
public:
	unsigned int *minute;
    int hour;

public:
    MimuteMapItem(int hour_index);
	virtual ~MimuteMapItem();

};

class E15_MinuteMap_HelperItem : public E15_QueueItem
{
public:
    E15_MinuteMap_HelperItem()
    {
        helper = new E15_MinuteMap_Helper;
    }
    virtual ~E15_MinuteMap_HelperItem()
    {
        delete helper;
    }

public:
    E15_MinuteMap_Helper * helper;
};