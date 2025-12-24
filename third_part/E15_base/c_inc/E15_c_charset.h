/****************************************************
 * file E15_c_charset.h dclare charset interface      *
 * Author   E15(易尧武)                            *
 * Date     2020-10-14                              *
 * EMail	e15.com@126.com                     *
 * version	0.9.0                               *
 ****************************************************/
#ifndef __E15_c_charset_H
#define __E15_c_charset_H

#include <stdarg.h>
#include "E15_c_object.h"

#ifdef __cplusplus
extern "C" {
#endif


//对象接口
// E15_object_Create(E15_charset) == E15_object_CreateP(E15_charset,0)
//E15_object_CreateP(E15_charset,const char * initstr)
E15_object_oitf(E15_charset);

typedef struct E15_charset_ *   E15_charset;

typedef enum E15_charset_type
{
	E15_charset_ascii = 0,
	E15_charset_utf8 = 1,
	E15_charset_gb18030 = 2, 
}E15_charset_type;

typedef struct E15_charset_char
{
	union
	{
		const unsigned char * data;
		const char * str;
	};
	unsigned char len;//一般1~4
	char type; //E15_charset_type
}E15_charset_char;

typedef struct E15_charset_data
{
	E15_charset_char * ch;
	E15_charset_char * raw;//如果发生转换，此内容为原始数据
	long long  index;		//最后一个处理的字符位置
	unsigned char latest; //最后一个处理的字符内容
}E15_charset_data;

typedef struct E15_charset_errmsg
{
	int id;
	const char *msg;
}E15_charset_errmsg;

typedef struct E15_charset_Handler E15_charset_Handler;

typedef void (*E15_charset_OnAscii)(E15_charset_Handler * h,int ch,long long index); //普通Ascii字符
typedef void (*E15_charset_OnChar)(E15_charset_Handler * h,E15_charset_data * ch);	//多字节字符
typedef void (*E15_charset_OnError)(E15_charset_Handler * h,E15_charset_errmsg * err,long long index,int ch); //错误

struct E15_charset_Handler
{
	union
	{
		void * cbdata;
		struct E15_string_ * * s;
	};
	short check;// = 0,auto(可以是混合编码，此时，不支持2字节utf8), =1:（只支持utf8）,=2:只支持gb18030，其他当作错误
	//当完整获取到一个字符时回调OnChar
	short convert; // = 0,不转换，=1,统一转换为utf8,2,统一转换为gb18030
	E15_charset_OnAscii OnAscii; //普通Ascii字符
	E15_charset_OnChar OnChar;	//多字节字符
	E15_charset_OnError OnError; //错误
	int stop_flag;
};

typedef struct E15_charset_
{
	void (*SetHandler)(E15_charset * itf,E15_charset_Handler * handler);// decode_type = 0,auto , =1:utf8,=2:gb18030
	void (*HandleByte)(E15_charset * itf,unsigned char ch);
	void (*HandleBytes)(E15_charset * itf,unsigned char *str);
	void (*HandleBytesLen)(E15_charset * itf,unsigned char *str,int len);
}E15_charset_;

#ifdef __cplusplus
 }
#endif

#endif
