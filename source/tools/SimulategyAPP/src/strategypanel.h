#ifndef STRATEGYPANEL_H
#define STRATEGYPANEL_H

#include <QWidget>
#include<QTableWidget>
#include<QHBoxLayout>
#include<QHeaderView>
#include<QScrollBar>
#include<QComboBox>
#include<QLabel>
#include<QPushButton>
#include"stockdata.h"

#include<QDateEdit>
#include"mytablewidget.h"
#include<QHelpSearchQueryWidget>
#include"mysearchwidget.h"
#include "mytreewidget.h"
#include<QSplitter>
#include<QTreeWidget>
#include<QMediaPlayer>
class StrategyPanel : public QWidget
{
    Q_OBJECT
public:
    explicit StrategyPanel(QWidget *parent = 0);

    void initTable(QTableWidget*table,QStringList header);
    void initTree(QTreeWidget* tree,QStringList header);
    void set_top_background_color(QTreeWidgetItem*,int row);
signals:

public slots:
    void show_strategy_info();
    void date_change(QDate);
    void on_pre();
    void on_next();
    void open();
    void close();
    void close2();
    void change_strategy(int ,int);
    void show_strategy_position();
    void update_strategy_profit(QString);
    void search_slot(QString);
    void close_strategy_position();

    void insert_strategy_position(StrategyWidget*,PositionInfo&);//策略开仓插入记录
    void delete_strategy_position(QTreeWidgetItem*top,QTreeWidgetItem*child);//策略平仓删除记录
    void expand_strategy_info(int);

protected:
//    bool eventFilter(QObject *target, QEvent *event);

private:
    MyTableWidget* m_strategy_list;
    QTableWidget *m_history;
    MYTreeWidget*m_position;
    QVBoxLayout *m_v_layout;
    QHBoxLayout *m_h_layout_hp;
    QVBoxLayout*m_v_layout_sp;

    QLabel * strategy_label;

    QVBoxLayout*m_v_layout_th;
    QPushButton*pre;
    QPushButton*next;
    QDateEdit *date;
    QHBoxLayout*m_h_layout_time;
    int cur_strategy_id;
    MySearchWidget *search;

    QSplitter *m_splitter;
    int isExpanding;

    QMediaPlayer*player;
};

#endif // STRATEGYPANEL_H
