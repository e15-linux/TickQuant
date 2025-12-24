#ifndef __E15_Date_H
#define __E15_Date_H

#include "E15_string.h"

class E15_cxx_object_API E15_Date : public E15_Object
{
public:
	E15_Date();
	virtual ~E15_Date();

public:
	int getYear();
	int getMonth();
	int getDay();
	int getHour();
	int getMinute();
	int getSecond();
	unsigned long long getTime(); //yyyymmddhhmiss
	E15_Date * addDays(int days);
	const char* format(E15_String * );
	void parse(const char *str);
	unsigned char *getRaw(int *len); //len ！= 0 ，存储长度
	void setRaw(const unsigned char *rawdata);
	void setDateSec(long sec);
	void setDateYmd(int iYear,int iMonth,int iDay,int iHour,int iMinute,int iSecond);
};

#endif
