#源文件所在路径 （目录列表）
PROJECT_SOURCE= ../../src \
                ../../../../inf_ctp/ \
                ../../../../inf_ctp/trade/ \
                ../../../../../../public/day_time_conv/ \

#头文件路径(-I目录)
ifeq ($(api),gmssl)
CTP_INC=../../../../../../../third_part/ctp/v6.6.2_P11/include/
else
CTP_INC=../../../../../../../third_part/ctp/current/include/
endif

LoginSMField := $(shell grep -q "struct CThostFtdcReqUserLoginSMField" "$(CTP_INC)/ThostFtdcUserApiStruct.h" && echo 1 || echo 0)

PROJECT_INCLUDE=../../src \
                ../../../../inf_ctp/trade/ \
                ../../../../../../sdk/include/ \
                ../../../../../../public/day_time_conv/ \
		../../../../ctrl_inc/ \
                ../../../../../../../third_part/E15_base/include/ \
		$(CTP_INC)
