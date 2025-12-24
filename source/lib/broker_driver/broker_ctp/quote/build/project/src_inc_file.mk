#源文件所在路径 （目录列表）
PROJECT_SOURCE= ../../src \
                ../../../../inf_ctp/ \
                ../../../../inf_ctp/quote/ \
                ../../../../../../public/day_time_conv/ \



#头文件路径(-I目录)
ifeq ($(api),auth_test)
CTP_INC=../../../../../../../third_part/ctp/v6.6.2_P11/include/
else
CTP_INC=../../../../../../../third_part/ctp/current/include/
endif

PROJECT_INCLUDE= ../../src \
                ../../../../inf_ctp/quote/ \
                ../../../../../../sdk/include/ \
                ../../../../../../public/day_time_conv/ \
		        ../../../../ctrl_inc/ \
                ../../../../../../../third_part/E15_base/include/ \
		 $(CTP_INC)
