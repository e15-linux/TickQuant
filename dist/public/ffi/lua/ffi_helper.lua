if ffi_helper_lua then
    return
end

ffi_helper_lua = true

ffi = require "ffi"

ffi.cdef[[

typedef void * E15_object;
typedef struct E15_string E15_string;
typedef struct E15_string_array E15_string_array;
typedef struct E15_key E15_key;
typedef struct E15_date E15_date;
typedef struct E15_value E15_value;
typedef struct E15_value_table E15_value_table;
typedef struct E15_ini E15_ini;
typedef struct E15_queue_item E15_queue_item;
typedef struct E15_queue E15_queue;
typedef struct E15_zip E15_zip;
typedef struct E15_dispatch E15_dispatch;

#pragma pack(1)

//小写的应用在
typedef struct E15_id
{
	union
	{
		struct
		{
			unsigned int h;//对象的id(高位)
			unsigned int l;//对象的id(低位)
		};
		long long id;
		void * ptr;
	};
}E15_id;

typedef struct E15_id E15_Id;

typedef struct E15_Object
{
    void * vtable;
	union
	{
		void * cObj;
		struct E15_string * s;
		struct E15_value * v;
		struct E15_string_array * sa;
	};
	
}E15_Object;

typedef E15_Object E15_Key;
typedef E15_Object E15_String;
typedef E15_Object E15_StringArray;

typedef E15_Object E15_Date;
typedef E15_Object E15_Value;
typedef E15_Object E15_ValueTable;

typedef E15_Object E15_Log;

typedef struct E15_QueueItem
{
    E15_Object o;
	union
	{
		void * data;
		struct StrategyRefKline * ki; //为了其他代码编写方便
	};
}E15_QueueItem;

typedef E15_Object E15_Queue;

]]
