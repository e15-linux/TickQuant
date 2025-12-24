
unsigned long YYYYMMDD2Int(const char * date)
{
	unsigned long ret = 0;
	int i;
	for (i = 0; i < 8; i++)
	{
		if( !date[i] )
			return 0;
		ret *= 10;
		ret += date[i] - '0';
	}
	return ret;
}

unsigned long HHMISS2time(const char * timestr) //时分秒
{
	unsigned long ret = 0; //时分秒
	ret += ((timestr[0] - '0') * 10 + (timestr[1] - '0')) * 10000;

	ret += ((timestr[3] - '0') * 10 + (timestr[4] - '0')) * 100;

	ret += ((timestr[6] - '0') * 10 + (timestr[7] - '0'));

	return ret;
}

int diff_time_hhmiss(unsigned int t1, unsigned int t2)
{
	long s1 = (t1 / 10000) * 3600 + ((t1 / 100) % 100) * 60 + t1 % 100;
	long s2 = (t2 / 10000) * 3600 + ((t2 / 100) % 100) * 60 + t2 % 100;
	return s1 - s2;
}
