#ifndef USERQUERYDIALOG_H
#define USERQUERYDIALOG_H

#include <QDialog>
#include "backend.h" // 引入后台数据结构

namespace Ui {
class UserQueryDialog;
}

class UserQueryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UserQueryDialog(QWidget *parent = nullptr);
    ~UserQueryDialog();

private slots:
    void on_btnSearch_clicked();
    void on_chkHideSent_stateChanged(int arg1);

private:
    Ui::UserQueryDialog *ui;
    std::vector<UserQueryResult> allResults;
    void refreshTable();
};

#endif // USERQUERYDIALOG_H