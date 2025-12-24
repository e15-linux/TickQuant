#ifndef POSITIONWIDGET_H
#define POSITIONWIDGET_H

#include <QWidget>
#include<QTableWidget>
#include<QHBoxLayout>
#include<QHeaderView>
#include<QMessageBox>
#include<QJsonParseError>
#include<QJsonDocument>
#include<QJsonObject>
#include<QJsonDocument>
#include<QScrollBar>
#include<QComboBox>
#include<QLabel>
#include<QSplitter>
#include"closetradedialog.h"
#include "mytablewidget.h"
#include"opentradedialog.h"
class PositionWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PositionWidget(QWidget *parent = 0);
    void initTable(QTableWidget*,QStringList header);
    void update_strategy_list_slot(QStringList);
    void insert_position(int &id_count ,int &volume, long long & profit);
    void update_position(int &id_count ,int &volume, long long & profit);

signals:

public slots:
    void update_position_slot(QString="");
    void change_position(QString);
    void update_position_profit(QString);
    void close_position(int,int);
    void update_all_position(int);
    void close_trade(int ,int);
    void remove_invalid_position();
    void open_trade();
    bool eventFilter(QObject *obj, QEvent *eve);
private:
    MyTableWidget*m_position_info;
    QBoxLayout *m_v_layout;

    MyTableWidget*m_all_position_info;

    QHBoxLayout * m_h_layout;
    QComboBox *combo;
    QLabel *account_name;
    QSplitter*splitter;

    QFrame *statistics_back;
    QHBoxLayout *label_layout;
    QLabel *id_count_label;
    QLabel *position_label;
    QLabel *profit_label;

    CloseTradeDialog *close_trade_dialog;
    OpenTRadeDialog *open_trade_dialog;


};

#endif // POSITIONWIDGET_H
