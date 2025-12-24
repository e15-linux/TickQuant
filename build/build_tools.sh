#!/bin/bash

OLD_DIR="$( pwd )"
echo $OLD_DIR
 
DIR="$(cd "$(dirname "$0")" && pwd)"
 
cd $DIR

build_list="tools/ffv3/"
build_list+=" tools/depth/push/"
build_list+=" tools/depth/copy/"
build_list+=" tools/task2csv/"

for pro in $build_list
do
	echo ""
	echo "----------------------------"
	echo "build  $pro ..."
	../tools/E15_build/make.sh $* ../source/$pro/build/project 
	echo "build  $build ok"
	echo "----------------------------"
	echo ""
done

cd $OLD_DIR
