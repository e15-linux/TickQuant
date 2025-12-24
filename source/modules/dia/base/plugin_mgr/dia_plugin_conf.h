#ifndef __Dia_Plugin_Conf_H
#define __Dia_Plugin_Conf_H

#include "E15_debug.h"
#include "E15_tree.h"
#include "E15_queue.h"
#include "E15_value.h"
#include "E15_ini.h"

#include "E15_thread.h"
#include "DiaTypeMap.h"

#include "dia_plugin.h"

class DelayLoadInfo;

class Dia_PluginConf
{
public:
	Dia_PluginConf();
	virtual ~Dia_PluginConf();

public:
	//初始化插件
	void InitPlugins(DiaTypeMap * dia,const char * path,E15_Value * json);

private:
	void InitPlugins(E15_Value * json,const char * path,DiaTypeMap * dia,int i);
	void InitPlugin(E15_Value * json,DiaTypeMap * dia,E15_Ini * ini, int plugin_type,int final = 0);
	int InitOutConfigParams(E15_Value * json,DiaTypeMap * dia,E15_Ini * ini,int out_index,DiaType * output,DiaType * in_dt,const char * cls_name);

	PluginInfo * FindPlugin(const char * cls_name);
	DelayLoadInfo * FindDelayPlugin(const char * dep_name);
	E15_Queue * m_delay;

	PluginInfo m_raw;
	E15_Tree m_map;
	E15_Queue * m_plugin;
};


#endif
