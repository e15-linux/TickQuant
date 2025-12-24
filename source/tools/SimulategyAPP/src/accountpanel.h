#ifndef ACCOUNTPANEL_H
#define ACCOUNTPANEL_H

#include <QFrame>
#include<QDebug>
#include<QLabel>
#include<QHBoxLayout>
#include<QTableWidget>
#include<QComboBox>
#include<QTableWidgetItem>
#include<QScrollBar>
#include<QJsonParseError>
#include<QJsonDocument>
#include<QJsonObject>
#include<QJsonDocument>
#include<QHeaderView>
#include<QTreeWidget>
#include<QPushButton>
#include<QTabWidget>
#include<QDateTime>
#include<QCheckBox>
#include"positionwidget.h"
#include"historypanel.h"
#include"addidsetdialog.h"
#include"stockdata.h"
#include "strategyset.h"
#include<QMimeData>
#include "mainwindow.h"
#include "strategypanel.h"
class MainWindow;
class AccountPanel : public QWidget
{
    Q_OBJECT
public:
    explicit AccountPanel(MainWindow*main,QWidget *parent = 0);
    void initTable(QTableWidget*,QStringList header);
    void initTree(QTreeWidget*,QStringList header);
    void update_label();
    void show_strategy_set(QMap<QString,InstrumentInfoItem> &map);
signals:

public slots:
    void update_account_slot(QStringList);
    void update_strategy_list_slot(QStringList);
    void changeAccount(int ,int);
    void close_account_position();
protected:
    bool eventFilter(QObject *obj, QEvent *eve);
public:
    QBoxLayout *m_h_layout;

    MyTableWidget*m_accout_info;
    QVBoxLayout *m_account_layout;
    QFrame *statistics_back;

    QHBoxLayout *label_layout;
    QLabel *statistics_label;
    QLabel *init_label;
    QLabel *legal_label;
    QLabel *profit_label;


    QTabWidget* m_position_history;
    StrategySet*m_strategy_set;


    QPushButton *history_btn;

    PositionWidget* positionWidget;
    HistoryPanel *historypanel;
    MainWindow*m_main;
    int isExpanding;
    QSplitter *m_splitter;
    void swap(int row1, int row2);
    void update_item(Account *account2);
    void write_account();
    void read_account();
};

#endif // ACCOUNTPANEL_H
