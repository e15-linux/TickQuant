CODE_TYPE=standar
IOS_FLAG=-D_IOS

ifeq ($(bitcode),yes)
CODE_TYPE=bitcode
IOS_FLAG=-fembed-bitcode 
endif