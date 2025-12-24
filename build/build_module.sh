#!/bin/bash

OLD_DIR="$( pwd )"
echo $OLD_DIR
 
DIR="$(cd "$(dirname "$0")" && pwd)"
 
cd $DIR

DATA_PLUGIN_LIST="kline shuttle brick brick_p brick2 staff tick "
TAG_PLUGIN_LIST="kavg cmi pbx epbx rsi wr eavg KAvgTriangle vix vix2 "
TAG_PLUGIN_LIST+=" twist/bi twist/dpo twist/segments "
TAG_PLUGIN_LIST+=" bear3/cpoint bear3/bi bear3/tri bear3/BackStroke bear3tri "

for pn in $DATA_PLUGIN_LIST;
do
../tools/E15_build/make.sh $* dia_type=data plugin=$pn ../source/modules/dia/build/plugins
done

for pn in $TAG_PLUGIN_LIST;
do
../tools/E15_build/make.sh $* dia_type=tag plugin=$pn ../source/modules/dia/build/plugins
done

../tools/E15_build/make.sh $* ../source/modules/draw_dia/build/project
../tools/E15_build/make.sh $* ../source/modules/trade/build/project
../tools/E15_build/make.sh $* ../source/modules/strategy/build/project
../tools/E15_build/make.sh $* ../source/strategy/script/build/project/

cd $OLD_DIR
