#ifndef MYSEARCHWIDGET_H
#define MYSEARCHWIDGET_H

#include <QLineEdit>
#include <QWidget>

class MySearchWidget : public QLineEdit
{
    Q_OBJECT
public:
    explicit MySearchWidget(QWidget *parent = nullptr);

};

#endif // MYSEARCHWIDGET_H
