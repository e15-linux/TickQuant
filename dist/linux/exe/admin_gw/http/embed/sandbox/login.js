
function login_check(data,status,xhr)
{
	if( data.errno != 0 )
	{
		$.messager.alert('登陆',data.errmsg,'error');
		magic = data.magic;
		return ;
	}
	$('body').empty();
	$('body').load('main');
}

function do_login()
{
	var user = $('#user').val();
	var pwd = $('#passwd').val();
	var md5Hash = pwd;
	if( md5Hash.length != 32 )
		md5Hash = CryptoJS.MD5(pwd).toString();

	var key = CryptoJS.enc.Utf8.parse(md5Hash);
	var iv = CryptoJS.enc.Utf8.parse(md5Hash.slice(16,32));
	var mode = { 
//					padding:CryptoJS.pad.NoPadding		
					iv:iv,
					mode: CryptoJS.mode.CFB,
					keySize:256

				};

	var min = 1000000000;
	var max = 4000000000;

	var randomInt2 = Math.floor(Math.random() * (max - min + 1)) + min;

	var x = `{magic1:${magic[0]},magic2:${magic[1]},b:"${user}",c:${randomInt2}}`;
	const encrypted = CryptoJS.AES.encrypt(x, key, mode );//.toString();

	var base64String = encrypted.toString();//E15_base64_encode(encryptedByteArray);
	var data = {
		user:user,
		info:{
			data:base64String,
			mode:{
				keySize:2, //256
				base64:true,
				type:1 //CFB
			}
		}
	}
	str = JSON.stringify(data);
	//true,success:login_ret,
	$.ajax({method:"POST",url:"login",data: str,success:login_check});    
}

$(document).keydown(function(event){
	var event = window.event ? window.event : evt
	if( event.keyCode == 13 )
	{
		do_login()
	}

})
