#ifndef __cpoint_H
#define __cpoint_H

#include "E15_queue.h"
#include "top_bottom.h"

class Bear3Cpoint
{
public:
	void Reset();

	E15_K_Item * CheckTop(E15_K_Item * k);
	E15_K_Item * CheckBottom(E15_K_Item * k);

	//获得参考点（左点满足）
	E15_K_Item * CheckTopRef(E15_K_Item * k);
	E15_K_Item * CheckBottomRef(E15_K_Item * k);

	void ResetTopAck();
	void ResetBottomAck();

public:
	Bear3Cpoint();
	virtual ~Bear3Cpoint();

private:

	struct
	{
		E15_K_Item * ref;	//参考C点的K线
		struct
		{
			short equal;	//连续相等的K线数量
			short left; 	//左边是否存在相对参考点
			char ack; 	//当前是否确认为C点
		};
	}top,bottom;
};

#endif
