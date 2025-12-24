#ifndef __E15_c_date_H
#define __E15_c_date_H

#include "E15_c_string.h"

#ifdef __cplusplus
extern "C" {
#endif

//不需要创建参数
E15_object_oitf(E15_date);

typedef struct E15_date_ *   E15_date;

typedef struct E15_date_
{
	int (*getYear)(E15_date * obj);
	int (*getMonth)(E15_date * obj);
	int (*getDay)(E15_date * obj);
	int (*getHour)(E15_date * obj);
	int (*getMinute)(E15_date * obj);
	int (*getSecond)(E15_date * obj);
	unsigned long long (*getTime)(E15_date * obj); //yyyymmddhhmiss
	E15_date * (*addDays)(E15_date * obj,int days);
	const char* (*format)(E15_date * obj,E15_string * );
	void (*parse)(E15_date * obj,const char *str);
	unsigned char *(*getRaw)(E15_date * obj,int *len); //len ！= 0 ，存储长度
	void (*setRaw)(E15_date * obj,const unsigned char *rawdata);
	void (*setDateSec)(E15_date * obj,long sec);
	void (*setDateYmd)(E15_date * obj,int iYear,int iMonth,int iDay,int iHour,int iMinute,int iSecond);
}E15_date_;

#ifdef __cplusplus
 };
#endif

#endif
