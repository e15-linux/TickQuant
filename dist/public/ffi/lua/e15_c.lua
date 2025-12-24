if E15_c_ffi_defined  then
	return
end

E15_c_ffi_defined = true;

ffi = require "ffi"

require "ffi_helper"

ffi.cdef[[

typedef struct E15_object_itf
{
	void * (*Create)(const void * p); //创建一个新对象
	void   (*Delete)(void * o); //删除一个对象
	void   (*Reset)(void * o);	//对象复位
	void   (*Copy)(void * dest ,const void * src); //复制对象obj_itf_src到obj_itf_dest

	int    (*Equal)(const void *a ,const void *b); //判断对象是否相同
	void * (*Dup)(const void * src); //克隆一个对象
	void * (*Owner)(const void * o);//获取对象的所有者
}E15_object_itf;

typedef struct E15_string_api
{
	int (*EqualCase)(const E15_string * a,const E15_string * b);//不区分大小写的比较
	int (*EqualStr)(const E15_string * a,const char * b,int nocase);//判断对象的值是否与字符串相等，如果nocase为真，则不区分大小写

	E15_string * (*truncate)(E15_string * ,unsigned long len); //字符串截到len长度
	E15_string * (*truncate_tail)(E15_string * ,unsigned long len);//截掉尾部的len长度字符，保留长度为 xx - len
	const char * (*tail)(E15_string * ,unsigned long len);//获取尾部len长度的字符串,相当于 c_str() + (xx - len);

	E15_string * (*Strncpy)(E15_string * , const char * data,unsigned long len);//拷贝最大长度len个字符
	E15_string * (*Strcpy)(E15_string * , const char * data);	//拷贝字符串
	E15_string * (*Strncat)(E15_string * , const char * data,unsigned long len); //追加拷贝最大len个字符
	E15_string * (*Strcat)(E15_string * , const char * data);	//追加拷贝字符串

	void (*Sprintf)(E15_string *,const char * fmt,...);	//格式化数据
	void (*Sprintf_append)(E15_string *,const char * fmt,...);//追加格式化数据
	void (*vSprintf)(E15_string *,const char * fmt,va_list ap);
	void (*vsprintf_append)(E15_string *,const char * fmt,va_list ap);

	E15_string * (*Memcpy)(E15_string * , const char * data,unsigned long len); //拷贝功能
	E15_string * (*Memcat)(E15_string * , const char * data,unsigned long len);

	E15_string * (*insert)(E15_string * obj,unsigned long offset,const char * ,...); //在指定位置格式化插入字符串
	E15_string * (*vinsert)(E15_string * obj,unsigned long offset,const char * ,va_list);

	E15_string * (*insert_char)(E15_string * obj,unsigned long offset,char ch,unsigned long count);//在指定位置插入字符
	E15_string * (*insert_str)(E15_string * obj,unsigned long offset,const char * str,unsigned long len);//在指定位置插入字符串

	E15_string * (*del)(E15_string * obj,unsigned long offset,unsigned long count); //在指定位置删除数据

	E15_string * (*Replace)(E15_string * obj,char ch,char newch); //替换字符
	E15_string * (*addch)(E15_string * obj,char ch);//追加1个字符
	E15_string * (*addnch)(E15_string * obj,char ch,unsigned long count);//追加多个字符

	void (*resize)(E15_string * obj,unsigned long count, int ch_init); //调整字符串长度，如果比原始数据大，则ch为添加的数据值
	char * (*Extend)(E15_string * obj,unsigned int len); //增加len个空间，并返回新增空间位置

	const char * (*c_str)(const E15_string * obj); //获得字符串
	long (*length)(const E15_string * obj); //获得字符串长度

	void (*TrimLeft)(E15_string * obj); //删除前导的空白字符
	void (*TrimRight)(E15_string * obj);//删除尾部的空白字符
	void (*Trim)(E15_string * obj);	//删除前后的空白字符
	unsigned long (*FindLastChar)(const E15_string * obj,char ch);//从尾部逆向开始查找ch,

	//offset为输入输出参数，指定搜索的开始偏移，搜到子串后为字串的开始位子
	const char * (*Find)(const E15_string * obj,unsigned long *offset,const char * substr,unsigned long sublen); //default sublen = 0，从指定位置开始查找字串
	const char * (*FindLast)(const E15_string * obj,unsigned long * offset,const char * substr,unsigned long sublen ); //default sublen = 0，从尾部开始查找字串
	const char * (*MatchBrack)(const E15_string * obj,unsigned long start_offset,const char * begin_flag,const char * end_flag,unsigned long * begin_offset, unsigned long  *end_offset);//匹配括号或者标记

	E15_string * (*Upper)(E15_string * obj); //转换为大写
	E15_string * (*Lower)(E15_string * obj); //转换为小写

	short (*GetAt)(E15_string * obj,unsigned long nIndex) ; //获得指定位置的字符
	void (*SetAt)(E15_string * obj,unsigned long nIndex, char ch); //设置指定位置的字符

	void (*Reverse)(E15_string * obj); //折返字符串

	const char * (*GetQuote)(const E15_string * obj);//获得字符串的引号标记
	void (*SetQuote)(E15_string * obj, char quote[2] ); //设置字符串引号标记, quote[0]开始标记，quote[1]结束标记
	void (*host2net)(E15_string * obj, const char * data,unsigned long len);//网络字节转换并追加到末尾

	E15_string * (*Align)(E15_string * obj,char align_fmt, char filled_char, unsigned long str_length);//对齐

	//时间相关
	E15_string * (*FormatDate)(E15_string * obj,long sec,const char * fmt );//格式化时间,if fmt = 0,default == "yyyy-mm-dd hh:mi:ss"，
	E15_string * (*Append_FormatDate)(E15_string * obj,long sec,const char * fmt );
	long         (*ToTime)(E15_string * obj,const char * fmt ) ;//按照指定格式转化时间

	//字符串与数值的转换，主要是处理配置或者转义字符等情况
	long  long   (*ToInt)(E15_string * obj,int format) ; //字符串转化为数值，10 = DEC,16=HEX,2=BIN
	double       (*ToFloat)(E15_string * obj) ;//转化为浮点
	char         (*ToChar)(E15_string * obj) ;	//转换为字符,支持 10进制，16进制0x??的格式
	long  	     (*GetTimePeriod)(const char * timefmt); //获得时间格式的周期yyyy的周期为年,yyyy-mm周期为月，yyyy-mm-dd 为天等等

	//把rawdata编码为base64格式存放在obj中，
	const char * (*Base64Encode)(E15_string * obj,const char * rawdata,unsigned long len);//编码为base64
	const char * (*Base64Decode)(E15_string * obj,const char * encdata,unsigned long len);//base64解码

	//字符集转换
	int (*utf8_2_unicode_onece)(E15_string * obj, const unsigned char *sraw, unsigned long n);//成功转换一个utf8即停止

	unsigned long (*utf8_2_unicode)(E15_string * obj, const char *s, unsigned long n);
	unsigned long (*unicode_2_utf8) (E15_string * obj, const char *s, unsigned long n);

	unsigned long (*utf8_2_gb18030) (E15_string * obj, const char *s, unsigned long n);
	unsigned long (*gb18030_2_utf8) (E15_string * obj, const char *s, unsigned long n);

	unsigned long (*unicode_2_gb18030) (E15_string * obj, const char *s, unsigned long n);
	unsigned long (*gb18030_2_unicode) (E15_string * obj, const char *s, unsigned long n);

	//快速加密算法
	unsigned long (*enc)(E15_string * obj,const char * data,unsigned long len,const char *key);//加密
	unsigned long (*dec)(E15_string * obj,const char * data,unsigned long len,const char *key);//解密

	unsigned long (*Hash)(E15_string * obj,int caseflag);

	const char * (*E15_64Encode)(E15_string * obj,const char * rawdata,unsigned long len);//编码为base64//不一样的排序
	const char * (*E15_64Decode)(E15_string * obj,const char * encdata,unsigned long len);//base64解码//不一样的排序

	unsigned long (*aes_enc)(E15_string * obj,const char * data,unsigned long len,const char *key,int key_len);//加密
	unsigned long (*aes_dec)(E15_string * obj,const char * data,unsigned long len,const char *key,int key_len);//解密

	const char * (*md5)(E15_string * obj,const char * data,unsigned long len);

	E15_string * (*FormatPrice)(E15_string * obj,long long price,long magnification,int rounded);
	E15_string * (*AppendPrice)(E15_string * obj,long long price,long magnification,int rounded); //追加
	E15_string * (*ReplaceString)(E15_string * obj,const char * old,const char * newstr); //替换字符串

	unsigned long (*rsa_enc)(E15_string * obj,const char * data,unsigned long len,const char *key);//加密
	unsigned long (*rsa_dec)(E15_string * obj,const char * data,unsigned long len,const char *key);//解密
	int (*EqualBin)(const E15_string * a,const char * b,long len,int nocase);
	E15_string * (*truncate_utf8)(E15_string * ,unsigned long len);

	int (*Split)(E15_string * itf,char ch,int chmode,int (*on_item)(int pos,const char * s,int len,void * cbdata),void * cbdata );
	int (*url_encode)(E15_string * itf,const char *src);
	int (*url_decode)(E15_string * itf,const char *src,int src_len,int is_form_data);
	int (*html_escape)(E15_string * itf,const char *src);

	const char * (*sha1)(E15_string * obj,const char * data,unsigned long len);

}E15_string_api;

typedef struct E15_string_array_api
{
	unsigned long (*Size)(const E15_string_array * obj);//返回数组大小

	E15_string * (*At)(const E15_string_array * obj,unsigned long nIndex) ; //返回指定位置的数据，nIndex = 0,返回第一个，-1，返回最后一个，超出范围，返回最后一个
	E15_string * (*Head)(const E15_string_array * obj) ;//返回第一个,Get的简化
	E15_string * (*Tail)(const E15_string_array * obj) ;//返回最后一个，Get的简化

	E15_string * (*Set)(E15_string_array * obj,unsigned long nIndex, const char * newElement,unsigned long len);//Get和memcpy的组合

	E15_string * (*Insert)(E15_string_array * obj,unsigned long nIndex, const char * newElement, unsigned long nCount);//插入一个
	void (*InsertArray)(E15_string_array * obj,unsigned long nStartIndex, const E15_string_array* pNewArray);//插入数组

	E15_string * (*Add)(E15_string_array * obj,const char * newElement,unsigned long len);//增加一个到最后，如果newElement = NULL,增加一个空串
	E15_string * (*AddString)(E15_string_array * obj,const E15_string * data);//增加一个到最后，如果data = NULL,增加一个空串
	unsigned long (*Append)(E15_string_array * obj, const E15_string_array * src);//拷贝src到obj的末尾

	void (*Remove)(E15_string_array * obj,unsigned long nIndex, unsigned long nCount);//从指定位置删除nCount个数据
	void (*RemoveTail)(E15_string_array * obj);//删除最后一个数据
	void (*RemoveAll)(E15_string_array * obj);//删除所有字符串

	unsigned long (*Split)(E15_string_array * obj,const char * data,char sep,int conmode);//把字符串data按sep分割成数组，conmode！=0表示如果遇到连续的seq作为一个处理
	unsigned long (*SplitString)(E15_string_array * obj,E15_string * pdata,char sep,int conmode);//把字符串data按sep分割成数组，conmode！=0表示如果遇到连续的seq作为一个处理

	void (*each)(E15_string_array * obj,int (*on_string)(E15_string * str,void * param),void * param);

	unsigned long (*Hash)(E15_string_array * obj,int caseflag);
	E15_string * (*Find)(E15_string_array * obj,const char * str,long len,int caseflag );
	unsigned long (*SplitBin)(E15_string_array * obj,const char * data,long data_len,char sep,int conmode);
}E15_string_array_api;

typedef enum E15_key_type E15_key_type;

typedef struct E15_key_api
{
	//序列化处理
	unsigned long (*Dump)(E15_key * obj,E15_string * buf);
	unsigned long (*Import)(E15_key * obj,const char * bytearray,int maxlen);

	unsigned long (*Hash)(E15_key * obj,int nocase);//计算hash值
	void (*SetNoCase)(E15_key * obj,int nocase); //设置字符串部分是否区分大小写

	void (*SetS)(E15_key * obj,const char * skey,int len,int nocase); //设置为字符串key
	void (*SetI)(E15_key * obj,unsigned int ukey,const char * name);  //设置为整形Key
	void (*SetL)(E15_key * obj,unsigned long ukey,const char * name); //设置为长整形key
	void (*SetII)(E15_key * obj,unsigned int hd,unsigned int ld,const char * name);//设置为双int key

	void (*SetIS)(E15_key * obj,unsigned int ukey,const char * skey,int nocase); //设置字符串+int
	void (*SetLS)(E15_key * obj,unsigned long ukey,const char * skey,int nocase); //字符串+long
	void (*SetIIS)(E15_key * obj,unsigned int hd,unsigned int ld,const char * skey,int nocase); //字符串+int+int

	E15_key_type (*GetType)(E15_key * obj);

	unsigned int (*GetIH)(E15_key * obj);
	unsigned int (*GetIL)(E15_key * obj);
	unsigned long (*GetL)(E15_key * obj);
	const char * (*GetS)(E15_key * obj);
//	E15_string * (*GetString)(E15_key * obj);

	int (*EqualI)(E15_key * a,unsigned int ukey);
	int (*EqualL)(E15_key * a,unsigned long ukey);
	int (*EqualII)(E15_key * a,unsigned int h,unsigned int l);
	int (*EqualS)(E15_key * a,const char * skey,int nocase);
	int (*EqualLS)(E15_key * a,unsigned long ukey,const char * skey,int nocase);

	//快速加密算法
	unsigned long (*enc)(E15_key * obj,const char * data,unsigned long len,E15_string * outbuf);//加密
	unsigned long (*dec)(E15_key * obj,const char * data,unsigned long len,E15_string * outbuf);//解密
}E15_key_api;

typedef enum E15_value_type E15_value_type;

typedef struct E15_value_api
{
	unsigned long (*Dump)(const E15_value * itf,E15_string *buf);
	unsigned long (*Import)(E15_value * itf,const char * bytearray,int maxlen);

	E15_value_type (*Type)(const E15_value * itf);
	void (*Init)(E15_value * itf,E15_value_type type);

	void (*SetString)(E15_value * itf,const char * data,int len);
	void (*SetChar)(E15_value * itf,const char data);
	void (*SetShort)(E15_value * itf,const short data);
	void (*SetLong)(E15_value * itf,const long data);
	void (*SetInt)(E15_value * itf,const int data);
	void (*SetFloat)(E15_value * itf,const float data);
	void (*SetDouble)(E15_value * itf,const double data);
	void (*SetInt64)(E15_value * itf,const long long data);

	void (*SetUChar)(E15_value * itf,const unsigned char data);
	void (*SetUShort)(E15_value * itf,const unsigned short data);
	void (*SetULong)(E15_value * itf,const unsigned long data);
	void (*SetUInt)(E15_value * itf,const unsigned int data);

	void (*SetShortArray)(E15_value * itf,const short * data,int icount);
	void (*SetIntArray)(E15_value * itf,const int * data,int icount);
	void (*SetLongArray)(E15_value * itf,const long * data,int icount);
	void (*SetFloatArray)(E15_value * itf,const float * data,int icount);
	void (*SetDoubleArray)(E15_value * itf,const double * data,int icount);
	void (*SetUShortArray)(E15_value * itf,const unsigned short * data,int icount);
	void (*SetUIntArray)(E15_value * itf,const unsigned int * data,int icount);
	void (*SetULongArray)(E15_value * itf,const unsigned long * data,int icount);

	void (*SetStringArray)(E15_value * itf,const E15_string_array * data);
	void (*SetTable)(E15_value * itf,const E15_value_table * data);
	void (*SetPtr)(E15_value * itf,const void * ptr);
	void (*SetRef)(E15_value * itf,const E15_value * pRealValue);
	void (*SetDate)(E15_value * itf,const E15_date * pDate);

	void (*AppendString)(E15_value * itf,const E15_string * data);
	void (*AppendStringArray)(E15_value * itf,const E15_string_array * data);

	void (*AppendShort)(E15_value * itf,const short data);
	void (*AppendLong)(E15_value * itf,const long data);
	void (*AppendInt)(E15_value * itf,const int data);

	void (*AppendUShort)(E15_value * itf,const unsigned short data);
	void (*AppendULong)(E15_value * itf,const unsigned long data);
	void (*AppendUInt)(E15_value * itf,const unsigned int data);

	void (*AppendFloat)(E15_value * itf,const float data);
	void (*AppendDouble)(E15_value * itf,const double data);
	void (*AppendBytes)(E15_value * itf,const char * data,int len);

	//////////////////////////////////////////////////////////////////////////
	char (*GetChar)(const E15_value * itf);
	short (*GetShort)(const E15_value * itf);
	int  (*GetInt)(const E15_value * itf);
	long (*GetLong)(const E15_value * itf);
	float (*GetFloat)(const E15_value * itf);
	double (*GetDouble)(const E15_value * itf);
	long long (*GetInt64)(const E15_value * itf);

	unsigned char (*GetUChar)(const E15_value * itf);
	unsigned short (*GetUShort)(const E15_value * itf);
	unsigned int  (*GetUInt)(const E15_value * itf);
	unsigned long (*GetULong)(const E15_value * itf);
	void * (*GetPtr)(const E15_value * itf);

	char * (*GetBytes)(const E15_value * itf,unsigned long * length);
	short * (*GetShortArray)(const E15_value * itf,unsigned long *itemcount);
	int * (*GetIntArray)(const E15_value * itf,unsigned long * itemcount);
	long * (*GetLongArray)(const E15_value * itf,unsigned long * itemcount);
	float * (*GetFloatArray)(const E15_value * itf,unsigned long * itemcount);
	double * (*GetDoubleArray)(const E15_value * itf,unsigned long * itemcount);

	unsigned short * (*GetUShortArray)(const E15_value * itf,unsigned long *itemcount);
	unsigned int * (*GetUIntArray)(const E15_value * itf,unsigned long * itemcount);
	unsigned long * (*GetULongArray)(const E15_value * itf,unsigned long * itemcount);

	E15_string * (*GetString)(const E15_value * itf);
	E15_string_array * (*GetStringArray)(const E15_value * itf);
	E15_value_table *  (*GetValueTable)(const E15_value * itf);

	E15_value * (*GetRef)(const E15_value * itf);
	E15_date * (*GetDate)(const E15_value * itf);

	void (*Echo)(const E15_value * itf,void (*pf)(void *obj,const char * ,...),void * p_obj,int dense);
	void (*Print)(const E15_value * itf,int quote);

	const char * (*Json_encode)(const E15_value * itf,E15_string * outstr); //如果outstr == NULL,表示输出到stdout
	int (*Json_decode)(E15_value * itf,const char * data,int len);

//作为Table容器的快捷操作
	E15_value * (*SetSS)(E15_value * itf,const char * skey,const char * value);
	E15_value * (*SetIS)(E15_value * itf,unsigned long ukey,const char * value);

	E15_value * (*SetSI)(E15_value * itf,const char * skey,long value);
	E15_value * (*SetII)(E15_value * itf,unsigned long ukey,long value);

	E15_value * (*SetPtrS)(E15_value * itf,const char * skey,void *);
	E15_value * (*SetPtrI)(E15_value * itf,unsigned long ukey,void *);

	E15_value * (*InsertS)(E15_value * itf,const char * key);
	E15_value * (*InsertI)(E15_value * itf,unsigned long ukey);
	E15_value * (*InsertK)(E15_value * itf,E15_key * key);

	E15_value * (*InsertAt)(E15_value * itf,int index);
	void (*RemoveAt)(E15_value * itf,int index);

	void (*ModifyKeyK)(E15_value * itf,int index,E15_key * key);
	void (*ModifyKeyS)(E15_value * itf,int index,const char * key);
	void (*ModifyKeyI)(E15_value * itf,int index,unsigned long key);

	E15_value * (*ValueK)(const E15_value * itf,E15_key * );
	E15_value * (*ValueS)(const E15_value * itf,const char *);
	E15_value * (*ValueI)(const E15_value * itf,unsigned long ukey);

	void * (*PtrK)(const E15_value * itf,E15_key * );
	void * (*PtrS)(const E15_value * itf,const char *);
	void * (*PtrI)(const E15_value * itf,unsigned long ukey);

	char * (*BytesK)(const E15_value * itf,E15_key * ,unsigned long * length );
	char * (*BytesS)(const E15_value * itf,const char *,unsigned long * length );
	char * (*BytesI)(const E15_value * itf,unsigned long ukey,unsigned long * length);

	unsigned long (*BaseK)(const E15_value * itf,E15_key * );
	unsigned long (*BaseS)(const E15_value * itf,const char *);
	unsigned long (*BaseI)(const E15_value * itf,unsigned long ukey);

	long long (*Int64K)(const E15_value * itf,E15_key * );
	long long (*Int64S)(const E15_value * itf,const char *);
	long long (*Int64I)(const E15_value * itf,unsigned long ukey);

	E15_value * (*First)(const E15_value * itf,E15_key **) ;
	E15_value * (*Next)(const E15_value * itf,E15_key **) ;
	E15_value * (*At)(const E15_value * itf,int index,E15_key **) ;

	void (*RemoveK)(E15_value * itf,E15_key *);
	void (*RemoveS)(E15_value * itf,const char * key);
	void (*RemoveI)(E15_value * itf,unsigned long ukey);
	void (*RemoveAll)(E15_value * itf);

	unsigned long (*Count)(const E15_value * itf);
	int (*Load_JsonFile)(E15_value * itf,const char * file_name);
	const char * (*Format)(E15_value * itf,E15_string *s,int quote);
	E15_value_type (*RealType)(const E15_value * itf);
	void (*CaseFlag)(E15_value * itf,int cf);

	void (*SetFmt)(E15_value * itf,const char * fmt,...);
	void (*SetFmtV)(E15_value * itf,const char * fmt,va_list ap);

	E15_value * (*FmtSS)(E15_value * itf,const char * skey,const char * fmt,...);
	E15_value * (*FmtIS)(E15_value * itf,unsigned long ukey,const char *fmt,...);
	E15_value * (*vFmtSS)(E15_value * itf,const char * skey,const char * fmt,va_list ap);
	E15_value * (*vFmtIS)(E15_value * itf,unsigned long ukey,const char *fmt,va_list ap);

	//强制字符转义
	const char * (*Json_encode_escape)(const E15_value * itf,E15_string * outstr); //如果outstr == NULL,表示输出到stdout

	void (*AppendString2)(E15_value * itf,const char * data,int len);
	E15_value * (*ValueS2)(const E15_value * itf,const char *,int len);

	void (*each)(const E15_value * itf,int (*f)(E15_key *,E15_value *,void *),void * params );
	const char * (*toUrl)(const E15_value * itf,E15_string * s);
	E15_value * (*SetSDbl)(E15_value * itf,const char * skey,double value);
	E15_value * (*SetIDbl)(E15_value * itf,unsigned long ukey,double value);
	E15_value * (*SetSChar)(E15_value * itf,const char * skey,char value);
}E15_value_api;

typedef struct E15_zip_init_param
{
	int max_windows_bits;
	int deflate_flush;
	int mem_level;
}E15_zip_init_param;

typedef struct E15_zip_api
{
	//压缩
	void (*zip_start)(E15_zip * obj,E15_string * buffer);
	unsigned long (*zip)(E15_zip * itf,const char * data, long len); //finish压缩结束
	void (*zip_end)(E15_zip * obj);

    //解压缩
	void (*unzip_start)(E15_zip * obj,E15_string * buffer);
	unsigned long (*unzip)(E15_zip * itf,const char * data, long len); //finish压缩结束
	void (*unzip_end)(E15_zip * obj);

	//选择压缩方式，默认启用zlib
	int (*zip_method)(E15_zip * obj,const char * method); //method = zlib,zstd ,default is zlib 
	const char *(*method_by_id)(E15_zip * itf,int method ); //method ,1=zlib,1=zstd

	void (*init_params)(E15_zip * itf,E15_zip_init_param * p);
}E15_zip_api;

typedef struct E15_ini_api
{
	int (*Read)(E15_ini * itf,const char *filename); //读配置文件
	int (*Dump)(E15_ini * itf,const char * filename); //写配置文件

	const char * (*FileName)(E15_ini * itf);//获得当前配置对应的配置文件名

	const char * (*SetSection)(E15_ini * itf,const char * fmt,...);//设置当前配置段位置
	const char * (*VSetSection)(E15_ini * itf,const char * fmt,va_list ap);//设置当前配置段位置
	const char * (*GetSection)(E15_ini * itf);//获得当前配置段位置

	int (*GetChildSectionCount)(E15_ini * itf,const char * name);//获得子section的数量
	const char * (*GetChildSectionName)(E15_ini * itf,int index);//获得子section的名字

	int (*GetKVCount)(E15_ini * itf);//获得配置项的数量
	const char * (*GetFirstKey)(E15_ini * itf);//获得第一个配置项的key
	const char * (*GetNextKey)(E15_ini * itf);//获得下一个配置项的key

	void (*RemoveSection)(E15_ini * itf);//删除配置段
	void (*RemoveChildSection)(E15_ini * itf,const char * secname,int index); //default = 0，删除子配置段，如果有多个同名，则删除指定位置的配置段，当index为0，删除所有
	const char * (*ToChildSection)(E15_ini * itf,const char * secname,int index); //default = 0,进入子配置段
	void (*ToParentSection)(E15_ini * itf);//返回上层配置段
	void (*ToTopSection)(E15_ini * itf);//返回顶层配置段

	void (*RemoveKey)(E15_ini * itf,const char * key);//删除配置项
	void (*AddSection)(E15_ini * itf,const char * name);//增加配置段

	int (*ReadChar)(E15_ini * itf, const char * keyname,char * data);
	int (*ReadShort)(E15_ini * itf,const char * keyname,short * data);
	int (*ReadInt)(E15_ini * itf,const char * keyname,int * data);
	int (*ReadLong)(E15_ini * itf,const char * keyname,long * data);
	int (*ReadFloat)(E15_ini * itf,const char * keyname,float * data);
	int (*ReadDouble)(E15_ini * itf,const char * keyname,double * data);
	int (*ReadBytes)(E15_ini * itf, const char * keyname,char * data,int len);

	int (*ReadUChar)(E15_ini * itf, const char * keyname,unsigned char * data);
	int (*ReadUShort)(E15_ini * itf,const char * keyname,unsigned short * data);
	int (*ReadUInt)(E15_ini * itf,const char * keyname,unsigned int * data);
	int (*ReadULong)(E15_ini * itf,const char * keyname,unsigned long * data);

	const char * (*ReadString)(E15_ini * itf,const char * keyname,const char * def); //default = 0

	int (*WriteChar)(E15_ini * itf, const char * keyname,const char data);
	int (*WriteShort)(E15_ini * itf,const char * keyname,const short data ,int hex );//default = 0
	int (*WriteInt)(E15_ini * itf,const char * keyname,const int  data,int hex );//default = 0
	int (*WriteLong)(E15_ini * itf,const char * keyname,const long data ,int hex );//default = 0
	int (*WriteFloat)(E15_ini * itf,const char * keyname,const float  data);
	int (*WriteDouble)(E15_ini * itf,const char * keyname,const double data);
	int (*WriteString)(E15_ini * itf,const char * keyname,const char * data);

	int (*WriteUChar)(E15_ini * itf,const char * keyname,const unsigned char data);
	int (*WriteUShort)(E15_ini * itf,const char * keyname,const unsigned short data,int hex );//default = 0
	int (*WriteUInt)(E15_ini * itf,const char * keyname,const unsigned int data,int hex );//default = 0
	int (*WriteULong)(E15_ini * itf,const char * keyname,const unsigned long data,int hex );//default = 0

	int (*ReadLLong)(E15_ini * itf,const char * keyname,long long * data);
	int (*WriteLLong)(E15_ini * itf,const char * keyname,const long long data,int hex );//default = 0

	const char * (*ForceSection)(E15_ini * itf,const char * fmt,...);//设置当前配置段位置,如果不存在，则创建该配置段
	const char * (*VForceSection)(E15_ini * itf,const char * fmt,va_list ap);//设置当前配置段位置，则创建该配置段
	const char * (*ForceChildSection)(E15_ini * itf,const char * secname,int index); //default = 0,进入子配置段
	E15_string * (*RawString)(E15_ini * itf,const char * keyname);
	void (*Each)( E15_ini * itf,int(*on_item)(const char * keyname,E15_string * raw,void * cb_obj),void * cb_obj );
	const char * (*ChangeRoot)(E15_ini * obj,const char * fmt,...);
	const char * (*ChangeRootVag)(E15_ini * obj,const char * fmt,va_list ap);
}E15_ini_api;

typedef long (*E15_msg_handler)(void * obj,struct E15_msg * msg);
typedef void (*E15_dispatch_busy)(void * obj,long busy_flag);
typedef unsigned long (*E15_dispatch_delta_ms)(E15_id * timerid,unsigned long repeatCount,unsigned long raw_ms,void * userdata);

typedef struct E15_dispatch_ext_api
{
	//同步调用，等待返回
	long (*Send)(E15_dispatch * itf,E15_id * sender,E15_id * receiver,unsigned long msgid,long sub_msgid,const E15_string * s);
	//异步调用，立即返回，对于事件太多，可能被抛弃
	long (*Post)(E15_dispatch * itf,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,const E15_string * s);
	//异步调用，立即返回，并且不可抛弃
	long (*Push)(E15_dispatch * itf,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,const E15_string * s);

	//同步调用，等待返回
	long (*SendFirst)(E15_dispatch * itf,E15_id * sender,E15_id * receiver,unsigned long msgid,long sub_msgid,const E15_string * s,int absolute);
	//异步调用，立即返回，对于事件太多，可能被抛弃
	long (*PostFirst)(E15_dispatch * itf,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,const E15_string * s,int absolute);
	//异步调用，立即返回，并且不可抛弃
	long (*PushFirst)(E15_dispatch * itf,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,const E15_string * s,int absolute);
}E15_dispatch_ext_api;

typedef struct E15_value_ext_api
{
	void (*json_decode)(E15_value * v,E15_string * s);
	E15_value * (*Append)(E15_value * target);
	void (*AppendVal)(E15_value * target,E15_value * data);
	E15_value * (*InsertS)(E15_value * target,const char * name,E15_value * data);
	E15_value * (*InsertI)(E15_value * v,long index,E15_value * i);
	E15_value * (*InsertAt)(E15_value * target,int pos,E15_value * data);
	void (*SetRef)(E15_value * target,int pos,E15_value * data);

	void (*SetChar)(E15_value * v,const char * name,char i);
	void (*SetInt)(E15_value * v,const char * name,long i);
	void (*SetInt64)(E15_value * v,const char * name,long long i);
	void (*SetDouble)(E15_value * v,const char * name,double i);

	void (*SetFmt)(E15_value * v,const char * name,const char * fmt,...);

	char (*GetChar)(E15_value * target,const char * name);
	long (*GetInt)(E15_value * target,const char * name);
	long long (*GetInt64)(E15_value * target,const char * name);
	double (*GetDouble)(E15_value * target,const char * name);
	
	const char * (*GetBytes)(E15_value * target,const char * name);
	E15_string * (*GetString)(E15_value * target,const char * name);
	E15_value * (*At)(const E15_value * itf,int index) ;
	E15_value * (*AppendI)(E15_value * v,long long data);
	E15_value * (*FmtPrice)(E15_value * v,long long price,long magnification,int rounded);
	E15_value * (*AppendPrice)(E15_value * v,long long price,long magnification,int rounded);

	void (*CopyBytes)(E15_value * target,const char * name,void * buffer,long size);
	void (*CopyString)(E15_value * target,const char * name,void * buffer,long size);
	
}E15_value_ext_api;

typedef struct E15_string_ext_api
{
	const char * (*AES_Enc)(E15_string * itf,E15_value * aes_info);
	const char * (*AES_Dec)(E15_string * itf,E15_value * aes_info);
	const char * (*Zip)(int method,E15_string * s,const char * data,long len);
	const char * (*UnZip)(int method,E15_string * s,const char * data,long len);
	const char * (*MD5)(E15_string * itf,E15_string * data);
	void (*Printf)(E15_string * itf);
	unsigned int (*DateTime)(E15_string * itf);
}E15_string_ext_api;

typedef struct E15_object_ext_api
{
	E15_string * (*CreateString)();
	E15_value * (*CreateValue)();
	void (*Reset)(void * v);
	void (*Delete)(void * v);
}E15_object_ext_api;

typedef struct E15_c_ext_api
{
	//扩展的函数，方便脚本使用
	E15_object_ext_api * o;
	E15_string_ext_api * s;
	E15_value_ext_api * v;
	E15_dispatch_ext_api *dp;
}E15_c_ext_api;

typedef struct E15_c_Api
{
	E15_c_ext_api * ext;
	struct
	{
		E15_object_itf * oitf;
		E15_string_api * api;
	}str;
	struct
	{
		E15_object_itf * oitf;
		E15_string_array_api * api;
	}sa;
	struct
	{
		E15_object_itf * oitf;
		E15_key_api * api;
	}key;
	struct
	{
		E15_object_itf * oitf;
		E15_value_api * api;
	}value;

	struct
	{
		E15_object_itf * oitf;
		struct E15_queue_item_api * api;
	}qi;
	struct
	{
		E15_object_itf * oitf;
		struct E15_queue_api * api;
	}queue;
	struct
	{
		E15_object_itf * oitf;
		E15_zip_api * api;
	}zip;
	struct
	{
		E15_object_itf * oitf;
		E15_ini_api * api;
	}ini;
}E15_c_Api;

]]

--遍历value当前层的元素
function value_Each(e15Api,val,on_value,cbdata)
    if nil == val then
        return 0;
    end
    if type(on_value) ~= "function" then
        return 0;
    end

	local ret = 0
    local k = e15Api.sys.AllocPtrRef();
    local v = e15Api.c.value.api.First(val,k.ref_key);
    while( v ~= nil )
    do
        on_value(k.ptr,v,cbdata);
		ret = ret + 1
        v = e15Api.c.value.api.Next(val,k.ref_key);
    end
	e15Api.sys.FreePtrRef(k);
    return ret
end
