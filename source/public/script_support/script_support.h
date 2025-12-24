#ifndef __Script_Support_H
#define __Script_Support_H

#include "E15_queue.h"
#include "E15_script_glue.h"

class ScriptSupportItem : public E15_QueueItem
{
public:
    ScriptSupportItem();
    ~ScriptSupportItem();

    E15_script_glue_api * Init(const char * dll,E15_script_share * share);

    E15_script_glue_api * api;

private:
    
    void * script_plugin_so;
};


#endif