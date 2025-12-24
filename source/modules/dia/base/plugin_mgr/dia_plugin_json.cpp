#include <string.h>

#include "dia_base.h"
#include "E15_finder.h"
#include "E15_file.h"
#include "E15_stream.h"
#include "E15_string_array.h"
#include "E15_ini.h"
#include "E15_system.h"

#include "dia_plugin_json.h"

#include "plugin_item.h"
#include "dia_pri.h"


Dia_PluginJson::Dia_PluginJson()
{
	m_plugin = new E15_Queue(0,0);
	m_delay = 0;
}

Dia_PluginJson::~Dia_PluginJson()
{
	delete m_plugin;
	delete m_delay;
}


void Dia_PluginJson::InitPlugins(DiaTypeMap * dia,E15_Value * dia_info)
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

	InitPlugins(dia_info,dia,0);
	InitPlugins(dia_info,dia,1);

	DelayLoadInfo * delay =  (DelayLoadInfo *)m_delay->Head(0);
	while( delay )
	{
		InitPlugin(dia,delay->t , delay->plugin_type, 1 );
		delete delay;
		delay =  (DelayLoadInfo *)m_delay->Head(0);
	}
	delete 	m_delay ;
	m_delay = 0;


}

void Dia_PluginJson::InitPlugins(E15_Value * info,DiaTypeMap * dia,int plugin_type)
{
	E15_Value * vt = info->ValueS(_g_s_plugin_type_name[plugin_type]);
	if( !vt )
		return ;

	int cnt = vt->Count();

	E15_Key * k = 0;
	for( int i=0; i< cnt ; i++)
	{
		E15_Value *ht = vt->At(i, &k);
		InitPlugin(dia,ht,plugin_type);
	}

}
//////////////////////////////////

int Dia_PluginJson::InitOutConfigParams(DiaTypeMap * dia,E15_Value * params,int out_index,DiaType * output,DiaType * in_dt,const char * cls_name)
{
	int c = params->Count();
	if( c == 0 )
		return 0;
	int i;
	const char * data_class;
	const char * data_name;
	long data_param;

	const char * tag_class;
	const char * tag_name;
	long tag_param;
	E15_Value * p;

	DiaType * input_dt;
	DiaType * input_tt;
	E15_Key * key;
	unsigned long len;
	for( i=0; i< c; i++)
	{
		input_dt = 0;
		input_tt = 0;
		p = params->At(i, &key);
		if( !p )
			continue;
		data_class = p->BytesS("data_class", &len);
		if( !data_class )
			data_class = in_dt->class_name;
		data_name = p->BytesS("data_name", &len);
		if( !data_name )
			data_name = in_dt->name;
		data_param = in_dt->param;
		if( p->ValueS("data_type") )
			data_param = p->BaseS("data_type");

		tag_class = p->BytesS("tag_class",0 );

		tag_name = p->BytesS("tag_name", &len);
		if( !tag_name )
			tag_name = tag_class ;
		tag_param = p->BaseS("tag_type");

		input_dt = dia->Peek(data_class,data_name,data_param,0);
		if( !input_dt )
			continue;

		if( tag_class && tag_name  )
		{

			input_tt = dia->Insert(tag_class,tag_name,tag_param,input_dt->type_index);
			if( !input_tt )
				continue;
		}

		if( !input_tt )
		{
			dia->SetDriver(output, input_dt);
		}
		else
		{
			dia->SetDriver(output, input_tt);
		}

	}

	return 1;
}

void Dia_PluginJson::InitPlugin(DiaTypeMap * dia,E15_Value * t, int plugin_type,int final )
{
	unsigned long len;
	const char * input_class =  t->BytesS("input.class", &len);
	if( !input_class )
		return ; //没有指定输入，不用处理
	const char * cls_name = t->BytesS("class", &len);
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


	ti = m_map.PeekItem(0,input_class);
	if( !ti )
	{
		if( final )
		{
			E15_Debug::PrintfNT(0,"未找到输入源 %s\n",input_class);
			return ;
		}
		//可能还未加载，本任务缓存
		DelayLoadInfo * delay = new DelayLoadInfo;
		delay->cls_name = cls_name;
		delay->dep_cls = input_class;
		delay->t = t;
		delay->plugin_type = plugin_type;
		m_delay->PutTail( delay );
		return ;
	}

	PluginInfo * input = (PluginInfo *)ti->user_obj;
	if( input->m_output->Count() == 0 )
		return ; //该插件没有有效输出

	E15_Value * output = t->ValueS("output");
	if( !output )
		return ;
	//处理输出数据
	int c = output->Count();
	if( c == 0 )
		return ; //没有配置有效输出

	//处理输出
	int i;
	long type = 0;
	const char * name;

	DiaOutputRef * input_info = 0;
	DiaType * input_dt = 0;
	DiaType * dt = 0 ;

	E15_Key * key;
	E15_Value * item;
	E15_Value * params;
	int value_cnt = 1;
	for( i=0; i<c ;i++)
	{
		type = i;
		item = output->At(i,&key);
		if( !item )
			continue;
		const char * plugin_ini = item->BytesS("ini", &len);
		name = item->BytesS("name", &len);
		if( !name )
			name = cls_name;
		type = item->BaseS("type");
		value_cnt = item->BaseS("val_cnt");
		if( value_cnt > DiaTagBase_ValueMax )
			value_cnt = DiaTagBase_ValueMax;
			//input class的所有输出
		input_info = (DiaOutputRef *)input->m_output->Head(0);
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

				params = item->ValueS("p");
				if( params )
					InitOutConfigParams(dia,params,i,dt,input_dt,cls_name);
				//input本身驱动
				dia->SetDriver(dt, input_dt);
			}while(0);

			input_info = (DiaOutputRef *)input_info->Next();
		}
	}

	//检查是否有依赖的对象
	DelayLoadInfo * delay =  FindDelayPlugin(cls_name);
	if( !delay )
		return ;

	delay->Remove();
	InitPlugin(dia,delay->t, delay->plugin_type, 0 );
	delete delay;
}


PluginInfo * Dia_PluginJson::FindPlugin(const char * cls_name)
{
	E15_TreeItem * ti = m_map.PeekItem(0,cls_name);
	if( !ti )
		return 0;
	return (PluginInfo*)ti->user_obj;
}


DelayLoadInfo * Dia_PluginJson::FindDelayPlugin(const char * dep_name)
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



