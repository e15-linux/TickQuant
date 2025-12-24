#include "E15_debug.h"
#include "top_bottom.h"

E15_K_Item::E15_K_Item()
{
}

E15_K_Item::~E15_K_Item()
{

}


E15_K_TopBottom::E15_K_TopBottom()
{
	uuid.uuid = 0;
	type = 0; //-1 || 1

	value = 0;
	height = 0;
	ref_val = 0;
	kindex = 0;
}

E15_K_TopBottom::~E15_K_TopBottom()
{

}
