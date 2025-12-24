
//有一个主文件，每个文件中也有该信息
const char * l_create_ins_map = "CREATE TABLE IF NOT EXISTS ins_map2("
		            "ins_id VARCHAR(64) PRIMARY KEY, "
		            "mangle int NOT NULL,"
					"begin_day int not null,"
					"end_day int not null,"
					"exchange varchar(32) null,"
					"product varchar(32) null,"
					"OpenDate int null,"
					"ExpireDate int null"
					");";

const char * l_CreateProductMap =
		"CREATE TABLE IF NOT EXISTS T_Pmap("
		"product VARCHAR(32) PRIMARY KEY, "
		"exchange varchar(64) ,"
		"name varchar(128),"
		"mangle int NOT NULL,"
		"price_tick int not null,"
		"multi int not null,"
		"begin_day int not null,"
		"end_day int not null,"
		"ProductType integer null"
		");";

const char * l_save_depth = "replace INTO T%u VALUES(?, ? , ? , ? , ? , ?);";

const char * l_create_tick_mangle = 
	"CREATE TABLE IF NOT EXISTS T%u("
	"datetime BIGINT PRIMARY KEY,"
	"day int not null,"
	"time not null,"
	"cnt int not null,"
	"tick BLOB NOT NULL,"
	"kinfo varbinary(128) NULL);";

const char * l_insert_dia_sql =
	"REPLACE INTO T%u(type_id,dateseq, parent_index, type_index,day,seq,cnt, data) "
	"VALUES(?,?, ?, ?, ?, ?, ?,?);";


const char * l_save_ins_map = "REPLACE INTO ins_map2 VALUES(?, ?,?,? ,?,?,?,?);";

const char * l_create_dia_mangle =
	"CREATE TABLE IF NOT EXISTS T%u("
	"type_id int not null,"
	"dateseq BIGINT NOT NULL,"
	"parent_index INT2 NOT NULL,"
	"type_index INT2 NOT NULL, "
	"day int not null,"
	"seq int not null,"
	"cnt int not null,"
	"data BLOB NOT NULL,"
	"PRIMARY KEY(type_id,dateseq));";

const char * l_create_dia_map_sql =
	"CREATE TABLE IF NOT EXISTS dia_map("
	"class VARCHAR(32) NOT NULL,"
	"name VARCHAR(32) NOT NULL,"
	"param INT NOT NULL,"
	"parent_index INT NOT NULL,"
	"type_index INT NOT NULL,"
	"PRIMARY KEY(class, name, param, parent_index));";

const char * l_save_dia_map_sql = "replace INTO dia_map VALUES(?, ?, ?, ?, ?);";


const char * l_save_dominant_sql = "REPLACE INTO dominant VALUES(?,?,?,?);";
const char * l_dominant_sql = "select day,pid,ins,minor from dominant where day >= ? and day <= ?;" ;
const char * l_dominant_by_pid_sql = "select day,pid,ins,minor from dominant where day >= ? and day <= ? and  pid= ? ;" ;

const char * l_create_dominant =
		"CREATE TABLE IF NOT EXISTS dominant("
		"pid varchar(32) not null,"
		"day int not null,"
		"ins varchar(32) NOT NULL,"
		"minor varchar(32)  NULL,"
		"PRIMARY KEY(pid,day) );";


