#ifndef __E15_DepthObj_H
#define __E15_DepthObj_H

#include "instrument_mgr.h"
#include "E15_quote_api.h"

class E15_DepthDataObj : public E15_QIF_DepthData
{

public:
	E15_DepthDataObj();

	virtual ~E15_DepthDataObj();

	virtual MarketDepthData2 * Exchange(E15_String *& data);
	virtual E15_QIF_DepthData * SetIns( const char * id);
	virtual MarketBidAsk * InitBidAsk(int cnt);
	virtual void Dump(E15_String * buffer) const;
	virtual void Import(const E15_String * buffer);
	virtual void Copy(const E15_QIF_DepthData * src) ;
//	virtual void SetDepth(const MarketDepthFull * depth);
	virtual void SetDepth(const char * id,const MarketDepthFull * depth);
private:

	E15_String * buffer;
	MarketDepthFull full_info;
};

#endif
