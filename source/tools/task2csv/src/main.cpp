#include "E15_file.h"
#include "E15_stream.h"
#include "E15_debug.h"
#include "E15_ini.h"
#include "E15_system.h"

#include "E15_db_client.h"

const char * sql_text = "select ins_id,level,overweight,date,time,close_date,close_time,open_price,close_price,Direction,( (close_price - open_price)*Direction*open_vol*multiple)/10000  from t_task where open_price >0 and close_price > 0 and date > 20190201 and ins_id like 'I%' ";
const char * dbfile = "./task/history/finish.db";
const char * out_file = "./交易历史记录.csv";
const char * dbfile2 = "./task/db.working";

void * l_db_so = 0;
E15_DB_Client * (*l_db_Create)() = 0;

int main(int argc ,const char * argv[])
{
	l_db_so = E15_SystemApi::LoadDll("E15_db_sqlite.dll");
	if( !l_db_so )
	{
		E15_Debug::Printf(0,"加载E15_db_sqlite.dll失败\n");
		return 0;
	}
	l_db_Create = ( E15_DB_Client * (*)() ) E15_SystemApi::Function(l_db_so, "Create_DB_Client");

	E15_DB_Client * db = l_db_Create();
	E15_SqlCmd * cmd = db->CreateCmd();

	E15_Ini ini;
	ini.Read("./conf.ini");

	sql_text = ini.ReadString("sql_text",sql_text);
	dbfile = ini.ReadString("dbfile",dbfile);
	dbfile2 = ini.ReadString("dbfile2",0);
	out_file = ini.ReadString("out_file",out_file);

	db->Open(dbfile);
	cmd->SetSql(sql_text);

	cmd->ExecuteSql();

	int h;
	h = E15_FileApi::Open(out_file, E15_F_READWRITE|E15_F_CREATE | E15_F_TRUNC|E15_F_BIN, 00644);
	E15_Stream s;
	s.Attach(h);

	int i;
	int index = 0;
	const char * data;
	long long profit;
	long long profit_total = 0;
	long cnt = 0;
	s.Write((char)0xEF);
	s.Write((char)0xBB);
	s.Write((char)0xBF);
	s.Printf("合约,级别,加仓,开仓日期,开仓时间,平仓日期,平仓时间,开仓价,平仓价,多空,盈亏\n");
	while( cmd->Fetch() )
	{
		cnt++;
		index = 0;
		data = cmd->GetResult(index++)->GetString();
		s.Printf("%s",data);
		for( i=0 ; i< 9; i++ )
		{
			data = cmd->GetResult(index++)->GetString();
			s.Printf(",%s",data);
		}
		profit = cmd->GetResult(index++)->GetInt();
		s.Printf(",%lld\n",profit);
		profit_total += profit;

	}

	db->Close();
	delete cmd;
	cmd = db->CreateCmd();

	if( dbfile2 )
	{
		db->Open(dbfile2);
		cmd->SetSql(sql_text);
		cmd->ExecuteSql();
		while( cmd->Fetch() )
		{
			cnt++;
			index = 0;
			data = cmd->GetResult(index++)->GetString();
			s.Printf("%s",data);
			for( i=0 ; i< 9; i++ )
			{
				data = cmd->GetResult(index++)->GetString();
				s.Printf(",%s",data);
			}
			profit = cmd->GetResult(index++)->GetInt();
			s.Printf(",%lld\n",profit);
			profit_total += profit;

		}
	}

	s.Detach();

	E15_FileApi::Close(h);
	delete cmd;
	delete db;

	E15_Debug::PrintfNT(0, "共开仓 %ld 次，profit = %lld\n",cnt,profit_total);

	E15_SystemApi::UnloadDll(l_db_so);	
	return 0;
}
