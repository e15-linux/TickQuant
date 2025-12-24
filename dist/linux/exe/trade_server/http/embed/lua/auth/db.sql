-- 账户表
CREATE TABLE IF NOT EXISTS t_users(
    id VARCHAR(128) PRIMARY KEY not null,
    nick VARCHAR(256) not null,
    pwd VARCHAR(256) not null,
    mail varchar(128) not null,
    department varchar(128) not null,
    role int not null, -- 0,超级管理员，1部门经理，2,部门成员，3,关联成员（），1000.访客（只读）
    ct DATETIME not null ,
    disable int not null
);

insert into t_users values('e15','武哥','7ac0fb7bbca3e09e552f3885350a5289','yiyw@rohon.net','',0,datetime('now','localtime'),0);


CREATE TABLE IF NOT EXISTS t_trader(
    name varchar(128) PRIMARY KEY not null,
    pwd VARCHAR(256) not null,
    role VARCHAR(256) not null,
    mode int not null,
    ip VARCHAR(256)  null,
    port int null
);

insert into t_trader values('trade_e15','rh123456','trade',0,null,null);
