[broker --]
	id = 6090
	name = CTP行情
	api=ctp/auth_work

	user= test
	pwd= 123456

	<default>
		<addr>
			//新湖
			trade = "tcp://116.228.171.216:52207"
			quote = "tcp://116.228.171.216:52215"
		</addr>
		<addr>
			一德
			trade = "tcp://front1.ctp.ydqh.cn:51205"
			quote = "tcp://front1.ctp.ydqh.cn:51213"
		</addr>
		<addr>
                        trade = "tcp://116.228.31.199:43205"
                        quote = "tcp://116.228.31.199:43213"
		</addr>
	</default>

