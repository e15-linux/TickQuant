/****************************************************
 * file E15_c_string.h dclare string interface      *
 * Author   E15(易尧武)                            *
 * Date     2013-10-14                              *
 * EMail	e15.com@126.com                     *
 * version	0.9.0                               *
 ****************************************************/
#ifndef __E15_c_string_H
#define __E15_c_string_H

#include <stdarg.h>
#include "E15_c_object.h"

#ifdef __cplusplus
extern "C" {
#endif

//对象接口
// E15_object_Create(E15_string) == E15_object_CreateP(E15_string,0)
//E15_object_CreateP(E15_string,const char * initstr)
E15_object_oitf(E15_string);

typedef struct E15_string_ *   E15_string;

typedef enum E15_crypto_aes_block
{
    E15_crypto_aes_CBC,
    E15_crypto_aes_CFB,
    E15_crypto_aes_CTR,
    E15_crypto_aes_OFB,
    E15_crypto_aes_ECB
}E15_crypto_aes_block;

typedef enum E15_crypto_aes_keysize
{
    E15_crypto_aes_key128,
    E15_crypto_aes_key192,
    E15_crypto_aes_key256
}E15_crypto_aes_keysize;

typedef enum E15_crypto_aes_padding
{
    E15_crypto_aes_pad_Pkcs7,
    E15_crypto_aes_pad_Iso97971,
    E15_crypto_aes_pad_AnsiX923,
    E15_crypto_aes_pad_Iso10126,
    E15_crypto_aes_pad_ZeroPadding,
    E15_crypto_aes_pad_NoPadding
}E15_crypto_aes_padding;

typedef struct E15_crypto_aes_params
{
    unsigned int block_type;//CBC,CFB,CTR,OFB,ECB
    unsigned int key_size;//E15_crypto_aes_key128,E15_crypto_aes_key192,E15_crypto_aes_key256
    int base64; //[{0:raw},{1:base64,2:e15base64}
    unsigned int padding;//E15_crypto_aes_padding
    // const char * iv;
    // int iv_len;
}E15_crypto_aes_params;

typedef enum E15_crypto_aes_method
{
	E15_crypto_aes_DEC, //解密
	E15_crypto_aes_ENC	//加密
}E15_crypto_aes_method;

typedef struct E15_crypto_aes_input
{
	E15_crypto_aes_method method;
    const char * data;
	unsigned long srclen;
	const char *key;
	unsigned long key_len;
}E15_crypto_aes_input;

typedef struct E15_string_
{
	int (*EqualCase)(const E15_string * a,const E15_string * b);//不区分大小写的比较
	int (*EqualStr)(const E15_string * a,const char * b,int nocase);//判断对象的值是否与字符串相等，如果nocase为真，则不区分大小写

	E15_string * (*truncate)(E15_string * ,unsigned long len); //字符串截到len长度
	E15_string * (*truncate_tail)(E15_string * ,unsigned long len);//截掉尾部的len长度字符，保留长度为 xx - len
	const char * (*tail)(E15_string * ,unsigned long len);//获取尾部len长度的字符串,相当于 c_str() + (xx - len);

	E15_string * (*Strncpy)(E15_string * , const char * data,unsigned long len);//拷贝最大长度len个字符
	E15_string * (*Strcpy)(E15_string * , const char * data);	//拷贝字符串
	E15_string * (*Strncat)(E15_string * , const char * data,unsigned long len); //追加拷贝最大len个字符
	E15_string * (*Strcat)(E15_string * , const char * data);	//追加拷贝字符串

	void (*Sprintf)(E15_string *,const char * fmt,...);	//格式化数据
	void (*Sprintf_append)(E15_string *,const char * fmt,...);//追加格式化数据
	void (*vSprintf)(E15_string *,const char * fmt,va_list ap);
	void (*vsprintf_append)(E15_string *,const char * fmt,va_list ap);

	E15_string * (*Memcpy)(E15_string * , const char * data,unsigned long len); //拷贝功能
	E15_string * (*Memcat)(E15_string * , const char * data,unsigned long len);

	E15_string * (*insert)(E15_string * obj,unsigned long offset,const char * ,...); //在指定位置格式化插入字符串
	E15_string * (*vinsert)(E15_string * obj,unsigned long offset,const char * ,va_list);

	E15_string * (*insert_char)(E15_string * obj,unsigned long offset,char ch,unsigned long count);//在指定位置插入字符
	E15_string * (*insert_str)(E15_string * obj,unsigned long offset,const char * str,unsigned long len);//在指定位置插入字符串

	E15_string * (*del)(E15_string * obj,unsigned long offset,unsigned long count); //在指定位置删除数据

	E15_string * (*Replace)(E15_string * obj,char ch,char newch); //替换字符
	E15_string * (*addch)(E15_string * obj,char ch);//追加1个字符
	E15_string * (*addnch)(E15_string * obj,char ch,unsigned long count);//追加多个字符

	void (*resize)(E15_string * obj,unsigned long count, int ch_init); //调整字符串长度，如果比原始数据大，则ch为添加的数据值
	char * (*Extend)(E15_string * obj,unsigned int len); //增加len个空间，并返回新增空间位置

	const char * (*c_str)(const E15_string * obj); //获得字符串
	long (*length)(const E15_string * obj); //获得字符串长度

	void (*TrimLeft)(E15_string * obj); //删除前导的空白字符
	void (*TrimRight)(E15_string * obj);//删除尾部的空白字符
	void (*Trim)(E15_string * obj);	//删除前后的空白字符
	unsigned long (*FindLastChar)(const E15_string * obj,char ch);//从尾部逆向开始查找ch,

	//offset为输入输出参数，指定搜索的开始偏移，搜到子串后为字串的开始位子
	const char * (*Find)(const E15_string * obj,unsigned long *offset,const char * substr,unsigned long sublen); //default sublen = 0，从指定位置开始查找字串
	const char * (*FindLast)(const E15_string * obj,unsigned long * offset,const char * substr,unsigned long sublen ); //default sublen = 0，从尾部开始查找字串
	const char * (*MatchBrack)(const E15_string * obj,unsigned long start_offset,const char * begin_flag,const char * end_flag,unsigned long * begin_offset, unsigned long  *end_offset);//匹配括号或者标记

	E15_string * (*Upper)(E15_string * obj); //转换为大写
	E15_string * (*Lower)(E15_string * obj); //转换为小写

	short (*GetAt)(E15_string * obj,unsigned long nIndex) ; //获得指定位置的字符
	void (*SetAt)(E15_string * obj,unsigned long nIndex, char ch); //设置指定位置的字符

	void (*Reverse)(E15_string * obj); //折返字符串

	const char * (*GetQuote)(const E15_string * obj);//获得字符串的引号标记
	void (*SetQuote)(E15_string * obj, char quote[2] ); //设置字符串引号标记, quote[0]开始标记，quote[1]结束标记
	void (*host2net)(E15_string * obj, const char * data,unsigned long len);//网络字节转换并追加到末尾

	E15_string * (*Align)(E15_string * obj,char align_fmt, char filled_char, unsigned long str_length);//对齐

	//时间相关
	E15_string * (*FormatDate)(E15_string * obj,long sec,const char * fmt );//格式化时间,if fmt = 0,default == "yyyy-mm-dd hh:mi:ss"，
	E15_string * (*Append_FormatDate)(E15_string * obj,long sec,const char * fmt );
	long         (*ToTime)(E15_string * obj,const char * fmt ) ;//按照指定格式转化时间

	//字符串与数值的转换，主要是处理配置或者转义字符等情况
	long  long   (*ToInt)(E15_string * obj,int format) ; //字符串转化为数值，10 = DEC,16=HEX,2=BIN
	double       (*ToFloat)(E15_string * obj) ;//转化为浮点
	char         (*ToChar)(E15_string * obj) ;	//转换为字符,支持 10进制，16进制0x??的格式
	long  	     (*GetTimePeriod)(const char * timefmt); //获得时间格式的周期yyyy的周期为年,yyyy-mm周期为月，yyyy-mm-dd 为天等等

	//把rawdata编码为base64格式存放在obj中，
	const char * (*Base64Encode)(E15_string * obj,const char * rawdata,unsigned long len);//编码为base64
	const char * (*Base64Decode)(E15_string * obj,const char * encdata,unsigned long len);//base64解码

	//字符集转换
	int (*utf8_2_unicode_onece)(E15_string * obj, const unsigned char *sraw, unsigned long n);//成功转换一个utf8即停止

	unsigned long (*utf8_2_unicode)(E15_string * obj, const char *s, unsigned long n);
	unsigned long (*unicode_2_utf8) (E15_string * obj, const char *s, unsigned long n);

	unsigned long (*utf8_2_gb18030) (E15_string * obj, const char *s, unsigned long n);
	unsigned long (*gb18030_2_utf8) (E15_string * obj, const char *s, unsigned long n);

	unsigned long (*unicode_2_gb18030) (E15_string * obj, const char *s, unsigned long n);
	unsigned long (*gb18030_2_unicode) (E15_string * obj, const char *s, unsigned long n);

	//快速加密算法
	unsigned long (*enc)(E15_string * obj,const char * data,unsigned long len,const char *key);//加密
	unsigned long (*dec)(E15_string * obj,const char * data,unsigned long len,const char *key);//解密

	unsigned long (*Hash)(E15_string * obj,int caseflag);

	const char * (*E15_64Encode)(E15_string * obj,const char * rawdata,unsigned long len);//编码为base64//不一样的排序
	const char * (*E15_64Decode)(E15_string * obj,const char * encdata,unsigned long len);//base64解码//不一样的排序

	unsigned long (*aes_enc)(E15_string * obj,const char * data,unsigned long len,const char *key,int key_len);//加密
	unsigned long (*aes_dec)(E15_string * obj,const char * data,unsigned long len,const char *key,int key_len);//解密

	const char * (*md5)(E15_string * obj,const char * data,unsigned long len);

	E15_string * (*FormatPrice)(E15_string * obj,long long price,long magnification,int rounded);
	E15_string * (*AppendPrice)(E15_string * obj,long long price,long magnification,int rounded); //追加
	E15_string * (*ReplaceString)(E15_string * obj,const char * old,const char * newstr); //替换字符串

	unsigned long (*rsa_enc)(E15_string * obj,const char * data,unsigned long len,const char *key);//加密
	unsigned long (*rsa_dec)(E15_string * obj,const char * data,unsigned long len,const char *key);//解密
	int (*EqualBin)(const E15_string * a,const char * b,long len,int nocase);
	E15_string * (*truncate_utf8)(E15_string * ,unsigned long len);

	//int (*on_item)(int pos,const char * s,int len,void * cbdata)
	// on_item ret < 0 : 出错，终止split, == 0 不需要的数据，> 0 ：成功获得一个数据元素
	int (*Split)(E15_string * itf,char ch,int chmode,int (*on_item)(int pos,const char * s,int len,void * cbdata),void * cbdata );
	int (*url_encode)(E15_string * itf,const char *src);
	int (*url_decode)(E15_string * itf,const char *src,int src_len,int is_form_data);
	int (*html_escape)(E15_string * itf,const char *src);

	const char * (*sha1)(E15_string * obj,const char * data,unsigned long len);

	unsigned long (*aes)(E15_string * obj,E15_crypto_aes_input * data,E15_crypto_aes_params * params);//复杂参数的AES加解密

	//智能转换，原始数据可以是UTF8,GB18030,或者混合编码,返回已经使用的数据s长度，max_out = -1,表示不限制，全部转换
	unsigned long (*iconv_gb18030) (E15_string * obj, const char *s, unsigned long n,long max_out);
	//智能转换，原始数据可以是UTF8,GB18030,或者混合编码,返回已经使用的数据s长度，max_out = -1,表示不限制，全部转换
	unsigned long (*iconv_utf8) (E15_string * obj, const char *s, unsigned long n,long max_out);
}E15_string_;

E15_c_object_API unsigned long host_net_exchange(const char * rawdata,char * out_buf,unsigned long len);//网络字节转换


#define E15_string_Write(obj,value)\
do\
{\
	long E15_f_temp_len;\
	E15_f_temp_len = sizeof(value);\
	const char * E15_f_temp_pch = (const char * )&(value);\
	(*(obj))->host2net(obj,E15_f_temp_pch,E15_f_temp_len);\
}while(0);

#define E15_string_Write2(obj,type,c_val)\
do\
{\
	long E15_f_temp_len;\
	type value = c_val;\
	E15_f_temp_len = sizeof(value);\
	const char * E15_f_temp_pch = (const char * )&(value);\
	(*(obj))->host2net(obj,E15_f_temp_pch,E15_f_temp_len);\
}while(0);

#define E15_string_WriteArray(obj,array_data,iCount)\
do\
{\
	long E15_f_temp_len;\
	long E15_f_temp_i;\
	const char * E15_f_temp_pch;\
	E15_f_temp_len = sizeof((array_data)[0]);\
	E15_string_Write2(obj,unsigned int,iCount);\
	E15_f_temp_pch = (const char * )(array_data);\
	for(E15_f_temp_i =0; E15_f_temp_i< iCount;E15_f_temp_i++)\
	{\
		(*(obj))->host2net(obj,E15_f_temp_pch,E15_f_temp_len);\
		E15_f_temp_pch += E15_f_temp_len;\
	}\
}while(0);

#define E15_string_WriteLong(obj,c_val)\
do\
{\
	long E15_f_temp_len;\
	long E15_f_temp_value = (long)c_val;\
	E15_f_temp_len = sizeof(E15_f_temp_value);\
	(*obj)->addch(obj,E15_f_temp_len);\
	const char * E15_f_temp_pch = (const char * )&(E15_f_temp_value);\
	(*(obj))->host2net(obj,E15_f_temp_pch,E15_f_temp_len);\
}while(0);

#define E15_string_WriteLongArray(obj,array_data,iCount)\
do\
{\
	long E15_f_temp_len;\
	long E15_f_temp_i;\
	const char * E15_f_temp_pch;\
	E15_f_temp_len = sizeof(long);\
	E15_f_temp_pch = (const char * )(array_data);\
	E15_string_Write2(obj,unsigned int,iCount);\
	(*obj)->addch(obj,E15_f_temp_len);\
	for( E15_f_temp_i=0; E15_f_temp_i< iCount;E15_f_temp_i++)\
	{\
		(*(obj))->host2net(obj,E15_f_temp_pch,E15_f_temp_len);\
		E15_f_temp_pch += E15_f_temp_len;\
	}\
}while(0);

#define E15_f_read_var(net_buf,value) \
do\
{\
	long E15_f_read_var_temp_len;\
	E15_f_read_var_temp_len = sizeof( value ) ;\
	unsigned char * E15_f_read_var_temp_pch = (unsigned char * )&(value );\
	E15_f_read_var_temp_len = host_net_exchange(net_buf,(char *)E15_f_read_var_temp_pch,E15_f_read_var_temp_len);\
	net_buf += E15_f_read_var_temp_len;\
}\
while(0);

#define E15_f_read_long(net_buf,value,net_long_size) \
do\
{\
	if( sizeof(long) == (net_long_size) )\
	{\
		unsigned char * pch = (unsigned char * )( &(value) );\
		host_net_exchange((net_buf),(char *)pch,net_long_size);\
		(net_buf) += net_long_size;\
		break;\
	}\
	if( net_long_size == 4 )\
	{\
		unsigned int E15_f_temp_len = 0;\
		unsigned char * E15_f_temp_pch = (unsigned char * )( &E15_f_temp_len );\
		host_net_exchange(net_buf,(char *)E15_f_temp_pch,4);\
		net_buf += 4;\
		value = E15_f_temp_len;\
		break;\
	}\
	if( net_long_size == 8 )\
	{\
		unsigned char * E15_f_temp_pch = (unsigned char * )( &(value) );\
		net_buf += 4;\
		host_net_exchange(net_buf,(char *)E15_f_temp_pch,4);\
		net_buf += 4;\
		break;\
	}\
}\
while(0);

#define E15_f_write_var(net_buf,value) \
do\
{\
	long E15_f_temp_len;\
	E15_f_temp_len = sizeof(value);\
	const char * E15_f_temp_pch = (const char * )&(value);\
	E15_f_temp_len = host_net_exchange(E15_f_temp_pch,net_buf,E15_f_temp_len);\
	net_buf += E15_f_temp_len;\
}\
while(0);

#define E15_f_write_var2(net_buf,type,c_val) \
do\
{\
	long E15_f_temp_len;\
	E15_f_temp_len = sizeof(type);\
	type value = c_val;\
	const char * E15_f_temp_pch = (const char * )&(value);\
	E15_f_temp_len = host_net_exchange(E15_f_temp_pch,net_buf,E15_f_temp_len);\
	net_buf += E15_f_temp_len;\
}\
while(0);


#ifdef __cplusplus
 }
#endif

#endif
