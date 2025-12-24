[sql_template]

	1 = CREATE TABLE IF NOT EXISTS T_Dia(
		ins VARCHAR(128) not null,
		day int not null,
		nTime int not null,
		dia varbinary(64000) not null,
		PRIMARY KEY(ins, day, nTime) 
	    )


	2 = CREATE TABLE IF NOT EXISTS T_Signal2(
		ins VARCHAR(128) not null,
		day int not null,
		openclose int not null,
		id1 bigint not null,
		id2 bigint not null,
		id3 bigint not null,
		sig varbinary(128) not null,
		PRIMARY KEY(ins, day, openclose,id1,id2,id3)
	    )


	3 = select day from t_Dia order by day desc limit 1

	4 = CREATE TABLE IF NOT EXISTS T_MoneyInfo(
		ins VARCHAR(128) not null,
		dia int not null,
		day int not null,
		id bigint not null,
		pclose  bigint not null,
		ppos bigint not null,
		PRIMARY KEY(ins, dia,day,id)
	    )

	101 = replace into T_Dia(ins,day,nTime,dia) 
		values(:ins,:day,:nTime,:dia)

	102 = replace into T_Signal2(ins,day,openclose,id1,id2,id3,sig) 
		values(:ins,:day,:openclose,:id1,:id2,:id3,:sig)


	201 = select dia from T_Dia where ins =:ins and day >= :day

	202 = select sig from T_Signal2 where ins =:ins and day >= :day
	
	204 = select ins,dia,id,pclose,ppos from T_MoneyInfo where ins=:ins and day >=:day

	401 = replace into T_MoneyInfo(ins,dia,day,id,pclose,ppos) values(:ins,:dia,:day,:id,:close,:pos)
	

