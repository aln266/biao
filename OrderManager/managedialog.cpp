#include "managedialog.h"
#include "ui_managedialog.h"
#include "backend.h"
#include <QMessageBox>
#include <QTableWidgetItem>

ManageDialog::ManageDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ManageDialog)
{
    ui->setupUi(this);
    this->setWindowTitle("按团员管理制品状态");

    // 把窗口初始大小调大一点
    this->resize(800, 600);

    // 初始化表格
    ui->tableWidget->setColumnCount(3);
    ui->tableWidget->setHorizontalHeaderLabels({"勾选", "制品名称", "当前状态"});

    // 设置列宽策略
    // 第 0 列（勾选）根据内容自适应
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    // 第 1 列（制品名称）自动拉伸，填满剩余空间
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    // 第 2 列（状态）根据内容自适应
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);

    // 禁止直接修改文字
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    // 整行选中
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
}
ManageDialog::~ManageDialog()
{
    delete ui;
}

// ================== 内部辅助函数 ==================

// 刷新表格数据
void ManageDialog::refreshTable()
{
    if (currentCN.empty()) return;

    // 获取后台数据
    auto goodsMap = get_user_goods(currentCN);
    bool showSent = ui->chkShowSent->isChecked();

    ui->tableWidget->setRowCount(0); // 清空表格
    int row = 0;

    for (const auto& pair : goodsMap) {
        std::string good = pair.first;
        std::string status = pair.second;

        // 过滤逻辑：如果没勾选“显示已排发”，且当前是已排发，就跳过不显示
        if (!showSent && status == "已排发") continue;

        ui->tableWidget->insertRow(row);

        // 第一列：复选框
        QTableWidgetItem* checkItem = new QTableWidgetItem();
        checkItem->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        checkItem->setCheckState(Qt::Unchecked);
        ui->tableWidget->setItem(row, 0, checkItem);

        // 第二列：制品名
        QTableWidgetItem* nameItem = new QTableWidgetItem(QString::fromStdString(good));
        nameItem->setToolTip(QString::fromStdString(good)); // ★ 加上这一行
        ui->tableWidget->setItem(row, 1, nameItem);

        // 第三列：状态
        QTableWidgetItem* statusItem = new QTableWidgetItem(QString::fromStdString(status));
        if (status == "已排发") statusItem->setForeground(QBrush(Qt::green));
        else statusItem->setForeground(QBrush(Qt::red));
        ui->tableWidget->setItem(row, 2, statusItem);
        row++;
    }
}

// 批量修改状态
void ManageDialog::applyStatus(const std::string& newStatus)
{
    std::vector<std::string> selectedGoods;
    for (int i = 0; i < ui->tableWidget->rowCount(); ++i) {
        QTableWidgetItem* checkItem = ui->tableWidget->item(i, 0);
        if (checkItem && checkItem->checkState() == Qt::Checked) {
            selectedGoods.push_back(ui->tableWidget->item(i, 1)->text().toStdString());
        }
    }

    if (selectedGoods.empty()) {
        QMessageBox::warning(this, "提示", "你还没有勾选任何制品哦！请先勾选左边的框。");
        return;
    }

    update_user_goods_status(currentCN, selectedGoods, newStatus);

    QMessageBox::information(this, "成功", QString("已成功将 %1 个制品设为【%2】！").arg(selectedGoods.size()).arg(QString::fromStdString(newStatus)));

    refreshTable(); // 刷新表格
}

// ================== 槽函数（按钮点击事件） ==================

// 查询按钮
void ManageDialog::on_btnQuery_clicked()
{
    QString cn = ui->inputCN->text().trimmed();
    if (cn.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入 CN！");
        return;
    }
    currentCN = cn.toStdString();

    if (global_stats.find(currentCN) == global_stats.end()) {
        QMessageBox::warning(this, "提示", "该团员不存在或无购买记录！");
        ui->tableWidget->setRowCount(0);
        return;
    }
    refreshTable();
}

// 切换显示已排发
void ManageDialog::on_chkShowSent_stateChanged(int arg1)
{
    refreshTable();
}

// 全选未排发
void ManageDialog::on_btnSelectUnsent_clicked()
{
    for (int i = 0; i < ui->tableWidget->rowCount(); ++i) {
        QTableWidgetItem* statusItem = ui->tableWidget->item(i, 2);
        if (statusItem && statusItem->text() == "未排发") {
            ui->tableWidget->item(i, 0)->setCheckState(Qt::Checked);
        }
    }
}

// 设为已排发
void ManageDialog::on_btnSetSent_clicked()
{
    applyStatus("已排发");
}

// 设为未排发
void ManageDialog::on_btnSetUnsent_clicked()
{
    applyStatus("未排发");
}

// 一键清理已排发
void ManageDialog::on_btnClearAll_clicked()
{
    int ret = QMessageBox::warning(this, "高危操作",
                                   "确定要一键删除【所有人】的【所有已排发】记录吗？\n\n"
                                   "⚠ 警告：此操作不可逆！请慎重选择！",
                                   QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        clear_all_dispatched_goods();
        refreshTable();
        QMessageBox::information(this, "清理完成", "所有已排发记录已被永久清理！");
    }
}