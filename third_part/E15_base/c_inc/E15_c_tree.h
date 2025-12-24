#ifndef __E15_c_tree_H
#define __E15_c_tree_H

#include "E15_c_object.h"

#ifdef __cplusplus
extern "C" {
#endif

E15_object_oitf(E15_tree_item);
E15_object_oitf(E15_tree);

typedef struct E15_tree_item_ * E15_tree_item;

/**************************************
  队列元素的接口
**************************************/

typedef struct E15_tree_code_info
{
	const unsigned char * code;
	int code_len;
}E15_tree_code_info;

typedef struct E15_tree_item_
{
	//队列元素绑定一个数据对象，并返回原来绑定的对象（如果原来没有绑定则为NULL）,del 为删除该对象的方法
	void * (*Attach)( E15_tree_item * ,void * obj ,void (* del)(void *) );
	//返回元素绑定的数据对象
	void * (*GetAttach)(E15_tree_item * );
	const char * (*Path)(E15_tree_item * );
	const char * (*Path2)(E15_tree_item *,long * len ); //支持二进制
}E15_tree_item_;

typedef struct E15_tree_ *   E15_tree;

typedef struct E15_tree_
{
	E15_tree_item * (*GetItem)(E15_tree * itf,unsigned int type, const char * code);
	E15_tree_item * (*PeekItem)(E15_tree * itf,unsigned int type, const char * code);

	long (*CountAll)(E15_tree * itf);
	long (*CountType)(E15_tree * itf,int type );
	void (*RemoveAll)(E15_tree * itf);
	void (*RemoveType)(E15_tree * itf,int type);
	void (*Remove)(E15_tree * itf,int type, const char * code);

	long (*EachAll)(E15_tree * itf,int (*f)(E15_tree_item * obj,void * param), void * param);
	long (*EachType)(E15_tree * itf,unsigned int type,int (*f)(E15_tree_item * obj,void * param), void * param);
	long (*TypeCount)(E15_tree * itf); //获取类型的数量
	long (*EachAll2)(E15_tree * itf,int (*f)(E15_tree_item * obj,void * param,int isLast), void * param);
	long (*EachType2)(E15_tree * itf,unsigned int type,int (*f)(E15_tree_item * obj,void * param,int isLast), void * param);

	E15_tree_item * (*GetItem2)(E15_tree * itf,unsigned int type, const char * code,int len);	//支持二进制数据
	E15_tree_item * (*PeekItem2)(E15_tree * itf,unsigned int type, const char * code,int len);
	void (*Remove2)(E15_tree * itf,int type, const char * code,int len);
	void *(*RemoveNode)(E15_tree * itf,int type, const char * code,int len); //不调用删除
	void (*CaseFlag)(E15_tree * obj,int cf); //不区分大小写

	//应用场景暂时不需要二进制
	E15_tree_item * (*GetItemArrayKey)(E15_tree * itf,unsigned int type, E15_tree_code_info code[],int code_cnt);	//支持二进制数据
	E15_tree_item * (*PeekItemArrayKey)(E15_tree * itf,unsigned int type, E15_tree_code_info code[],int code_cnt);
	void (*RemoveArrayKey)(E15_tree * itf,int type, E15_tree_code_info code[],int code_cnt);
	void *(*RemoveNodeArrayKey)(E15_tree * itf,int type, E15_tree_code_info code[],int code_cnt); //不调用删除

}E15_tree_;

#ifdef __cplusplus
 }
#endif

#endif
