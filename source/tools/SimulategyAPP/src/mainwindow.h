#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include<QTabWidget>
#include"accountpanel.h"
#include"strategypanel.h"
#include<QLabel>
#include<QTextBrowser>
namespace Ui {
class MainWindow;
}
class AccountPanel;
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

    AccountPanel *accountPanel;
    QTextBrowser *notify;
    QVBoxLayout*layout;
    QString notifyString;
    QTabWidget *m_tab;
    QTabWidget* m_strategy_position_set;
    QHBoxLayout*m_h_layout;
    StrategyPanel *strategyPanel;

protected:
    bool eventFilter(QObject *target, QEvent *event);
public slots:
    void appendNotify(int,QString tt);
    void close_all_position();
    void open_all_position();

private:
    Ui::MainWindow *ui;
    QMenu*pop_menu ;
    int m_ctrl;

};

#endif // MAINWINDOW_H
