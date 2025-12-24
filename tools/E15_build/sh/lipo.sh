#!/bin/bash
#$(e15_tool)/sh/lipo.sh $(OBJ_PATH) $(CODE_TYPE) $(PROJECT_BASENAME) lib$(PROJECT_BASENAME)-$(PROJECT_VERSION).a

mkdir -p $1/sdk/$2

flist=""
for arch in $1/lib/$2/$3/*
do
	flist="$flist $arch/$4"
done

rm -f $1/sdk/$2/$4
lipo -create -output $1/sdk/$2/$4 $flist

