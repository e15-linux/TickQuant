#ifndef __E15_c_value_H
#define __E15_c_value_H


#include "E15_c_object.h"

#include "E15_c_string.h"
#include "E15_c_string_array.h"
#include "E15_c_key.h"
#include "E15_c_date.h"
#include "E15_c_tree.h"

#ifdef __cplusplus
extern "C" {
#endif

//E15_object_Create(E15_value);
//E15_object_Create(E15_value_table);
E15_object_oitf(E15_value);
E15_object_oitf(E15_value_table);

typedef struct E15_value_ *  E15_value;
typedef struct E15_value_table_ * E15_value_table;

///////////////////////////////////////////////////////////////
// value
///////////////////////////////////////////////////////////////

typedef enum E15_value_type {
	E15_value_Unknown = 0,
	E15_value_CHAR,
	E15_value_UCHAR,
	E15_value_SHORT,
	E15_value_USHORT,
	E15_value_INT,
	E15_value_UINT,
	E15_value_LONG,
	E15_value_ULONG,

	E15_value_PTR,
	E15_value_Ref,

	//
	E15_value_FloatStart,
	E15_value_INT64,
	E15_value_UINT64,

	E15_value_FLOAT,
	E15_value_DOUBLE,
	E15_value_LDOUBLE,

	E15_value_ArrayStart,

	E15_value_STRING,
	E15_value_PCHAR,
	E15_value_PUCHAR,
	E15_value_PSHORT,
	E15_value_PUSHORT,
	E15_value_PINT,
	E15_value_PUINT,
	E15_value_PLONG,
	E15_value_PULONG,

	E15_value_PFLOAT,
	E15_value_PDOUBLE,
	E15_value_PLDOUBLE,
	E15_value_ArrayOtherObject,

	E15_value_STRINGARRAY,
	E15_value_Table,
	E15_value_Date,
	E15_value_End
}E15_value_type;


typedef struct E15_value_
{
	unsigned long (*Dump)(const E15_value * itf,E15_string *buf);
	unsigned long (*Import)(E15_value * itf,const char * bytearray,int maxlen);

	E15_value_type (*Type)(const E15_value * itf);
	void (*Init)(E15_value * itf,E15_value_type type);

	void (*SetString)(E15_value * itf,const char * data,int len);
	void (*SetChar)(E15_value * itf,const char data);
	void (*SetShort)(E15_value * itf,const short data);
	void (*SetLong)(E15_value * itf,const long data);
	void (*SetInt)(E15_value * itf,const int data);
	void (*SetFloat)(E15_value * itf,const float data);
	void (*SetDouble)(E15_value * itf,const double data);
	void (*SetInt64)(E15_value * itf,const long long data);

	void (*SetUChar)(E15_value * itf,const unsigned char data);
	void (*SetUShort)(E15_value * itf,const unsigned short data);
	void (*SetULong)(E15_value * itf,const unsigned long data);
	void (*SetUInt)(E15_value * itf,const unsigned int data);

	void (*SetShortArray)(E15_value * itf,const short * data,int icount);
	void (*SetIntArray)(E15_value * itf,const int * data,int icount);
	void (*SetLongArray)(E15_value * itf,const long * data,int icount);
	void (*SetFloatArray)(E15_value * itf,const float * data,int icount);
	void (*SetDoubleArray)(E15_value * itf,const double * data,int icount);
	void (*SetUShortArray)(E15_value * itf,const unsigned short * data,int icount);
	void (*SetUIntArray)(E15_value * itf,const unsigned int * data,int icount);
	void (*SetULongArray)(E15_value * itf,const unsigned long * data,int icount);

	void (*SetStringArray)(E15_value * itf,const E15_string_array * data);
	void (*SetTable)(E15_value * itf,const E15_value_table * data);
	void (*SetPtr)(E15_value * itf,const void * ptr);
	void (*SetRef)(E15_value * itf,const E15_value * pRealValue);
	void (*SetDate)(E15_value * itf,const E15_date * pDate);

	void (*AppendString)(E15_value * itf,const E15_string * data);
	void (*AppendStringArray)(E15_value * itf,const E15_string_array * data);

	void (*AppendShort)(E15_value * itf,const short data);
	void (*AppendLong)(E15_value * itf,const long data);
	void (*AppendInt)(E15_value * itf,const int data);

	void (*AppendUShort)(E15_value * itf,const unsigned short data);
	void (*AppendULong)(E15_value * itf,const unsigned long data);
	void (*AppendUInt)(E15_value * itf,const unsigned int data);

	void (*AppendFloat)(E15_value * itf,const float data);
	void (*AppendDouble)(E15_value * itf,const double data);
	void (*AppendBytes)(E15_value * itf,const char * data,int len);

	//////////////////////////////////////////////////////////////////////////
	char (*GetChar)(const E15_value * itf);
	short (*GetShort)(const E15_value * itf);
	int  (*GetInt)(const E15_value * itf);
	long (*GetLong)(const E15_value * itf);
	float (*GetFloat)(const E15_value * itf);
	double (*GetDouble)(const E15_value * itf);
	long long (*GetInt64)(const E15_value * itf);

	unsigned char (*GetUChar)(const E15_value * itf);
	unsigned short (*GetUShort)(const E15_value * itf);
	unsigned int  (*GetUInt)(const E15_value * itf);
	unsigned long (*GetULong)(const E15_value * itf);
	void * (*GetPtr)(const E15_value * itf);

	char * (*GetBytes)(const E15_value * itf,unsigned long * length);
	short * (*GetShortArray)(const E15_value * itf,unsigned long *itemcount);
	int * (*GetIntArray)(const E15_value * itf,unsigned long * itemcount);
	long * (*GetLongArray)(const E15_value * itf,unsigned long * itemcount);
	float * (*GetFloatArray)(const E15_value * itf,unsigned long * itemcount);
	double * (*GetDoubleArray)(const E15_value * itf,unsigned long * itemcount);


	unsigned short * (*GetUShortArray)(const E15_value * itf,unsigned long *itemcount);
	unsigned int * (*GetUIntArray)(const E15_value * itf,unsigned long * itemcount);
	unsigned long * (*GetULongArray)(const E15_value * itf,unsigned long * itemcount);

	E15_string * (*GetString)(const E15_value * itf);
	E15_string_array * (*GetStringArray)(const E15_value * itf);
	E15_value_table *  (*GetValueTable)(const E15_value * itf);

	E15_value * (*GetRef)(const E15_value * itf);
	E15_date * (*GetDate)(const E15_value * itf);

	void (*Echo)(const E15_value * itf,void (*pf)(void *obj,const char * ,...),void * p_obj,int dense);
	void (*Print)(const E15_value * itf,int quote);

	const char * (*Json_encode)(const E15_value * itf,E15_string * outstr); //如果outstr == NULL,表示输出到stdout
	int (*Json_decode)(E15_value * itf,const char * data,int len);

//作为Table容器的快捷操作
	E15_value * (*SetSS)(E15_value * itf,const char * skey,const char * value);
	E15_value * (*SetIS)(E15_value * itf,unsigned long ukey,const char * value);

	E15_value * (*SetSI)(E15_value * itf,const char * skey,long value);
	E15_value * (*SetII)(E15_value * itf,unsigned long ukey,long value);

	E15_value * (*SetPtrS)(E15_value * itf,const char * skey,void *);
	E15_value * (*SetPtrI)(E15_value * itf,unsigned long ukey,void *);

	E15_value * (*InsertS)(E15_value * itf,const char * key);
	E15_value * (*InsertI)(E15_value * itf,unsigned long ukey);
	E15_value * (*InsertK)(E15_value * itf,E15_key * key);

	E15_value * (*InsertAt)(E15_value * itf,int index);
	void (*RemoveAt)(E15_value * itf,int index);

	void (*ModifyKeyK)(E15_value * itf,int index,E15_key * key);
	void (*ModifyKeyS)(E15_value * itf,int index,const char * key);
	void (*ModifyKeyI)(E15_value * itf,int index,unsigned long key);

	E15_value * (*ValueK)(const E15_value * itf,E15_key * );
	E15_value * (*ValueS)(const E15_value * itf,const char *);
	E15_value * (*ValueI)(const E15_value * itf,unsigned long ukey);

	void * (*PtrK)(const E15_value * itf,E15_key * );
	void * (*PtrS)(const E15_value * itf,const char *);
	void * (*PtrI)(const E15_value * itf,unsigned long ukey);

	char * (*BytesK)(const E15_value * itf,E15_key * ,unsigned long * length );
	char * (*BytesS)(const E15_value * itf,const char *,unsigned long * length );
	char * (*BytesI)(const E15_value * itf,unsigned long ukey,unsigned long * length);

	unsigned long (*BaseK)(const E15_value * itf,E15_key * );
	unsigned long (*BaseS)(const E15_value * itf,const char *);
	unsigned long (*BaseI)(const E15_value * itf,unsigned long ukey);

	long long (*Int64K)(const E15_value * itf,E15_key * );
	long long (*Int64S)(const E15_value * itf,const char *);
	long long (*Int64I)(const E15_value * itf,unsigned long ukey);

	E15_value * (*First)(const E15_value * itf,E15_key **) ;
	E15_value * (*Next)(const E15_value * itf,E15_key **) ;
	E15_value * (*At)(const E15_value * itf,int index,E15_key **) ;

	void (*RemoveK)(E15_value * itf,E15_key *);
	void (*RemoveS)(E15_value * itf,const char * key);
	void (*RemoveI)(E15_value * itf,unsigned long ukey);
	void (*RemoveAll)(E15_value * itf);

	unsigned long (*Count)(const E15_value * itf);
	int (*Load_JsonFile)(E15_value * itf,const char * file_name);
	const char * (*Format)(E15_value * itf,E15_string *s,int quote);
	E15_value_type (*RealType)(const E15_value * itf);
	void (*CaseFlag)(E15_value * itf,int cf);

	void (*SetFmt)(E15_value * itf,const char * fmt,...);
	void (*SetFmtV)(E15_value * itf,const char * fmt,va_list ap);

	E15_value * (*FmtSS)(E15_value * itf,const char * skey,const char * fmt,...);
	E15_value * (*FmtIS)(E15_value * itf,unsigned long ukey,const char *fmt,...);
	E15_value * (*vFmtSS)(E15_value * itf,const char * skey,const char * fmt,va_list ap);
	E15_value * (*vFmtIS)(E15_value * itf,unsigned long ukey,const char *fmt,va_list ap);

	//强制字符转义
	const char * (*Json_encode_escape)(const E15_value * itf,E15_string * outstr); //如果outstr == NULL,表示输出到stdout

	void (*AppendString2)(E15_value * itf,const char * data,int len);
	E15_value * (*ValueS2)(const E15_value * itf,const char *,int len);

	void (*each)(const E15_value * itf,int (*f)(E15_key *,E15_value *,void *),void * params );
	const char * (*toUrl)(const E15_value * itf,E15_string * s);

	const char * (*Json_encode_quote)(const E15_value * itf,E15_string * buffer,int quote);

	E15_value * (*SetSDbl)(E15_value * itf,const char * skey,double value);
	E15_value * (*SetIDbl)(E15_value * itf,unsigned long ukey,double value);
	E15_value * (*SetSChar)(E15_value * itf,const char * skey,char value);

}E15_value_;

///////////////////////////////////////////////////////////////
// tables
///////////////////////////////////////////////////////////////

typedef struct E15_value_table_
{
	unsigned long (*Dump)(const E15_value_table * itf,E15_string *buf);
	unsigned long (*Import)(E15_value_table * itf,const char * bytearray,int maxlen);

	E15_value * (*SetSS)(E15_value_table * itf,const char * skey,const char * value);
	E15_value * (*SetIS)(E15_value_table * itf,unsigned long ukey,const char * value);

	E15_value * (*SetSI)(E15_value_table * itf,const char * skey,long value);
	E15_value * (*SetII)(E15_value_table * itf,unsigned long ukey,long value);

	E15_value * (*SetSInt64)(E15_value_table * itf,const char * skey,long long value);
	E15_value * (*SetIInt64)(E15_value_table * itf,unsigned long ukey,long long value);

	E15_value * (*SetPtrS)(E15_value_table * itf,const char * skey,void *);
	E15_value * (*SetPtrI)(E15_value_table * itf,unsigned long ukey,void *);

	E15_value * (*InsertS)(E15_value_table * itf,const char * key);
	E15_value * (*InsertI)(E15_value_table * itf,unsigned long ukey);
	E15_value * (*InsertK)(E15_value_table * itf,E15_key * key);

	E15_value * (*InsertAt)(E15_value_table * itf,int index);
	void (*RemoveAt)(E15_value_table * itf,int index);

	void (*ModifyKeyK)(E15_value_table * itf,int index,E15_key * key);
	void (*ModifyKeyS)(E15_value_table * itf,int index,const char * key);
	void (*ModifyKeyI)(E15_value_table * itf,int index,unsigned long key);


	E15_value_table * (*InsertTableI)(E15_value_table * itf,unsigned long ukey);
	E15_value_table * (*InsertTableS)(E15_value_table * itf,const char * skey);
	E15_value_table * (*InsertTableK)(E15_value_table * itf,E15_key *key);

	E15_value * (*ValueK)(const E15_value_table * itf,E15_key * );
	E15_value * (*ValueS)(const E15_value_table * itf,const char *);
	E15_value * (*ValueI)(const E15_value_table * itf,unsigned long ukey);

	E15_value_table * (*TableK)(const E15_value_table * itf,E15_key * );
	E15_value_table * (*TableS)(const E15_value_table * itf,const char *);
	E15_value_table * (*TableI)(const E15_value_table * itf,unsigned long ukey);

	void * (*PtrK)(const E15_value_table * itf,E15_key * );
	void * (*PtrS)(const E15_value_table * itf,const char *);
	void * (*PtrI)(const E15_value_table * itf,unsigned long ukey);

	char * (*BytesK)(const E15_value_table * itf,E15_key * ,unsigned long * length );
	char * (*BytesS)(const E15_value_table * itf,const char *,unsigned long * length );
	char * (*BytesI)(const E15_value_table * itf,unsigned long ukey,unsigned long * length);

	unsigned long (*BaseK)(const E15_value_table * itf,E15_key * );
	unsigned long (*BaseS)(const E15_value_table * itf,const char *);
	unsigned long (*BaseI)(const E15_value_table * itf,unsigned long ukey);

	long long (*Int64K)(const E15_value_table * itf,E15_key * );
	long long (*Int64S)(const E15_value_table * itf,const char *);
	long long (*Int64I)(const E15_value_table * itf,unsigned long ukey);

	E15_value * (*First)(const E15_value_table * itf,E15_key **) ;
	E15_value * (*Next)(const E15_value_table * itf,E15_key **) ;
	E15_value * (*At)(const E15_value_table * itf,int index,E15_key **) ;

	void (*RemoveK)(E15_value_table * itf,E15_key *);
	void (*RemoveS)(E15_value_table * itf,const char * key);
	void (*RemoveI)(E15_value_table * itf,unsigned long ukey);
	void (*RemoveAll)(E15_value_table * itf);

	unsigned long (*Count)(const E15_value_table * itf);

	E15_value_table * (*Append)(E15_value_table * itf,const E15_value_table * data);
	void (*CaseFlag)(E15_value_table * itf,int cf);

	void (*each)(const E15_value_table * itf,int (*f)(E15_key *,E15_value *,void *),void * params );
	void (*Print)(const E15_value_table * itf);
	void (*Echo)(const E15_value_table * itf,void (*pf)(void *obj,const char * ,...),void * p_obj,int dense);

	E15_value * (*FmtSS)(E15_value_table * itf,const char * skey,const char * fmt,...);
	E15_value * (*FmtIS)(E15_value_table * itf,unsigned long ukey,const char * fmt,...);

	E15_value * (*vFmtSS)(E15_value_table * itf,const char * skey,const char * fmt,va_list ap);
	E15_value * (*vFmtIS)(E15_value_table * itf,unsigned long ukey,const char * fmt,va_list ap);

	const char * (*Format)(E15_value_table * itf,E15_string *s,int quote);
	E15_value * (*ValueS2)(const E15_value_table * itf,const char *,int len);

	E15_value * (*SetSDbl)(E15_value_table * itf,const char * skey,double value);
	E15_value * (*SetIDbl)(E15_value_table * itf,unsigned long ukey,double value);	
	E15_value * (*SetSChar)(E15_value_table * itf,const char * skey,char value);
}E15_value_table_;


#ifdef __cplusplus
 };
#endif

#endif
