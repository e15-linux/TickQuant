#ifndef OPENTRADEDIALOG_H
#define OPENTRADEDIALOG_H

#include <QDialog>

namespace Ui {
class OpenTRadeDialog;
}

class OpenTRadeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit OpenTRadeDialog(QWidget *parent = nullptr);
    ~OpenTRadeDialog();

private slots:
    void on_open_clicked();

private:
    Ui::OpenTRadeDialog *ui;
};

#endif // OPENTRADEDIALOG_H
