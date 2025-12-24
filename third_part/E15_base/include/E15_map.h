#ifndef __E15_map_H
#define __E15_map_H

#include "E15_key.h"
#include "E15_string_array.h"

class E15_cxx_object_API E15_Strmap : public E15_Object
{
public:
    E15_Strmap();
    virtual ~E15_Strmap();

	unsigned long HashTableSize() const;
	void Init(unsigned long hashSize);

	int Count() const;
	int IsEmpty()  const;
	void CaseFlag(int cf) const;

	void * LookupK(E15_Key * key) const;
	void * LookupI(unsigned long ukey) const;
	void * LookupS(const char * key) const;
	void * LookupSI(const char * strkey,unsigned long ukey) const;

	void SetAtK(void * newValue,E15_Key * key);
	void SetAtI(void * newValue,unsigned long ukey);
	void SetAtS(void * newValue,const char * strkey);
	void SetAtSI(void * newValue,const char * strkey,unsigned long ukey);

	void * RemoveK(E15_Key * key);
	void * RemoveI(unsigned long ukey);
	void * RemoveS(const char * strkey);
	void * RemoveSI(const char * strkey,unsigned long ukey);

	void RemoveAll();

	void * NextK( E15_Key ** key, void ** pos)  const;
	void * NextSI(const char ** strkey,unsigned long *ukey, void ** pos)  const;

	void each( int (*f)(E15_Key * key,void * value,void * param) ,void * param) const;
	void each( int (*f)(const char * skey,unsigned long ukey,void * value,void * param) ,void * param) const;
};


//-----------------------------------------------------------------------------------

class E15_cxx_object_API E15_Intmap : public E15_Object
{
public:
    E15_Intmap();
    virtual ~E15_Intmap();


	unsigned long HashTableSize()  const;
	void Init(unsigned long hashSize);

	int Count()  const;
	int IsEmpty() const;

	void * Lookup1(unsigned long ukey1) const;
	void * Lookup2(unsigned long ukey1,unsigned long ukey2) const;
	void * Lookup3(unsigned long ukey1,unsigned long ukey2,unsigned long ukey3) const;

	// add a new (key, value) pair
	void SetAt1(void * newValue,unsigned long ukey1);
	void SetAt2(void * newValue,unsigned long ukey1,unsigned long ukey2);
	void SetAt3(void * newValue,unsigned long ukey1,unsigned long ukey2,unsigned long ukey3);

	void * Remove1(unsigned long ukey1);
	void * Remove2(unsigned long ukey1,unsigned long ukey2);
	void * Remove3(unsigned long ukey1,unsigned long ukey2,unsigned long ukey3);

	void RemoveAll();
	void * Next(unsigned long *ukey1,unsigned long *ukey2,unsigned long *ukey3, void ** pos)  const;

	void each( int (*f)(unsigned long key1,unsigned long key2, unsigned long key3,void * value,void * param) ,void * param)  const;
};



//-----------------------------------
/*
class E15_cxx_object_API E15_Strmap2 : public E15_Object
{
public:
    E15_Strmap2();
    virtual ~E15_Strmap2();

	unsigned long HashTableSize() const;
	void Init(unsigned long hashSize);

	int Count() const;
	int IsEmpty()  const;
	void CaseFlag(int cf) const;


	void * LookupI(unsigned long ukey)  const;
	void * LookupS(const char * key)  const;
	void * LookupSI(const char * strkey,unsigned long ukey) const;

	void SetAtI(void * newValue,unsigned long ukey);
	void SetAtS(void * newValue,const char * strkey);
	void SetAtSI(void * newValue,const char * strkey,unsigned long ukey);


	void * RemoveI(unsigned long ukey);
	void * RemoveS(const char * strkey);
	void * RemoveSI(const char * strkey,unsigned long ukey);

	void RemoveAll();

	void * NextSI(const char ** strkey,unsigned long *ukey, void ** pos) const;

	void each( int (*f)(const char * skey,unsigned long key,void * value,void * param) ,void * param) const;
};

*/
class E15_cxx_object_API E15_Arrmap : public E15_Object
{
public:
	E15_Arrmap();
	virtual ~E15_Arrmap();

public:
	unsigned long HashTableSize()  const;
	void Init(unsigned long hashSize);

	int Count()  const;
	int IsEmpty()  const;
	void CaseFlag(int cf)  const;

	void * LookupS(const char * skey[],int kc) const;
	void * LookupI(const long long ukey[],int kc) const;
	void * LookupSI(const char *skey[],int scount,const long long ukey[],int ucount) const;
	void * LookupSA(E15_StringArray * skey) const;
	void * LookupSAI(E15_StringArray * skey,const long long ukey[],int ucount) const;

	// add a new (key, value) pair
	void SetS(void * newValue,const char * skey[],int kc);
	void SetI(void * newValue,const long long ukey[],int kc);
	void SetSI(void * newValue,const char *skey[],int scount,const long long ukey[],int ucount);
	void SetSA(void * newValue,E15_StringArray * skey);
	void SetSAI(void * newValue,E15_StringArray * skey,const long long ukey[],int ucount);

	void * RemoveS(const char * skey[],int kc);
	void * RemoveI(const long long ukey[],int kc);
	void * RemoveSI(const char *skey[],int scount,const long long ukey[],int ucount);
	void * RemoveSA(E15_StringArray * skey);
	void * RemoveSAI(E15_StringArray * skey,const long long ukey[],int ucount);

	void RemoveAll();
	void * First(E15_StringArray *& skey, long long *& ukey,int & ucount, void * & pos) const;
	void * Next(E15_StringArray *& skey, long long *&  ukey,int & ucount, void * & pos) const;

	void each(int (*on_data)(E15_StringArray * skey, long long ukey[],int ucount,void * data,void * params) ,void * param) const;

};

#endif

