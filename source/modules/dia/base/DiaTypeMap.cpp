#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "E15_tree.h"

#include "DiaTypeMap.h"


class DiaTypeDescription : public E15_TreeItem
{
public:
	DiaType m_dt;

	unsigned int m_cnt;
	unsigned int m_max;
	DiaTypeDescription ** m_sub;

	E15_String cls;
	E15_String name;		//数据名称,如秒，小时，分钟，天

	void InitSub()
	{
		if( m_cnt < m_max )
			return;
		m_max += 64;
		m_sub = (DiaTypeDescription **)realloc(m_sub , sizeof(DiaTypeDescription *)* m_max);

		unsigned int i;
		for( i=m_cnt;i< m_max;i++  )
			m_sub[i] = 0;
	}

	int Each(int (*f)(DiaType * obj,DiaType * ,void * param), void * param)
	{
		unsigned int i;
		for( i=0; i< m_cnt; i++ )
		{
			if( !m_sub[i])
				continue;

			if( f( &m_sub[i]->m_dt,&m_dt,param) )
				return 1;
		}
		return 0;
	}

public:
	DiaTypeDescription()
	{
		m_max = 0;
		m_cnt = 0;
		m_sub = 0;
		m_dt.class_name = 0;
		//m_dt.name = 0;
	}
	virtual ~DiaTypeDescription()
	{
		delete m_dt.children;
		delete m_dt.drivers;
		m_dt.children = 0;
		m_dt.drivers = 0;
		if( m_sub )
			free( m_sub );
	}
};


DiaTypeDescription * Create_DiaTypeDescription()
{
	return new DiaTypeDescription;
}


class DiaTypeMap::DiaTypeMapPrivateData
{
public:

	unsigned int seq;
	unsigned int m_cnt;
	unsigned int m_max;
	DiaTypeDescription ** m_list;
	E15_Tree  m_tree;
	DiaType sys_tick;

	DiaTypeDescription * Insert(const char * cls,const char * name,long param,unsigned int parent_index);
	DiaTypeDescription * InsertAt(const char * cls,const char * name,long param,unsigned int index,unsigned int parent_index);

	void ClearAt(unsigned int index,unsigned int parent_index);
	void SetAt(unsigned int index,unsigned int parent_index,DiaTypeDescription * des);

	DiaTypeDescription * Peek(const char * cls,const char * name,long param,unsigned int parent_index);

public:
	DiaTypeMapPrivateData()
	{
		seq = 0;
		m_cnt = 0;
		m_max = 64;
		m_list = (DiaTypeDescription **)malloc( sizeof(DiaTypeDescription *)*m_max);

		for( int i = 0; i< 64;i++)
			m_list[i] = 0;

		sys_tick.type_index = DiaType_Invalid;
		sys_tick.parent_index = DiaType_Invalid;
		sys_tick.class_name = "sys::def";
		sys_tick.name = "tick";
		sys_tick.param = 0;
		sys_tick.children = new E15_Queue(0,0);
	}
	~DiaTypeMapPrivateData()
	{
		delete sys_tick.children;
		free(m_list);
	}
};

DiaTypeDescription * DiaTypeMap::DiaTypeMapPrivateData::Peek(const char * cls,const char * name,long param,unsigned int parent_index)
{
	E15_String uuid;
	uuid.Sprintf("%lx@%x/",param,parent_index);
	uuid.Strcat(name);
	uuid.Addch('@');
	uuid.Strcat(cls);

	DiaTypeDescription * des = (DiaTypeDescription*)m_tree.PeekItem(0,uuid.c_str());
	return des;
}

void DiaTypeMap::DiaTypeMapPrivateData::SetAt(unsigned int index,unsigned int parent_index,DiaTypeDescription * des)
{
	if( index < 1 )
		return ;

	if( parent_index == DiaType_Invalid )
	{
		if( index  <= m_cnt )
		{
			m_list[index-1] = des;
			return ;
		}

		m_cnt = index;

		if( m_max <= m_cnt )
		{
			m_max = ((m_cnt >> 6 ) << 6) + 64;
			m_list = (DiaTypeDescription **)realloc( m_list, sizeof(DiaTypeDescription *)*m_max);
			unsigned int i;
			for( i=m_cnt;i< m_max;i++  )
				m_list[i] = 0;
		}

		m_list[index-1] = des;
		return;
	}

	DiaTypeDescription * parent = 0;

	do
	{
		if( parent_index <= m_cnt )
		{
			parent = m_list[parent_index-1];
			break;
		}

		m_cnt = parent_index ;
		if( m_max <= m_cnt )
		{
			unsigned int i;
			m_max = ((m_cnt >> 6 ) << 6) + 64;
			m_list = (DiaTypeDescription **)realloc( m_list, sizeof(DiaTypeDescription *)*m_max);
			for( i=m_cnt;i< m_max;i++  )
				m_list[i] = 0;
		}

		parent = m_list[parent_index-1];

	}while(0);

	if( !parent )
		return ;
	if( index <= parent->m_cnt  )
	{
		if( !parent->m_sub[index - 1] )
			parent->m_dt.tag_cnt++;
		parent->m_sub[index - 1] = des;
		return;
	}

	parent->m_cnt = index ;

	parent->InitSub();
	if( !parent->m_sub[index - 1] )
		parent->m_dt.tag_cnt++;
	parent->m_sub[index - 1] = des;

}

void DiaTypeMap::DiaTypeMapPrivateData::ClearAt(unsigned int index,unsigned int parent_index)
{
	if( index == 0 )
		return ;
	if( parent_index == DiaType_Invalid )
	{
		if( index > m_cnt )
			return ;
		m_list[index - 1] = 0;
		return;
	}while(0);

	if( parent_index > m_cnt )
		return;

	DiaTypeDescription * parent = m_list[parent_index-1];
	if( !parent )
		return ;
	if( parent->m_cnt < index )
		return;

	parent->m_dt.tag_cnt--;
	parent->m_sub[index-1] = 0;
}

BarTypeIndex dia_get_bar_type(const char * class_name,const char * name)
{
	if( strcmp(class_name,"tick") == 0 )
		return BarType_Tick;
	if( strcmp(class_name,"kline") == 0)
	{
		if( strcmp(name,"分钟") == 0)
			return BarType_MinK;
		if( strcmp(name,"小时") == 0)
			return BarType_HourK;
		if( strcmp(name,"日") == 0)
			return BarType_DayK;
		if( strcmp(name,"周") == 0)
			return BarType_WeekK;
		if( strcmp(name,"月") == 0)
			return BarType_MonthK;
		if( strcmp(name,"年") == 0)
			return BarType_YearK;

		return BarType_Unknown;
	}
	if( strcmp(class_name,"brickP") == 0)
		return BarType_BrickP;
	if( strcmp(class_name,"brickT") == 0)
		return BarType_BrickT;
	return BarType_Unknown;
}

DiaTypeDescription * DiaTypeMap::DiaTypeMapPrivateData::InsertAt(const char * cls,const char * name,long param,unsigned int index,unsigned int parent_index)
{
	E15_String uuid;
	uuid.Sprintf("%lx@%x/",param,parent_index);
	uuid.Strcat(name);
	uuid.Addch('@');
	uuid.Strcat(cls);

	DiaTypeDescription * des = (DiaTypeDescription*)m_tree.GetItem(0,uuid.c_str(),(Create_E15_TreeItem)Create_DiaTypeDescription);

/*	if( des->m_dt.parent_index == parent_index && des->m_dt.type_index == index )
		return des;*/
	unsigned int localIndex = des->m_dt.localIndex;
	if( des->m_dt.class_name )
	{
		ClearAt(des->m_dt.type_index,des->m_dt.parent_index);
	}
	else
	{
		localIndex = seq++;
	}

	des->cls.Strcpy(cls);
	des->name.Strcpy(name);
	des->m_dt.class_name = des->cls.c_str();
	des->m_dt.name = des->name.c_str();
	des->m_dt.param = param;
	des->m_dt.parent_index = parent_index;
	des->m_dt.type_index = index;
	des->m_dt.localIndex = localIndex;

	des->m_dt.bar_type = dia_get_bar_type(des->m_dt.class_name,des->m_dt.name);

	SetAt(index,parent_index,des);

	return des;
}

DiaTypeDescription * DiaTypeMap::DiaTypeMapPrivateData::Insert(const char * cls,const char * name,long param,unsigned int parent_index)
{
	DiaTypeDescription * parent = 0;
	do
	{
		if( parent_index == DiaType_Invalid )
			break;
		if( parent_index > m_cnt )
			return 0;

		parent = m_list[parent_index - 1];
		if( parent )
			break;
		return 0;
	}while(0);


	E15_String uuid;
	uuid.Sprintf("%lx@%x/",param,parent_index);
	uuid.Strcat(name);
	uuid.Addch('@');
	uuid.Strcat(cls);

	DiaTypeDescription * des = (DiaTypeDescription*)m_tree.GetItem(0,uuid.c_str(),(Create_E15_TreeItem)Create_DiaTypeDescription);

	if( des->m_dt.class_name )
		return des;


	des->cls.Strcpy(cls);
	des->name.Strcpy(name);
	des->m_dt.class_name = des->cls.c_str();
	des->m_dt.name = des->name.c_str();
	des->m_dt.param = param;
	des->m_dt.parent_index = parent_index;
	des->m_dt.localIndex = seq++;
	des->m_dt.bar_type = dia_get_bar_type(des->m_dt.class_name,des->m_dt.name);
	if( parent_index == DiaType_Invalid )
	{
		m_cnt++;
		if( m_cnt >= m_max )
		{
			m_max += 64;
			m_list = (DiaTypeDescription **)realloc( m_list, sizeof(DiaTypeDescription *)*m_max);

			unsigned int i;
			for( i=m_cnt;i< m_max;i++  )
				m_list[i] = 0;
		}
		m_list[m_cnt -1] = des;

		des->m_dt.type_index = m_cnt;


		return des;
	}

	parent->m_cnt++;
	parent->InitSub() ;

	des->m_dt.type_index = parent->m_cnt;
	parent->m_sub[des->m_dt.type_index - 1] = des;


	return des;
}

DiaTypeMap::DiaTypeMap()
{
	m_pri = new DiaTypeMapPrivateData;
	sys_tick = &m_pri->sys_tick;
}

DiaTypeMap::~DiaTypeMap()
{
	delete m_pri;
}

DiaType * DiaTypeMap::Peek(const char * cls,const char * name,long param,unsigned int parent_index)
{
	DiaTypeDescription * des = m_pri->Peek(cls,name,param,parent_index);
	if( !des )
		return 0;
	return &des->m_dt;
}

DiaType * DiaTypeMap::Insert(const char * cls,const char * name,long param,unsigned int parent_index)
{
	DiaTypeDescription * des = m_pri->Insert(cls,name,param,parent_index);
	if( !des )
		return 0;
	do
	{
		if( des->m_dt.drivers && des->m_dt.drivers->Count() > 0 )
			break;
		if( DiaType_Invalid == parent_index )
		{
			SetDriver(&des->m_dt,0);
			break;
		}
		DiaTypeDescription * parent = m_pri->m_list[parent_index-1];
		if( !parent )
			break;
		SetDriver(&des->m_dt,&parent->m_dt);
	}while(0);

	return &des->m_dt;
}

DiaType * DiaTypeMap::InsertAt(const char * cls,const char * name,long param,unsigned int index,unsigned int parent_index )
{
	DiaTypeDescription * des = m_pri->InsertAt(cls,name,param,index,parent_index);
	if( !des )
		return 0;
	do
	{
		if( des->m_dt.drivers && des->m_dt.drivers->Count() > 0 )
			break;
		if( DiaType_Invalid == parent_index )
		{
			SetDriver(&des->m_dt,0);
			break;
		}
		DiaTypeDescription * parent = m_pri->m_list[parent_index-1];
		if( !parent )
			break;
		SetDriver(&des->m_dt,&parent->m_dt);
	}while(0);
	return &des->m_dt;
}

DiaType * DiaTypeMap::Map(DiaType * dia,unsigned int parent_index )
{
	DiaTypeDescription * des = m_pri->Peek(dia->class_name,dia->name,dia->param,parent_index);
	if( !des )
		return 0;

	return &des->m_dt;

}

struct TypeMapParam
{
	unsigned int parent;
	DiaTypeMap * dt;
	DiaTypeMap * map;
};

int do_tt_alias(DiaType * tt,DiaType *,TypeMapParam * p)
{
	tt->alias = p->map->Map(tt,p->parent);
	return 0;
}

int do_dt_alias(DiaType * dt,DiaType *,TypeMapParam * p)
{
	dt->alias = p->map->Map(dt);
	if( !dt->alias )
		return 0;

	//查看tag
	p->parent = dt->alias->type_index;
	p->dt->Each(dt->type_index, (int (*)(DiaType *,DiaType *,void *))do_tt_alias, p);
	return 0;
}


void DiaTypeMap::Map(DiaTypeMap * target)
{
	TypeMapParam p;
	p.map = target;
	p.dt = this;
	EachData( (int (*)(DiaType *,DiaType *,void *))do_dt_alias, &p);
}

DiaType * DiaTypeMap::Peek(unsigned int index,unsigned int parent_index )
{
	if( index == DiaType_Invalid )
		return 0;

	if( parent_index != DiaType_Invalid )
	{
		if( parent_index > m_pri->m_cnt )
			return 0;

		DiaTypeDescription * parent = m_pri->m_list[parent_index-1];
		if( !parent )
			return 0;

		if( parent->m_cnt < index )
			return 0;

		if( !parent->m_sub[index - 1])
			return 0;

		return &parent->m_sub[index - 1]->m_dt;
	}

	if( m_pri->m_cnt < index )
		return 0;

	if( !m_pri->m_list[index-1] )
		return 0;

	return &m_pri->m_list[index-1]->m_dt;
}

int DiaTypeMap::CountAll()
{
	return m_pri->m_tree.Count();
}

int DiaTypeMap::Count(unsigned int parent_index)
{
	if( parent_index == DiaType_Invalid)
		return m_pri->m_cnt;

	if( m_pri->m_cnt < parent_index )
		return 0;

	if( !m_pri->m_list[parent_index-1] )
		return 0;

	return m_pri->m_list[parent_index-1]->m_cnt;
}

void DiaTypeMap::Clear()
{
	m_pri->sys_tick.children->RemoveAll();

	m_pri->m_tree.Remove();
	m_pri->m_cnt = 0;
	m_pri->seq = 0;

	unsigned int i;
	for( i= 0; i< m_pri->m_max; i++)
	{
		m_pri->m_list[i] = 0;
	}
}

void DiaTypeMap::Each(int (*f)(DiaType * ,DiaType * ,void * ), void * param)
{
	unsigned int i;
	for(i=0; i< m_pri->m_cnt;i++)
	{
		if( m_pri->m_list[i] )
		{
			DiaTypeDescription * parent = m_pri->m_list[i];
			if( f( &parent->m_dt,0,param) )
				return ; //保证顺序
			for(unsigned int j =0; j< parent->m_cnt; j++ )
			{
				if( !parent->m_sub[j])
					continue;

				if( f( &parent->m_sub[j]->m_dt,&parent->m_dt,param) )
					return ;
			}
		}
	}
}


void DiaTypeMap::Each(unsigned int parent_index , int (*f)(DiaType * obj,DiaType * ,void * param), void * param)
{
	if( parent_index == DiaType_Invalid )
		return ;

	if( parent_index > m_pri->m_cnt )
		return ;

	DiaTypeDescription * parent = m_pri->m_list[parent_index-1];
	if( !parent )
		return ;

	parent->Each(f, param);
}

void DiaTypeMap::EachData(int (*f)(DiaType * obj,DiaType * ,void * param) ,void * param,const char * cls_name )
{
	unsigned int i;
	for(i=0; i< m_pri->m_cnt;i++)
	{
		if( m_pri->m_list[i] )
		{
			DiaTypeDescription * parent = m_pri->m_list[i];
			if( cls_name )
			if( strcmp(parent->m_dt.class_name,cls_name) != 0 )
				continue;
			if( f( &parent->m_dt,0,param) )
				return ; //保证顺序
		}
	}
}

void DiaTypeMap::EachTag(int (*f)(DiaType * obj,DiaType * ,void * param),void * obj,const char * data_cls)
{
	unsigned int i;
	for(i=0; i< m_pri->m_cnt;i++)
	{
		if( m_pri->m_list[i] )
		{
			DiaTypeDescription * parent = m_pri->m_list[i];
			if( data_cls )
			if( strcmp(parent->m_dt.class_name,data_cls) != 0 )
				continue;
			if( parent->Each(f, obj) )
				return ;
		}
	}
}

void DiaTypeMap::EachTag(int (*f)(DiaType * ,DiaType * ,void * ),const char * cls,const char * name,long param,void * obj,const char * data_cls)
{
	unsigned int i;
	for(i=0; i< m_pri->m_cnt;i++)
	{
		if( m_pri->m_list[i] )
		{
			DiaTypeDescription * parent = m_pri->m_list[i];
			if( data_cls )
			if( strcmp(parent->m_dt.class_name,data_cls) != 0 )
				continue;
			DiaTypeDescription * tag = m_pri->Peek(cls,name,param,parent->m_dt.type_index);
			if( !tag )
				continue;
			if( f( &tag->m_dt,&parent->m_dt,obj) )
				return ; //保证顺序
		}
	}
}

typedef struct OnTagParam
{
	DiaTypeMap * dm;
	DiaType * dt ;

}OnTagParam;

int on_tag_desc(E15_Key * k,E15_Value *v,OnTagParam * p)
{
	unsigned int index = k->GetL();
	if( index == 0 )
	{
		const char * k_id = k->GetS();
		if( !k_id )
			return  0;
		index = atoi(k_id);
		if( index == 0 )
			return 0;
	}

	const char * cls = v->BytesS("class",0);
	const char * name = v->BytesS("name",0);
	long param = v->BaseS("param");


	DiaType * dt = p->dm->InsertAt(cls,name,param,index,p->dt->type_index);
	dt->value_cnt = v->BaseS("val_cnt");
	if( dt->value_cnt < 1 )
		dt->value_cnt = 1;
	else if( dt->value_cnt > DiaTagBase_ValueMax )
		dt->value_cnt = DiaTagBase_ValueMax;
		
	dt->draw_type = (DiaDrawType)v->BaseS("draw_t");
	dt->draw_max = v->BaseS("draw_max");
	dt->draw_min = v->BaseS("draw_min");
	dt->rounded = v->BaseS("rounded");
	return 0;
}


int on_data_desc(E15_Key * k,E15_Value *v,DiaTypeMap * dm)
{
	unsigned int index = k->GetL();
	if( index == 0 )
	{
		const char * k_id = k->GetS();
		if( !k_id )
			return  0;
		index = atoi(k_id);
		if( index == 0 )
			return 0;
	}

	const char * cls = v->BytesS("class",0);
	const char * name = v->BytesS("name",0);
	long param = v->BaseS("param");

	DiaType * dt = dm->InsertAt(cls,name,param,index,0);
	dt->value_cnt = v->BaseS("val_cnt");
	if( dt->value_cnt < 1 )
		dt->value_cnt = 1;
	else if( dt->value_cnt > DiaTagBase_ValueMax )
		dt->value_cnt = DiaTagBase_ValueMax;
	//E15_Debug::Printf(0,"data[ %u] %s : %s : %ld\n",dt->type_index,dt->class_name,dt->name,dt->param );
	dt->draw_type = (DiaDrawType)v->BaseS("draw_t");
	dt->draw_max = v->BaseS("draw_max");
	dt->draw_min = v->BaseS("draw_min");
	dt->rounded = v->BaseS("rounded");
	E15_Value *tags = v->ValueS("tags");
	if( !tags )
		return 0;

	E15_Value * t = tags;

	OnTagParam pp;
	pp.dm = dm;
	pp.dt = dt;
	t->each( (int (*)(E15_Key * k,E15_Value *v,void *))on_tag_desc,&pp);

	return 0;
}

void DiaTypeMap::Import(const char * data,long len)
{
	Clear();
	E15_Value v;
	v.Import(data, len);

	v.each( (int (*)(E15_Key * k,E15_Value *v,void *))on_data_desc,this);
}

void DiaTypeMap::Import(E15_Value * v)
{
	Clear();
	v->each( (int (*)(E15_Key * k,E15_Value *v,void *))on_data_desc,this);
}

void do_set_children(DiaType * src,DiaType * target)
{
	DiaTypeRef * ref;
	if( !src->children )
	{
		src->children = new E15_Queue(0,0) ;
		ref = new DiaTypeRef;
		ref->dia = target;
		src->children->PutTail(ref);
		return ;
	}

	ref = (DiaTypeRef * )src->children->Head(0);
	while( ref )
	{
		if( ref->dia == target )
			break;
		ref = (DiaTypeRef *)ref->Next();
	}
	if( ref )
		return ;
	ref = new DiaTypeRef;
	ref->dia = target;
	src->children->PutTail(ref);

}

void do_set_driver(DiaType * dt,DiaType * driver)
{
	if( !dt->drivers )
		dt->drivers = new E15_Queue(0,0);
	DiaTypeRef * ref;
	ref = (DiaTypeRef *)dt->drivers->Head(0);
	while( ref )
	{
		if( ref->dia == driver )
			break;
		ref = (DiaTypeRef *)ref->Next();
	}
	if( ref )
		return ;
	ref = new DiaTypeRef;
	ref->dia = driver;
	dt->drivers->PutTail(ref);

}

void DiaTypeMap::SetDriver(DiaType * output,DiaType * driver)
{
	if( !driver )
		driver = (DiaType *)sys_tick;

	do_set_driver(output,driver);
	do_set_children(driver,output);
}


int doDump(DiaType * dt,DiaType * p,E15_Value * json_val)
{
	E15_Value * v;
	if( dt->disable )
		return 0;
	if( !dt->parent_index )
	{
		v = json_val->InsertI(dt->type_index);
		v->SetSS("class",dt->class_name );
		v->SetSS("name",dt->name );
		v->SetSI("param",dt->param);
		v->SetSI("disable", dt->disable);
		v->SetSI("draw_t",dt->draw_type);
		v->SetSI("draw_max",dt->draw_max);
		v->SetSI("draw_min",dt->draw_min);
		v->SetSI("rounded",dt->rounded);
		return 0;
	}

	E15_Value * t;
	t = json_val->ValueI(dt->parent_index);
	if( !t )
		return 0;


	E15_Value * tags = t->InsertS("tags");
	v = tags->InsertI(dt->type_index);
	v->SetSS("class",dt->class_name );
	v->SetSS("name",dt->name );
	v->SetSI("param",dt->param);
	if( dt->value_cnt > 1 )
		v->SetSI("val_cnt",dt->value_cnt);
	v->SetSI("disable", dt->disable);

	v->SetSI("draw_t",dt->draw_type);
	v->SetSI("draw_max",dt->draw_max);
	v->SetSI("draw_min",dt->draw_min);
	v->SetSI("rounded",dt->rounded);
	return 0;
}

void DiaTypeMap::Dump(E15_Value * vt)
{
	Each((int (*)(DiaType * ,DiaType *,void * ))doDump,vt);
}


void DiaTypeMap::Dump(E15_String * s)
{
	E15_Value vt;
	Each((int (*)(DiaType * ,DiaType *,void * ))doDump,&vt);
	vt.Dump(s);
}

void DiaTypeMap::ToJson(E15_String * s)
{
	E15_Value vt;
	Each((int (*)(DiaType * ,DiaType *,void * ))doDump,&vt);
	vt.Json_encode(s);
}

void DiaTypeMap::FromJson(const char * json,long len)
{
	E15_Value v;
	const char * ptr = json;
	if( ptr[0] == '{' || ptr[0] == '[')
		v.Json_decode(ptr, len );
	else if( ptr[0] == 32) //E15_value_Table
		v.Import(ptr, len );
	Import(&v);
}

void DiaTypeMap::Print()
{
	E15_Value v;
	Dump( &v );
	v.Print();
}

typedef struct DiaCloneParam
{
	DiaTypeMap * t;
	DiaTypeMap * s;
	int map_flag;
}DiaCloneParam;

int dia_do_clone(DiaType * t, DiaType *t_parent,DiaCloneParam * p)
{
	DiaType * ret = 0;

	if( t->parent_index == DiaType_Invalid )
	{
		ret = p->t->Insert(t->class_name,t->name,t->param);

		if( ret )
			ret->alias = t;
		return 0;
	}

	DiaType * parent = p->s->Peek(t->parent_index);
	if( !parent )
		return 0;

	DiaType * x = p->t->Peek(parent->class_name,parent->name,parent->param);
	if ( !x )
		return 0;
	ret = p->t->Insert(t->class_name,t->name,t->param,x->type_index);
	ret->draw_type = t->draw_type;
	ret->draw_max = t->draw_max;
	ret->draw_min = t->draw_min;
	ret->rounded = t->rounded;
	ret->value_cnt = t->value_cnt;
	if( ret )
		ret->alias = t;

	return 0;
}

inline DiaType * dt_map_type(DiaTypeMap * a,DiaType * t,DiaTypeMap * b)
{
	DiaType * dt = 0;
	if( DiaType_Invalid != t->parent_index )
	{
		DiaType * parent = b->Peek(t->parent_index);
		if( !parent )
			return 0;
		DiaType * x = a->Peek(parent->class_name,parent->name,parent->param);
		if ( !x )
			return 0;

		dt = a->Peek(t->class_name,t->name,t->param,x->type_index);
	}
	else
		dt = a->Peek(t->class_name,t->name,t->param);

	return dt;
}



int dia_do_clone_driver(DiaType * t,DiaType *t_parent, DiaCloneParam * p)
{
	DiaType * dt = dt_map_type(p->t,t,p->s);
	if( !dt )
		return 0;

	dt->disable = t->disable;

	DiaTypeRef * ref;
	DiaTypeRef * r;
	DiaType * x;

	if( !t->drivers )
	{
		delete dt->drivers;
		dt->drivers = 0;
	}
	else
	{
		if( !dt->drivers )
			dt->drivers = new E15_Queue(0,0);
		dt->drivers->RemoveAll();

		ref = (DiaTypeRef *) t->drivers->Head(0);
		while(ref )
		{
			x = dt_map_type(p->t,ref->dia,p->s);
			if( x )
			{
				r = new DiaTypeRef;
				r->dia = x;

				dt->drivers->PutTail(r);

				do_set_children(x,dt);
			}
			ref = (DiaTypeRef *)ref->Next();
		}
	}
	if( !t->children )
	{
		delete dt->children;
		dt->children = 0;
	}
	else
	{
		if( !dt->children )
			dt->children = new E15_Queue(0,0);
		dt->children->RemoveAll();

		ref = (DiaTypeRef *) t->children->Head(0);
		while(ref )
		{
			x = dt_map_type(p->t,ref->dia,p->s);
			if( x )
			{
				r = new DiaTypeRef;
				r->dia = x;

				dt->children->PutTail(r);

				do_set_driver(x,dt);
			}
			ref = (DiaTypeRef *)ref->Next();
		}
	}
	return 0;
}

void DiaTypeMap::Clone(DiaTypeMap * src,int map_flag )
{
	DiaCloneParam p;
	p.s = src;
	p.t = this;
	p.map_flag = map_flag;
	src->Each(  (int (*)(DiaType * t,DiaType *, void * p))  dia_do_clone,&p);

	sys_tick->children->RemoveAll();

	if( !src->sys_tick->children )
		return ;


	DiaTypeRef * ref;
	DiaTypeRef * r;
	DiaType * x;

	ref = (DiaTypeRef *) src->sys_tick->children->Head(0);
	while(ref )
	{
		x = dt_map_type(this,ref->dia,src);
		if( x )
		{
			r = new DiaTypeRef;
			r->dia = x;

			sys_tick->children->PutTail(r);
		}
		ref = (DiaTypeRef *)ref->Next();
	}

	src->Each(  (int (*)(DiaType * t,DiaType *, void * p))  dia_do_clone_driver,&p);
}



void do_copy_drivers(DiaType * src,DiaType * target)
{
	if( !target->drivers )
		target->drivers = new E15_Queue(0,0);
	target->drivers->RemoveAll();
	if( !src->drivers )
		return ;
	DiaTypeRef * ref;
	DiaTypeRef * r;

	ref = (DiaTypeRef *) src->drivers->Head(0);
	while( ref )
	{
		r = new DiaTypeRef;
		r->dia = ref->dia;
		target->drivers->PutTail(r);

		do_set_children(ref->dia,target);

		ref = (DiaTypeRef *) ref->Next();
	}

}

void DiaTypeMap::CopyTags(DiaType * target)
{
	if( target->parent_index != DiaType_Invalid )
		return ;

	if( m_pri->m_cnt == 0 )
		return ;
	unsigned int i = 0;
	DiaTypeDescription * parent = 0;
	for( i=0; i< m_pri->m_cnt; i++)
	{
		if( !parent->cls.Equal(target->class_name))
			continue;
		parent = m_pri->m_list[i];
		break;
	}

	if( !parent )
		return ;

	DiaType * tag;

	for( i=0; i< parent->m_cnt; i++ )
	{
		if( !parent->m_sub[i])
			continue;
		tag = Insert(parent->m_sub[i]->m_dt.class_name,parent->m_sub[i]->m_dt.name,parent->m_sub[i]->m_dt.param,target->type_index);
		tag->value_cnt = target->value_cnt;
		do_copy_drivers(&parent->m_sub[i]->m_dt,tag);
	}

}

void InitDiaTypes(DiaTypeMap * dia,E15_Value * json);

void DiaTypeMap_API_Init(DiaTypeMap * dia,E15_Value * json)
{
	InitDiaTypes(dia,json);
}