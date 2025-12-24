#ifndef HISTORYPANEL_H
#define HISTORYPANEL_H

#include <QWidget>
#include<QTableWidget>
#include<QScrollBar>
#include<QHeaderView>
#include<QVBoxLayout>
#include<QPushButton>
#include<QDateEdit>
#include<QLabel>
class Statistics:public QWidget{
    Q_OBJECT
public:
    QLabel *name;
    QLabel *volume;
    QLabel *profit;
    QLabel *name1;
    QLabel *volume1;
    QLabel *profit1;
    QHBoxLayout *layout;
    explicit Statistics(QString n,QWidget *parent) :
        QWidget(parent){
        name = new QLabel(n,this);
        volume = new QLabel("成交量",this);
        profit = new QLabel("盈亏",this);


         layout = new QHBoxLayout(this);
         layout->addWidget(name);
         layout->addWidget(volume);
         layout->addWidget(profit);
    }


};

class HistoryPanel : public QWidget
{
    Q_OBJECT
public:
    explicit HistoryPanel(QWidget *parent = 0);
    void init_table(QTableWidget*,QStringList );
signals:

public slots:
    void update_history_trade_slot();
    void date_change(QDate);
    void on_pre();
    void on_next();
private:
    QTableWidget* history;
    QVBoxLayout*layout;
    QHBoxLayout *h_layout;
    QPushButton*pre;
    QPushButton*next;
    QDateEdit *date;

    Statistics*title;
    Statistics*all;
    Statistics*mul;
    Statistics*empty;
};

#endif // HISTORYPANEL_H
