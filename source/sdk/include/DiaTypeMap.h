#ifndef __DiaTypeMap_H
#define __DiaTypeMap_H

#include "E15_string.h"
#include "E15_value.h"

#include "stock_data.h"
#include "dia_base.h"

class E15_dia_base_API DiaTypeMap
{
public:
	DiaTypeMap();
	~DiaTypeMap();

	DiaType * InsertAt(const char * cls,const char * name,long param,unsigned int index,unsigned int parent_index = DiaType_Invalid);
	DiaType * Insert(const char * cls,const char * name,long param,unsigned int parent_index = DiaType_Invalid);

	DiaType * Map(DiaType * dia,unsigned int parent_index = DiaType_Invalid);
	void Map(DiaTypeMap * target);

	DiaType * Peek(unsigned int index,unsigned int parent_index = DiaType_Invalid);
	DiaType * Peek(const char * cls,const char * name,long param,unsigned int parent_index = DiaType_Invalid);

	int CountAll(); //所有类型的总数量
	int Count(unsigned int parent_index = DiaType_Invalid ); //默认获取主数据类型的数量，否则获取指定类型的tag数量
	void Clear();
	void Each(int (*f)(DiaType * obj,DiaType * parent,void * param), void * param);
	void Each(unsigned int parent , int (*f)(DiaType * obj,DiaType * parent,void * param), void * param);
	void EachData(int (*f)(DiaType * obj,DiaType * parent,void * param) ,void * param,const char * cls_name = 0);

	void EachTag(int (*f)(DiaType * obj,DiaType * parent,void * param),void * obj,const char * data_cls = 0);
	void EachTag(int (*f)(DiaType * obj,DiaType * parent,void * param),const char * cls,const char * name,long param,void * obj,const char * data_cls = 0);

	void Dump(E15_String * s);
	void Import(const char * data,long len);

	void Dump(E15_Value * vt);
	void Import(E15_Value * vt);

	void SetDriver(DiaType * output,DiaType * driver);
	void Clone(DiaTypeMap * src,int map_flag = 0);
	void CopyTags(DiaType * target); //从同一个class的数据下copy所有tag

	void ToJson(E15_String * json);
	void FromJson(const char * json,long len);

	void Print();

	const 	DiaType * sys_tick;
private:

	class DiaTypeMapPrivateData;
	DiaTypeMapPrivateData * m_pri;
};

E15_dia_base_API BarTypeIndex dia_get_bar_type(const char * class_name,const char * name);
E15_dia_base_API void DiaTypeMap_API_Init(DiaTypeMap * dia,E15_Value * json);

#endif
