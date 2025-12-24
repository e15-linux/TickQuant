#ifndef __E15_c_file_H
#define __E15_c_file_H

#include <stdarg.h>

#include "E15_c_object.h"
#include "E15_c_string_array.h"
#include "E15_c_stream.h"

#ifdef __cplusplus
extern "C" {
#endif
	
//不需要创建参数
E15_object_oitf_only(E15_file);

#ifdef WIN32
	#define E15_c_F_READ              0x00000000
	#define E15_c_F_WRITE             0x00000001
	#define E15_c_F_READWRITE         0x00000002
	#define E15_c_F_APPEND            0x00000008
	#define E15_c_F_CREATE            0x00000100
	#define E15_c_F_TRUNC             0x00000200
	#define E15_c_F_TEXT              0x00004000
	#define E15_c_F_BIN               0x00008000
#else
	#define E15_c_F_READ              00
	#define E15_c_F_WRITE             01
	#define E15_c_F_READWRITE         02
	#define E15_c_F_APPEND            02000
	#define E15_c_F_CREATE            0100
	#define E15_c_F_TRUNC             01000
	#define E15_c_F_TEXT              00
	#define E15_c_F_BIN               00

#endif

#define E15_FCOPY_SAFE			0
#define E15_FCOPY_OVERWRITE		1
#define E15_FCOPY_APPEND		2

typedef struct E15_file_api_ E15_file_api_;
typedef struct E15_file_ E15_file_;
typedef E15_file_ * E15_file;

//函数型接口
E15_c_object_API extern const E15_file_api_ *  E15_file_api;

struct E15_file_
{
	long (*GetInfo)(E15_file * obj,const char * filename);
	void (*Unlink)(E15_file * obj);

	int (*IsExist)(E15_file * obj);
	int (*IsDir)(E15_file * obj);
	int (*IsModified)(E15_file * obj);

	const char * (*FullName)(E15_file * obj);
	const char * (*Path)(E15_file * obj);
	const char * (*Name)(E15_file * obj);

	const char * (*BaseName)(E15_file * obj);
	const char * (*Suffix)(E15_file * obj);

	unsigned long (*Size)(E15_file * obj);

	long (*AccessTime)(E15_file * obj);
	long (*ModifyTime)(E15_file * obj);
	long (*CreateTime)(E15_file * obj);
	void (*Refresh)(E15_file * obj); //重新获取信息
};

struct E15_file_api_
{
	int (*Exist)(const char * filename);
	int  (*Open)(const char * filename,int flag,int mod);
	void (*Close)(int fd);
	long (*Seek)(int fd,long offset,int from);

	long (*Write)(int fd,const char * data,long len);
	long (*Printf)(int fd,const char * fmt,...);
	long (*PrintfV)(int fd,const char * fmt,va_list ap);

	long (*Copy)(const char * sourcefile,const char * target,int mode);
	long (*Rename)(const char * sourceFile,const char * target,int mode);

	const char *	(*Temp)(char *tempFilename);
	unsigned long	(*Size)(const char * pathname);
	unsigned long	(*fSize)(int fd);

	unsigned long	(*Lines)(const char * pathname);
	unsigned long	(*fLines)(int fd);
	/*
		result data:
		[0] :: 相对路径
		[1] :: 文件名
		[2] :: 文件名不包含后缀部分
		[3] :: 文件后缀名
	*/
	void	(*FileNameInfo)(const char * pathname,E15_string_array * result);
	int	(*mkdir)(const char * dir,int mode);
	int	(*Type)(const char * file); //目录=0 or file=1
	int	(*Error)();

	const char * (*GetRealPathName)(const char * file,E15_string * realpath);

	int (*DeleteFiles)(const char * path,const char * filter,int subdir ); //default = 1
	int (*DeleteTree)(const char * path);
	void (*Link)(const char * src,const char * link_name);
	void (*Unlink)(const char * path);
	void (*Mkdir4File)(const char * file,int mode);
	const char * (*FomatPathName)(E15_string * outs,const char * file,char dir_indicate);

	const char * (*Load)(const char * file,E15_string * data);//全部内容加载到string中
	int (*LoadLines)(const char * file,E15_string_array * lines,long skip,long max_line); //skip = 0,max_line = -1，加载指定行到 string_array
};



#ifdef __cplusplus
 };
#endif

#endif
