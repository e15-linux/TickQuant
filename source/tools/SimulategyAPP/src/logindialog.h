#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

namespace Ui {
class LoginDialog;
}

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = 0);
    ~LoginDialog();
    void read_file();
    void write_file();
private slots:
    void on_login_clicked();
    void login_ok();
private:
    Ui::LoginDialog *ui;
};

#endif // LOGINDIALOG_H
