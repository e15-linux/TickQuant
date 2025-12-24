#ifndef __E15_c_pool_H
#define __E15_c_pool_H

#include "E15_c_object.h"

#ifdef __cplusplus
extern "C" {
#endif

//E15_pool_CreateParams * p
E15_object_oitf(E15_pool);

typedef struct E15_pool_ *   E15_pool;

typedef struct E15_pool_CreateParams
{
	unsigned int max_res; //资源池最大容量 <= 0x1000000
	void * (*Create)(const void * params); //创建一个新对象
	void (*Delete)(void * itf); //删除一个对象
	void (*Reset)(void * itf);	//对象复位
	unsigned long   mask;				//随机掩码，避免冲突的一种方式
}E15_pool_CreateParams;

typedef struct E15_pool_
{
	void * (*Alloc)(E15_pool * obj,void * params,E15_id * rid); //随机分配
	void * (*AllocAt)(E15_pool * obj,unsigned int index_z_order,void * params,E15_id * rid); //从指定位置分配一个资源
	void * (*AllocBy)(E15_pool * obj,void * params,const E15_id * id); //按照id来分配,必须是指定了相同mask的数据，用来作镜像数据

	void * (*Peek)(E15_pool * obj,const E15_id * rid); //精确查找

	//指定位置的方式，index 范围 [0,max_res)
	void * (*PeekAt)(E15_pool * obj,unsigned int index_z_order); //查看指定位置的对象
	unsigned int (*ToIndex)(E15_pool * obj,const E15_id * rid); //获得id对应的资源位置编号

	unsigned int (*Counts)(E15_pool * obj); //当前占用资源数量
	int (*Recycle)(E15_pool * obj,const E15_id * rid);

	void (*RecycleAll)(E15_pool * obj);//把已经分配的资源全部回收

	//当pf返回非 0 ，表示终止当前循环,对已经分配资源进行一次遍历
	void (*each)(E15_pool * obj,int (*handler)(void * obj,void * param),void * param);
}E15_pool_;

#ifdef __cplusplus
 };
#endif

#endif
