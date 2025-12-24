path=`pwd`
cd $1
ln -sf $2 $3
ln -sf $3 $4
if [ $# -gt 4 ] ;
then
	rm -f $5
	ln -sf $4 $5
fi

cd $path
