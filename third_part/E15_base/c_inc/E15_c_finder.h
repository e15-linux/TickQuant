#ifndef __E15_c_finder_H
#define __E15_c_finder_H

#include <stdarg.h>

#include "E15_c_file.h"

//不需要创建参数
E15_object_oitf(E15_finder);

typedef struct E15_finder_ * E15_finder;


#ifdef __cplusplus
extern "C" {
#endif

typedef struct E15_finder_
{
	unsigned long (*Find)(E15_finder * obj,const char * filter);
	void (*SortSize)(E15_finder * obj);
	void (*SortModifyTime)(E15_finder * obj);
	void (*SortCreateTime)(E15_finder * obj);
	void (*SortName)(E15_finder * obj);

	E15_file * (*First)(E15_finder * obj);
	E15_file * (*Tail)(E15_finder * obj);
	E15_file * (*Next)(E15_finder * obj);
	E15_file * (*Prev)(E15_finder * obj);

	unsigned long (*Count)(E15_finder * obj);
	unsigned long (*Dir)(E15_finder * obj,const char * dir_name,const char * filter);
	
}E15_finder_;



#ifdef __cplusplus
 }
#endif

#endif
