#!/bin/bash
OLD_DIR="$( pwd )"
echo $OLD_DIR
 
DIR="$(cd "$(dirname "$0")" && pwd)"
 
cd $DIR

build_list="  lib/instrument/"
build_list+=" lib/gm_helper/"
build_list+=" lib/broker_driver/broker_ctrl/"
build_list+=" lib/store_history/zip_base/"
build_list+=" modules/dia/"
build_list+=" lib/trade_limit/"
build_list+=" lib/store_history/trade_record/"
build_list+=" lib/store_history/store_csv/"
build_list+=" lib/store_history/store_distributed/"
build_list+=" lib/store_history/zip_mysql/"
build_list+=" lib/store_history/zip_sqlite/"

for pro in $build_list
do
	echo ""
	echo "----------------------------"
	echo "build  $pro ..."
	../tools/E15_build/make.sh ../source/$pro/build/project $*
	echo "build  $pro ok"
	echo "----------------------------"
	echo ""
done


../tools/E15_build/make.sh $* broker=ctp api=auth_work ../source/lib/broker_driver/broker_ctp/quote/build/project
../tools/E15_build/make.sh $* broker=ctp api=auth_work ../source/lib/broker_driver/broker_ctp/trade/build/project

../tools/E15_build/make.sh $* broker=simnow api=auth_work ../source/lib/broker_driver/broker_ctp/quote/build/project
../tools/E15_build/make.sh $* broker=simnow api=auth_work ../source/lib/broker_driver/broker_ctp/trade/build/project

../tools/E15_build/make.sh $* broker=ctp api=gmssl ../source/lib/broker_driver/broker_ctp/quote/build/project
../tools/E15_build/make.sh $* broker=ctp api=gmssl ../source/lib/broker_driver/broker_ctp/trade/build/project

cd $OLD_DIR
