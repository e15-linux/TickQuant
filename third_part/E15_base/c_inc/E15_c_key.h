#ifndef __E15_c_key_H
#define __E15_c_key_H

#include "E15_c_string.h"

#ifdef __cplusplus
extern "C" {
#endif

//不需要创建参数
E15_object_oitf(E15_key);

///////////////////////////
// key
///////////////////////////
typedef enum E15_key_type {
	E15_key_type_Unvalid = 0,
	E15_key_type_I,
	E15_key_type_L,
	E15_key_type_II,
	E15_key_type_String,
	E15_key_type_IS,
	E15_key_type_LS,
	E15_key_type_IIS
}E15_key_type;

typedef struct E15_key_ *   E15_key;

typedef struct E15_key_
{
	//序列化处理
	unsigned long (*Dump)(E15_key * obj,E15_string * buf);
	unsigned long (*Import)(E15_key * obj,const char * bytearray,int maxlen);

	unsigned long (*Hash)(E15_key * obj,int nocase);//计算hash值
	void (*SetNoCase)(E15_key * obj,int nocase); //设置字符串部分是否区分大小写

	void (*SetS)(E15_key * obj,const char * skey,int len,int nocase); //设置为字符串key
	void (*SetI)(E15_key * obj,unsigned int ukey,const char * name);  //设置为整形Key
	void (*SetL)(E15_key * obj,unsigned long ukey,const char * name); //设置为长整形key
	void (*SetII)(E15_key * obj,unsigned int hd,unsigned int ld,const char * name);//设置为双int key

	void (*SetIS)(E15_key * obj,unsigned int ukey,const char * skey,int nocase); //设置字符串+int
	void (*SetLS)(E15_key * obj,unsigned long ukey,const char * skey,int nocase); //字符串+long
	void (*SetIIS)(E15_key * obj,unsigned int hd,unsigned int ld,const char * skey,int nocase); //字符串+int+int

	E15_key_type (*GetType)(E15_key * obj);

	unsigned int (*GetIH)(E15_key * obj);
	unsigned int (*GetIL)(E15_key * obj);
	unsigned long (*GetL)(E15_key * obj);
	const char * (*GetS)(E15_key * obj);
//	E15_string * (*GetString)(E15_key * obj);

	int (*EqualI)(E15_key * a,unsigned int ukey);
	int (*EqualL)(E15_key * a,unsigned long ukey);
	int (*EqualII)(E15_key * a,unsigned int h,unsigned int l);
	int (*EqualS)(E15_key * a,const char * skey,int nocase);
	int (*EqualLS)(E15_key * a,unsigned long ukey,const char * skey,int nocase);

	//快速加密算法
	unsigned long (*enc)(E15_key * obj,const char * data,unsigned long len,E15_string * outbuf);//加密
	unsigned long (*dec)(E15_key * obj,const char * data,unsigned long len,E15_string * outbuf);//解密

}E15_key_;

E15_c_object_API unsigned long E15_key_HashString(const char * s,int nocase);
E15_c_object_API unsigned long E15_key_HashLong(unsigned long l);
E15_c_object_API unsigned long E15_key_HashLS(unsigned long ukey, const char * s,int nocase);
E15_c_object_API unsigned long E15_key_HashInt64(long long ll);

#ifdef __cplusplus
 };
#endif

#endif
