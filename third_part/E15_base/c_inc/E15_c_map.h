#ifndef __E15_c_map_H
#define __E15_c_map_H

#include "E15_c_key.h"
#include "E15_c_string_array.h"

#ifdef __cplusplus
extern "C" {
#endif


//无创建参数
E15_object_oitf(E15_strmap);
E15_object_oitf(E15_intmap);
E15_object_oitf(E15_strmap2);
E15_object_oitf(E15_arrmap);

typedef struct E15_strmap_ * E15_strmap ;
typedef struct E15_intmap_ * E15_intmap ;
typedef struct E15_strmap2_ * E15_strmap2 ; //节省内存的字符串，限制字符串长度在32个字节以内

typedef struct E15_arrmap_ * E15_arrmap;

typedef struct E15_strmap_
{
	unsigned long (*HashTableSize)(E15_strmap * obj) ;
	void (*Init)(E15_strmap * obj,unsigned long hashSize);

	int (*Count)(E15_strmap * obj) ;
	int (*IsEmpty)(E15_strmap * obj) ;
	void (*CaseFlag)(E15_strmap * obj,int cf);

	void * (*LookupK)(E15_strmap * obj,E15_key * key);
	void * (*LookupI)(E15_strmap * obj,unsigned long ukey);
	void * (*LookupS)(E15_strmap * obj,const char * key);
	void * (*LookupSI)(E15_strmap * obj,const char * strkey,unsigned long ukey);

	//支持二进制的key
	void (*SetAtK)(E15_strmap * obj,void * newValue,E15_key * key);
	void (*SetAtI)(E15_strmap * obj,void * newValue,unsigned long ukey);
	void (*SetAtS)(E15_strmap * obj,void * newValue,const char * strkey);
	void (*SetAtSI)(E15_strmap * obj,void * newValue,const char * strkey,unsigned long ukey);

	//支持二进制的key

	void * (*RemoveK)(E15_strmap * obj,E15_key * key);
	void * (*RemoveI)(E15_strmap * obj,unsigned long ukey);
	void * (*RemoveS)(E15_strmap * obj,const char * strkey);
	void * (*RemoveSI)(E15_strmap * obj,const char * strkey,unsigned long ukey);

	void (*RemoveAll)(E15_strmap * obj);

	void * (*Next)(E15_strmap * obj, E15_key ** key, void ** pos);
	void * (*NextSI)(E15_strmap * obj,const char ** strkey,unsigned long *ukey, void ** pos);

	void (*eachKV)(E15_strmap * obj,int (*on_data)( E15_key * key,void * data,void * params) ,void * param);
	void (*each)(E15_strmap * obj,int (*on_data)(const char * strkey,unsigned long ukey,void * data,void * params) ,void * param);

}E15_strmap_;

/////-------------------------------------------------------------------------------
/*
typedef struct E15_strmap2_
{
	unsigned long (*HashTableSize)(E15_strmap2 * obj) ;
	void (*Init)(E15_strmap2 * obj,unsigned long hashSize);

	int (*Count)(E15_strmap2 * obj) ;
	int (*IsEmpty)(E15_strmap2 * obj) ;
	void (*CaseFlag)(E15_strmap2 * obj,int cf);

	void * (*LookupI)(E15_strmap2 * obj,unsigned long ukey);
	void * (*LookupS)(E15_strmap2 * obj,const char * key);
	void * (*LookupSI)(E15_strmap2 * obj,const char * strkey,unsigned long ukey);

	void (*SetAtI)(E15_strmap2 * obj,void * newValue,unsigned long ukey);
	void (*SetAtS)(E15_strmap2 * obj,void * newValue,const char * strkey);
	void (*SetAtSI)(E15_strmap2 * obj,void * newValue,const char * strkey,unsigned long ukey);

	void * (*RemoveI)(E15_strmap2 * obj,unsigned long ukey);
	void * (*RemoveS)(E15_strmap2 * obj,const char * strkey);
	void * (*RemoveSI)(E15_strmap2 * obj,const char * strkey,unsigned long ukey);

	void (*RemoveAll)(E15_strmap2 * obj);
	void * (*Next)(E15_strmap2 * obj,const char ** strkey,unsigned long *ukey, void ** pos);
	void (*each)(E15_strmap2 * obj,int (*on_data)(const char * strkey,unsigned long ukey,void * data,void * params) ,void * param);

}E15_strmap2_;

*/

//-----------------------------------------------------------------------------------

typedef struct E15_intmap_
{
	unsigned long (*HashTableSize)(E15_intmap * obj) ;
	void (*Init)(E15_intmap * obj,unsigned long hashSize);

	int (*Count)(E15_intmap * obj) ;
	int (*IsEmpty)(E15_intmap * obj) ;

	void * (*Lookup1)(E15_intmap * obj,unsigned long ukey1);
	void * (*Lookup2)(E15_intmap * obj,unsigned long ukey1,unsigned long ukey2);
	void * (*Lookup3)(E15_intmap * obj,unsigned long ukey1,unsigned long ukey2,unsigned long ukey3);

	// add a new (key, value) pair
	void (*SetAt1)(E15_intmap * obj,void * newValue,unsigned long ukey1);
	void (*SetAt2)(E15_intmap * obj,void * newValue,unsigned long ukey1,unsigned long ukey2);
	void (*SetAt3)(E15_intmap * obj,void * newValue,unsigned long ukey1,unsigned long ukey2,unsigned long ukey3);

	void * (*Remove1)(E15_intmap * obj,unsigned long ukey1);
	void * (*Remove2)(E15_intmap * obj,unsigned long ukey1,unsigned long ukey2);
	void * (*Remove3)(E15_intmap * obj,unsigned long ukey1,unsigned long ukey2,unsigned long ukey3);

	void (*RemoveAll)(E15_intmap * obj);
	void * (*First)(E15_intmap * obj,unsigned long *ukey1,unsigned long *ukey2,unsigned long *ukey3, void ** pos);
	void * (*Next)(E15_intmap * obj,unsigned long *ukey1,unsigned long *ukey2,unsigned long *ukey3, void ** pos);

	void (*each)(E15_intmap * obj,int (*on_data)(unsigned long ukey1,unsigned long ukey2,unsigned long ukey3,void * data,void * params) ,void * param);

}E15_intmap_;

typedef struct E15_arrmap_
{
	unsigned long (*HashTableSize)(E15_arrmap * obj) ;
	void (*Init)(E15_arrmap * obj,unsigned long hashSize);

	int (*Count)(E15_arrmap * obj) ;
	int (*IsEmpty)(E15_arrmap * obj) ;
	void (*CaseFlag)(E15_arrmap * obj,int cf);

	void * (*LookupS)(E15_arrmap * obj,const char * skey[],int kc);
	void * (*LookupI)(E15_arrmap * obj,const long long ukey[],int kc);
	void * (*LookupSI)(E15_arrmap * obj,const char *skey[],int scount,const long long ukey[],int ucount);
	void * (*LookupSA)(E15_arrmap * obj,E15_string_array * skey);
	void * (*LookupSAI)(E15_arrmap * obj,E15_string_array * skey,const long long ukey[],int ucount);

	// add a new (key, value) pair
	void (*SetS)(E15_arrmap * obj,void * newValue,const char * skey[],int kc);
	void (*SetI)(E15_arrmap * obj,void * newValue,const long long ukey[],int kc);
	void (*SetSI)(E15_arrmap * obj,void * newValue,const char *skey[],int scount,const long long ukey[],int ucount);
	void (*SetSA)(E15_arrmap * obj,void * newValue,E15_string_array * skey);
	void (*SetSAI)(E15_arrmap * obj,void * newValue,E15_string_array * skey,const long long ukey[],int ucount);

	void * (*RemoveS)(E15_arrmap * obj,const char * skey[],int kc);
	void * (*RemoveI)(E15_arrmap * obj,const long long ukey[],int kc);
	void * (*RemoveSI)(E15_arrmap * obj,const char *skey[],int scount,const long long ukey[],int ucount);
	void * (*RemoveSA)(E15_arrmap * obj,E15_string_array * skey);
	void * (*RemoveSAI)(E15_arrmap * obj,E15_string_array * skey,const long long ukey[],int ucount);

	void (*RemoveAll)(E15_arrmap * obj);
	void * (*First)(E15_arrmap * obj,E15_string_array ** skey, long long **ukey,int *ucount, void ** pos);
	void * (*Next)(E15_arrmap * obj,E15_string_array ** skey, long long **ukey,int *ucount, void ** pos);

	void (*each)(E15_arrmap * obj,int (*on_data)(E15_string_array * skey, long long ukey[],int ucount,void * data,void * params) ,void * param);

}E15_arrmap_;


#ifdef __cplusplus
 }
#endif

#endif

