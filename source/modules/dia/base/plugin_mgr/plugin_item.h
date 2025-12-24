#ifndef __Dia_Plugin_Item_H
#define __Dia_Plugin_Item_H

#include "E15_tree.h"
#include "dia_base.h"

class DiaPluginSo : public E15_TreeItem
{
public:
	const char * clsname;
	DiaHandler * (*pfHandler)();
	const DiaTypeInfo *dia_info;
public:
	DiaPluginSo();
	virtual ~DiaPluginSo();


	void LoadPlugin(const char * plugin_file,const char * fn,int data_or_tag);
	DiaHandler * CreateHandler();

private:
	void * so_handle;
	E15_Queue * m_list;
};


#endif
