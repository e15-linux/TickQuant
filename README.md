# TickQuant
基于tick级别数据高性能程序化量化回测和执行软件，采用C/C++实现，支持C++/python/lua脚本编写策略插件。
--------------------------------------------------------------------------------------
TickQuant
├── build   //编译脚本                                      
│   ├── build_all.sh       //编译全部
│   ├── build_lib.sh       //编译插件库
│   ├── build_module.sh    //编译功能模块
│   ├── build_server.sh    //编译服务程序
│   ├── build_strategy.sh  //编译策略
│   └── build_tools.sh     //编译其他辅助工具
├── dist  //运行文件路径（编译输出）
│   ├── linux     //Linux版本
│   ├── public    //公用文件
│   └── win64     //Windows 64版本
├── make.sh -> tools/E15_build/make.sh
├── source        //源代码路径
│   ├── lib       //插件库
│   ├── modules   //功能模块
│   ├── public    //公共文件
│   ├── sdk       //本项目头文件
│   ├── server    //服务程序
│   ├── strategy  //策略
│   └── tools     //辅助小工具
├── third_part    //使用的第三方API库
│   ├── ctp       //CTP柜台的API
│   └── E15_base  //E15基础开发库
└── tools
    └── E15_build //编译脚本
