#include <stdlib.h>

#include "E15_system.h"
#include "E15_tree.h"

#include "dia_base.h"
#include "dia_pri.h"
#include "plugin_item.h"
#include "plugin_mgr.h"


DiaPluginMgr::DiaPluginMgr()
{
}

DiaPluginMgr::~DiaPluginMgr()
{
}


E15_TreeItem * Create_DiaPluginSo()
{
	return new DiaPluginSo;
}

const char * handler_type[] =
{
		"data",
		"tag"
};

const char * handler_name[] =
{
		"CreateDataHandler",
		"CreateTagHandler"
};

#ifdef DEBUG
const char * plugin_dir_type = "debug";
#else
const char * plugin_dir_type = "release";
#endif

void DiaPluginMgr::LoadPlugins(const char * path,const char * ini_type,E15_Value * json )
{
	int i;
	E15_Ini ini;
	E15_String ini_file ;
	const char * module_path = getenv("E15_Stock_Modules_Path");
	if( !module_path )	
		module_path = "../modules/";

	if( !ini_type )
		ini_type = "default";

	if( path )
	{
		ini_file.Sprintf("%s/conf/%s/plugin.ini",path,ini_type);
	}
	else
	{
		ini_file.Sprintf("%s/dia/conf/%s/plugin.ini",module_path,ini_type);
	}

	ini.Read(ini_file.c_str() );
	DiaPluginSo * so = 0;

	E15_Value * vt = 0;
	if( json )
	{
		vt = json->InsertS("plugin");
		vt->Init(E15_Value::Value_Table);
	}



	E15_Value * plugin = 0;
	for( i=0; i< 2; i ++)
	{
		if( vt )
			plugin = vt->InsertS(handler_type[i]);

		ini.SetSection(handler_type[i]);
		const char * clsname = ini.GetFirstKey();

		while(clsname)
		{
			so = (DiaPluginSo*)m_map.GetItem(i, clsname, Create_DiaPluginSo);
			do
			{
				if( so->clsname )
					break;
				so->clsname = so->Path();
				const char *filename = ini.ReadString(clsname, "");
				if( filename[0] == 0 )
					break;
				tempstr.Sprintf("%s/dia/so/%s/%s/%s",module_path,handler_type[i],plugin_dir_type,filename);
				so->LoadPlugin(tempstr.c_str(), "CreateDiaHandler",i);

				if( !plugin )
					break;

				plugin->SetSS(clsname, filename);
			}while(0);
			clsname = ini.GetNextKey();
		}
	}
}

DiaHandler * DiaPluginMgr::GetHandler(DiaType * dia)
{
	DiaPluginSo* so = 0;
	if( DiaType_Invalid == dia->parent_index )
	{
		//这是Data
		so = (DiaPluginSo*)m_map.PeekItem(0, dia->class_name);
		if( !so )
			return 0;
	}
	else
	{
		so = (DiaPluginSo*)m_map.PeekItem(1, dia->class_name);
		if( !so )
			return 0;
	}
//	E15_Debug::Printf(0, "DiaSo =%p,class=%s dia=%s:%s:%ld\n",so->pfHandler,so->clsname,dia->class_name,dia->name,dia->param);
	return so->CreateHandler();
}

void DiaPluginMgr::SetDrawType(DiaType * dia)
{
	DiaPluginSo* so = 0;
	if( DiaType_Invalid == dia->parent_index )
	{
		//这是Data
		so = (DiaPluginSo*)m_map.PeekItem(0, dia->class_name);
	}
	else
	{
		so = (DiaPluginSo*)m_map.PeekItem(1, dia->class_name);
	}
	if( !so )
		return ;
	if( !so->dia_info )
		return ;
	dia->draw_type = so->dia_info->draw_type;
	dia->draw_max = so->dia_info->value_max;
	dia->draw_min = so->dia_info->value_min;
	dia->rounded = so->dia_info->rounded;
	dia->value_cnt = so->dia_info->value_cnt;
	if( dia->value_cnt < 1 )
		dia->value_cnt = 1;
}

void DiaPluginMgr::LoadPlugins(E15_Value * json)
{
	E15_Value * plugin = json->ValueS("plugin");
	if( !plugin )
		return ;
	doLoadPlugins(plugin,0);
	doLoadPlugins(plugin,1);
}

struct load_plugin_params
{
	E15_Tree * map;
	int type;

};

int do_load_plugin(E15_Key *key,E15_Value *s,load_plugin_params * p)
{
	unsigned  long len = 0;
	const char * clsname = key->GetS();
	const char * filename = s->GetBytes(&len);
	if( !filename )
		return 0;
	if( filename[0] == 0 )
		return 0;

	E15_String tempstr;
	DiaPluginSo * so = 0;
	so = (DiaPluginSo*)p->map->GetItem(p->type, clsname, Create_DiaPluginSo);
	if( so->clsname )
		return 0;//已经存在
	so->clsname = so->Path();
	const char * module_path = getenv("E15_Stock_Modules_Path");
	if( !module_path )	
		module_path = "../modules";

	tempstr.Sprintf("%s/%s/%s/%s/%s",module_path,"dia/so/",handler_type[p->type],plugin_dir_type,filename);
	so->LoadPlugin(tempstr.c_str(), "CreateDiaHandler",0);

	return 0;
}

void DiaPluginMgr::doLoadPlugins(E15_Value * json,int type)
{
	E15_Value * plugin_v = json->ValueS(handler_type[type]);
	if( !plugin_v )
		return ;

	E15_Value * plugin = plugin_v;
	if( !plugin )
		return ;
	load_plugin_params p;
	p.map = &m_map;
	p.type = type;

	plugin->each( (int (*)(E15_Key *,E15_Value *,void *))do_load_plugin, &p);
}

