#ifndef store_sqlite_cmdtext_h
#define store_sqlite_cmdtext_h

//有一个主文件，每个文件中也有该信息
extern const char * l_create_ins_map ;

extern const char * l_save_depth ;

extern const char * l_create_tick_mangle ;

extern const char * l_insert_dia_sql ;


extern const char * l_save_ins_map ;

extern const char * l_create_dia_mangle ;


extern const char * l_dia_index_sql ;

extern const char * l_create_dia_map_sql ;

extern const char * l_save_dia_map_sql ;

extern const char * l_dominant_sql ;
extern const char * l_save_dominant_sql ;
extern const char * l_dominant_by_pid_sql;

extern const char * l_create_dominant ;
extern const char * l_CreateProductMap;

struct dia_id
{
	union
	{
		struct
		{
			unsigned int iid;
			unsigned short index;
			unsigned short parent_index;
		};
		long long uuid;
	};
};


#endif
