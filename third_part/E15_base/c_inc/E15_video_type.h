#ifndef __E15_video_type_H
#define __E15_video_type_H

enum E15_video_type
{
	E15_video_subqcif = 0,//128x96
	E15_video_qcif,	//176X144
	E15_video_cga,	//320x200
	E15_video_qvga,	//320x240
	E15_video_cif, 	//352x288
	E15_video_dcif,	//528x384
	E15_video_ega,	//640x350
	E15_video_vga,	//640x480
	E15_video_4cif,	//704x576
	E15_video_svga,	//800x600,
	E15_video_xga,	//1024x768
	E15_video_720p,	//1280x720
	E15_video_xgaw,	//1280x768
	E15_video_qxgaw,	//1280x960
	E15_video_sxga,	//1280x1024
	E15_video_sxgaplus,	//1400x1050
	E15_video_sxgaw,	//1600x1024
	E15_video_uga,	//1600x1200
	E15_video_hdtv,	//1920x1080 (1080p)
	E15_video_uxga,	//1900x1200
	E15_video_uxgaw,	//1920x1200
	E15_video_2k,	//2048x1152(16:9) 2048x1024(2:1)
	E15_video_qxga,	//2048x1536
	E15_video_qsxga,	//2560x2048
	E15_video_3k,	//3072x1728
	E15_video_quxga,	//3200x2400
	E15_video_quxgaw,//3840x2400
	E15_video_4k,	//4096x2048(2:1) 4096x2304 (16:9)
};

#endif
