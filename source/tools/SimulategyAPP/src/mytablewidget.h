#ifndef MYTABLEWIDGET_H
#define MYTABLEWIDGET_H

#include <QTableWidget>
#include<QMenu>
#include<QAction>
#include<QWidget>
#include<QContextMenuEvent>
/**
 * @brief The MyTableWidget class
 * desc:自定义实现鼠标右击显示菜单
 */
class MyTableWidget : public QTableWidget
{
    Q_OBJECT
public:
    explicit MyTableWidget(QWidget* p = 0);
    void contextMenuEvent(QContextMenuEvent *event);
    void addAction(QAction*);
    int row;
    QMenu *pop_menu;
signals:
    void mouseRightClicked();
};

#endif // MYTABLEWIDGET_H
