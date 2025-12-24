
var com_EnBase64Tab=[
	'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P','Q','R','S','T','U','V','W','X','Y','Z',
	'a','b','c','d','e','f','g','h','i','j','k','l','m','n','o','p','q','r','s','t','u','v','w','x','y','z',
	'0','1','2','3','4','5','6','7','8','9','+','/'
];

function E15_base64_encode(arr)
{
	var ret = '';
	var nDiv = Math.floor(arr.length / 3);
	var nMod = arr.length % 3;	

	var c1;
	var c2;
	var c3;

	for(pos = 0;pos < nDiv * 3;  )
	{
		c1 = arr[pos];
		c2 = arr[pos+1];
		c3 = arr[pos+2];

		ret += com_EnBase64Tab[ c1 >>> 2];
		ret += com_EnBase64Tab[( ( c1 << 4) | ( c2 >>> 4) ) & 0x3f ];
		ret += com_EnBase64Tab[((c2 << 2) | (c3 >>> 6)) & 0x3f];
		ret += com_EnBase64Tab[c3 & 0x3f];

		pos += 3;
	}
	if( nMod == 0 )
		return ret;

	pos = nDiv * 3;
	c1 = arr[pos];
	if (nMod == 1)
	{
		ret += com_EnBase64Tab[(c1 & 0xfc) >>> 2];
		ret += com_EnBase64Tab[((c1 & 0x03) << 4)];
		ret += '==';
		return ret;
	}
	c1 = arr[pos+1];
	if (nMod == 2)
	{
		ret += com_EnBase64Tab[(c1 & 0xfc) >>> 2];
		ret += com_EnBase64Tab[((c1 & 0x03) << 4) | ((c2 & 0xf0) >>> 4)];
		ret += com_EnBase64Tab[((c2 & 0x0f) << 2)];
		ret += '=';
	}
	return ret;
}

var b_littleEndian = false;

var E15_value_type = {
	Unknown : 0,
	CHAR: 1,
	UCHAR : 2,
	SHORT: 3,
	USHORT : 4,
	INT : 5,
	UINT: 6,
	LONG : 7 ,
	ULONG : 8,

	PTR : 9,
	Ref : 10,
	//
	FloatStart: 11,
	INT64 : 12,
	UINT64 : 13,

	FLOAT : 14,
	DOUBLE : 15,
	LDOUBLE : 16,

	ArrayStart : 17,

	STRING : 18,
	PCHAR : 19,
	PUCHAR : 20,
	PSHORT : 21,
	PUSHORT : 22 ,
	PINT : 23,
	PUINT : 24,
	PLONG : 25,
	PULONG : 26,

	PFLOAT : 27,
	PDOUBLE : 28,
	PLDOUBLE : 29,
	ArrayOtherObject : 30 ,

	STRINGARRAY : 31,
	Table : 32,
	Date : 33,
	End : 34
};

function get_number_type_size(v)
{
    var ret = {
        type:E15_value_type.DOUBLE,
        len:8
    }
    if( !Number.isInteger(v) )
        return ret;

    if( v >= 0 )
    {
        if( v < 65536 )
        {
            ret.type = E15_value_type.USHORT;//USHORT
            ret.len = 2;
        }
        else if( v < 0xffffffff)
        {
            ret.type = E15_value_type.UINT;//UINT
            ret.len = 4;
        }
        else
        {
            ret.type = E15_value_type.UINT64;//UINT64
            ret.len = 8;
        }
        return ret;
    }

    if( v > -32768 )
    {
        ret.type = E15_value_type.SHORT;//
        ret.len = 2;
    }
    else if( v > -0x7fffffff)
    {
        ret.type = E15_value_type.INT; //E15_value_INT
        ret.len = 4;
    }
    else
    {
        ret.type = E15_value_type.INT64; //E15_value_INT64
        ret.len = 8;
    }
    return ret;
}

function isInteger(value) {
    return Number.isInteger(value);
}
 
// 判断是否为浮点数
function isFloat(value) {
    return typeof value === 'number' && !Number.isInteger(value);
}

DataView.prototype.getInt64 = function(byteOffset,littleEndian)
{
    if( littleEndian )
    {
        const left = this.getUint32(byteOffset,littleEndian);
        const right = this.getInt32(byteOffset+4,littleEndian);

        if( right == 0 )
            return left;
        if( right > 0x3fffff )
            return BigInt(left) + 2n**32n*BigInt(right) ;
        return (left) + 2**32*(right) ;

    }

    const left = this.getInt32(byteOffset,littleEndian);
    const right = this.getUint32(byteOffset+4,littleEndian);
    
    if(left == 0 )
        return right;

    if( left > 0x3fffff )
        return BigInt(right) + 2n**32n*BigInt(left) ;// right + 2**32*left;

    return right + 2**32*(left);
}
    
DataView.prototype.getUint64 = function(byteOffset,littleEndian)
{
    const left = this.getUint32(byteOffset,littleEndian);
    const right = this.getUint32(byteOffset+4,littleEndian);

    if( littleEndian )
    {
        if(right == 0) 
            return left;
        if( right > 0x3fffff )
            return BigInt(left) + 2n**32n*BigInt(right);
        return (left) + 2**32*(right);
    }
    if( left == 0 )
        return right;
    if( left > 0x3fffff)
        return BigInt(right) + 2n**32n*BigInt(left);
    return (right) + 2**32*(left);
}

function E15_dump_long_arr(arr)
{
    if( arr.length < 1)
        return null;

    var buffer = new ArrayBuffer(8*arr.length);
    var dataView = new DataView(buffer);

    for( i=0; i< arr.length ; i++ )
    {
        dataView.setBigInt64(i*8,BigInt(arr[i]),true);
    }

    return buffer;
}

function E15_dump_double_arr(arr)
{
    if( arr.length < 1)
        return null;

    var buffer = new ArrayBuffer(8*arr.length);
    var dataView = new DataView(buffer);

    for( i=0; i< arr.length ; i++ )
    {
        dataView.setFloat64(i*8,arr[i],true);
    }
    return buffer;
}


function E15_String()
{
    this.buffer = null;
    this.str_ok = false;
    this.str = null;
}

// E15_String.prototype = Object.create(ArrayBuffer.prototype);
// E15_String.prototype.constructor = E15_String;

E15_String.prototype.toString = function()
{
    if( !this.str_ok )
    {
        var u8_s = new Uint8Array(this.buffer,0,this.buffer.byteLength);
        try
        {
            this.str = new TextDecoder("gb18030",true).decode(u8_s);
        }
        catch(err)
        {
            this.str = new TextDecoder().decode(u8_s);
        }
        this.str_ok = true;
    }
    return this.str;
}

E15_String.prototype.valueOf = function(o)
{
    return this.toString();
}


function E15_Value()
{
    this.dump = new Object();
    this.import = new Object();
}

E15_Value.prototype.on_key = function(k)
{
    //计算k的空间，目前只有2种k，int ，string
	//type|<id>|<len>|<data>|
	//1   | 4~8|  2  | n    |    
    var t = typeof k ;
    if( !k )
    {
        this.dump.size += 1;
        return;
    }
    if( typeof k === 'string' )
    {
        var f = this.dump.encoder.encode(k);
        len = f.buffer.byteLength;
        this.dump.size += (len + 3);
    }
    else
    {
        //E15_key_type_L
        this.dump.size += 6;
    }
}

E15_Value.prototype.on_value = function(k,t,v)
{
    this.dump.size ++;//type
    if( v === undefined || v === null )
    {
        if( this.dump.debug )
        {
            console.log(this.dump.pre,`${k}::${t}::null`);
        }
        return;
    }

    if( t !== 'object' )
    {
        if( t === 'number' )
        {
            var size_info = get_number_type_size(v);
            this.dump.size += size_info.len;//统一按照8位(无论整数还是浮点)
        }
        else
        {
            this.dump.size += 4;
            var f = this.dump.encoder.encode(v);
            len = f.buffer.byteLength;
            this.dump.size += len;
        }
        if( this.dump.debug )
            console.log(this.dump.pre,`${k}::${t}::${v}`,len);
    }
    else
    {
        //二进制，作为bytes array 拷贝
        if(v instanceof ArrayBuffer)
        {
            this.dump.size += 4;
            this.dump.size += v.byteLength;
            if( this.dump.debug )
                console.log(this.dump.pre,`${k}::${t}::${v}`,len);
            return;
        }

        if( this.dump.debug )
        {
            if( Object.keys(v).length < 1)
                console.log(this.dump.pre,`${k}::${t}::null`);
            else
                console.log(this.dump.pre,`${k}::array(${v.length})`);
        }
    }
}

E15_Value.prototype.on_kv = function(t,k, v)
{
    this.on_key(k);
    this.on_value(k,t,v);    
}

E15_Value.prototype.doCalcBufferSize = function(obj,name,t)
{
    // 使用递归函数来遍历多层嵌套的对象
	//|nocase|count|<key|value>| ...
	//| 1    | 4   |<key|value>| ...
    this.dump.size += 5;

    if( Array.isArray(obj) )
    {
        for( i=0; i< obj.length ; i++ )
        {
            this.on_key(null);
            t = typeof obj[i];
            this.on_value(`${name}[${i}]`,t,obj[i]);
            if ( !obj[i] )
                continue;
            if( t !== 'object' )
                continue;
            if(obj[i] instanceof ArrayBuffer)
                continue;
            if( Object.keys(obj[i]).length < 1 )
                continue;
            this.callCalcBufferSize(obj[i],`${name}[${i}]`,t);
        }
        return;
    }
    //kv数据
    for (let key in obj)
    {
        t = typeof obj[key];
        this.on_kv(t,key,obj[key], obj);
        if( !obj[key] )
            continue;
        if ( t !== 'object' )
            continue;
        if( Object.keys(obj[key]).length < 1 )
            continue;
        if(obj[key] instanceof ArrayBuffer)
            continue;
        // 如果属性值是对象，则递归遍历
        this.callCalcBufferSize(obj[key], key,t);
    }
}

E15_Value.prototype.callCalcBufferSize = function(obj,name,t)
{
    if( this.dump.debug )
    {
        if( this.dump.deep > 0 )
            this.dump.pre += "  ";
        this.dump.deep ++;
    }
    this.doCalcBufferSize(obj,name,t);
    if( this.dump.debug )
    {
        this.dump.deep --;
        if( this.dump.pre.length > 2 )
        {
            var len = this.dump.pre.length - 2;
            this.dump.pre = this.dump.pre.substring(0, len);
        }
    }
}

E15_Value.prototype.CalcBufferSize = function(obj,debug)
{
    this.dump.size = 0;
    if( !obj )
        return;
    if( debug )
        this.dump.debug = true;

    if( !this.dump.encoder)
        this.dump.encoder = new TextEncoder();
    this.dump.deep = 0;
    this.dump.pre = "";
    var t = typeof obj;
    if( t !== "object")
        return;
    this.dump.size = 1;
    if( Object.keys(obj).length < 1 )
        return;
    this.callCalcBufferSize(obj,undefined,t);
}

//二进制流
E15_Value.prototype.doKVDump = function(t,k, v)
{
    this.doKeyDump(k);
    this.valDump(t,v);
}

E15_Value.prototype.doKeyDump = function(k)
{
   //计算k的空间，目前只有2种k，int ，string
	//type|<id>|<len>|<data>|
	//1   | 4~8|  2  | n    |  
    var t = typeof k;  
    if( !k )
    {
        this.dump.dataView.setUint8(this.dump.offset,0);
        this.dump.offset++;
        return;
    }

    if( t === 'string' )
    {
        var kt = 4 | 0x20;
        var len = 0;
        var f;
        if( k.length > 0 )
        {
            kt |= 0x40;
            f = this.dump.encoder.encode(k.toString());
            len = f.buffer.byteLength;
        }
        
        this.dump.dataView.setUint8(this.dump.offset,kt);
        this.dump.dataView.setUint16(this.dump.offset+1,len,b_littleEndian);
        this.dump.offset += 3;

        this.copyBuffer(f.buffer);
    }
    else
    {
        var kt = 2;
        this.dump.dataView.setUint8(this.dump.offset,kt);
        this.dump.dataView.setUint8(this.dump.offset+1,4);
        this.dump.dataView.setUint32(this.dump.offset+2,k,b_littleEndian);
        this.dump.offset += 6;
    }
}

E15_Value.prototype.valDump = function(t,v)
{
    if( v === undefined || v === null )
    {
        this.dump.dataView.setUint8(this.dump.offset,0);
        this.dump.offset++;
        return;
    }

    if( t === 'object')
    {
        if(v instanceof ArrayBuffer)
        {
            this.dump.dataView.setUint8(this.dump.offset,E15_value_type.PCHAR);
            this.dump.offset++;
            this.dump.dataView.setUint32(this.dump.offset,v.byteLength,b_littleEndian);
            this.dump.offset += 4;
            this.copyBuffer(v);
            return;
        }
        if( Object.keys(v).length > 0 )
            this.dump.dataView.setUint8(this.dump.offset,32); //E15_value_Table
        else
            this.dump.dataView.setUint8(this.dump.offset,0); //E15_value_Table
        this.dump.offset++;
        return;
    }
    if( t === 'number' )
    {
        var size_info = get_number_type_size(v);
        this.dump.dataView.setUint8(this.dump.offset,size_info.type);
        this.dump.offset++;
        switch( size_info.type )
        {
        case E15_value_type.SHORT:
            this.dump.dataView.setInt16(this.dump.offset,v,b_littleEndian);
            break;
        case E15_value_type.USHORT:
            this.dump.dataView.setUint16(this.dump.offset,v,b_littleEndian);
            break;
        case E15_value_type.INT:
            this.dump.dataView.setInt32(this.dump.offset,v,b_littleEndian);
            break;
        case E15_value_type.UINT:
            this.dump.dataView.setUint32(this.dump.offset,v,b_littleEndian);
            break;
        case E15_value_type.INT64:
            this.dump.dataView.setBigInt64(this.dump.offset,BigInt(v),b_littleEndian);
            break;
        case E15_value_type.UINT64:
            this.dump.dataView.setBigUint64(this.dump.offset,BigInt(v),b_littleEndian);
            break;
        case E15_value_type.FLOAT:
            this.dump.dataView.setFloat32(this.dump.offset,v,b_littleEndian);
            break;
        case E15_value_type.DOUBLE:
            this.dump.dataView.setFloat64(this.dump.offset,v,b_littleEndian);
            break;
        }
        this.dump.offset += size_info.len;
    }
    else
    {
        this.dump.dataView.setUint8(this.dump.offset,18); //E15_value_STRING
        this.dump.offset++;
        var f = this.dump.encoder.encode(v.toString());
        len = f.buffer.byteLength;
        this.dump.dataView.setUint32(this.dump.offset,len,b_littleEndian);
        this.dump.offset += 4;
        this.copyBuffer(f.buffer);
    }
}

function do_copy_buffer(target,offset,src)
{
    if( src.byteLength < 1 )
        return 0;
    var srcView = new DataView(src);
    var len = src.byteLength;
    for( var i=0; i< len; i++)
    {
        target.setUint8(offset+i,srcView.getUint8(i));
    }
    return src.byteLength;
}

E15_Value.prototype.copyBuffer = function(src)
{
    this.dump.offset += do_copy_buffer(this.dump.dataView,this.dump.offset,src);
}

E15_Value.prototype.doJsonDump = function(obj,t)
{
	//|nocase|count|<key|value>| ...
	//| 1    | 4   |<key|value>| ...
    this.dump.dataView.setUint8(this.dump.offset,0);
    this.dump.offset++;
    this.dump.dataView.setUint32(this.dump.offset,Object.keys(obj).length,b_littleEndian);
    this.dump.offset += 4;

    if( Array.isArray(obj) )
    {
        for( i=0; i< obj.length ; i++ )
        {
            t = typeof obj[i];
            
            this.doKeyDump(null);
            this.valDump(t,obj[i]);

            if( !obj[i] )
                continue;
            if( t !== 'object' )
                continue;

            if( Object.keys(obj[i]).length < 1 )
                continue;

            this.doJsonDump(obj[i],t);
        }
        return;
    }
    //kv数据
    for (let key in obj)
    {
        t = typeof obj[key];
        this.doKVDump(t,key,obj[key], obj);
        if( !obj[key] )
            continue;
        if ( t !== 'object')
            continue;
        if( Object.keys(obj[key]).length < 1 )
            continue;
        this.doJsonDump(obj[key],t);
    }
}

E15_Value.prototype.JsonDump = function(obj,buffer,offset)
{
    if( !obj )
        return;
    var t = typeof obj;
    if( t !== "object")
        return;

    if( !this.dump.encoder )
        this.dump.encoder = new TextEncoder();
    this.dump.size = 0;
    this.dump.debug = false;
    this.dump.deep = 0;
    this.dump.pre = "";

    this.dump.offset = 0;
    this.dump.buffer = null;
    this.dump.dataView = null;

    if( !buffer )
    {
        this.CalcBufferSize(obj);

        this.dump.buffer = new ArrayBuffer(this.dump.size);
        this.dump.dataView = new DataView(this.dump.buffer);
    }
    else
    {
        this.dump.buffer = buffer;
        this.dump.dataView = new DataView(buffer);
        this.dump.offset = offset;
    }
    this.valDump(t,obj);
    if( Object.keys(obj).length < 1 )
        return;
    this.doJsonDump(obj,t);
    return this.dump.buffer;
}

E15_Value.prototype.check_size = function( len )
{
    if( (this.import.offset + len ) > this.import.len )
    {
        this.import.offset = this.import.len;
        return false;
    }
    return true;
}

E15_Value.prototype.key_import = function()
{
    if( (this.import.offset + 1 ) > this.import.len )
        return null;

    var key = new Object();
    var c = this.import.dataView.getUint8(this.import.offset);
    key['type'] = c & 0xf;
    this.import.offset += 1;

    if( key.type != 0 && key.type != 4 )
    {
        key['id'] = 0;
    }

    if( (c & 0x10 ) != 0 )
    {
        if( key.type == 1 )
        {
            if( !this.check_size(4))
            {
                key = null;
                return null;
            }
            key['id'] = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
            this.import.offset += 4;
        }
		else
		{
			if ( key.type == 3 )
			{
                if( (this.import.offset + 8 ) > this.import.len )
                if( !this.check_size(8))
                {
                    key = null;
                    return null;
                }
                key['id'] = this.import.dataView.getUint64(this.import.offset,b_littleEndian);
                this.import.offset += 8;
			}
			else
			{
                var byte_len = this.import.dataView.getUint8(this.import.offset);
                this.import.offset++;
                if( (this.import.offset + byte_len ) > this.import.len )
                if( !this.check_size(byte_len))
                {
                    key = null;
                    return null;
                }
				if( byte_len == 8  )
                {
                    key['id'] = this.import.dataView.getUint64(this.import.offset,b_littleEndian);
                    this.import.offset += 8;
                }
                else
                {
                    key['id'] = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
                    this.import.offset += 4;
                }
			}
		}
    }

    key['cf'] = c & 0x80;
	if( (c & 0x20) != 0  )
	{
		if( (c & 0x40) != 0 )
		{
			var len = this.import.dataView.getUint16(this.import.offset,b_littleEndian);
            this.import.offset += 2;
            if( !this.check_size(len))
            {
                key = null;
                return null;
            }
            if( len > 0 )
            {
                key['s'] = this.import.decoder.decode(new Uint8Array(this.import.buffer,this.import.offset,len));
                this.import.offset += len;
            }
		}
	}
    return key;
}

E15_Value.prototype.import_once = function()
{
    if( this.import.offset >= this.import.len )
        return null;
    let type = this.import.dataView.getInt8(this.import.offset);

    this.import.offset++;
    if( type == E15_value_type.Unknown)
        return null;
    if( this.import.offset == this.import.len)
        return null;

    var ret = null;
    switch(type)
    {
    case E15_value_type.CHAR:
        ret = this.import.dataView.getInt8(this.import.offset);
        this.import.offset++;
        break;
    case E15_value_type.UCHAR:
        ret = this.import.this.import.dataView.getUint8(this.import.offset);
        this.import.offset++;
        break;
    case E15_value_type.SHORT:
        if( !this.check_size(2))
        {
            break;
        }
        ret = this.import.dataView.getInt16(this.import.offset,b_littleEndian);
        this.import.offset += 2;
        break;
    case E15_value_type.USHORT:
        if( !this.check_size(2))
        {
            break;
        }
        ret = this.import.dataView.getUint16(this.import.offset,b_littleEndian);
        this.import.offset += 2;        
        break;
    case E15_value_type.INT :
        if( !this.check_size(4))
        {
            break;
        }
        ret = this.import.dataView.getInt32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        break;
    case E15_value_type.UINT:
        if( !this.check_size(4))
        {
            break;
        }

        ret = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        break;
    case E15_value_type.LONG :
        var byte_len = this.import.dataView.getUint8(this.import.offset);
        this.import.offset++;
        if( !this.check_size(byte_len))
        {
            break;
        }
        if( byte_len == 8  )
            ret = this.import.dataView.getInt64(this.import.offset,b_littleEndian);
        else
            ret = this.import.dataView.getInt32(this.import.offset,b_littleEndian);
        this.import.offset += byte_len;
        break;

    case E15_value_type.ULONG :
    case E15_value_type.PTR :
    case E15_value_type.Ref :        
        var byte_len = this.import.dataView.getUint8(this.import.offset);
        this.import.offset++;
        if( !this.check_size(byte_len))
        {
            break;
        }
        if( byte_len == 8  )
            ret = this.import.dataView.getUint64(this.import.offset,b_littleEndian);
        else
            ret = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += byte_len;   
        break;
    //
    case E15_value_type.FloatStart: 
        break;
    case E15_value_type.INT64 :
        ret = this.import.dataView.getInt64(this.import.offset,b_littleEndian);
        if( !this.check_size(8))
        {
            break;
        }
        this.import.offset += 8;
        break;
    case E15_value_type.UINT64 :
        if( (this.import.offset+8) > this.import.len)
        if( !this.check_size(8))
        {
            break;
        }
        ret = this.import.dataView.getUint64(this.import.offset,b_littleEndian);
        this.import.offset += 8;
        break;
    case E15_value_type.FLOAT :
        if( !this.check_size(4))
        {
            break;
        }
        ret = this.import.dataView.getFloat32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        break;
    case E15_value_type.DOUBLE :
        if( !this.check_size(8))
        {
            this.import.offset = this.import.len;
            break;
        }
        ret = this.import.dataView.getFloat64(this.import.offset,b_littleEndian);
        this.import.offset += 8;
        break;
    case E15_value_type.LDOUBLE :
        if( !this.check_size(16))
        {
            break;
        }
        ret = this.import.dataView.getFloat64(this.import.offset,b_littleEndian);
        this.import.offset += 16;        
        break;

    case E15_value_type.ArrayStart :
        break;

    case E15_value_type.STRING :
    case E15_value_type.PCHAR :
    case E15_value_type.PUCHAR :
        if( !this.check_size(4))    
            break;
        var len = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        if( !this.check_size(len))
        {
            break;
        }
        //二进制数据和文本兼容转换
        ret = new E15_String();

        ret.buffer = this.import.buffer.slice(this.import.offset,this.import.offset + len);
        this.import.offset += len;
        break;
    case E15_value_type.PSHORT :
    case E15_value_type.PUSHORT :
        if( !this.check_size(4))
            break;
        var iCount = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        if( !this.check_size(iCount*2))
        {
            break;
        }

        var i;
        ret = new Array();
        if( E15_value_type.PSHORT == type )
        {
            for( i= 0; i< iCount; i++)
            {
                var v = this.import.dataView.getInt16(this.import.offset,b_littleEndian);
                this.import.offset += 2;
                ret.push(v);
            }
        }
        else
        {
            for( i= 0; i< iCount; i++)
            {
                var v = this.import.dataView.getUint16(this.import.offset,b_littleEndian);
                this.import.offset += 2;
                ret.push(v);
            }
        }
        
        break;
    case E15_value_type.PINT :
    case E15_value_type.PUINT :
        if( !this.check_size(4))
            break;
        var iCount = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        if( !this.check_size(iCount*4))
        {
            //此时数据有问题；
            break;
        }
        var i;
        ret = new Array();
        if( E15_value_type.PINT == type )
        {
            for( i= 0; i< iCount; i++)
            {
                var v = this.import.dataView.getInt32(this.import.offset,b_littleEndian);
                this.import.offset += 4;
                ret.push(v);
            }
        }
        else
        {
            for( i= 0; i< iCount; i++)
            {
                var v = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
                this.import.offset += 4;
                ret.push(v);
            }
        }
        break;
    case E15_value_type.PLONG :
        if( !this.check_size(iCount*5))
        {
            break;
        }
        var iCount = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        var net_long_size = this.import.dataView.getUint8(this.import.offset,b_littleEndian);
	    this.import.offset ++;

        if( !this.check_size(iCount*net_long_size))
        {
            //此时数据有问题；
            break;
        }        

        var i;
        ret = new Array();
        if( net_long_size == 8 )
        {
            for( i= 0; i< iCount; i++)
            {                
                var v = this.import.dataView.getInt64(this.import.offset,b_littleEndian);
                this.import.offset += 8;
                ret.push(v);
            }
        }
        else
        {
            for( i= 0; i< iCount; i++)
            {                
                var v = this.import.dataView.getInt32(this.import.offset,b_littleEndian);
                this.import.offset += 4;
                ret.push(v);
            }            
        }
        break;
    case E15_value_type.PULONG :
        if( !this.check_size(5))
        {
            this.import.offset = this.import.len;
            break;
        }
        var iCount = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        var net_long_size = this.import.dataView.getUint8(this.import.offset,b_littleEndian);
	    this.import.offset ++;

        if( !this.check_size(iCount*net_long_size))
        {
            break;
        }  

        var i;
        ret = new Array();
        if( net_long_size == 8 )
        {
            for( i= 0; i< iCount; i++)
            {                
                var v = this.import.dataView.getUint64(this.import.offset,b_littleEndian);
                this.import.offset += 8;
                ret.push(v);
            }
        }
        else
        {
            for( i= 0; i< iCount; i++)
            {                
                var v = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
                this.import.offset += 4;
                ret.push(v);
            }            
        }
        break;

    case E15_value_type.PFLOAT :
        if( !this.check_size(4))
            break;
        var iCount = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        if( !this.check_size(iCount*4))
        {
            break;
        }
        var i;
        ret = new Array();
        for( i= 0; i< iCount; i++)
        {
            var v = this.import.dataView.getFloat32(this.import.offset,b_littleEndian);
            this.import.offset += 4;
            ret.push(v);
        }
        break;
    case E15_value_type.PDOUBLE :
        if( !this.check_size(4))
        {
            break;
        }
        var iCount = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        if( !this.check_size(iCount*8))
        {
            break;
        }
        
        var i;
        ret = new Array();
        for( i= 0; i< iCount; i++)
        {
            var v = this.import.dataView.getFloat64(this.import.offset,b_littleEndian);
            this.import.offset += 8;
            ret.push(v);
        }
        break;        
    case E15_value_type.PLDOUBLE :
        if( !this.check_size(4))
        {
            break;
        }
        var iCount = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;
        if( !this.check_size(iCount*16))
        {
            break;
        }
        var i;
        ret = new Array();
        for( i= 0; i< iCount; i++)
        {
            var v = this.import.dataView.getFloat64(this.import.offset,b_littleEndian);
            this.import.offset += 16;
            ret.push(v);
        }
        break;
    case E15_value_type.ArrayOtherObject :
        break;
    case E15_value_type.STRINGARRAY :
        if( !this.check_size(2))
        {
            break;
        }
        var iCount = this.import.dataView.getUint16(this.import.offset,b_littleEndian);
        this.import.offset += 2;
        var i;
        ret = new Array();
        var len;
        for( i= 0; i< iCount; i++)
        {
            if( !this.check_size(2))
            {
                break;
            }
            len = this.import.dataView.getUint16(this.import.offset,b_littleEndian);
            this.import.offset += 2;
            if( len > 0 )
            {
                if( !this.check_size(len))
                {
                    break;
                }
                var s = new TextDecoder().decode(new Uint8Array(this.import.buffer,this.import.offset,len));
                this.import.offset += len;
                ret.push(s);
            }
        }
        break;
    case E15_value_type.Table :
        //json['case'] = this.import.dataView.getInt8(this.import.offset);
        if( !this.check_size(5))
        {
            break;
        }
        
        this.import.offset += 1;
        var c = this.import.dataView.getUint32(this.import.offset,b_littleEndian);
        this.import.offset += 4;

        for( var i=0; i< c; i++ )
        {
            var key = this.key_import();
            if( !key )
                break;

            if( key.type == 0 )
            {
                if( ret == null )
                    ret = new Array();

                ret.push( this.import_once());
            }
            else if( key.type < 4 )
            {
                if( ret == null )
                    ret = new Object();
                 ret[key.id] = this.import_once();  
            }
            else
            {
                if( ret == null )
                    ret = new Object();
                ret[key.s] = this.import_once();
            }
        }
        break;
    case E15_value_type.Date :
        {
            if( !this.check_size(7))
            {
                break;
            }
            
            b1 = this.import.dataView.getUint8(this.import.offset);
            this.import.offset++;
            b2 = this.import.dataView.getUint8(this.import.offset);
            this.import.offset++;
            b3 = this.import.dataView.getUint8(this.import.offset);
            this.import.offset++;
            b4 = this.import.dataView.getUint8(this.import.offset);
            this.import.offset++;
            b5 = this.import.dataView.getUint8(this.import.offset);
            this.import.offset++;
            b6 = this.import.dataView.getUint8(this.import.offset);
            this.import.offset++;
            b7 = this.import.dataView.getUint8(this.import.offset);
            this.import.offset++;

            if( b1 > 0 && b2 > 0 )
            {
                var year = (b1 - 100)*100 + b2 - 100;
                ret = `${year}-${b3}-${b4}`;
            }
            if( b5 >0 || b6 > 0 || b7 > 0 )
            {
                if( b1 > 0 && b2 > 0 )
                    ret += ' ';

                if( b5 > 0 )
                {
                    if( b5 < 11 )
                    {
                        ret += '0' + (b5 -1) + ':';
                    }
                    else
                    {
                        ret += (b5 -1) + ':'
                    }
                }
                else
                {
                    ret += '00:'
                }

                if( b6 > 0 )
                {
                    if( b6 < 11 )
                    {
                        ret += '0' + (b6 -1) + ':';
                    }
                    else
                    {
                        ret += (b6 -1) + ':'
                    }
                }
                else
                {
                    ret += '00:'
                }

                if( b7 > 0 )
                {
                    if( b7 < 11 )
                    {
                        ret += '0' + (b7 -1) ;
                    }
                    else
                    {
                        ret += (b7 -1);
                    }
                }
                else
                {
                    ret += '00'
                }
            }
        }
        break;
    case E15_value_type.End :
        break;
    }

    return ret;
}

E15_Value.prototype.JsonImport = function(buffer,offset,max_size)
{
    if( !buffer )
        return null;

    if( !(buffer instanceof ArrayBuffer) )
        return null;
    if( max_size === undefined)
        max_size = buffer.byteLength;
    if( offset === undefined )
        offset = 0;
    if( offset >= max_size )
        return null;

    var dataView = new DataView(buffer);
    var type = dataView.getInt8(offset);
    if( type == 91 || type == 123) //[ = 91, { = 123
    {
        var json_data = new E15_String();
        json_data.buffer = buffer.slice(offset,max_size);
        return JSON.parse(json_data.toString());
    }
    if( type >= E15_value_type.End )
    {
        var json_data = new E15_String();
        json_data.buffer = buffer.slice(offset,max_size);
        return json_data.toString();
    }

    this.import.decoder = new TextDecoder();
    this.import.offset = offset;
    this.import.len = max_size;
    this.import.buffer = buffer;
    this.import.dataView = dataView;

    var json = null;
    try
    {
        json = this.import_once();
    }
    catch(err)
    {
        console.log(err);
    }

    return json;
}


function E15_CmdJson()
{
    this.import = undefined;
    this.dump = undefined;
}

E15_CmdJson.prototype.Import = function(buffer)
{

}

E15_CmdJson.prototype.doDumpID = function(id,offset,dataView)
{
    if( id === undefined )
    {
        dataView.setUint32(offset,0,true);
        dataView.setUint32(offset+4,0,true);
        return 8;
    }
    if( Array.isArray(id) )
    {
        dataView.setUint32(offset,id[0],true);
        dataView.setUint32(offset+4,id[1],true);
        return 8;
    }
    if( id.h === undefined )
        dataView.setUint32(offset,0,true);
    else
        dataView.setUint32(offset,id.h,true);
    if( id.l === undefined )
        dataView.setUint32(offset+4,0,true);
    else
        dataView.setUint32(offset+4,id.l,true);
    return 8;
}

E15_CmdJson.prototype.doDumpUnit32 = function(val,offset,dataView)
{
    if( val === undefined )
        dataView.setUint32(offset,0,true);
    else
        dataView.setUint32(offset,val,true);
    return 4;
}

E15_CmdJson.prototype.doDumpUnit8 = function(val,offset,dataView)
{
    if( val === undefined )
        dataView.setUint8(offset,0,true);
    else
        dataView.setUint8(offset,val,true);
    return 1;
}

E15_CmdJson.prototype.doDumpFlag = function(flag,offset,dataView)
{
    if( flag === undefined )
    {
        offset += this.doDumpUnit8(1,offset,dataView);
        offset += this.doDumpUnit8(0,offset,dataView);
        offset += this.doDumpUnit8(0,offset,dataView);
        offset += this.doDumpUnit8(0,offset,dataView);
        return 4;
    }
    offset += this.doDumpUnit8(flag.isLast,offset,dataView);
    offset += this.doDumpUnit8(flag.zipType,offset,dataView);
    offset += this.doDumpUnit8(flag.encryptType,offset,dataView);
    offset += this.doDumpUnit8(flag.ttl,offset,dataView);
    return 4;
}

E15_CmdJson.prototype.doDumpCmd = function (cmd)
{
    if( !this.dump )
        return 0;
    if( !this.dump.buffer )
        return 0;

    var offset = 0;
    var dataView = new DataView(this.dump.buffer);
    offset += this.doDumpUnit32(cmd.version,offset,dataView); 
    offset += this.doDumpID(cmd.receiver,offset,dataView);
    offset += this.doDumpID(cmd.sender,offset,dataView);

    offset += this.doDumpUnit32(cmd.cmd,offset,dataView); 
    offset += this.doDumpUnit32(cmd.seq,offset,dataView); 
    offset += this.doDumpUnit32(cmd.status,offset,dataView); 

    offset += this.doDumpFlag(cmd.flag,offset,dataView);

    return offset;
}

E15_CmdJson.prototype.Dump = function(cmd,json)
{
    //sizeof(cmd) == 36
    if( !cmd && !json )
        return null;

    if( !this.v )
        this.v = new E15_Value;
    var buffer_size = 0;
    if( json )
    {
        this.v.CalcBufferSize(json);
        buffer_size = this.v.dump.size;
    }
    if( cmd )
        buffer_size += 36;
    if( buffer_size < 1 )
        return null;

    if( !this.dump )
        this.dump = new Object;
    
    this.dump.buffer = new ArrayBuffer(buffer_size);
    var offset = 0;
    
    if( cmd )
    {   
        offset = this.doDumpCmd(cmd);
    }
    if( json )
    {
        this.v.JsonDump(json,this.dump.buffer,offset);
    }

    return this.dump.buffer;
}

E15_CmdJson.prototype.doImportCmd = function()
{
    if( !this.import.buffer )
        return 0;
    var offset = 0;
    if( (offset + 36) > this.import.buffer.byteLength )
        return this.import.buffer.byteLength;

    
    var dataView = new DataView(this.import.buffer);
    
    this.import.cmd = {};

    this.import.cmd.version = dataView.getUint32(offset,true);
    offset += 4;

    this.import.cmd.receiver = {};
    this.import.cmd.sender = {};

    this.import.cmd.receiver.hh = dataView.getUint32(offset,true);
    offset += 4;
    this.import.cmd.receiver.ll = dataView.getUint32(offset,true);
    offset += 4;

    this.import.cmd.sender.hh = dataView.getUint32(offset,true);
    offset += 4;
    this.import.cmd.sender.ll = dataView.getUint32(offset,true);
    offset += 4;
    
    this.import.cmd.cmd = dataView.getUint32(offset,true);
    offset += 4;
    this.import.cmd.seq = dataView.getUint32(offset,true);
    offset += 4;
    this.import.cmd.status = dataView.getInt32(offset,true);
    offset += 4;

    this.import.cmd.flag = {};
    this.import.cmd.flag.isLast = dataView.getUint8(offset);
    offset += 1;
    this.import.cmd.flag.zipType = dataView.getUint8(offset);
    offset += 1;
    this.import.cmd.flag.encryptType = dataView.getUint8(offset);
    offset += 1;
    this.import.cmd.flag.ttl = dataView.getUint8(offset);
    offset += 1;

    return offset;
}

E15_CmdJson.prototype.Import = function(buffer)
{
    //sizeof(cmd) == 36
    if( !this.v )
        this.v = new E15_Value;

    if( !this.import )
        this.import = new Object;
    
    this.import.buffer = buffer;
    var offset = this.doImportCmd();
    this.import.json = this.v.JsonImport(buffer,offset,buffer.byteLength);

    return this.import.json;
}

function E15_RequestCmd()
{
    var cmd = {
        version:0,
        receiver:{h:0,l:0},
        sender:{h:0,l:0},
        cmd:0,
        seq:0,
        status:0,
        flag:{
            isLast:1,
            zipType:0,
            encryptType:0,
            ttl:0
        }
    };    
    return cmd;
}

function E15_build_buffer_ins_val(ins,obj)
{
    var pad_len = 0;
    encoder = new TextEncoder();
    var f = encoder.encode(ins);
    var ins_len = f.buffer.byteLength + 1;

    var pad = (ins_len + 2) % 4;
    if( pad > 0 )
        pad_len = 4 - pad;

    var len = ins_len + 2 + pad_len;
    var t = typeof obj;
    var ev;

    if( t == "object")
    {
        if(obj instanceof ArrayBuffer)
        {
            len += obj.byteLength;
        }
        else
        {
            ev = new E15_Value;
            ev.CalcBufferSize(obj);
            len += ev.dump.size;
        }
    }
    else if( t == "string")
    {
        var f = encoder.encode(obj);
        len += f.buffer.byteLength;
    }
    else if ( t == "number")
    {
        len += 8;
    }

    var buffer = new ArrayBuffer(len);
    var dataView = new DataView(buffer);
    dataView.setInt8(0,0);
    dataView.setInt8(1,ins_len + pad_len);
    f = encoder.encode(ins);
    var offset = 2;
    offset += do_copy_buffer(dataView,offset,f.buffer);
    dataView.setInt8(offset,0);
    offset += 1;
    offset += pad_len;

    if( t == "object")
    {
        if(obj instanceof ArrayBuffer)
        {
            offset += do_copy_buffer(dataView,offset,obj);
        }
        else
        {
            ev.JsonDump(obj,buffer,offset);
        }
    }
    else if( t == "string")
    {
        var f = encoder.encode(obj);
        offset += do_copy_buffer(dataView,offset,f.buffer);
    }
    else if ( t == "number")
    {
        len += 8;
        if( Number.isInteger(obj))
            dataView.setBigInt64(offset,BigInt(obj) );
        else
            dataView.setFloat64(offset,obj );
    }

    return buffer;
}