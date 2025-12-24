fname=$(basename $6)
basename=${fname%.*}

sh_dir="$(cd "$(dirname "$0")" && pwd)"

echo "$7/$basename.d : $6" >> $7/makefile.d
echo "	$sh_dir/depend.generic.sh \"$1\" \"$2\" \"$3\" \"$4\" \"$5\" \"$6\" \"$7\" \"$8\" " >> $7/makefile.d
echo "" >> $7/makefile.d
