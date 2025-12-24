[sql_template]
	1 = CREATE TABLE IF NOT EXISTS t_dia ( 
		Ins varchar2(128) not null, 
		nDay int not null, 
		nTime int not null,
		dia varbinary(64000) not null,
		PRIMARY KEY(Ins, nDay, nTime)
	     );
	
	2 = CREATE TABLE IF NOT EXISTS t_trade ( 
		Ins varchar2(128) not null,
		nDay int not null,
		uuid1 bigint not null,
		uuid2 bigint not null,
		uuid3 bigint not null,
		trade varbinary(256) not null,
		PRIMARY KEY(Ins,openclose,uuid1,uuid2,uuid3 )
	     );

	101 = replace into t_dia(Ins,nDay,nTime,dia ) 
			values(:ins,:day,:nTime,:dia) 
	
	102= replace into t_trade(Ins,nDay,uuid1,uuid2,uuid3,trade) 
			values(:ins,:day,:id1,:id2,:id3,:trade)

	201 = select dia from t_dia where nDay >= :day

	202 = select trade from t_trade where nDay >= :day
