#ifndef __Plugin_Mgr_H
#define __Plugin_Mgr_H

#include "E15_debug.h"
#include "E15_queue.h"
#include "E15_tree.h"
#include "E15_value.h"

#include "dia_base.h"

class DiaPluginSo;
class DiaPluginMgr
{
public:
	DiaPluginMgr();
    virtual ~DiaPluginMgr();

public:
	//加载插件class_name, filename,function
	void LoadPlugins(const char * path,const char * ini_type,E15_Value * json  = 0) ;
	void LoadPlugins(E15_Value * json);
	DiaHandler * GetHandler(DiaType * dia);
	void SetDrawType(DiaType * dia);

private:
	E15_Tree    m_map;
	E15_String tempstr;

	void doLoadPlugins(E15_Value * json,int type);
};


#endif
