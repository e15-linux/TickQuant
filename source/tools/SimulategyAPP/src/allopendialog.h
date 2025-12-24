#ifndef ALLOPENDIALOG_H
#define ALLOPENDIALOG_H

#include <QDialog>

namespace Ui {
class AllOpenDialog;
}

class AllOpenDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AllOpenDialog(QWidget *parent = nullptr);
    ~AllOpenDialog();

private slots:
    void on_ok_clicked();

private:
    Ui::AllOpenDialog *ui;
};

#endif // ALLOPENDIALOG_H
