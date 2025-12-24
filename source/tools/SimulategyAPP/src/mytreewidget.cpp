#include "mytreewidget.h"

MYTreeWidget::MYTreeWidget(QWidget*parent)
{
    pop_menu = new QMenu();
}

void MYTreeWidget::addAction(QAction* action){
    pop_menu->addAction(action);
}

void MYTreeWidget::contextMenuEvent(QContextMenuEvent *event)
{
    QPoint point = event->pos(); //得到窗口坐标
    QTreeWidgetItem *item = this->itemAt(point);
    if(item != nullptr)
    {
        if(item->parent()){
            QString tt = item->text(0);
            //菜单出现的位置为当前鼠标的位置
            row = item->toolTip(0).toInt();
            child_row = item->toolTip(1).toInt();
            pop_menu->exec(QCursor::pos());
            event->accept();
        }
        else{
            if(event->modifiers()==Qt::CTRL){
                id = item->text(0);
                pop_menu->exec(QCursor::pos());
                event->accept();
            }
        }
    }
    else{
        emit mouseRightClicked();
    }
    id = "";
}
