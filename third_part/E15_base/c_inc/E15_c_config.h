/*
    作者：易尧武
    邮件：e15.com@126.com
    版本: 2.0
    时间：2013.12.20
*/

/*
    简单xml格式(兼容windows ini格式)的配置文件读写
//	[section]
//
//		key = value
//		key = "this is test value"
//		key = 0x1234
//		key = 24.190
//
//
//	[section2]
//		<child-section>
//			<child-child-section2>
//				key = 
//				key2 = 
//			</child-child-section2>
//			...
//			<child-child-section2>
//			</child-child-section2>
//		</child-section>
//
//		<child-section>
//			<child-child-section2>
//			</child-child-section2>
//			....
//			<child-child-section2>
//			</child-child-section2>
//		</child-section>
//
//		<child-section2>
//			<child-child-section2>
//			</child-child-section2>
//			<child-child-section2>
//			</child-child-section2>
//		</child-section2>
*/

#ifndef _E15_c_config_H
#define _E15_c_config_H

#include <stdarg.h>

#include "E15_c_object.h"
#include "E15_c_string.h"


#ifdef __cplusplus
extern "C" {
#endif

// E15_object_Create(E15_config,0); //不需要创建参数
E15_object_oitf(E15_config);


typedef struct E15_config_ *   E15_config;
//
E15_c_object_API E15_config * Create_E15_config();
E15_c_object_API void Delete_E15_config(E15_config * obj);

typedef struct E15_config_
{
	int (*Read)(E15_config * itf,const char *filename); //读配置文件
	int (*Dump)(E15_config * itf,const char * filename); //写配置文件

	const char * (*FileName)(E15_config * itf);//获得当前配置对应的配置文件名

	const char * (*SetSection)(E15_config * itf,const char * fmt,...);//设置当前配置段位置
	const char * (*VSetSection)(E15_config * itf,const char * fmt,va_list ap);//设置当前配置段位置
	const char * (*GetSection)(E15_config * itf);//获得当前配置段位置

	int (*GetChildSectionCount)(E15_config * itf,const char * name);//获得子section的数量
	const char * (*GetChildSectionName)(E15_config * itf,int index);//获得子section的名字

	int (*GetKVCount)(E15_config * itf);//获得配置项的数量
	const char * (*GetFirstKey)(E15_config * itf);//获得第一个配置项的key
	const char * (*GetNextKey)(E15_config * itf);//获得下一个配置项的key

	void (*RemoveSection)(E15_config * itf);//删除配置段
	void (*RemoveChildSection)(E15_config * itf,const char * secname,int index); //default = 0，删除子配置段，如果有多个同名，则删除指定位置的配置段，当index为0，删除所有
	const char * (*ToChildSection)(E15_config * itf,const char * secname,int index); //default = 0,进入子配置段
	void (*ToParentSection)(E15_config * itf);//返回上层配置段
	void (*ToTopSection)(E15_config * itf);//返回顶层配置段

	void (*RemoveKey)(E15_config * itf,const char * key);//删除配置项
	void (*AddSection)(E15_config * itf,const char * name);//增加配置段

	int (*ReadChar)(E15_config * itf, const char * keyname,char * data);
	int (*ReadShort)(E15_config * itf,const char * keyname,short * data);
	int (*ReadInt)(E15_config * itf,const char * keyname,int * data);
	int (*ReadLong)(E15_config * itf,const char * keyname,long * data);
	int (*ReadFloat)(E15_config * itf,const char * keyname,float * data);
	int (*ReadDouble)(E15_config * itf,const char * keyname,double * data);
	int (*ReadBytes)(E15_config * itf, const char * keyname,char * data,int len);

	int (*ReadUChar)(E15_config * itf, const char * keyname,unsigned char * data);
	int (*ReadUShort)(E15_config * itf,const char * keyname,unsigned short * data);
	int (*ReadUInt)(E15_config * itf,const char * keyname,unsigned int * data);
	int (*ReadULong)(E15_config * itf,const char * keyname,unsigned long * data);

	const char * (*ReadString)(E15_config * itf,const char * keyname,const char * def); //default = 0

	int (*WriteChar)(E15_config * itf, const char * keyname,const char data);
	int (*WriteShort)(E15_config * itf,const char * keyname,const short data ,int hex );//default = 0
	int (*WriteInt)(E15_config * itf,const char * keyname,const int  data,int hex );//default = 0
	int (*WriteLong)(E15_config * itf,const char * keyname,const long data ,int hex );//default = 0
	int (*WriteFloat)(E15_config * itf,const char * keyname,const float  data);
	int (*WriteDouble)(E15_config * itf,const char * keyname,const double data);
	int (*WriteString)(E15_config * itf,const char * keyname,const char * data);

	int (*WriteUChar)(E15_config * itf,const char * keyname,const unsigned char data);
	int (*WriteUShort)(E15_config * itf,const char * keyname,const unsigned short data,int hex );//default = 0
	int (*WriteUInt)(E15_config * itf,const char * keyname,const unsigned int data,int hex );//default = 0
	int (*WriteULong)(E15_config * itf,const char * keyname,const unsigned long data,int hex );//default = 0

	int (*ReadLLong)(E15_config * itf,const char * keyname,long long * data);
	int (*WriteLLong)(E15_config * itf,const char * keyname,const long long data,int hex );//default = 0

	const char * (*ForceSection)(E15_config * itf,const char * fmt,...);//设置当前配置段位置,如果不存在，则创建该配置段
	const char * (*VForceSection)(E15_config * itf,const char * fmt,va_list ap);//设置当前配置段位置，则创建该配置段
	const char * (*ForceChildSection)(E15_config * itf,const char * secname,int index); //default = 0,进入子配置段
	E15_string * (*RawString)(E15_config * itf,const char * keyname);
	void (*Each)( E15_config * itf,int(*on_item)(const char * keyname,E15_string * raw,void * cb_obj),void * cb_obj );
	const char * (*ChangeRoot)(E15_config * obj,const char * fmt,...);
	const char * (*ChangeRootVag)(E15_config * obj,const char * fmt,va_list ap);
}E15_config_;

#ifdef __cplusplus
 }
#endif

#endif
