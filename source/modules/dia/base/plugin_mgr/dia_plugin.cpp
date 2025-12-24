#include <string.h>

#include "E15_string.h"
#include "E15_ini.h"
#include "E15_system.h"
#include "dia_plugin.h"

const char * _g_s_plugin_type_name[] =
{
	"data",
	"tag"
};

PluginInfo::PluginInfo()
{
	m_output = new E15_Queue(0,0);
}

PluginInfo::~PluginInfo()
{
	delete m_output;
}

DiaOutputRef::DiaOutputRef()
{
	dia = 0;
	plugin = 0;
	ini = 0;
}

DiaOutputRef::~DiaOutputRef()
{
	delete ini;
}
