#include "E15_debug.h"

#include "plugin_item.h"
#include "E15_system.h"

static DiaTypeInfo l_def_tag = {DiaDrawType_Tag,0,0,-1};
static DiaTypeInfo l_def_data = {DiaDrawType_Data,0,0,-1};

DiaPluginSo::DiaPluginSo()
{
	so_handle = 0;
	clsname = 0;

	pfHandler = 0;
	dia_info = 0;
	m_list = new E15_Queue(0,0);
}

DiaPluginSo::~DiaPluginSo()
{
	delete m_list;
	if( so_handle )
		E15_SystemApi::UnloadDll(so_handle);
	so_handle = 0;
}

DiaHandler * DiaPluginSo::CreateHandler()
{
	if( !pfHandler )
		return 0;

	DiaHandler * ret = pfHandler();
	m_list->PutTail(ret);
	return ret;
}

void DiaPluginSo::LoadPlugin(const char * plugin_file,const char * fn,int data_or_tag)
{
	so_handle = E15_SystemApi::LoadDll( plugin_file );
	if( !so_handle )
	{
		E15_Debug::Printf(0,"为 %s 加载插件 %s 失败\n",Path(),plugin_file );
		return ;
	}

	const DiaTypeInfo * (*pfunc_GetDiaTypeInfo)();

	pfunc_GetDiaTypeInfo = (const DiaTypeInfo * (*)())E15_SystemApi::Function( so_handle ,"GetDiaTypeInfo");
	if( pfunc_GetDiaTypeInfo )
		dia_info = pfunc_GetDiaTypeInfo();
	else
	{
		if( data_or_tag == 0 )
			dia_info = &l_def_data;
		else
			dia_info = &l_def_tag;
	}

	pfHandler = (DiaHandler * (*)())E15_SystemApi::Function( so_handle ,fn);
	if( !pfHandler )
	{
		E15_Debug::Printf(0,"为 %s 加载插件 %s 失败\n",Path(),plugin_file );
		return ;
	}
	E15_Debug::Printf(0,"%s 加载插件 %s 成功\n",Path(),plugin_file );

}


