#ifndef __E15_charset_H
#define __E15_charset_H

#include "E15_object.h"

typedef enum E15_CharSetType
{
	E15_CharSet_ascii = 0,
	E15_CharSet_utf8 = 1,
	E15_CharSet_gb18030 = 2, 
}E15_CharSetType;

typedef struct E15_CharSet_Char
{
	union
	{
		const unsigned char * data;
		const char * str;
	};
	unsigned char len;//一般1~4
	char type; //E15_charset_type
}E15_CharSet_Char;

typedef struct E15_CharSet_Data
{
	E15_CharSet_Char * ch;
	E15_CharSet_Char * raw;//如果发生转换，此内容为原始数据
	long long  index;		//最后一个处理的字符位置
	unsigned char latest; //最后一个处理的字符内容
}E15_CharSet_Data;

typedef struct E15_CharSet_Errmsg
{
	int id;
	const char *msg;
}E15_CharSet_Errmsg;

class E15_cxx_object_API E15_CharSetHandler
{
public:
    E15_CharSetHandler(){};
    virtual ~E15_CharSetHandler(){};

	virtual void Reset(){};

public:
    virtual void OnAscii(int ch,long long index) = 0; //普通Ascii字符
    virtual void OnChar(E15_CharSet_Data * ch) = 0;	//多字节字符
    virtual void OnError(E15_CharSet_Errmsg * err,long long index,int ch) = 0; //错误
};

class E15_cxx_object_API E15_CharSetApi : public E15_Object
{
public:
	//short check   = 0: auto(可以是混合编码，此时，不支持2字节utf8);   =1:(只支持utf8);    =2:只支持gb18030，其他当作错误
	//short convert = 0: 不转换;    =1:统一转换为utf8;   =2:统一转换为gb18030
    E15_CharSetApi(short check = 0,short convert = 1);
    virtual ~E15_CharSetApi();

	virtual void Reset();

public:
    void SetHandler(E15_CharSetHandler * h);
    void HandleByte(unsigned char ch);
	void HandleBytes(unsigned char *str);
	void HandleBytesLen(unsigned char *str,int len);
};

#endif