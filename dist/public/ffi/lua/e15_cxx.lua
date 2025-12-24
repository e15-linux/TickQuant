if E15_cxx_ffi_defined  then
	return
end

E15_cxx_ffi_defined = true;

ffi = require "ffi"

require "ffi_helper"

ffi.cdef[[

typedef struct E15_Object_itf
{
	void * (*Create)(const void * p); //创建一个新对象
	void   (*Delete)(void * o); //删除一个对象
	void   (*Reset)(void * o);	//对象复位
	void   (*Copy)(void * dest ,const void * src); //复制对象obj_itf_src到obj_itf_dest

	int    (*Equal)(const void *a ,const void *b); //判断对象是否相同
	void * (*Dup)(const void * src); //克隆一个对象
	void * (*Owner)(const void * o);//获取对象的所有者
}E15_Object_itf;


typedef struct E15_String_api
{
	int (*EqualCase)(const E15_String * a,const E15_String * b);//不区分大小写的比较
	int (*EqualStr)(const E15_String * a,const char * b,int nocase);//判断对象的值是否与字符串相等，如果nocase为真，则不区分大小写

	E15_String * (*truncate)(E15_String * ,unsigned long len); //字符串截到len长度
	E15_String * (*truncate_tail)(E15_String * ,unsigned long len);//截掉尾部的len长度字符，保留长度为 xx - len
	const char * (*tail)(E15_String * ,unsigned long len);//获取尾部len长度的字符串,相当于 c_str() + (xx - len);

	E15_String * (*Strncpy)(E15_String * , const char * data,unsigned long len);//拷贝最大长度len个字符
	E15_String * (*Strcpy)(E15_String * , const char * data);	//拷贝字符串
	E15_String * (*Strncat)(E15_String * , const char * data,unsigned long len); //追加拷贝最大len个字符
	E15_String * (*Strcat)(E15_String * , const char * data);	//追加拷贝字符串

	void (*Sprintf)(E15_String *,const char * fmt,...);	//格式化数据
	void (*Sprintf_append)(E15_String *,const char * fmt,...);//追加格式化数据
	void (*vSprintf)(E15_String *,const char * fmt,va_list ap);
	void (*vsprintf_append)(E15_String *,const char * fmt,va_list ap);

	E15_String * (*Memcpy)(E15_String * , const char * data,unsigned long len); //拷贝功能
	E15_String * (*Memcat)(E15_String * , const char * data,unsigned long len);

	E15_String * (*insert)(E15_String * obj,unsigned long offset,const char * ,...); //在指定位置格式化插入字符串
	E15_String * (*vinsert)(E15_String * obj,unsigned long offset,const char * ,va_list);

	E15_String * (*insert_char)(E15_String * obj,unsigned long offset,char ch,unsigned long count);//在指定位置插入字符
	E15_String * (*insert_str)(E15_String * obj,unsigned long offset,const char * str,unsigned long len);//在指定位置插入字符串

	E15_String * (*del)(E15_String * obj,unsigned long offset,unsigned long count); //在指定位置删除数据

	E15_String * (*Replace)(E15_String * obj,char ch,char newch); //替换字符
	E15_String * (*addch)(E15_String * obj,char ch);//追加1个字符
	E15_String * (*addnch)(E15_String * obj,char ch,unsigned long count);//追加多个字符

	void (*resize)(E15_String * obj,unsigned long count, int ch_init); //调整字符串长度，如果比原始数据大，则ch为添加的数据值
	char * (*Extend)(E15_String * obj,unsigned int len); //增加len个空间，并返回新增空间位置

	const char * (*c_str)(const E15_String * obj); //获得字符串
	long (*length)(const E15_String * obj); //获得字符串长度

	void (*TrimLeft)(E15_String * obj); //删除前导的空白字符
	void (*TrimRight)(E15_String * obj);//删除尾部的空白字符
	void (*Trim)(E15_String * obj);	//删除前后的空白字符
	unsigned long (*FindLastChar)(const E15_String * obj,char ch);//从尾部逆向开始查找ch,

	//offset为输入输出参数，指定搜索的开始偏移，搜到子串后为字串的开始位子
	const char * (*Find)(const E15_String * obj,unsigned long *offset,const char * substr,unsigned long sublen); //default sublen = 0，从指定位置开始查找字串
	const char * (*FindLast)(const E15_String * obj,unsigned long * offset,const char * substr,unsigned long sublen ); //default sublen = 0，从尾部开始查找字串
	const char * (*MatchBrack)(const E15_String * obj,unsigned long start_offset,const char * begin_flag,const char * end_flag,unsigned long * begin_offset, unsigned long  *end_offset);//匹配括号或者标记

	E15_String * (*Upper)(E15_String * obj); //转换为大写
	E15_String * (*Lower)(E15_String * obj); //转换为小写

	short (*GetAt)(E15_String * obj,unsigned long nIndex) ; //获得指定位置的字符
	void (*SetAt)(E15_String * obj,unsigned long nIndex, char ch); //设置指定位置的字符

	void (*Reverse)(E15_String * obj); //折返字符串

	const char * (*GetQuote)(const E15_String * obj);//获得字符串的引号标记
	void (*SetQuote)(E15_String * obj, char quote[2] ); //设置字符串引号标记, quote[0]开始标记，quote[1]结束标记
	void (*host2net)(E15_String * obj, const char * data,unsigned long len);//网络字节转换并追加到末尾

	E15_String * (*Align)(E15_String * obj,char align_fmt, char filled_char, unsigned long str_length);//对齐

	//时间相关
	E15_String * (*FormatDate)(E15_String * obj,long sec,const char * fmt );//格式化时间,if fmt = 0,default == "yyyy-mm-dd hh:mi:ss"，
	E15_String * (*Append_FormatDate)(E15_String * obj,long sec,const char * fmt );
	long         (*ToTime)(E15_String * obj,const char * fmt ) ;//按照指定格式转化时间

	//字符串与数值的转换，主要是处理配置或者转义字符等情况
	long  long   (*ToInt)(E15_String * obj,int format) ; //字符串转化为数值，10 = DEC,16=HEX,2=BIN
	double       (*ToFloat)(E15_String * obj) ;//转化为浮点
	char         (*ToChar)(E15_String * obj) ;	//转换为字符,支持 10进制，16进制0x??的格式
	long  	     (*GetTimePeriod)(const char * timefmt); //获得时间格式的周期yyyy的周期为年,yyyy-mm周期为月，yyyy-mm-dd 为天等等

	//把rawdata编码为base64格式存放在obj中，
	const char * (*Base64Encode)(E15_String * obj,const char * rawdata,unsigned long len);//编码为base64
	const char * (*Base64Decode)(E15_String * obj,const char * encdata,unsigned long len);//base64解码

	//字符集转换
	int (*utf8_2_unicode_onece)(E15_String * obj, const unsigned char *sraw, unsigned long n);//成功转换一个utf8即停止

	unsigned long (*utf8_2_unicode)(E15_String * obj, const char *s, unsigned long n);
	unsigned long (*unicode_2_utf8) (E15_String * obj, const char *s, unsigned long n);

	unsigned long (*utf8_2_gb18030) (E15_String * obj, const char *s, unsigned long n);
	unsigned long (*gb18030_2_utf8) (E15_String * obj, const char *s, unsigned long n);

	unsigned long (*unicode_2_gb18030) (E15_String * obj, const char *s, unsigned long n);
	unsigned long (*gb18030_2_unicode) (E15_String * obj, const char *s, unsigned long n);

	//快速加密算法
	unsigned long (*enc)(E15_String * obj,const char * data,unsigned long len,const char *key);//加密
	unsigned long (*dec)(E15_String * obj,const char * data,unsigned long len,const char *key);//解密

	unsigned long (*Hash)(E15_String * obj,int caseflag);

	const char * (*E15_64Encode)(E15_String * obj,const char * rawdata,unsigned long len);//编码为base64//不一样的排序
	const char * (*E15_64Decode)(E15_String * obj,const char * encdata,unsigned long len);//base64解码//不一样的排序

	unsigned long (*aes_enc)(E15_String * obj,const char * data,unsigned long len,const char *key,int key_len);//加密
	unsigned long (*aes_dec)(E15_String * obj,const char * data,unsigned long len,const char *key,int key_len);//解密

	const char * (*md5)(E15_String * obj,const char * data,unsigned long len);

	E15_String * (*FormatPrice)(E15_String * obj,long long price,long magnification,int rounded);
	E15_String * (*AppendPrice)(E15_String * obj,long long price,long magnification,int rounded); //追加
	E15_String * (*ReplaceString)(E15_String * obj,const char * old,const char * newstr); //替换字符串

	unsigned long (*rsa_enc)(E15_String * obj,const char * data,unsigned long len,const char *key);//加密
	unsigned long (*rsa_dec)(E15_String * obj,const char * data,unsigned long len,const char *key);//解密
	int (*EqualBin)(const E15_String * a,const char * b,long len,int nocase);
	E15_String * (*truncate_utf8)(E15_String * ,unsigned long len);

	int (*Split)(E15_String * itf,char ch,int chmode,int (*on_item)(int pos,const char * s,int len,void * cbdata),void * cbdata );
	int (*url_encode)(E15_String * itf,const char *src);
	int (*url_decode)(E15_String * itf,const char *src,int src_len,int is_form_data);
	int (*html_escape)(E15_String * itf,const char *src);

	const char * (*sha1)(E15_String * obj,const char * data,unsigned long len);

}E15_String_api;


typedef struct E15_StringArray_api
{
	unsigned long (*Size)(const E15_StringArray * obj);//返回数组大小

	E15_String * (*At)(const E15_StringArray * obj,unsigned long nIndex) ; //返回指定位置的数据，nIndex = 0,返回第一个，-1，返回最后一个，超出范围，返回最后一个
	E15_String * (*Head)(const E15_StringArray * obj) ;//返回第一个,Get的简化
	E15_String * (*Tail)(const E15_StringArray * obj) ;//返回最后一个，Get的简化

	E15_String * (*Set)(E15_StringArray * obj,unsigned long nIndex, const char * newElement,unsigned long len);//Get和memcpy的组合

	E15_String * (*Insert)(E15_StringArray * obj,unsigned long nIndex, const char * newElement, unsigned long nCount);//插入一个
	void (*InsertArray)(E15_StringArray * obj,unsigned long nStartIndex, const E15_StringArray* pNewArray);//插入数组

	E15_String * (*Add)(E15_StringArray * obj,const char * newElement,unsigned long len);//增加一个到最后，如果newElement = NULL,增加一个空串
	E15_String * (*AddString)(E15_StringArray * obj,const E15_String * data);//增加一个到最后，如果data = NULL,增加一个空串
	unsigned long (*Append)(E15_StringArray * obj, const E15_StringArray * src);//拷贝src到obj的末尾

	void (*Remove)(E15_StringArray * obj,unsigned long nIndex, unsigned long nCount);//从指定位置删除nCount个数据
	void (*RemoveTail)(E15_StringArray * obj);//删除最后一个数据
	void (*RemoveAll)(E15_StringArray * obj);//删除所有字符串

	unsigned long (*Split)(E15_StringArray * obj,const char * data,char sep,int conmode);//把字符串data按sep分割成数组，conmode！=0表示如果遇到连续的seq作为一个处理
	unsigned long (*SplitString)(E15_StringArray * obj,E15_String * pdata,char sep,int conmode);//把字符串data按sep分割成数组，conmode！=0表示如果遇到连续的seq作为一个处理

	void (*each)(E15_StringArray * obj,int (*on_string)(E15_String * str,void * param),void * param); //暂不实现

	unsigned long (*Hash)(E15_StringArray * obj,int caseflag);
	E15_String * (*Find)(E15_StringArray * obj,const char * str,long len,int caseflag );
	unsigned long (*SplitBin)(E15_StringArray * obj,const char * data,long data_len,char sep,int conmode);
}E15_StringArray_api;

typedef struct E15_Key_api
{
	//序列化处理
	unsigned long (*Dump)(E15_Key * obj,E15_String * buf);
	unsigned long (*Import)(E15_Key * obj,const char * bytearray,int maxlen);

	unsigned long (*Hash)(E15_Key * obj,int nocase);//计算hash值
	void (*SetNoCase)(E15_Key * obj,int nocase); //设置字符串部分是否区分大小写

	void (*SetS)(E15_Key * obj,const char * skey,int len,int nocase); //设置为字符串key
	void (*SetI)(E15_Key * obj,unsigned int ukey,const char * name);  //设置为整形Key
	void (*SetL)(E15_Key * obj,unsigned long ukey,const char * name); //设置为长整形key
	void (*SetII)(E15_Key * obj,unsigned int hd,unsigned int ld,const char * name);//设置为双int key

	void (*SetIS)(E15_Key * obj,unsigned int ukey,const char * skey,int nocase); //设置字符串+int
	void (*SetLS)(E15_Key * obj,unsigned long ukey,const char * skey,int nocase); //字符串+long
	void (*SetIIS)(E15_Key * obj,unsigned int hd,unsigned int ld,const char * skey,int nocase); //字符串+int+int

	int (*GetType)(E15_Key * obj);

	unsigned int (*GetIH)(E15_Key * obj);
	unsigned int (*GetIL)(E15_Key * obj);
	unsigned long (*GetL)(E15_Key * obj);
	const char * (*GetS)(E15_Key * obj);

	int (*EqualI)(E15_Key * a,unsigned int ukey);
	int (*EqualL)(E15_Key * a,unsigned long ukey);
	int (*EqualII)(E15_Key * a,unsigned int h,unsigned int l);
	int (*EqualS)(E15_Key * a,const char * skey,int nocase);
	int (*EqualLS)(E15_Key * a,unsigned long ukey,const char * skey,int nocase);

	//快速加密算法
	unsigned long (*enc)(E15_Key * obj,const char * data,unsigned long len,E15_String * outbuf);//加密
	unsigned long (*dec)(E15_Key * obj,const char * data,unsigned long len,E15_String * outbuf);//解密
}E15_Key_api;


typedef struct E15_Value_api
{
	unsigned long (*Dump)(const E15_Value * itf,E15_String *buf);
	unsigned long (*Import)(E15_Value * itf,const char * bytearray,int maxlen);

	int (*Type)(const E15_Value * itf);
	void (*Init)(E15_Value * itf,int type);

	void (*SetString)(E15_Value * itf,const char * data,int len);
	void (*SetChar)(E15_Value * itf,const char data);
	void (*SetShort)(E15_Value * itf,const short data);
	void (*SetLong)(E15_Value * itf,const long data);
	void (*SetInt)(E15_Value * itf,const int data);
	void (*SetFloat)(E15_Value * itf,const float data);
	void (*SetDouble)(E15_Value * itf,const double data);
	void (*SetInt64)(E15_Value * itf,const long long data);

	void (*SetUChar)(E15_Value * itf,const unsigned char data);
	void (*SetUShort)(E15_Value * itf,const unsigned short data);
	void (*SetULong)(E15_Value * itf,const unsigned long data);
	void (*SetUInt)(E15_Value * itf,const unsigned int data);

	void (*SetShortArray)(E15_Value * itf,const short * data,int icount);
	void (*SetIntArray)(E15_Value * itf,const int * data,int icount);
	void (*SetLongArray)(E15_Value * itf,const long * data,int icount);
	void (*SetFloatArray)(E15_Value * itf,const float * data,int icount);
	void (*SetDoubleArray)(E15_Value * itf,const double * data,int icount);
	void (*SetUShortArray)(E15_Value * itf,const unsigned short * data,int icount);
	void (*SetUIntArray)(E15_Value * itf,const unsigned int * data,int icount);
	void (*SetULongArray)(E15_Value * itf,const unsigned long * data,int icount);

	void (*SetStringArray)(E15_Value * itf,const E15_StringArray * data);
	void (*SetTable)(E15_Value * itf,const E15_ValueTable * data);
	void (*SetPtr)(E15_Value * itf,const void * ptr);
	void (*SetRef)(E15_Value * itf,const E15_Value * pRealValue);
	void (*SetDate)(E15_Value * itf,const E15_Date * pDate);

	void (*AppendString)(E15_Value * itf,const E15_String * data);
	void (*AppendStringArray)(E15_Value * itf,const E15_StringArray * data);

	void (*AppendShort)(E15_Value * itf,const short data);
	void (*AppendLong)(E15_Value * itf,const long data);
	void (*AppendInt)(E15_Value * itf,const int data);

	void (*AppendUShort)(E15_Value * itf,const unsigned short data);
	void (*AppendULong)(E15_Value * itf,const unsigned long data);
	void (*AppendUInt)(E15_Value * itf,const unsigned int data);

	void (*AppendFloat)(E15_Value * itf,const float data);
	void (*AppendDouble)(E15_Value * itf,const double data);
	void (*AppendBytes)(E15_Value * itf,const char * data,int len);

	//////////////////////////////////////////////////////////////////////////
	char (*GetChar)(const E15_Value * itf);
	short (*GetShort)(const E15_Value * itf);
	int  (*GetInt)(const E15_Value * itf);
	long (*GetLong)(const E15_Value * itf);
	float (*GetFloat)(const E15_Value * itf);
	double (*GetDouble)(const E15_Value * itf);
	long long (*GetInt64)(const E15_Value * itf);

	unsigned char (*GetUChar)(const E15_Value * itf);
	unsigned short (*GetUShort)(const E15_Value * itf);
	unsigned int  (*GetUInt)(const E15_Value * itf);
	unsigned long (*GetULong)(const E15_Value * itf);
	void * (*GetPtr)(const E15_Value * itf);

	char * (*GetBytes)(const E15_Value * itf,unsigned long * length);
	short * (*GetShortArray)(const E15_Value * itf,unsigned long *itemcount);
	int * (*GetIntArray)(const E15_Value * itf,unsigned long * itemcount);
	long * (*GetLongArray)(const E15_Value * itf,unsigned long * itemcount);
	float * (*GetFloatArray)(const E15_Value * itf,unsigned long * itemcount);
	double * (*GetDoubleArray)(const E15_Value * itf,unsigned long * itemcount);

	unsigned short * (*GetUShortArray)(const E15_Value * itf,unsigned long *itemcount);
	unsigned int * (*GetUIntArray)(const E15_Value * itf,unsigned long * itemcount);
	unsigned long * (*GetULongArray)(const E15_Value * itf,unsigned long * itemcount);

	E15_String * (*GetString)(const E15_Value * itf);
	E15_StringArray * (*GetStringArray)(const E15_Value * itf);
	E15_ValueTable *  (*GetValueTable)(const E15_Value * itf);

	E15_Value * (*GetRef)(const E15_Value * itf);
	E15_Date * (*GetDate)(const E15_Value * itf);

	void (*Echo)(const E15_Value * itf,void (*pf)(void *obj,const char * ,...),void * p_obj,int dense);
	void (*Print)(const E15_Value * itf,int quote);

	const char * (*Json_encode)(const E15_Value * itf,E15_String * outstr); //如果outstr == NULL,表示输出到stdout
	int (*Json_decode)(E15_Value * itf,const char * data,int len);

//作为Table容器的快捷操作
	E15_Value * (*SetSS)(E15_Value * itf,const char * skey,const char * value);
	E15_Value * (*SetIS)(E15_Value * itf,unsigned long ukey,const char * value);

	E15_Value * (*SetSI)(E15_Value * itf,const char * skey,long value);
	E15_Value * (*SetII)(E15_Value * itf,unsigned long ukey,long value);

	E15_Value * (*SetPtrS)(E15_Value * itf,const char * skey,void *);
	E15_Value * (*SetPtrI)(E15_Value * itf,unsigned long ukey,void *);

	E15_Value * (*InsertS)(E15_Value * itf,const char * key);
	E15_Value * (*InsertI)(E15_Value * itf,unsigned long ukey);
	E15_Value * (*InsertK)(E15_Value * itf,E15_Key * key);

	E15_Value * (*InsertAt)(E15_Value * itf,int index);
	void (*RemoveAt)(E15_Value * itf,int index);

	void (*ModifyKeyK)(E15_Value * itf,int index,E15_Key * key);
	void (*ModifyKeyS)(E15_Value * itf,int index,const char * key);
	void (*ModifyKeyI)(E15_Value * itf,int index,unsigned long key);

	E15_Value * (*ValueK)(const E15_Value * itf,E15_Key * );
	E15_Value * (*ValueS)(const E15_Value * itf,const char *);
	E15_Value * (*ValueI)(const E15_Value * itf,unsigned long ukey);

	void * (*PtrK)(const E15_Value * itf,E15_Key * );
	void * (*PtrS)(const E15_Value * itf,const char *);
	void * (*PtrI)(const E15_Value * itf,unsigned long ukey);

	char * (*BytesK)(const E15_Value * itf,E15_Key * ,unsigned long * length );
	union
	{
		char * (*BytesS)(const E15_Value * itf,const char *,unsigned long * length );
		char * (*GetData)(const E15_Value * itf,const char *,unsigned long * length );
	};
	char * (*BytesI)(const E15_Value * itf,unsigned long ukey,unsigned long * length);

	unsigned long (*BaseK)(const E15_Value * itf,E15_Key * );
	unsigned long (*BaseS)(const E15_Value * itf,const char *);
	unsigned long (*BaseI)(const E15_Value * itf,unsigned long ukey);

	long long (*Int64K)(const E15_Value * itf,E15_Key * );
	long long (*Int64S)(const E15_Value * itf,const char *);
	long long (*Int64I)(const E15_Value * itf,unsigned long ukey);

	E15_Value * (*First)(const E15_Value * itf,E15_Key **) ;
	E15_Value * (*Next)(const E15_Value * itf,E15_Key **) ;
	E15_Value * (*At)(const E15_Value * itf,int index,E15_Key **) ;

	void (*RemoveK)(E15_Value * itf,E15_Key *);
	void (*RemoveS)(E15_Value * itf,const char * key);
	void (*RemoveI)(E15_Value * itf,unsigned long ukey);
	void (*RemoveAll)(E15_Value * itf);

	unsigned long (*Count)(const E15_Value * itf);
	int (*Load_JsonFile)(E15_Value * itf,const char * file_name);
	const char * (*Format)(E15_Value * itf,E15_String *s,int quote);
	int (*RealType)(const E15_Value * itf);
	void (*CaseFlag)(E15_Value * itf,int cf);

	void (*SetFmt)(E15_Value * itf,const char * fmt,...);
	void (*SetFmtV)(E15_Value * itf,const char * fmt,va_list ap);

	E15_Value * (*FmtSS)(E15_Value * itf,const char * skey,const char * fmt,...);
	E15_Value * (*FmtIS)(E15_Value * itf,unsigned long ukey,const char *fmt,...);
	E15_Value * (*vFmtSS)(E15_Value * itf,const char * skey,const char * fmt,va_list ap);
	E15_Value * (*vFmtIS)(E15_Value * itf,unsigned long ukey,const char *fmt,va_list ap);

	//强制字符转义
	const char * (*Json_encode_escape)(const E15_Value * itf,E15_String * outstr); //如果outstr == NULL,表示输出到stdout

	void (*AppendString2)(E15_Value * itf,const char * data,int len);
	E15_Value * (*ValueS2)(const E15_Value * itf,const char *,int len);

	void (*each)(const E15_Value * itf,int (*f)(E15_Key *,E15_Value *,void *),void * params );
	const char * (*toUrl)(const E15_Value * itf,E15_String * s);
	E15_Value * (*SetSDbl)(E15_Value * itf,const char * skey,double value);
	E15_Value * (*SetSChar)(E15_Value * itf,const char * skey,char value);
}E15_Value_api;


typedef struct E15_Queue_Api
{
    E15_QueueItem * (*CreateItem)(int data_size);

	void (*QSort)(E15_Queue *, int (*)(void * obj1, void * obj2,void * param) ,void * compare_param );
	//获得队列大小
	unsigned long (*Count)(E15_Queue * );
	//删除所有队列元素
	void (*RemoveAll)(E15_Queue * );

	//等待队列可用,>0 队列可用
	int (*Wait)(E15_Queue * ,unsigned long ms);//等待队列有元素
	//设置队列可用信号
	void (*Set)(E15_Queue * ); //触发等待返回

	//在指定位置插入数据，0表示在队列头，-1表示队尾，其他为队列中的位置，如果order_index >= 队列元素量，则插入队尾
	E15_QueueItem * (*InsertAt)(E15_Queue*,E15_QueueItem *item,unsigned long z_order_index);
	//InsertAt的特殊参数函数
	E15_QueueItem * (*PutHead)(E15_Queue * ,E15_QueueItem *item);
	E15_QueueItem * (*PutTail)(E15_Queue* ,E15_QueueItem *item);

	//获取指定位置的队列元素，0表示在队列头，-1表示队尾，其他为队列中的位置，如果order_index >= 队列元素量，返回NULL
	E15_QueueItem * (*At)(E15_Queue *,unsigned long z_order_index,unsigned long waitTime_ms );
	E15_QueueItem * (*Head)(E15_Queue * ,unsigned long waitTime_ms);
	E15_QueueItem * (*Tail)(E15_Queue * ,unsigned long waitTime_ms);

	//获得指定位置元素并且从队列移除该元素
	E15_QueueItem * (*RemoveAt)(E15_Queue * ,unsigned long z_order_index,unsigned long waitTime_ms);
	E15_QueueItem * (*RemoveHead)(E15_Queue * ,unsigned long waitTime_ms);
	E15_QueueItem * (*RemoveTail)(E15_Queue * ,unsigned long waitTime_ms);
	E15_QueueItem * (*RemoveHead2)(E15_Queue * ,unsigned long waitTime_ms,unsigned long *cnt);

	void (*ToTail)(E15_QueueItem *);
	void (*ToHead)(E15_QueueItem *);
	E15_QueueItem * (*Next)(E15_QueueItem *);
	E15_QueueItem * (*Pre)(E15_QueueItem *);
	void (*Remove)(E15_QueueItem *);
}E15_Queue_Api;

typedef struct E15_Value_ext_api
{
	void (*json_decode)(E15_Value * v,E15_String * s);
	E15_Value * (*Append)(E15_Value * target);
	void (*AppendVal)(E15_Value * target,E15_Value * data);
	E15_Value * (*InsertS)(E15_Value * target,const char * name,E15_Value * data);
	E15_Value * (*InsertI)(E15_Value * v,long index,E15_Value * i);
	E15_Value * (*InsertAt)(E15_Value * target,int pos,E15_Value * data);
	void (*SetRef)(E15_Value * target,const char * name,E15_Value * data);

	void (*SetChar)(E15_Value * v,const char * name,char i);
	void (*SetInt)(E15_Value * v,const char * name,long i);
	void (*SetInt64)(E15_Value * v,const char * name,long long i);
	void (*SetDouble)(E15_Value * v,const char * name,double i);
	union
	{
		void (*SetFmt)(E15_Value * v,const char * name,const char * fmt,...);
		void (*SetString)(E15_Value * v,const char * name,const char * fmt,...);
	};

	char (*GetChar)(E15_Value * target,const char * name);
	long (*GetInt)(E15_Value * target,const char * name);
	long long (*GetInt64)(E15_Value * target,const char * name);
	double (*GetDouble)(E15_Value * target,const char * name);
	union
	{
		const char * (*GetBytes)(E15_Value * target,const char * name);
		const char * (*GetData)(E15_Value * target,const char * name);
	};
	E15_String * (*GetString)(E15_Value * target,const char * name);
	E15_Value * (*At)(const E15_Value * itf,int index) ;
	E15_Value * (*AppendI)(E15_Value * v,long long data);
	E15_Value * (*FmtPrice)(E15_Value * v,long long price,long magnification,int rounded);
	E15_Value * (*AppendPrice)(E15_Value * v,long long price,long magnification,int rounded);

	void (*CopyBytes)(E15_Value * target,const char * name,void * buffer,long size);
	void (*CopyString)(E15_Value * target,const char * name,void * buffer,long size);

}E15_Value_ext_api;

typedef struct E15_String_ext_api
{
	const char * (*AES_Enc)(E15_String * itf,E15_Value * aes_info);
	const char * (*AES_Dec)(E15_String * itf,E15_Value * aes_info);
	const char * (*Zip)(int method,E15_String * s,const char * data,long len);
	const char * (*UnZip)(int method,E15_String * s,const char * data,long len);
	const char * (*MD5)(E15_String * itf,E15_String * data);
	void 	(*Printf)(E15_String * itf);
}E15_String_ext_api;

typedef struct E15_Object_ext_api
{
	E15_String * (*CreateString)();
	E15_Value * (*CreateValue)();
	E15_Queue * (*CreateQueue)(int thread_safe);
	void (*Reset)(void * v);
	void (*Delete)(void * v);
}E15_Object_ext_api;

typedef struct E15_cxx_ext_api
{
	//扩展的函数，方便脚本使用
	E15_Object_ext_api * o;
	E15_String_ext_api * s;
	E15_Value_ext_api * v;
}E15_cxx_ext_api;

typedef struct E15_cxx_Api
{
	E15_cxx_ext_api * ext;
	struct
	{
		E15_Object_itf * oitf;
		E15_String_api * api;
	}str;
	struct
	{
		E15_Object_itf * oitf;
		E15_StringArray_api * api;
	}sa;
	struct
	{
		E15_Object_itf * oitf;
		E15_Key_api * api;
	}key;
	struct
	{
		E15_Object_itf * oitf;
		E15_Value_api * api;
	}value;
	struct
	{
		E15_Object_itf * oitf;
		E15_Queue_Api * api;
	}queue;
}E15_cxx_Api;

]]