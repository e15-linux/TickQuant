#ifndef __E15_c_object_H
#define __E15_c_object_H

#include <stdint.h>

#ifdef E15_c_object_export
        #ifndef E15_c_object_API
                #ifdef WIN32
                        #define E15_c_object_API __declspec(dllexport)
                #else
                        #define E15_c_object_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_c_object_API
                #ifdef WIN32
                        #define E15_c_object_API __declspec(dllimport)
                #else
                        #define E15_c_object_API
                #endif
        #endif
#endif

#define pack_align_size 8

#ifdef __cplusplus
extern "C" {
#endif


#pragma pack(1)
typedef struct E15_id
{
	union
	{
		struct
		{
			unsigned int h;//对象的id(高位)
			unsigned int l;//对象的id(低位)
		};
		long long id;
		void * ptr;
	};
}E15_id;

#pragma pack()

E15_c_object_API E15_id * E15_id_Create();
E15_c_object_API void  E15_id_Delete(E15_id * );


E15_c_object_API void E15_id_Reset(E15_id * id);
E15_c_object_API int E15_id_Equal(E15_id * ida,E15_id * idb);

typedef struct E15_object_itf
{
	void * (*Create)(const void * params); //创建一个新对象
	void   (*Delete)(void * obj_itf); //删除一个对象
	void   (*Reset)(void * obj_itf);	//对象复位
	void   (*Copy)(void * obj_itf_dest ,const void * obj_itf_src); //复制对象obj_itf_src到obj_itf_dest

	int    (*Equal)(const void *obj_itf_a ,const void *obj_itf_b); //判断对象是否相同
	void * (*Dup)(const void * obj_itf_src); //克隆一个对象
	void * (*Owner)(const void * obj_itf);//获取对象的所有者
	E15_id*(*Id)(const void * obj_itf);		//获取对象的ID
}E15_object_itf;

#define E15_object_oitf(class_name) \
E15_c_object_API extern const E15_object_itf * class_name##_oitf;\
E15_c_object_API extern const struct class_name##_ * class_name##_api;\

#define E15_object_oitf_only(class_name) \
E15_c_object_API extern const E15_object_itf * class_name##_oitf;\

E15_c_object_API extern const E15_object_itf * E15_object_oitf;

//虚拟对象的拥有者和在拥有者内部的资源编号，最大支持(int32)个对象编号
typedef struct E15_object_info
{
	E15_id  id;	//对象编号
	void * owner; 	//对象的拥有者
}E15_object_info;

E15_c_object_API E15_object_info * E15_object_info_Create();
E15_c_object_API void E15_object_info_Delete(E15_object_info *);

//任何可以通过虚拟函数操作的对象，都必须包含一个E15_virtual_object对象
typedef struct E15_object
{
	E15_object_info 	* info; //该值默认可以为0，表示没有相关信息提供
	const E15_object_itf * oitf; //对象基本接口地址
	const void *		itf;//对象接口
	void *              real_obj;
	long long			magic_data;
}E15_object;

#define E15_object_init(e15_obj,class_oitf,class_itf,infoptr) \
do\
{\
	e15_obj->info = infoptr ;\
	e15_obj->oitf = class_oitf;\
	e15_obj->itf = (const void *)(class_itf);\
}while(0)

E15_c_object_API E15_object *  E15_object_itf2object(const void * itf);

E15_c_object_API int  E15_object_Equal(const void * obj_itf_a,const void * obj_itf_b );
E15_c_object_API void * E15_object_Dup(const void * obj_itf); //克隆一个对象
E15_c_object_API void * E15_object_Owner(const void * obj_itf);
E15_c_object_API E15_id * E15_object_Id(const void * obj_itf);

E15_c_object_API void E15_object_SetOwner(void * obj_itf,void * owner);
E15_c_object_API void E15_object_SetId(void * obj_itf,const E15_id * id);


//创建对象，只用默认参数
#define E15_object_Create(class_name)  (class_name*)class_name##_oitf->Create(0)
#define E15_object_CreateP(class_name,p)  (class_name*)class_name##_oitf->Create(p)

#define E15_object_Delete(p) \
do\
{\
	if( !p) \
		break;\
	E15_object *  eobj =  ((E15_object *)((uintptr_t)(p) - (uintptr_t )(void *)(&(( E15_object *)0)->itf)));\
	eobj->oitf->Delete(p);\
	p = 0;\
}while(0)

//复位对象
#define E15_object_Reset(p) \
do\
{\
	if( !(p) )\
		break;\
	((E15_object *)((uintptr_t)(p) - (uintptr_t )(void *)(&(( E15_object *)0)->itf)))->oitf->Reset(p);\
}while(0)

//复制对象s--->p
#define E15_object_Copy(p,s) \
do\
{\
	if( !(p) || !(s) )\
		break;\
	((E15_object *)((uintptr_t)(p) - (uintptr_t )(void *)(&(( E15_object *)0)->itf)))->oitf->Copy(p,s);\
}while(0)

//以下宏目前只能再gcc下使用

#define E15_object_Invoke(obj,interface,...) (*(obj))->interface(obj,##__VA_ARGS__)

#define E15_object_SafeInvoke(obj,interface,...) \
do\
{\
	if( !obj )\
		break;\
	(*(obj))->interface(obj,##__VA_ARGS__);\
}while(0)

#define E15_object_SafeInvoke2(ret,obj,interface,...) \
do\
{\
	if( !obj )\
		break;\
	ret = (*(obj))->interface(obj,##__VA_ARGS__);\
}while(0)

#ifdef __cplusplus
 }
#endif


#endif
