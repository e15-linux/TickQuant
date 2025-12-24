#ifndef __E15_value_H
#define __E15_value_H


#include "E15_object.h"

#include "E15_string.h"
#include "E15_string_array.h"
#include "E15_key.h"
#include "E15_date.h"

///////////////////////////////////////////////////////////////
// value
///////////////////////////////////////////////////////////////
class E15_ValueTable;

class E15_cxx_object_API E15_Value : public E15_Object
{

public:
    E15_Value();
    virtual ~E15_Value();

    enum ValueType {
        Value_Unknown = 0,
        Value_CHAR,
        Value_UCHAR,
        Value_SHORT,
        Value_USHORT,
        Value_INT,
        Value_UINT,
        Value_LONG,
        Value_ULONG,

        Value_PTR,
        Value_Ref,
        //
        Value_FloatStart,
        Value_Int64,
        Value_UInt64,
        Value_FLOAT,
        Value_DOUBLE,
        Value_LDOUBLE,
        Value_ArrayStart,

        Value_STRING,
        Value_PCHAR,
        Value_PUCHAR,
        Value_PSHORT,
        Value_PUSHORT,
        Value_PINT,
        Value_PUINT,
        Value_PLONG,
        Value_PULONG,

        Value_PFLOAT,
        Value_PDOUBLE,
        Value_PLDOUBLE,
        Value_ArrayOtherObject,

        Value_STRINGARRAY,
        Value_Table,
		Value_Date,
        Value_End
    };

	unsigned long Dump(E15_String *buf) const;
	unsigned long Import(const char * bytearray,int maxlen);

	E15_Value::ValueType Type() const;
	void Init(E15_Value::ValueType type);

	void SetString(const char * data,int len);
	void SetChar(const char data);
	void SetShort(const short data);
	void SetLong(const long data);
	void SetInt(const int data);
	void SetFloat(const float data);
	void SetDouble(const double data);
	void SetInt64(const long long data);

	void SetUChar(const unsigned char data);
	void SetUShort(const unsigned short data);
	void SetULong(const unsigned long data);
	void SetUInt(const unsigned int data);

	void SetShortArray(const short * data,int icount);
	void SetIntArray(const int * data,int icount);
	void SetLongArray(const long * data,int icount);
	void SetFloatArray(const float * data,int icount);
	void SetDoubleArray(const double * data,int icount);
	void SetUShortArray(const unsigned short * data,int icount);
	void SetUIntArray(const unsigned int * data,int icount);
	void SetULongArray(const unsigned long * data,int icount);

	void SetStringArray(const E15_StringArray * data);
	void SetTable(const E15_ValueTable * data);
	void SetPtr(const void * ptr);
	void SetRef(const E15_Value * pRealValue);
	void SetDate(const E15_Date * pdate);

	void AppendString(const E15_String * data);
	void AppendStringArray(const E15_StringArray * data);

	void AppendShort(const short data);
	void AppendLong(const long data);
	void AppendInt(const int data);

	void AppendUShort(const unsigned short data);
	void AppendULong(const unsigned long data);
	void AppendUInt(const unsigned int data);

	void AppendFloat(const float data);
	void AppendDouble(const double data);
	void AppendBytes(const char * data,int len);

	//////////////////////////////////////////////////////////////////////////
	char GetChar() const;
	short GetShort() const;
	int  GetInt() const;
	long GetLong() const;
	float GetFloat() const;
	double GetDouble() const;
	long long GetInt64() const;

	unsigned char GetUChar() const;
	unsigned short GetUShort() const;
	unsigned int  GetUInt() const;
	unsigned long GetULong() const;
	void * GetPtr() const;
	E15_Date * GetDate() const;

	char * GetBytes(unsigned long * length) const;
	short * GetShortArray(unsigned long *itemcount) const;
	int * GetIntArray(unsigned long * itemcount) const;
	long * GetLongArray(unsigned long * itemcount) const;
	float * GetFloatArray(unsigned long * itemcount) const;
	double * GetDoubleArray(unsigned long * itemcount) const;


	unsigned short * GetUShortArray(unsigned long *itemcount) const;
	unsigned int * GetUIntArray(unsigned long * itemcount) const;
	unsigned long * GetULongArray(unsigned long * itemcount) const;

	E15_String * GetString() const ;
	E15_StringArray * GetStringArray() const;
	E15_ValueTable *  GetValueTable() const;

	E15_Value * GetRef() const;

	void Echo(void pf(void *obj,const char * ,...),void * p_obj,int dense) const;
	void Print() const;

	const char * Json_encode( E15_String * outstr) const; //如果outstr == NULL,表示输出到stdout
	int Json_decode(const char * data,int len) ;


	E15_Value * SetSS(const char * skey,const char * value);
	E15_Value * SetIS(unsigned long ukey,const char * value);

	E15_Value * SetSI(const char * skey,long value);
	E15_Value * SetII(unsigned long ukey,long value);

	E15_Value * SetPtrS(const char * skey,void *);
	E15_Value * SetPtrI(unsigned long ukey,void *);

	E15_Value * InsertS(const char * key);
	E15_Value * InsertI(unsigned long ukey);
	E15_Value * InsertK(E15_Key * key);

	E15_Value * InsertAt(int index);
	void RemoveAt(int index);

	void ModifyKeyK(int index,E15_Key * key);
	void ModifyKeyS(int index,const char * key);
	void ModifyKeyI(int index,unsigned long key);

	E15_Value * ValueK(const E15_Key * ) const;
	E15_Value * ValueS(const char *) const;
	E15_Value * ValueI(const unsigned long ukey) const;

	void * PtrK(const E15_Key * ) const;
	void * PtrS(const  char *) const;
	void * PtrI(const unsigned long ukey) const;

	char * BytesK(const E15_Key * ,unsigned long * length ) const;
	char * BytesS(const  char *,unsigned long * length ) const;
	char * BytesI(const unsigned long ukey,unsigned long * length) const;

	unsigned long BaseK(const E15_Key * ) const;
	unsigned long BaseS(const  char *) const;
	unsigned long BaseI(const unsigned long ukey) const;

	long long Int64K(const E15_Key * ) const;
	long long Int64S(const  char *) const;
	long long Int64I(const unsigned long ukey) const;

	E15_Value * First(E15_Key **) const;
	E15_Value * Next(E15_Key **) const;
	E15_Value * At(int index,E15_Key **) const;

	void RemoveK(E15_Key *);
	void RemoveS(const char * key);
	void RemoveI(unsigned long ukey);
	void RemoveAll();

	unsigned long Count() const;

	int Load_JsonFile(const char * jf);
	const char * Format(E15_String * s,int quote = 0) const;
	E15_Value::ValueType RealType() const; //如果为Ref类型，则继续获取真实类型

	void CaseFlag(int cf) const; //设置Key值是否区分大小写,1,不区分，0，区分

	void SetFmt(const char * fmt,...);
	void SetFmtV(const char * fmt,va_list ap);

	E15_Value * FmtSS(const char * skey,const char * fmt,...);
	E15_Value * FmtIS(unsigned long ukey,const char *fmt,...);
	E15_Value * vFmtSS(const char * skey,const char * fmt,va_list ap);
	E15_Value * vFmtIS(unsigned long ukey,const char *fmt,va_list ap);

	void SetNULL();//插入一个NULL值
	void SetData();//插入一个NULL值
	void SetData(int data);
	
	void SetData(unsigned int data);
	void SetData(short data);
	void SetData(const char * data);
	void SetData(char data);
	void SetData(double data);

	void SetData(long data);
	void SetData(unsigned long data);
	void SetData(long long data);

	void SetFormatData(const char* szFormat, ...);
	const char * Json_encode_escape( E15_String * outstr) const; //如果outstr == NULL,表示输出到stdout,强制转义

	void each( int (*f)(E15_Key *,E15_Value *,void *),void * params ) const;

	const char * Json_encode_quote( E15_String * outstr,int quote = '"') const; //如果outstr == NULL,表示输出到stdout
};

///////////////////////////////////////////////////////////////
// tables
///////////////////////////////////////////////////////////////

class E15_cxx_object_API E15_ValueTable : public E15_Object
{
public:
    E15_ValueTable();
    virtual ~E15_ValueTable();

	unsigned long Dump(E15_String *buf) const;
	unsigned long Import(const char * bytearray,int maxlen);

	E15_Value * SetSS(const char * skey,const char * value); 
	E15_Value * SetIS(unsigned long ukey,const char * value);

	E15_Value * SetSI(const char * skey,long value);
	E15_Value * SetII(unsigned long ukey,long value);

	E15_Value * SetSInt64(const char * skey,long long value);
	E15_Value * SetIInt64(unsigned long ukey,long long value);

	E15_Value * SetPtrS(const char * skey,void *);
	E15_Value * SetPtrI(unsigned long ukey,void *);

	E15_Value * InsertS(const char * key);
	E15_Value * InsertI(unsigned long ukey);
	E15_Value * InsertK(E15_Key * key);

	E15_Value * InsertAt(int index);
	void RemoveAt(int index);

	void ModifyKeyK(int index,E15_Key * key);
	void ModifyKeyS(int index,const char * key);
	void ModifyKeyI(int index,unsigned long key);


	E15_ValueTable * InsertTableI(unsigned long ukey);
	E15_ValueTable * InsertTableS(const char * skey);
	E15_ValueTable * InsertTableK(E15_Key *key);

	E15_Value * ValueK(const E15_Key * ) const;
	E15_Value * ValueS(const char *) const;
	E15_Value * ValueI(const unsigned long ukey) const;

	E15_ValueTable * TableK(const E15_Key * ) const;
	E15_ValueTable * TableS(const char *) const;
	E15_ValueTable * TableI(const unsigned long ukey) const;

	void * PtrK(const E15_Key * ) const;
	void * PtrS(const char *) const;
	void * PtrI(const unsigned long ukey) const;

	char * BytesK(const E15_Key * ,unsigned long * length = 0 ) const;
	char * BytesS(const char *,unsigned long * length = 0) const;
	char * BytesI(const unsigned long ukey,unsigned long * length = 0) const;

	unsigned long BaseK(const E15_Key * ) const;
	unsigned long BaseS(const char *) const;
	unsigned long BaseI(const unsigned long ukey) const;

	long long Int64K(const E15_Key * ) const;
	long long Int64S(const char *) const;
	long long Int64I(const unsigned long ukey) const;

	E15_Value * First(E15_Key **) const;
	E15_Value * Next( E15_Key **) const;
	E15_Value * At( int index,E15_Key **) const;

	void RemoveK(E15_Key *) ;
	void RemoveS(const char * key);
	void RemoveI(unsigned long ukey);
	void RemoveAll();

	unsigned long Count() const;

	E15_ValueTable * Append(const E15_ValueTable * data);
	void CaseFlag(int cf) const;

	void each( int (*f)(E15_Key *,E15_Value *,void *),void * params ) const;
	void Print() const;
	void Echo( void (*pf)(void *obj,const char * ,...),void * p_obj,int dense) const;
	
	E15_Value * FmtSS(const char * skey,const char * fmt,...);
	E15_Value * FmtIS(unsigned long ukey,const char * fmt,...);

	E15_Value * vFmtSS(const char * skey,const char * fmt,va_list ap);
	E15_Value * vFmtIS(unsigned long ukey,const char * fmt,va_list ap);

};


#endif
