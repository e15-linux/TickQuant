#ifndef __E15_c_stream_H
#define __E15_c_stream_H

#include <stdarg.h>

#include "E15_c_object.h"
#include "E15_c_string.h"
#include "E15_c_string_array.h"

#ifdef __cplusplus
extern "C" {
#endif

//无创建参数
E15_object_oitf(E15_stream);

typedef struct E15_stream_ * E15_stream;

typedef enum {E15_stream_file,E15_stream_sock,E15_stream_com}E15_stream_type;


typedef struct E15_stream_
{
	int (*Handle)(E15_stream * obj);
	int (*Error)(E15_stream * obj);
	void (*SetType)(E15_stream * obj, E15_stream_type type);

	//mod = 0:read
	//mod = 1:write
	//mod = 2:read and write
	void (*Attach)(E15_stream * obj,int fd);
	void (*Detach)(E15_stream * obj);
	long (*Seek)(E15_stream * obj,long offset,int from);

	int (*ReadChar)(E15_stream * obj,char * data);
	int (*ReadShort)(E15_stream * obj,short * data);
	int (*ReadInt)(E15_stream * obj,int *data);
	int (*ReadLong)(E15_stream * obj,long *data);
	int (*ReadFloat)(E15_stream * obj,float *data);
	int (*ReadDouble)(E15_stream * obj,double *data);

	int (*ReadUChar)(E15_stream * obj,unsigned char *data);
	int (*ReadUShort)(E15_stream * obj,unsigned short *data);
	int (*ReadUInt)(E15_stream * obj,unsigned int *data);
	int (*ReadULong)(E15_stream * obj,unsigned long *data);
	int (*ReadLDouble)(E15_stream * obj,long double *data);
	int (*ReadBytes)(E15_stream * obj,char * buff,int len);

	const char * (*ReadLine)(E15_stream * obj,int stripnl,int MaxLength );//default 0,-1

	int (*WriteChar)(E15_stream * obj,char data,int count );//default 1
	int (*WriteShort)(E15_stream * obj,short data);
	int (*WriteInt)(E15_stream * obj,int data);
	int (*WriteLong)(E15_stream * obj,long data);
	int (*WriteFloat)(E15_stream * obj,float data);
	int (*WriteDouble)(E15_stream * obj,double data);

	int (*WriteUChar)(E15_stream * obj,unsigned char,int count);//default 1,
	int (*WriteUShort)(E15_stream * obj,unsigned short data);
	int (*WriteUInt)(E15_stream * obj,unsigned int data);
	int (*WriteULong)(E15_stream * obj,unsigned long data);
	int (*WriteLDouble)(E15_stream * obj,long double data);
	int (*Write)(E15_stream * obj,const char * data,int len);//default -1,写入一个完整字符串

	int (*Flush)(E15_stream * obj);

	int (*Printf)(E15_stream * obj,const char * fmt,...);
	int (*vPrintf)(E15_stream * obj,const char * fmt,va_list);
	unsigned char (*last_char)(E15_stream * obj);


	void (*SetByteOrder)(E15_stream * obj,int order);
	void (*Skip)(E15_stream * obj,unsigned long len);
	int (*GetReadBuffCount)(E15_stream * obj);

	void (*SetBlockTime)(E15_stream * obj,int ms);
	int (*RawRead)(E15_stream * pstream);	//数据可读后进行一次读操作

	//支持多行写法，行尾用\来连接
	const char * (*ReadLineExt)(E15_stream * obj);
	//
	const char * (*ReadLine2String)(E15_stream * obj,E15_string * s,int stripnl,int MaxLength );//default 0,-1
	int (*Open)(E15_stream * itf,const char * filename,int flag,int mod);
	void (*EachLine)(E15_stream * itf,int (*on_line)(E15_string * line,void * cbdata),void * cbdata,int stripnl ,int MaxLength );

	int (*SplitLine)(E15_stream * obj,E15_string_array * sa,char ch,int (*on_item)(int pos,E15_string * s,void * cbdata),void * cbdata );
	int (*SplitLine2)(E15_stream * obj,char ch,int (*on_item)(int pos,E15_string ** s,void * cbdata),void * cbdata );
}E15_stream_;


#ifdef __cplusplus
 }
#endif

#endif
