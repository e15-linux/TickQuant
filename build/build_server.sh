#!/bin/bash

OLD_DIR="$( pwd )"
echo $OLD_DIR
 
DIR="$(cd "$(dirname "$0")" && pwd)"
 
cd $DIR

build_list="server/quote_server/"
build_list+=" server/trade_server/"
build_list+=" server/strategy_server/"
build_list+=" server/dia_server/"
build_list+=" server/dia_proxy/"
build_list+=" server/admin_gw/"
build_list+=" server/dia_agw/"


for pro in $build_list
do
	echo ""
	echo "----------------------------"
	echo "build  $pro ..."
	../tools/E15_build/make.sh $* ../source/$pro/build/project 
	echo "buid  $pro ok"
	echo "----------------------------"
	echo ""
done

cd $OLD_DIR
