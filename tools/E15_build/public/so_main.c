#include <stdlib.h>
#include <stdio.h>

#ifdef _LINUX
	#ifndef _MAC
		const char e15_so_interp[] __attribute__((section(".interp"))) = "/lib64/ld-linux-x86-64.so.2";
		void e15_so_main(int argc, char **argv)
		{
			//E15_PROJECT_VERSION,E15_PROJECT_AUTHOR,E15_PROJECT_BUILD_TIME
			printf("%s    \n版本号:%s\n编译时间：%s\n作者:%s\n产品号:%s\n",
				E15_PRO_NAME,
				E15_PRO_VERSION,
				E15_PRO_BUILD_TIME,
				E15_PRO_AUTHOR,
				E15_PRO_PRODUCT_VERSION );

			exit(0);
		}
	#endif
#endif

#ifdef WIN32
	#include <windows.h>
	#define RTLD_LAZY 0
	#define E15_dlopen(name,flag) LoadLibrary(name)
	#define E15_dlsym(handle,fname) GetProcAddress((HMODULE)handle,fname)
	#define E15_dlclose(handle) FreeLibrary((HMODULE)handle)
#else
	#include <dlfcn.h>
	#define E15_dlopen(name,flag) dlopen(name,flag)
	#define E15_dlsym(handle,fname) dlsym(handle,fname)
	#define E15_dlclose(handle) dlclose(handle)
#endif

typedef void (*E15_app_itf_Init)(const char * version,const char * author,const char * build_time);
typedef void (*E15_app_itf_SetProduct)(const char * product);

#ifndef E15_c_object_export

__attribute__((constructor)) void e15_so_main_start(void)
{
	void * handle = 0;
	E15_app_itf_Init f1 = 0;
	E15_app_itf_SetProduct f2 = 0;
#ifdef WIN32
	handle = E15_dlopen("E15_c_object.dll", RTLD_LAZY);
#else
	handle = E15_dlopen(NULL, RTLD_LAZY);
#endif	
	do
	{
		if( !handle )
			break;
		f1 = (E15_app_itf_Init)E15_dlsym(handle,"E15_app_itf_Init");
		f2 = (E15_app_itf_SetProduct)E15_dlsym(handle,"E15_app_itf_SetProduct");
		if( f1 )
			f1(E15_PRO_VERSION,E15_PRO_AUTHOR,E15_PRO_BUILD_TIME);
		if( f2 )
			f2(E15_PRO_PRODUCT_VERSION);
	} while (0);
//	printf("handle=%x,f1=%x,f2=%x\n",handle,f1,f2);
	E15_dlclose(handle);
}

#endif