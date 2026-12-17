#ifndef STORESELECTDIALOG_H
#define STORESELECTDIALOG_H

#include <QDialog>
#include <QListWidget>

namespace Ui {
class StoreSelectDialog;
}

class StoreSelectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit StoreSelectDialog(QWidget *parent = nullptr);
    ~StoreSelectDialog();

    // ★ 声明供主窗口获取的变量
    QString selectedStoreName;

private slots:
    // ★ 补上进入和新建按钮的声明
    void on_btnEnter_clicked();
    void on_btnCreate_clicked();

    // ★ 补上双击列表项的声明 (这就是你截图里报错的原因)
    void on_listWidget_itemDoubleClicked(QListWidgetItem *item);

private:
    Ui::StoreSelectDialog *ui;
};

#endif // STORESELECTDIALOG_H