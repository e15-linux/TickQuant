#ifndef __E15_exception_H_
#define __E15_exception_H_

#include "E15_object.h"


#include <stdarg.h>

class E15_cxx_object_API E15_Exception : public E15_Object
{
public:
	E15_Exception();
	E15_Exception(int code,const char * msg);
	E15_Exception(int level,int code,const char * msg);
	E15_Exception(const char * fmt,...);

	E15_Exception(const E15_Exception & e);
	
	virtual ~E15_Exception();

	E15_Exception & operator = (const E15_Exception & e);
public:
	int getErrCode() const ;
	int getErrLevel() const ;
	const char * getMessage() const ;
	
	void FormatMsg(int level,int errcode , const char* format,...);
	void VFormatMsg(int level,int errcode , const char* format,va_list );

	void FormatMsg(const char* format,...);
	void VFormatMsg(const char* format,va_list);

	void setErrCode(int );
	void setErrLevel(int );

private:
	class E15_ExceptionData;
	E15_ExceptionData* m_data;
};

#endif
