#include <string.h>

#include "dia_base.h"
#include "E15_finder.h"
#include "E15_file.h"
#include "E15_stream.h"
#include "E15_string.h"
#include "E15_ini.h"
#include "E15_system.h"

#include "dia_plugin_conf.h"

#include "plugin_item.h"
#include "dia_pri.h"



Dia_PluginConf::Dia_PluginConf()
{
	m_plugin = new E15_Queue(0,0);
	m_delay = 0;
}

Dia_PluginConf::~Dia_PluginConf()
{
	delete m_plugin;
	delete m_delay;

}


void Dia_PluginConf::InitPlugins(DiaTypeMap * dia,const char * path,E15_Value * json)
{
	//第一个是内部原始数据处理器
	PluginInfo * raw = &m_raw;
	raw->m_class = "sys::def";

	DiaOutputRef * output = new DiaOutputRef;
	output->dt = (DiaType*)dia->sys_tick;
	output->plugin = raw;

	raw->m_output->PutTail(output);

	E15_TreeItem * ti = m_map.GetItem(0,"sys::def"); //0对应的插件
	ti->user_obj = raw;

	m_delay = new E15_Queue(0,0);

	E15_Value * data = 0;
	E15_Value * tag = 0;

	if( json )
	{
		data = json->InsertS("data");
		tag = json->InsertS("tag");
	}

	InitPlugins(data,path,dia,0);
	InitPlugins(tag,path,dia,1);

	DelayLoadInfo * delay =  (DelayLoadInfo *)m_delay->Head(0);
	while( delay )
	{
		E15_Ini ini2;
		const char * ini_f_name = delay->ini_fname.c_str();
		ini2.Read( ini_f_name );
		InitPlugin(delay->json,dia,&ini2 , delay->plugin_type, 1);

		delete delay;
		delay =  (DelayLoadInfo *)m_delay->Head(0);
	}

	delete 	m_delay ;
	m_delay = 0;


}

void Dia_PluginConf::InitPlugins(E15_Value * json,const char * path,DiaTypeMap * dia,int plugin_type)
{
	E15_Finder flist;
	E15_File * plugin_ini;

	E15_Ini ini;
	E15_String filter;
	filter.Sprintf("%s/%s/*.ini",path,_g_s_plugin_type_name[plugin_type]);

	flist.Find( filter.c_str() );
	flist.SortName();

	plugin_ini = flist.First();
	while(plugin_ini)
    {
		if( !plugin_ini->IsDir() )
		{
			const char * ini_f_name = plugin_ini->FullName();
			ini.Read( ini_f_name );
			InitPlugin(json,dia,&ini,plugin_type);
		}

		plugin_ini = flist.Next();
	}

}
//////////////////////////////////

int Dia_PluginConf::InitOutConfigParams(E15_Value * json,DiaTypeMap * dia,E15_Ini * ini,int out_index,DiaType * output,DiaType * in_dt,const char * cls_name)
{
	if( !ini->SetSection("handler.output.item[%d].params",out_index) )
		return 0 ;

	int c = ini->GetChildSectionCount("p");
	if( c == 0 )
		return 0;


	E15_Value * p = 0;
	if( json )
		p = json->InsertS("p");

	int i;
	const char * data_class;
	const char * data_name;
	long data_param;

	const char * tag_class;
	const char * tag_name;
	long tag_param;


	DiaType * input_dt;
	DiaType * input_tt;

	int p_cnt = 0;
	for( i=0; i< c; i++)
	{
		input_dt = 0;
		input_tt = 0;
		ini->ToChildSection("p",i);

		data_class = ini->ReadString("data_class",in_dt->class_name);
		data_name = ini->ReadString("data_name",in_dt->name);
		data_param = in_dt->param;
		ini->Read("data_type",data_param);

		tag_class = ini->ReadString("tag_class",0 );
		tag_name = ini->ReadString("tag_name",tag_class );
		tag_param = 0;
		ini->Read("tag_type",tag_param);

		input_dt = dia->Peek(data_class,data_name,data_param,0);
		if( !input_dt )
			continue;

		if( tag_class && tag_name  )
		{

			input_tt = dia->Insert(tag_class,tag_name,tag_param,input_dt->type_index);
			if( !input_tt )
				continue;
		}

		if( json )
		{
			p_cnt++;
			E15_Value * pi = p->InsertAt(p_cnt);
			if( data_class != in_dt->class_name )
			{
				pi->SetSS("data_class", data_class);
				pi->SetSS("data_name", data_name);
				pi->SetSI("data_type", data_param);
			}
			pi->SetSS("tag_class", tag_class);
			pi->SetSS("tag_name", tag_name);
			pi->SetSI("tag_type", tag_param);
		}

		if( !input_tt )
		{
			dia->SetDriver(output, input_dt);
		}
		else
		{
			dia->SetDriver(output, input_tt);
		}

		ini->ToParentSection();
	}

	return 1;
}


void Dia_PluginConf::InitPlugin(E15_Value * json,DiaTypeMap * dia,E15_Ini * ini, int plugin_type,int final)
{
	if( !ini->SetSection("handler") )
		return ;

	const char * cls_name = ini->ReadString("class", plugin_type == 0 ? "sys::def" : 0);
	if( !cls_name )
		return ;

	PluginInfo * pi = 0;
	E15_TreeItem * ti = m_map.GetItem(0,cls_name);
	if( !ti->user_obj )
	{
		pi = new PluginInfo;
		ti->user_obj = pi;
		m_plugin->PutTail(pi);
		pi->m_class = ti->Path();
	}
	else
		pi = (PluginInfo *)ti->user_obj;

	ini->SetSection("handler.input");
	const char * input_class = ini->ReadString("class",0);
	if( !input_class )
		return ; //没有指定输入，不用处理

	ti = m_map.PeekItem(0,input_class);
	if( !ti )
	{
		if( final )
		{
			E15_Debug::PrintfNT(0,"文件加载失败 %s：未找到输入源 %s\n",ini->FileName(),input_class);
			return ;
		}
		//可能还未加载，本任务缓存
		DelayLoadInfo * delay = new DelayLoadInfo;
		delay->cls_name = cls_name;
		delay->dep_cls = input_class;
		delay->ini_fname = ini->FileName();
		delay->plugin_type = plugin_type;
		delay->json = json;
		m_delay->PutTail( delay );
		return ;
	}

	PluginInfo * input = (PluginInfo *)ti->user_obj;
	if( input->m_output->Count() == 0 )
		return ; //该插件没有有效输出

	//处理输出数据
	if( !ini->SetSection("handler.output") )
		return ;

	int c = ini->GetChildSectionCount("item");
	if( c == 0 )
		return ; //没有配置有效输出


	//对应的json;
	//json->in
	int json_cnt = json->Count();
	E15_Value * json_cls = json->InsertAt(json_cnt);
	json_cls->Init(E15_Value::Value_Table);

	json_cls->SetSS("class", cls_name);
	json_cls->SetSS("input.class", input_class);

	E15_Value * json_out = json_cls->InsertS("output");

	E15_Value * json_item;

	//处理输出
	int i;
	long type = 0;
	const char * name;

	DiaOutputRef * input_info = 0;
	DiaType * input_dt = 0;
	DiaType * dt = 0 ;
	int value_cnt;
	for( i=0; i<c ;i++)
	{
		json_item = json_out->InsertAt(i);

		type = i;
		value_cnt = 1;
		ini->SetSection("handler.output.item[%d]",i);
		const char * plugin_ini = ini->ReadString("ini",0);

		if( plugin_ini )
			json_item->SetSS("ini", plugin_ini);

		if( ini->SetSection("handler.output.item[%d].out",i) )
		{
			name = ini->ReadString("name",cls_name );
			json_item->SetSS("name", name);
			if( !ini->Read("type",type) )
				type++;
			json_item->SetSI("type", type);

			ini->Read("val_cnt",value_cnt);
			if( value_cnt > DiaTagBase_ValueMax )
				value_cnt = DiaTagBase_ValueMax;

			if( value_cnt > 1 )
				json_item->SetSI("val_cnt", value_cnt);
			//input class的所有输出
			input_info = (DiaOutputRef *)input->m_output->Head(0);
			int json_flag = 1;
			while( input_info )
			{
				input_dt = input_info->dt;
				if( plugin_type )
					dt = dia->Insert(cls_name,name,type,input_info->dia->type_index);
				else
					dt = dia->Insert(cls_name,name,type,DiaType_Invalid);
				do
				{
					if( !dt )
						break;

					dt->value_cnt = value_cnt;
					DiaOutputRef * oref  = new DiaOutputRef;
					oref->dia = dt;
					oref->plugin = pi;
					pi->m_output->PutTail(oref);
					if( plugin_ini )
					{
						oref->ini = new E15_Ini;
						oref->ini->Read(plugin_ini);
					}
					if( json_flag )
					{
						if( InitOutConfigParams(json_item,dia,ini,i,dt,input_dt,cls_name) )
							break;//特定的参数来驱动
					}
					else
					{
						if( InitOutConfigParams(0,dia,ini,i,dt,input_dt,cls_name) )
							break;//特定的参数来驱动
					}
					//input本身驱动
					dia->SetDriver(dt, input_dt);
				}while(0);

				json_flag = 0;
				input_info = (DiaOutputRef *)input_info->Next();
			}
		}
	}

	//检查是否有依赖的对象
	DelayLoadInfo * delay =  FindDelayPlugin(cls_name);
	if( !delay )
		return ;

	delay->Remove();

	E15_Ini ini2;
	const char * ini_f_name = delay->ini_fname.c_str();
	ini2.Read( ini_f_name );
	InitPlugin(delay->json,dia,&ini2 , delay->plugin_type, 0 );

	delete delay;
}


PluginInfo * Dia_PluginConf::FindPlugin(const char * cls_name)
{
	E15_TreeItem * ti = m_map.PeekItem(0,cls_name);
	if( !ti )
		return 0;
	return (PluginInfo*)ti->user_obj;
}


DelayLoadInfo * Dia_PluginConf::FindDelayPlugin(const char * dep_name)
{
	DelayLoadInfo * info = (DelayLoadInfo*)m_delay->Head(0);
	while( info )
	{
		if( info->dep_cls.Equal(dep_name ) )
			return info;

		info = (DelayLoadInfo*)info->Next();
	}

	return info;
}



