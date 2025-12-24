#ifndef __E15_c_zip_H
#define __E15_c_zip_H


#include "E15_c_object.h"
#include "E15_c_string.h"

#ifdef __cplusplus
extern "C" {
#endif


/*
#define Z_NO_FLUSH      0
#define Z_PARTIAL_FLUSH 1
#define Z_SYNC_FLUSH    2
#define Z_FULL_FLUSH    3
#define Z_FINISH        4
#define Z_BLOCK         5
#define Z_TREES         6
*/

typedef struct E15_zip_init_param
{
	int max_windows_bits;
	int deflate_flush;
	int mem_level;
}E15_zip_init_param;

//E15_object_Create(E15_zip);
//E15_object_CreateP(E15_zip,E15_zip_init_param * );

E15_object_oitf(E15_zip);


typedef struct E15_zip_ *  E15_zip;


typedef struct E15_zip_
{
	//压缩
	void (*zip_start)(E15_zip * obj,E15_string * buffer);
	unsigned long (*zip)(E15_zip * itf,const char * data, long len); //finish压缩结束
	void (*zip_end)(E15_zip * obj);

    //解压缩
	void (*unzip_start)(E15_zip * obj,E15_string * buffer);
	unsigned long (*unzip)(E15_zip * itf,const char * data, long len); //finish压缩结束
	void (*unzip_end)(E15_zip * obj);

	//选择压缩方式，默认启用zlib
	int (*zip_method)(E15_zip * obj,const char * method); //method = zlib,zstd ,default is zlib 
	const char *(*method_by_id)(E15_zip * itf,int method ); //method ,1=zlib,1=zstd

	void (*init_params)(E15_zip * itf,E15_zip_init_param * p);
}E15_zip_;



#ifdef __cplusplus
 };
#endif

#endif
