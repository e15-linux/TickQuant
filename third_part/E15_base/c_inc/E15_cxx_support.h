#ifndef __E15_cxx_support_H
#define __E15_cxx_support_H

#include "E15_c_string.h"
#include "E15_c_string_array.h"
#include "E15_c_key.h"
#include "E15_c_value.h"
#include "E15_c_fsm.h"
#include "E15_c_date.h"
#include "E15_c_queue.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct E15_cxx_support_ E15_cxx_support_;
//函数型接口
E15_c_object_API extern const E15_cxx_support_ *  E15_cxx_support;

struct E15_cxx_support_
{
	void (*delete_obj)(void *);
	E15_string * (*new_string)();
	E15_string_array * (*new_array)();
	E15_value * (*new_value)();
	E15_value_table * (*new_table)();
	E15_key * (*new_key)();
	E15_fsm_state * (*new_state)();
	E15_date * (*new_date)();

	E15_queue_item * (*new_qi)(int data_size);
	E15_queue * (*new_queue)(int thread_safe);

	void (*set_delete)(void (*f)(void* obj) );
	void (*set_new_string)( E15_string * (*f)() );
	void (*set_new_array)( E15_string_array * (*f)() );
	void (*set_new_value)( E15_value * (*f)() );
	void (*set_new_table)( E15_value_table * (*f)() );
	void (*set_new_key)( E15_key * (*f)() );
	void (*set_new_state)( E15_fsm_state * (*f)() );
	void (*set_new_date)( E15_date * (*f)() );
	
	void (*set_new_qi)( E15_queue_item * (*f)(int data_size) );
	void (*set_new_queue)( E15_queue * (*f)(int thread_safe) );

	void (*reset_func)();
};



#ifdef __cplusplus
 };
#endif


#endif
