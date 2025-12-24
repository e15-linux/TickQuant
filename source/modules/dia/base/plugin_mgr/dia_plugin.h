#ifndef __Dia_Plugin_H
#define __Dia_Plugin_H

#include "E15_queue.h"
#include "E15_ini.h"
#include "DiaTypeMap.h"

class PluginInfo : public E15_QueueItem
{
public:
	PluginInfo();
	virtual ~PluginInfo();

public: //插件文件和函数
	const char * m_class;
	E15_Queue *  m_output; //数据输出
};

class DiaOutputRef : public E15_QueueItem
{
public:
	union
	{
		DiaType * dia;
		DiaType * dt;
	};
	PluginInfo * plugin;
	E15_Ini * ini;

public:
	DiaOutputRef();
	virtual ~DiaOutputRef();
};

class DelayLoadInfo : public E15_QueueItem
{
public:
	E15_String ini_fname;
	E15_String cls_name;
	E15_String dep_cls;
	int plugin_type;

	E15_Value * json;
	E15_Value * t;
};

extern const char * _g_s_plugin_type_name[];

#endif
