#ifndef _E15_c_crypto_H
#define _E15_c_crypto_H


#include "E15_c_string.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct E15_crypto_api_ E15_crypto_api_;
//函数型接口
E15_c_object_API extern const E15_crypto_api_ *  E15_crypto_api;

const char * e15_base64_map;

typedef struct E15_crypto_sha_params
{
    int level; //1,2,3
    int size; //1:[],2:[256,512],3:[224,256,384,512]
}E15_crypto_sha_params;

struct E15_crypto_api_
{
	unsigned long (*quick_enc)(E15_string * obj,const char * data,unsigned long len,const char *key);//加密
	unsigned long (*quick_dec)(E15_string * obj,const char * data,unsigned long len,const char *key);//解密

	unsigned long (*Hash)(E15_string * obj,int caseflag);
    const char * (*MD5)(E15_string * obj,const char * data,unsigned long len);
    const char * (*SHA)(E15_string * obj,const char * data,unsigned long len,E15_crypto_sha_params * params);//level 1,2,3

    const char *(*RIPEMD)(E15_string * obj,const char * data,unsigned long len,int level); //level = 160

	const char * (*Base64_enc)(E15_string * obj,const char * rawdata,unsigned long len,int type);//编码为base64//不一样的排序,0,1,stand,2,E1564
	const char * (*Base64_dec)(E15_string * obj,const char * encdata,unsigned long len,int type);//base64解码//不一样的排序,0,1,stand,2,E1564

	const char * (*AES_enc)(E15_string * obj,const char * data,unsigned long len,const char *key,int key_len,E15_crypto_aes_params * params);//加密
	const char * (*AES_dec)(E15_string * obj,const char * data,unsigned long len,const char *key,int key_len,E15_crypto_aes_params * params);//解密

	unsigned long (*RSA_enc)(E15_string * obj,const char * data,unsigned long len,const char *key);//加密
	unsigned long (*RSA_dec)(E15_string * obj,const char * data,unsigned long len,const char *key);//解密

	int (*URL_encode)(E15_string * itf,const char *src);
	int (*URL_decode)(E15_string * itf,const char *src,int src_len,int is_form_data);
	int (*HTML_escape)(E15_string * itf,const char *src);
};

#ifdef __cplusplus
 };
#endif


#endif