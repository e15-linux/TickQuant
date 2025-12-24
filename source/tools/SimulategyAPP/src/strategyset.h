#ifndef STRATEGYSET_H
#define STRATEGYSET_H

#include "addidsetdialog.h"
#include"stockdata.h"

#include <QWidget>
#include<QTreeWidget>
#include<QVBoxLayout>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include<QHeaderView>
#include<QJsonDocument>
#include<QJsonArray>
#include<QJsonObject>
#include<QDebug>
class StrategySet : public QWidget
{
    Q_OBJECT
public:
    explicit StrategySet(QWidget *parent = nullptr);

signals:

public slots:
    void set_strategy_switch();
    void cancel_edit();
    void openEditor(QTreeWidgetItem *item, int column);
    void add_strategy_set(QTreeWidgetItem *item, int);
    void save_edit();
    void change_strategy(QString temp);
    void expand_strategy_info(int);
    void update_strategy_set_slot(int strategy_id);
    void update_strategy_user_set(int strategy_id);
    void init_id_att();
public:
    QComboBox *strategy_list;
    QTreeWidget*m_strategy_set;
    QTabWidget*m_all_id_tab;
    QList<QTreeWidget*> m_id_tree_list;
    QHBoxLayout *layout_title2;
    QBoxLayout *m_v_layout2;
    QCheckBox*mul,*empty,*add;
    QHBoxLayout *layout_sace_cancel;
    QPushButton *save;
    QPushButton *cacel;
    int cur_strategy_id;

    int isExpanding;

    AddIdSetDialog *addSetDialog;

    void initTree(QTreeWidget *tree, QStringList header);
    void init_id_tab();
    void show_strategy_set(QMap<QString, InstrumentInfoItem> &map);
    void init_strategy_list(QStringList);
};

#endif // STRATEGYSET_H
