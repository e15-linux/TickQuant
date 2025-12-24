bn=$(basename $1)

if [[ $bn =~ ^moc_.* ]]; then
    exit 0
fi

qobj=`grep Q_OBJECT $1`
if [ -n "$qobj" ]; then
	echo $1
fi
