#ifndef CLOSETRADEDIALOG_H
#define CLOSETRADEDIALOG_H

#include <QDialog>

namespace Ui {
class CloseTradeDialog;
}

class CloseTradeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CloseTradeDialog(QWidget *parent = 0);
    ~CloseTradeDialog();

    void show(QString ,QString ,QString);
    int max_volume;
    int dir;
    QString id;
private slots:
    void on_close_clicked();

private:
    Ui::CloseTradeDialog *ui;
};

#endif // CLOSETRADEDIALOG_H
