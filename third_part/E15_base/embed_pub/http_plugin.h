#ifndef __HTTP_Plugin_H
#define __HTTP_Plugin_H

#include "E15_http_embed.h"

class E15_HttpPlugin
{
public:
    E15_HttpPlugin();
    ~E15_HttpPlugin();

    void Init(const char * embed_dll);
    E15_HttpEmbed * CreateEmbed();
private:    
	void * dll;
    E15_HttpEmbed * (*func)();
};

#endif