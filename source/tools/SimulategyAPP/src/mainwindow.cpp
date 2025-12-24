#include "mainwindow.h"
#include "ui_mainwindow.h"
#include"signals.h"
#include"stockdata.h"
#include"md_client.h"
#include "allopendialog.h"
#include<QDebug>
#include<QSound>
//#include"speech.h"

extern MD_Client * g_client;
extern StockData g_stockData;
extern Signals g_signals;
extern E15_Id g_infoSeverId;
//aip::Speech * g_speech;
MainWindow::MainWindow(QWidget *parent) :QMainWindow(parent),ui(new Ui::MainWindow)
{
    ui->setupUi(this);
//    g_speech = new aip::Speech("16053852", "GpPWeVYS1E0lDXFi2DI6Bb2C", "vrslHmxdbbP6uSmThkNFPXjzIGeEHseC");
    accountPanel = new AccountPanel(this,this);
    m_tab = new QTabWidget(this);
    m_tab->addTab(accountPanel,"帐户");
    notify = new QTextBrowser(this);
    layout = new QVBoxLayout(centralWidget());
    notify->setMaximumHeight(200);
    notifyString = "";
    notify->setText(notifyString);
    connect(&g_signals,SIGNAL(notify_change(int,QString)),this,SLOT(appendNotify(int,QString)));

    m_h_layout = new QHBoxLayout();
    strategyPanel = new StrategyPanel(this);
    m_strategy_position_set = new QTabWidget(this);
    m_strategy_position_set->addTab(strategyPanel,"策略");
    m_h_layout->addWidget(m_tab,6);
    m_h_layout->addWidget(m_strategy_position_set,4);
    layout->addLayout(m_h_layout,9);
    layout->addWidget(notify,1);
    m_strategy_position_set->tabBar()->installEventFilter(this);
    pop_menu = new QMenu(m_strategy_position_set->tabBar());
    QAction*action_open = new QAction("所有策略平仓",this);
    QAction*action_open1 = new QAction("所有策略补仓",this);
    pop_menu->addAction(action_open);
    pop_menu->addAction(action_open1);

    connect(action_open,SIGNAL(triggered()),this,SLOT(close_all_position()));
    connect(action_open1,SIGNAL(triggered()),this,SLOT(open_all_position()));

    m_ctrl = 0;
}
void MainWindow::open_all_position(){
    AllOpenDialog d(this);
    appendNotify(3,"的苏联的年苏联年");
    d.exec();
}

void MainWindow::close_all_position(){
    QString ss;
    ss+="所有策略清仓\n";
    ss+="        所有策略清仓\n";
    ss+="\t所有策略清仓\n";
    QMessageBox mess(QMessageBox::Warning,"所有策略清仓\n",ss) ;
    QPushButton *cancel = new QPushButton("取消");
    QPushButton *ok = new QPushButton("确定");
    mess.addButton(cancel,QMessageBox::DestructiveRole);
    mess.addButton(ok,QMessageBox::HelpRole);
    mess.setDefaultButton(cancel);
    mess.setStyleSheet("color:#FF0000;");
    ok->setStyleSheet("color:#000000;");
    cancel->setStyleSheet("color:#000000;");
    mess.exec();
    if(mess.clickedButton()==ok){
        E15_ClientMsg cmd;
        cmd.cmd = Trade_Msg_ClearPosition;
        cmd.status = 3;
        g_client->Request(&g_infoSeverId,&cmd,"",0);
    }
}

bool MainWindow::eventFilter(QObject *target, QEvent *event){
    if(target==m_strategy_position_set->tabBar()){
        if(event->type()==QEvent::MouseButtonPress){
            QMouseEvent *mouseEvent = (QMouseEvent*)event;
            if(mouseEvent&&mouseEvent&&Qt::CTRL==mouseEvent->modifiers()&&mouseEvent->button()==Qt::RightButton){
                qDebug()<<target->objectName()<<endl;
                pop_menu->exec(QCursor::pos());
                return true;
            }
        }
    }
    return QWidget::eventFilter(target,event);
}

MainWindow::~MainWindow()
{
    delete ui;
}
//QString baidu_tts(QString data){
//    std::ofstream ofile;
//        std::string file_ret;
//        std::map<std::string, std::string> options;
//        options["spd"] = "5";
//        options["per"] = "2";
//        ofile.open("./tts.mp3", std::ios::out | std::ios::binary);
//        Json::Value result = g_speech->text2audio(data.toStdString().c_str(), options, file_ret);
//        // 如果file_ret为不为空则说明合成成功，返回mp3文件内容
//        if (!file_ret.empty())
//        {
//            // 合成成功保存文件
//            ofile << file_ret;
//            return "./tts.mp3";
//            std::cout << "语音合成成功，打开目录下的tts.mp3文件听听看" << std::endl;
//        } else {
//            // 合成出错，打印错误信息
//            std::cout << result.toStyledString();
//            return NULL;
//        }
//}
void MainWindow::appendNotify(int state ,QString tt )
{
    notify->moveCursor(QTextCursor::End);
    if(tt.contains("多仓")){
        notify->insertHtml(QString("<font color=#FF0000>%1</font><br>").arg(tt));
    }
    else if(tt.contains("空仓"))
    {
        notify->insertHtml(QString("<font color=#007f23>%1</font><br>").arg(tt));
    }
    else{
        notify->insertHtml(QString("%1<br>").arg(tt));
    }
//    QString dd = baidu_tts(tt);
    if(1){
        switch (state) {
        case 3:
            QSound::play("./open.wav");
            break;
        case 4:
            QSound::play("./close.wav");
            break;
        default:
            break;
        }
    }
//    else {
//        QMediaPlayer *player = new QMediaPlayer;
//           player->setMedia(QUrl::fromLocalFile("/home/zhu/work/qtCreator/build-SimulategyAPP-Desktop_Qt_5_12_2_GCC_64bit-Debug/tts.mp3"));
//           player->setVolume(30);
//           player->play();
////           delete  player;
//    }
}



