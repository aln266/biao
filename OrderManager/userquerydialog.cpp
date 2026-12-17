#include "userquerydialog.h"
#include "ui_userquerydialog.h"
#include <QMessageBox>

UserQueryDialog::UserQueryDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::UserQueryDialog)
{
    ui->setupUi(this);
    this->setWindowTitle("团员排发查询系统");

    // 设置窗口初始大小
    this->resize(800, 500);

    // 设置表格列数和表头
    ui->tableWidget->setColumnCount(4);
    ui->tableWidget->setHorizontalHeaderLabels({"谷团名称", "制品名称", "数量", "当前状态"});

    // ★ 核心设置：让列宽合理分配
    // 第 1 列（制品名称）自动拉伸，填满剩余空间
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    // 其他列根据内容自动调整宽度
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);

    // 禁止直接编辑表格
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
}

UserQueryDialog::~UserQueryDialog()
{
    delete ui;
}

// 刷新表格（带过滤）
void UserQueryDialog::refreshTable()
{
    bool hideSent = ui->chkHideSent->isChecked();

    ui->tableWidget->setRowCount(0); // 清空表格
    int row = 0;

    for (const auto& res : allResults) {
        // 过滤已排发
        if (hideSent && res.status == "已排发") continue;

        ui->tableWidget->insertRow(row);

        // 1. 谷团名称
        QTableWidgetItem* storeItem = new QTableWidgetItem(QString::fromStdString(res.store_name));
        storeItem->setToolTip(QString::fromStdString(res.store_name)); // ★ 鼠标悬停显示全名
        ui->tableWidget->setItem(row, 0, storeItem);

        // 2. 制品名称
        QTableWidgetItem* goodItem = new QTableWidgetItem(QString::fromStdString(res.good_name));
        goodItem->setToolTip(QString::fromStdString(res.good_name)); // ★ 鼠标悬停显示全名
        ui->tableWidget->setItem(row, 1, goodItem);

        // 3. 数量
        ui->tableWidget->setItem(row, 2, new QTableWidgetItem(QString::number(res.count)));

        // 4. 状态
        QTableWidgetItem* statusItem = new QTableWidgetItem(QString::fromStdString(res.status));
        if (res.status == "已排发") {
            statusItem->setForeground(QBrush(Qt::green));
        } else {
            statusItem->setForeground(QBrush(Qt::red));
        }
        ui->tableWidget->setItem(row, 3, statusItem);

        row++;
    }
}

// 查询按钮
void UserQueryDialog::on_btnSearch_clicked()
{
    QString cn = ui->inputCN->text().trimmed();
    if (cn.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入 CN！");
        return;
    }

    // 调用后台函数跨谷团查询
    allResults = query_user_across_stores(cn.toStdString());

    if (allResults.empty()) {
        QMessageBox::information(this, "提示", "该团员在所有谷团中均无记录。");
    }

    refreshTable();
}

// 切换隐藏/显示已排发
void UserQueryDialog::on_chkHideSent_stateChanged(int arg1)
{
    refreshTable();
}