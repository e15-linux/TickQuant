#ifndef _E15_c_string_array_H
#define _E15_c_string_array_H

#include <stdarg.h>

#include "E15_c_string.h"

#ifdef __cplusplus
extern "C" {
#endif

//无创建参数
E15_object_oitf(E15_string_array);

typedef struct E15_string_array_ * E15_string_array;

typedef struct E15_string_array_
{
	unsigned long (*Size)(const E15_string_array * obj);//返回数组大小

	E15_string * (*At)(const E15_string_array * obj,unsigned long nIndex) ; //返回指定位置的数据，nIndex = 0,返回第一个，-1，返回最后一个，超出范围，返回最后一个
	E15_string * (*Head)(const E15_string_array * obj) ;//返回第一个,Get的简化
	E15_string * (*Tail)(const E15_string_array * obj) ;//返回最后一个，Get的简化

	E15_string * (*Set)(E15_string_array * obj,unsigned long nIndex, const char * newElement,unsigned long len);//Get和memcpy的组合

	E15_string * (*Insert)(E15_string_array * obj,unsigned long nIndex, const char * newElement, unsigned long nCount);//插入一个
	void (*InsertArray)(E15_string_array * obj,unsigned long nStartIndex, const E15_string_array* pNewArray);//插入数组

	E15_string * (*Add)(E15_string_array * obj,const char * newElement,unsigned long len);//增加一个到最后，如果newElement = NULL,增加一个空串
	E15_string * (*AddString)(E15_string_array * obj,const E15_string * data);//增加一个到最后，如果data = NULL,增加一个空串
	unsigned long (*Append)(E15_string_array * obj, const E15_string_array * src);//拷贝src到obj的末尾


	void (*Remove)(E15_string_array * obj,unsigned long nIndex, unsigned long nCount);//从指定位置删除nCount个数据
	void (*RemoveTail)(E15_string_array * obj);//删除最后一个数据
	void (*RemoveAll)(E15_string_array * obj);//删除所有字符串

	unsigned long (*Split)(E15_string_array * obj,const char * data,char sep,int conmode);//把字符串data按sep分割成数组，conmode！=0表示如果遇到连续的seq作为一个处理
	unsigned long (*SplitString)(E15_string_array * obj,E15_string * pdata,char sep,int conmode);//把字符串data按sep分割成数组，conmode！=0表示如果遇到连续的seq作为一个处理

	void (*each)(E15_string_array * obj,int (*on_string)(E15_string * str,void * param),void * param);

	unsigned long (*Hash)(E15_string_array * obj,int caseflag);
	E15_string * (*Find)(E15_string_array * obj,const char * str,long len,int caseflag );
	unsigned long (*SplitBin)(E15_string_array * obj,const char * data,long data_len,char sep,int conmode);
}E15_string_array_;


#ifdef __cplusplus
 }
#endif

#endif
