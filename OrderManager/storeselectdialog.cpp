#include "storeselectdialog.h"
#include "ui_storeselectdialog.h"
#include "backend.h"
#include <QInputDialog>
#include <QMessageBox>

StoreSelectDialog::StoreSelectDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::StoreSelectDialog)
{
    ui->setupUi(this);
    this->setWindowTitle("请选择要进入的【谷团】");

    // 从后台读取所有已有的谷团
    std::vector<std::string> stores = get_all_stores();
    for (const auto& store : stores) {
        ui->listWidget->addItem(QString::fromStdString(store));
    }

    // ★ 修复 1：清除默认的焦点和选中状态
    ui->listWidget->clearSelection();
    ui->listWidget->setCurrentItem(nullptr);
}

StoreSelectDialog::~StoreSelectDialog()
{
    delete ui;
}

// 对应 UI 里的【进入】按钮
void StoreSelectDialog::on_btnEnter_clicked()
{
    // ★ 修复 2：使用 selectedItems() 判断用户是否真的用鼠标点了
    QList<QListWidgetItem*> selectedItems = ui->listWidget->selectedItems();

    if (selectedItems.isEmpty()) {
        QMessageBox::warning(this, "提示", "请先在列表中用鼠标点击选择一个谷团！");
        return;
    }

    selectedStoreName = selectedItems.first()->text();
    this->accept();
}

// 对应 UI 里的【新建】按钮
void StoreSelectDialog::on_btnCreate_clicked()
{
    bool ok;
    QString new_name = QInputDialog::getText(this, "新建谷团", "请输入新谷团名称:", QLineEdit::Normal, "", &ok);
    if (!ok || new_name.isEmpty()) return;

    // 查重
    QList<QListWidgetItem*> items = ui->listWidget->findItems(new_name, Qt::MatchExactly);
    if (!items.isEmpty()) {
        QMessageBox::warning(this, "错误", "该谷团已存在，请换一个名称！");
        return;
    }

    selectedStoreName = new_name;
    this->accept();
}

// （可选）双击列表项直接进入
void StoreSelectDialog::on_listWidget_itemDoubleClicked(QListWidgetItem *item)
{
    if (!item) return;
    selectedStoreName = item->text();
    this->accept();
}