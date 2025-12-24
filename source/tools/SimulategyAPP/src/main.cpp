#include "loginhttp.h"
#include "mainwindow.h"
#include <QApplication>
#include <QFile>
#include <qtextstream.h>
#include"signals.h"
#include"stockdata.h"

#include "E15_socket.h"

StockData g_stockData;
Signals g_signals;

E15_Socket * g_socket = 0;

int main(int argc, char *argv[])
{
//    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));
    g_socket = new E15_Socket;
    g_socket->Start();

    do
    {
        QApplication a(argc, argv);
        QString AppStyle=":/image/dev.css";        //应用程序样式
        QFile file(AppStyle);
        if (file.open(QFile::ReadOnly)) {
            QTextStream styleIn(&file);
            QString qss = styleIn.readAll();
            qApp->setStyleSheet(qss);
            QString PaletteColor = qss.mid(20, 7);
            qApp->setPalette(QPalette(QColor(PaletteColor)));
            file.close();
        }
        qRegisterMetaType<StrategyWidget>("StrategyWidget");
        qRegisterMetaType<StrategyWidget>("StrategyWidget&");
        qRegisterMetaType<PositionInfo>("PositionInfo");
        qRegisterMetaType<PositionInfo>("PositionInfo&");
        LoginHttp login;
        QCoreApplication::setAttribute(Qt::AA_DisableHighDpiScaling);
        MainWindow w;
        if(login.exec()==QDialog::Accepted)
        {
    //        w.setWindowTitle("策略配置");
            w.showMaximized();
            a.exec();
        }
    } while (0);

    g_socket->Stop();
    delete g_socket;

    return 0;
}
