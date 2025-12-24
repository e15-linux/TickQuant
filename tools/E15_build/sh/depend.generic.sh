fname=$(basename $6)
basename=${fname%.*}
extention=${fname##*.}


debug=
debug_def=

if [ $8 = "debug" ];then
	debug="-g"
	debug_def="-DDEBUG \$(PROJECT_DEF_DEBUG)"
else
	debug="-O3"
	debug_def="\$(PROJECT_DEF_RELEASE)"
fi

cc="PROJECT_CXX"
cc_flag="PRO_CXX_FLAGS"
data=

sh_dir="$(cd "$(dirname "$0")" && pwd)"

if [ $extention = "c" ];then
	cc_flag="PRO_CC_FLAGS"
	cc="PROJECT_CC"
	debug_def="\$(PROJECT_DEF_DEBUG)"
	data=`$1 $3 -MM $6`
elif [ $extention = "rc" ];then
	cc="PROJECT_RC"
elif [ $extention = "rc2" ];then
	cc="PROJECT_RC"
else
	data=`$2 $4 -MM $6`
fi


if [ $extention = "rc" ];then
	echo "$7/$basename.o : $sh_dir/../public/$basename.rc"   > $7/$basename.d
	echo "	\$(PROJECT_RC) -I\$(PRO_OUT_PATH)/ver -J rc -O coff -i \$< -o \$@"   >> $7/$basename.d
elif [ $extention = "rc2" ];then
	echo "$7/$basename.o : $sh_dir/../public/$basename.rc"   > $7/$basename.d
	echo "	\$(PROJECT_RC) -I\$(PRO_OUT_PATH)/ver -J rc -O coff -i \$< -o \$@"   >> $7/$basename.d
elif [ -z "$data" ];then
	echo "依赖文件检查错误 for $6"
else
	echo "$7/$data"   > $7/$basename.d
	echo "	\$($cc) \$($cc_flag) $debug_def $debug -c \$< -o \$@" >> $7/$basename.d
fi
