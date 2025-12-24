if [ $# -eq 0 ];
then
    echo "请指定编译平台类型 linux | win32 | win64"
    exit
fi

#make broker=ctp api=auth_test -C $1
make broker=ctp api=auth_work -C $1
make broker=simnow api=api -C $1
make broker=rhzg api=api -C $1
make broker=rhzg_IB api=api -C $1
