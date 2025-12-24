/****************************************************
 * file E15_c_string.h dclare string interface      *
 * Author   E15(易尧武)                            *
 * Date     2013-10-14                              *
 * EMail	e15.com@126.com                     *
 * version	0.9.0                               *
 ****************************************************/
#ifndef __E15_tree_H
#define __E15_tree_H

#include "E15_object.h"

class E15_cxx_object_API E15_TreeItem : public E15_Object
{
public :
	E15_TreeItem();
	virtual ~E15_TreeItem();
	//获得元素所在队列的对象
	const char * Path();

	union
	{
		void * user_obj; //快速引用
		long 	  user_int;
		struct
		{
			union
			{
				/* data */
				unsigned int h;
				struct
				{
					unsigned char h1;
					unsigned char h2;
					unsigned char h3;
					unsigned char h4;
				};
				struct
				{
					unsigned short hs1;
					unsigned short hs2;
				};
			};
			union
			{
				/* data */
				unsigned int l;
				struct
				{
					unsigned char l1;
					unsigned char l2;
					unsigned char l3;
					unsigned char l4;
				};
				struct
				{
					unsigned short ls1;
					unsigned short ls2;
				};
				
			};
		};
		long long user_id;
		double user_dbl;
	};
	void (*user_obj_del_func)(void * );
	void * ext_obj;
	void (*ext_obj_del_func)(void * );
};

typedef E15_TreeItem * (*Create_E15_TreeItem)();

typedef struct E15_TreeCodeInfo
{
	union 
	{
		void * code;
		const unsigned char * uccode;
		const char * ccode;
	};
	int code_len;
}E15_TreeCodeInfo;

class E15_cxx_object_API E15_Tree : public E15_Object
{
public:
	E15_Tree();
	virtual ~E15_Tree();

	E15_TreeItem * GetItem(unsigned int type, const char * code,Create_E15_TreeItem cf = 0);
	E15_TreeItem * PeekItem(unsigned int type, const char * code) const;

	long Count() const;
	long Count(int type ) const;
	void Remove();
	void Remove(int type);
	void Remove(int type, const char * code);

	long Each(int (*f)(E15_TreeItem * obj,void * param), void * param) const;
	long Each(unsigned int type,int (*f)(E15_TreeItem * obj,void * param), void * param) const;
	long TypeCount() const;
	long Each(int (*f)(E15_TreeItem * obj,void * param,int isLast), void * param) const;
	long Each(unsigned int type,int (*f)(E15_TreeItem * obj,void * param,int isLast), void * param) const;	

	E15_TreeItem * GetItem2(unsigned int type, const char * code,int len,Create_E15_TreeItem cf = 0);	//支持二进制数据
	E15_TreeItem * PeekItem2(unsigned int type, const char * code,int len);
	void Remove2(int type, const char * code,int len);
	E15_TreeItem *RemoveNode(int type, const char * code,int len); //不调用删除
	void CaseFlag(int cf); //不区分大小写

	E15_TreeItem * GetItemArrayKey(unsigned int type, E15_TreeCodeInfo code[],int code_cnt,Create_E15_TreeItem cf = 0);	//支持二进制数据
	E15_TreeItem * PeekItemArrayKey(unsigned int type, E15_TreeCodeInfo code[],int code_cnt);
	void RemoveArrayKey(int type, E15_TreeCodeInfo code[],int code_cnt);
	void * RemoveNodeArrayKey(int type, E15_TreeCodeInfo code[],int code_cnt); //不调用删除
};



#endif
