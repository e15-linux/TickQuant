#ifndef __Strategy_Python_Support_H
#define __Strategy_Python_Support_H


#ifdef E15_StrategyPythonSupport_export
	#ifndef E15_StrategyPythonSupport_API
		#ifdef WIN32
			#define E15_StrategyPythonSupport_API __declspec(dllexport)
		#else
			#define E15_StrategyPythonSupport_API __attribute__((visibility("default")))
		#endif
	#endif
#else
	#ifndef E15_StrategyPythonSupport_API
		#ifdef WIN32
			#define E15_StrategyPythonSupport_API __declspec(dllimport)
		#else
			#define E15_StrategyPythonSupport_API
		#endif
	#endif
#endif


class E15_StrategyPythonSupport_API E15_StrategyPythonSupport
{
public:
	E15_StrategyPythonSupport(){}
	virtual ~E15_StrategyPythonSupport(){};

public:

	virtual void Init() = 0;
	virtual void * ThreadInit() = 0;

	virtual void PrepareCall(void *) = 0;
	virtual void PostCall(void *) = 0;

	virtual void ThreadUninit(void *) = 0;


	virtual void DeInit() = 0;
};



extern "C"
{
	E15_StrategyPythonSupport_API E15_StrategyPythonSupport * CreatePythonSupport();
}

#endif
