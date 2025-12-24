#include <string.h>

#include <ft2build.h>
#include <freetype/freetype.h>

#include <cairo/cairo.h>
#include <cairo/cairo-ft.h>
#include <freetype/ftoutln.h>

#include "E15_debug.h"

#include "draw_font.h"

struct Draw_FT_Font_Data
{
	FT_Library	library;
	FT_Face		face;
	FT_Error	error;
	FT_UInt		charIdx;
	wchar_t		wch;
//	int			startX, startY;	// 字符图像开始装入的位置
};


DrawFontObj::DrawFontObj()
{
	font_face = 0;
	font_info = new Draw_FT_Font_Data;
	memset(font_info,0,sizeof(Draw_FT_Font_Data) );
	font_info->wch = 'a';
	// 1. 初始化freetype2库
	font_info->error = FT_Init_FreeType(&font_info->library);

}

DrawFontObj::~DrawFontObj()
{
	if( font_face )
	{
		cairo_font_face_destroy ((cairo_font_face_t*)font_face);
		font_face = 0;
	}
	if( font_info->face )
		FT_Done_Face(font_info->face);
	FT_Done_FreeType(font_info->library);
	delete font_info;
}


void * DrawFontObj::LoadFont(const char * font_file)
{
	// 2. 创建一个face
	if( !font_info->library )
		return 0;

	font_info->error = FT_New_Face(font_info->library,font_file, 0, &font_info->face);
	if( !font_info->face )
		return 0;
/*	font_info->charIdx = FT_Get_Char_Index(font_info->face, font_info->wch);
	FT_Load_Glyph(font_info->face, font_info->charIdx, FT_LOAD_DEFAULT);
	int strength = 1 << 6;
	//FT_Outline_Embolden(&font_info->face->glyph->outline, strength);
	FT_Outline_Embolden(&(font_info->face->glyph->outline), strength);
	FT_Render_Glyph(font_info->face->glyph, FT_RENDER_MODE_MONO);*/


	font_face = cairo_ft_font_face_create_for_ft_face (font_info->face,0);

	return font_face;
}
