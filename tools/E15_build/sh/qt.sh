#首先找到.cpp  .ui 和包含Q_OBJECT的.h文件
if [ -z $2 ] ; then
	exit 0;
fi

cc=$1
qt_obj=$2
depend_x=$3
qt5_bin=$4
qt5_sys=$5
out=$6
prj_inc=$7
dir_list=$8
def=$9

QT_FORMS= 
QT_MOC=
QT_QRC=

echo "dir_list= [$dir_list]"

for i in $dir_list ;
do

data=`find $i -maxdepth 1 -name *.ui`
QT_FORMS="${QT_FORMS} ${data}"

sh_dir="$(cd "$(dirname "$0")" && pwd)"
echo "find $i -maxdepth 1 -name *.h -exec $sh_dir/qobject.sh {}"
data=`find $i -maxdepth 1 -name *.h -exec $sh_dir/qobject.sh {} \;`
QT_MOC="${QT_MOC} ${data}"

data=`find $i -maxdepth 1 -name *.qrc`
QT_QRC="${QT_QRC} ${data}"

done

#echo $QT_FORMS
#echo $QT_MOC
#echo $QT_QRC

echo "!!!!!!debug $out/qt/"

mkdir -p $out/qt/

QT_DEFINES="-DQT_DEPRECATED_WARNINGS -DQT_NO_DEBUG -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB"
#首先生成moc_predefs.h文件

echo "$out/qt/moc_predefs.h: $qt5_sys/mkspecs/features/data/dummy.cpp" > $depend_x
echo "	$cc -pipe -O2 -std=gnu++11 -Wall -W -dM -E -o $out/qt/moc_predefs.h $qt5_sys/mkspecs/features/data/dummy.cpp" >> $depend_x



#生成uic文件
for uic in $QT_FORMS;
do
fname=$(basename $uic)
bn=${fname%.*}

echo "" >> $depend_x
echo "$out/qt/ui_$bn.h : $uic" >> $depend_x
echo "	$qt5_bin/uic $uic -o $out/qt/ui_$bn.h" >> $depend_x

done

#资源文件
for qrc in $QT_QRC;
do
fname=$(basename $qrc)
bn=${fname%.*}
echo "" >> $depend_x
echo "$out/qt/qrc_$bn.cpp : $qrc" >> $depend_x
echo "	$qt5_bin/rcc -name $bn $qrc -o $out/qt/qrc_$bn.cpp" >> $depend_x
done

#moc文件

echo $qt5_bin/moc

for moc in $QT_MOC;
do
fname=$(basename $moc)
bn=${fname%.*}
echo "" >> $depend_x
echo "$out/qt/moc_$bn.cpp : $moc" >> $depend_x
echo "	$qt5_bin/moc $QT_DEFINES --include $out/qt/moc_predefs.h -I$qt5_sys/mkspecs/linux-g++ $prj_inc  $moc -o $out/qt/moc_$bn.cpp" >> $depend_x
done

#.o
for qrc in $QT_QRC;
do
fname=$(basename $qrc)
bn=${fname%.*}
echo "" >> $depend_x
echo "$out/qt/qrc_$bn.o : $out/qt/qrc_$bn.cpp " >> $depend_x
echo "	$cc $prj_inc $def -c \$< -o \$@ " >> $depend_x
done

for moc in $QT_MOC;
do
fname=$(basename $moc)
bn=${fname%.*}
echo "" >> $depend_x
echo " $out/qt/moc_$bn.o :  $out/qt/moc_$bn.cpp " >> $depend_x
echo "	$cc $prj_inc $def -fPIC -c \$< -o \$@ " >> $depend_x
done

echo "" >> $depend_x
