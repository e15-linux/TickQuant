#!/bin/sh

#export LD_LIBRARY_PATH=/data/gcc/lib/:/opt/rh/devtoolset-3/root/lib64/
export GCC_COLORS='error=01;31:warning=01;35:note=01;36:caret=01;32:locus=01:quote=01'

real_path=$(readlink -fn "$0")

DIR="$(cd "$(dirname "$real_path")" && pwd)"
PROJECT=
param=
target=linux

# 指定工程目录必须包括
# project.mk
# src_inc_file.mk
# 文件

is_e15_project()
{
	if [ ! -d $1 ] ; then
	    return 0
	fi
	if [ ! -f "$1/project.mk" ] ; then
	    return 0
	fi
	if [ ! -f "$1/src_inc_file.mk" ] ; then
	    return 0
	fi

	return 1
}

thread_cnt=1

SHORTOPTS="j:p:"
LONGOPTS="jthread:project"
ARGS=$(getopt --options $SHORTOPTS  \
  --longoptions $LONGOPTS -- "$@" )

eval set -- "$ARGS"

ext=

while true;
do
    case $1 in
        -j|--jthread)
              thread_cnt=$2
           shift 2
           ;;
		-p|--project)
				PROJECT=$2
			shift 2
			;;
        --)
                shift
        ;;
        *)
           ext="$ext $@"
           shift
           break
           ;;
    esac
done

#遍历参数
for i in $ext ;
do
#首先判断是否为工程目录
	is_e15_project $i
	if [ $? -eq 1 ] ; then
		#当前参数为工程配置目录
		PROJECT=$i
		continue
	fi
	if [ -d $DIR/platform/$i ] ; then
		target=$i
		continue;
	fi
	param="$param $i"
done

if [ -z $PROJECT ] ; then
    echo "$PROJECT"
    echo "请指定有效的项目编译参数目录"
    echo "$0 [options] ... [项目参数目录project]"
    exit
fi

PRO_DIR="$(cd "$PROJECT" && pwd)"

#echo "make e15_target=$target e15_tool=$DIR $param -C $PRO_DIR -f $DIR/platform/$target/makefile"
make e15_target=$target e15_tool=$DIR thread=$thread_cnt $param -C $PRO_DIR -f $DIR/platform/$target/makefile
