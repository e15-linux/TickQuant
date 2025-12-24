#ifndef MYTREEWIDGET_H
#define MYTREEWIDGET_H

#include <QTreeWidget>
#include <QWidget>
#include<QMenu>
#include<QContextMenuEvent>

class MYTreeWidget : public QTreeWidget
{
    Q_OBJECT
public:
    MYTreeWidget(QWidget* p = 0);
    void contextMenuEvent(QContextMenuEvent *event);
    void addAction(QAction*);
    int row,child_row;
    QString id;
    QMenu *pop_menu;
signals:
    void mouseRightClicked();
};

#endif // MYTREEWIDGET_H
