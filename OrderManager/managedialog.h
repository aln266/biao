#ifndef MANAGEDIALOG_H
#define MANAGEDIALOG_H

#include <QDialog>
#include <QString>
#include <string>

namespace Ui {
class ManageDialog;
}

class ManageDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ManageDialog(QWidget *parent = nullptr);
    ~ManageDialog();

private slots:
    // Qt 自动连接槽函数（名字必须严格对应）
    void on_btnQuery_clicked();
    void on_chkShowSent_stateChanged(int arg1);
    void on_btnSelectUnsent_clicked();
    void on_btnSetSent_clicked();
    void on_btnSetUnsent_clicked();
    void on_btnClearAll_clicked();

private:
    Ui::ManageDialog *ui;

    // 内部辅助函数
    void refreshTable();
    void applyStatus(const std::string& newStatus);

    // 记录当前正在操作的人名
    std::string currentCN;
};

#endif // MANAGEDIALOG_H