#ifndef __Bi_H
#define __Bi_H

#include "dia_base.h"
#include "E15_queue.h"
#include "top_bottom.h"
#include "cpoint.h"



typedef void (*Bear3BiTriger)(E15_K_TopBottom * bi,int mode,void * cb);

class Bear3Bi
{
public:
	Bear3Bi();
	virtual ~Bear3Bi();

	void SetTriger(Bear3BiTriger triger);

	E15_K_Item * CheckBi(E15_K_Item * ch,E15_K_Item * cl,void * cb,Bear3Cpoint * cpoint);
	virtual void Reset();


private:
	E15_K_Item * trigerBi(E15_K_Item * c,int type,void * cb);
	E15_K_Item * doTriger(E15_K_Item * c,int type,void * cb);
private:
	E15_K_TopBottom * tb_current;
	struct
	{
		E15_StockDataUUID id;
		long long val;
		int type;
	}pre_tb[2];

	struct
	{
		Bear3BiTriger  func;
	}triger;
};

#endif
