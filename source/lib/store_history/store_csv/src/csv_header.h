#ifndef __CSV_HEADER_h
#define __CSV_HEADER_h

#include "E15_tree.h"
#include "stock_data.h"

class InstrumentInfo;

typedef void (*do_csv_write)(InstrumentInfo * info,const MarketDepthFull * depth);

void csv_Nothing(InstrumentInfo * info,const MarketDepthFull * depth);
void InitHeadFunc(E15_Tree * header);

#endif
