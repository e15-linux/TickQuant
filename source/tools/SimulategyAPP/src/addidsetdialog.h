#ifndef ADDIDSETDIALOG_H
#define ADDIDSETDIALOG_H

#include <QDialog>
#include<QLineEdit>
#include<QJsonDocument>
#include<QJsonObject>
#include<QJsonArray>
namespace Ui {
class AddIdSetDialog;
}

class AddIdSetDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AddIdSetDialog(QWidget *parent = 0);
    ~AddIdSetDialog();
    void init_dialog(QString,int);
    void show(QString,int);
private slots:
    void on_ok_clicked();

private:
    Ui::AddIdSetDialog *ui;
    int cur_strategy_id;
};

#endif // ADDIDSETDIALOG_H
