#ifndef __DT_Conv_H
#define __DT_Conv_H

unsigned long YYYYMMDD2Int(const char * date);
unsigned long HHMISS2time(const char * timestr); //时分秒
int diff_time_hhmiss(unsigned int t1, unsigned int t2);

#endif

