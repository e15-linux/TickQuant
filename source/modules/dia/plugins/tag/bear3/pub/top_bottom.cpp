#include "E15_debug.h"
#include "top_bottom.h"

E15_K_Item::E15_K_Item()
{
	kindex = 0;
}

E15_K_Item::~E15_K_Item()
{

}

E15_K_TopBottom::E15_K_TopBottom()
{
	uuid.uuid = 0;
	type = 0; //-1 || 1
	left = 0;
	right = 0;
	value = 0;
	height = 0;
	kindex = 0;
}

E15_K_TopBottom::~E15_K_TopBottom()
{

}

void E15_K_TopBottom::Copy(const E15_K_TopBottom * src)
{
	if( this == src )
		return ;
	uuid.uuid = src->uuid.uuid;
	type = src->type;
	left = src->left;
	right = src->right;
	value = src->value;
	height = src->height;
	kindex = src->kindex;
}
