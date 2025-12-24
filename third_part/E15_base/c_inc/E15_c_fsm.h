#ifndef __E15_c_fsm_H
#define __E15_c_fsm_H

#include "E15_c_object.h"
#include "E15_c_log.h"

#ifdef __cplusplus
extern "C" {
#endif


//E15_fsm CreateParams = const E15_log * log,可以为NULL
E15_object_oitf(E15_fsm);

E15_object_oitf(E15_fsm_state);

//不需要创建参数
E15_object_oitf(E15_fsm_item);


typedef struct E15_fsm_ * E15_fsm;
typedef struct E15_fsm_item_ *  E15_fsm_item;
typedef struct E15_fsm_state_ * E15_fsm_state;


#define E15_fsm_stateInitState 0
#define E15_fsm_stateSelfState ""

//驱动对象状态的事件
typedef struct E15_fsm_msg
{
	const char * sMsg;
	unsigned long iMsg;
	long status;
	void * params;
	E15_fsm * fsm;
}E15_fsm_msg;

typedef struct E15_fsm_item_
{
	void * cpp_compatible;
}E15_fsm_item_;


typedef void (*E15_fsm_handler)(E15_fsm_item * item,E15_fsm_msg * msg,E15_fsm_state * pre,E15_fsm_state *current,E15_fsm_state*next);

typedef struct E15_fsm_state_
{
	const char * (*Name)(E15_fsm_state * obj);

	//整形消息处理函数和对应状态逻辑
	void (*SetIntMsgHandle)(E15_fsm_state * state,unsigned long iMsg,long Status,E15_fsm_handler pHandler ,const char * pNextStateName);
	void (*SetIntMsgHandleRange)(E15_fsm_state * state,unsigned long iMsg,long StatusLeft,long StatusRight,E15_fsm_handler pHandler ,const char * pNextStateName);
	void (*SetIntMsgHandleDefault)(E15_fsm_state * state,unsigned long iMsg,E15_fsm_handler pHandler ,const char * pNextStateName);

	//字符串型消息处理函数和对应状态逻辑
	void (*SetStrMsgHandle)(E15_fsm_state * state,const char * sMsg,long Status,E15_fsm_handler pHandler ,const char * pNextStateName);
	void (*SetStrMsgHandleRange)(E15_fsm_state * state,const char * sMsg,long StatusLeft,long StatusRight,E15_fsm_handler pHandler ,const char * pNextStateName);
	void (*SetStrMsgHandleDefault)(E15_fsm_state * state,const char * sMsg,E15_fsm_handler pHandler ,const char * pNextStateName);

	//未知事件的处理
	void (*SetUnExceptEventHandle)(E15_fsm_state * state,E15_fsm_handler pHandler ,const char * pNextStateName);
	//进入状态的处理，pre and next is null
	void (*SetStateEnterHandler)(E15_fsm_state * state,E15_fsm_handler pHandler);
	//无条件转移到pNextStateName状态，pre and next is null
	void (*SetForceState)(E15_fsm_state * state,const char * pNextStateName,E15_fsm_handler pHandler );
	//退出状态的处理函数，pre and next is null
	void (*SetStateExitHandler)(E15_fsm_state * state,E15_fsm_handler pHandler);
	//进入某个状态后，该对象的状态机完结，需要作资源回收了
	void (*SetStateCleanHandler)(E15_fsm_state * obj,E15_fsm_handler pHandler);

}E15_fsm_state_;


//first state = GetState(NULL);
//state_current ---msg-->(1 handler msg,2,state_current state exit) ----> new_state(state enter)

typedef struct E15_log_ * E15_fsm_CreateParams;

typedef void (*E15_fsm_cpp_handler)(void * realHandler,void * pthis,E15_fsm_item * item,E15_fsm_msg * msg,E15_fsm_state * pre,E15_fsm_state *current,E15_fsm_state*next);


typedef struct E15_fsm_
{
	int (*HandleStrMsg)(E15_fsm * fsm,E15_fsm_item * item,const char *  sMsg,long status,void * params);
	int (*HandleIntMsg)(E15_fsm * fsm,E15_fsm_item * item,unsigned long iMsg,long status,void * params);

	//增加状态的名称不能为空或者NULL
	//初始状态不支持无条件转
	E15_fsm_state * (*AddState)(E15_fsm * fsm,const char * name);
	E15_fsm_state * (*GetState)(E15_fsm * fsm,const char * name);
	unsigned long (*GetStateCount)(E15_fsm * fsm);

	//任何状态下都可能要做的响应
	void (*SetIntMsgHandle)(E15_fsm * fsm,unsigned long iMsg,long Status,E15_fsm_handler pHandler,const char * pNextStateName );
	void (*SetIntMsgHandleRange)(E15_fsm * fsm,unsigned long iMsg,long StatusLeft,long StatusRight,E15_fsm_handler pHandler,const char * pNextStateName );
	void (*SetIntMsgHandleDefault)(E15_fsm * fsm,unsigned long iMsg,E15_fsm_handler pHandler,const char * pNextStateName );

	void (*SetStrMsgHandle)(E15_fsm * fsm,const char * sMsg,long Status,E15_fsm_handler pHandler,const char * pNextStateName );
	void (*SetStrMsgHandleRange)(E15_fsm * fsm,const char * sMsg,long StatusLeft,long StatusRight,E15_fsm_handler pHandler,const char * pNextStateName );
	void (*SetStrMsgHandleDefault)(E15_fsm * fsm,const char * sMsg,E15_fsm_handler pHandler,const char * pNextStateName );

	void (*SetUnExceptEventHandle)(E15_fsm * fsm,E15_fsm_handler pHandler ,const char * pNextStateName);
	//检查是否有孤岛状态以及未定义状态,0表示OK，0x1表示引用了未定义的状态，0x2表示存在未被引用的状态，0x3 = 0x1 && 0x2
	int (*Inspect)(E15_fsm * fsm);
	void (*EachState)(E15_fsm * fsm,int (*f)(E15_fsm_state * pstate) );

    //为了C++封装方便增加以下接口
	void (*SetCPPHandler)(E15_fsm * fsm,E15_fsm_cpp_handler handler,void * cpp_fsm_obj);

	void (*SetLog)(E15_fsm * fsm,E15_log *);
}E15_fsm_;

#ifdef __cplusplus
 }
#endif

#endif
