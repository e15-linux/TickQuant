#ifndef __Draw_Font_H
#define __Draw_Font_H

typedef struct Draw_FT_Font_Data Draw_FT_Font_Data;

class DrawFontObj
{
public:
	DrawFontObj();
	~DrawFontObj();

public:
	void * LoadFont(const char * file);

	void * font_face;
	Draw_FT_Font_Data * font_info;
};

#endif
