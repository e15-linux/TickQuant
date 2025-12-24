#ifndef __Ins_Group_H
#define __Ins_Group_H

#include "E15_queue.h"

#include "depth_header.h"
#include "draw_obj.h"

class DepthDrawGroup : public E15_QueueItem
{
public:
	const char * name;
	int group_index;

	int m_index_width;
	int m_index_width2;

	int selected_index;//选中的序号//相对于rows_first的位置
	int first_index;
	long offset;//起始位置,左右移动
	int ins_update;
	int cols_offset;

	E15_Queue * ins_list;
	E15_DepthDrawItem * rows_first;
	DiaDepth_HeaderItem * sort_cols;
	int sort_type;
	int m_rows_max;

	E15_Tree tree;
public:
	DepthDrawGroup();
	virtual ~DepthDrawGroup();

	E15_DepthDrawItem * PreRow(E15_DepthDrawItem * cur);//前移一个当前行
	E15_DepthDrawItem * NextRow(E15_DepthDrawItem * cur);//前移一个当前行

	int AddIns(E15_InstrumentCache * cache,const char * ins_id);
	int RemoveIns(E15_InstrumentCache * cache,const char * ins);

	int AddProduct(E15_InstrumentCache * cache,const char * product);
	int AddAllProduct(E15_InstrumentCache * cache);
	int AddExchangeProduct(E15_InstrumentCache * cache,const char * exchange);
	int AddArbitrage(E15_InstrumentCache * cache);
	int RemoveProduct(E15_InstrumentCache * cache,const char * id_id);
	int RemoveAll(E15_InstrumentCache * cache);
	int doAddProduct(E15_InstrumentCache * cache,E15_QIF_Product * product);

	void Sort(DiaDepth_HeaderItem *);

	void OnDominantChange(E15_QIF_Product * p);
private:
	int AddSubIns(E15_InstrumentCache * cache,E15_DepthDrawItem * ddi);
	int doAddIns(E15_InstrumentCache * cache,E15_QIF_Instrument * ins,E15_DepthDrawItem * ddi );

};


#endif
