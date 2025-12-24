#include "minute_map.h"

unsigned int E15_MinuteMap_Helper::Minute(unsigned int ms)
{
    unsigned int hour = ms / 10000000;
    unsigned int minute_ret = (ms - ms % 100000) / 1000;

    if( !minutes_map[hour])
        return minute_ret;

    unsigned int minute_index = (minute_ret / 100) % 100;
    if( minute_index > 59 )
        return minute_ret;
    return minutes_map[hour][minute_index];
}

unsigned int E15_MinuteMap_Helper::Normalization(unsigned int ms)
{
    unsigned int hour = ms / 10000000;

    if( !minutes_map[hour])
    {
        return (ms - ms % 1000);
    }

    unsigned int ret = (ms - ms % 100000);
    unsigned int minute_index = (ret / 100000) % 100;
    if( minute_index > 59 )
        return (ms - ms % 1000);

    unsigned int mi = minutes_map[hour][minute_index] * 1000 ;
    if( mi >= ret )
        return mi;
    return mi + 59999;
}

unsigned int ** E15_MinuteMap_Helper::MapData()
{
    return minutes_map;
}

E15_MinuteMap_Helper::E15_MinuteMap_Helper()
{
    int i=0;
    for( i=0; i< 24; i++)
    {
        minutes_map[i] = 0;
    }
}

E15_MinuteMap_Helper::~E15_MinuteMap_Helper()
{

}

void E15_MinuteMap_Helper::SetHour(unsigned int hour,unsigned int * minutes_data)
{
    minutes_map[hour] = minutes_data;
}


MimuteMapItem::MimuteMapItem(int hour_index)
{
    hour = hour_index;
    minute = new unsigned int[60];
	for(int i=0; i< 60;i++)
	{
		minute[i] = hour*10000 + i*100;
	}
}

MimuteMapItem::~MimuteMapItem()
{
    delete minute;
}
