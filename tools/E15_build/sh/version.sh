#!/bin/bash

fv=${4//\./,}

echo "FILEVERSION $fv" > $1
echo "BEGIN" >> $1
echo "    BLOCK \"StringFileInfo\"" >> $1
echo "    BEGIN" >> $1
echo "       BLOCK \"080404b0\"" >> $1
echo "       BEGIN" >> $1

echo "VALUE \"ProductName\", \"$2\0\"" >> $1
echo "VALUE \"CompanyName\", \"$3\0\"" >> $1
echo "VALUE \"LegalCopyright\", \"$3\0\"" >> $1
echo "VALUE \"ProductVersion\", \"$6\0\"" >> $1
echo "VALUE \"FileDescription\", \"$2 $5\0\"" >> $1

echo "       END" >> $1
echo "    END" >> $1
echo "    BLOCK \"VarFileInfo\"" >> $1
echo "    BEGIN" >> $1
echo "        VALUE \"Translation\", 0x804, 1200" >> $1
echo "    END" >> $1
echo "END" >> $1

