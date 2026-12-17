#include "admindialog.h"
#include "ui_admindialog.h"
#include "backend.h"
#include "managedialog.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QDateTime>
#include <QListWidget>
#include <QVBoxLayout> // 列表弹窗需要用到
#include <QString>

AdminDialog::AdminDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AdminDialog)
{
    ui->setupUi(this);
    connect(ui->btnManage, &QPushButton::clicked, this, &AdminDialog::on_btnManage_clicked);
    this->setWindowTitle("管理员控制台 - 当前谷团: " + QString::fromStdString(current_store_name));
}

AdminDialog::~AdminDialog()
{
    delete ui;
}

void AdminDialog::on_btnImport_clicked()
{
    QString filePath = QFileDialog::getOpenFileName(this, "请选择要导入的 Excel 批次表", "", "Excel 文件 (*.xlsx *.xls)");
    if (filePath.isEmpty()) return;

    std::string filepath_std = filePath.toStdString();
    std::string batch_name = extract_stem(filepath_std);
    std::string final_batch_name = batch_name;

    // 覆盖/追加判断逻辑
    std::string batch_path = UTF8ToGBK(current_store_path + "\\batches\\" + final_batch_name);
    if (fs::exists(batch_path)) {
        QMessageBox msgBox(this);
        msgBox.setText(QString("警告：批次【%1】已存在！").arg(QString::fromStdString(final_batch_name)));
        QPushButton* btnOverwrite = msgBox.addButton("覆盖", QMessageBox::ActionRole);
        QPushButton* btnAppend = msgBox.addButton("追加", QMessageBox::ActionRole);
        msgBox.addButton("取消", QMessageBox::RejectRole);
        msgBox.exec();

        if (msgBox.clickedButton() == btnOverwrite) {
            fs::remove_all(batch_path);
        } else if (msgBox.clickedButton() == btnAppend) {
            final_batch_name += QDateTime::currentDateTime().toString("_HHmmss").toStdString();
        } else {
            return;
        }
    }

    bool success = import_excel_to_batch(filepath_std, final_batch_name);
    if (success) {
        QString xlsxPath = QString::fromStdString(current_store_path) + "/batches/" + QString::fromStdString(final_batch_name) + "/肾表.xlsx";
        if (QMessageBox::question(this, "成功", "导入成功！是否打开肾表？") == QMessageBox::Yes) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(xlsxPath));
        }
    } else {
        QMessageBox::warning(this, "失败", "解析失败，请检查格式！");
    }
}

void AdminDialog::on_btnHistory_clicked()
{
    QDialog listDialog(this);
    listDialog.setWindowTitle("历史批次列表 (双击打开肾表)");
    listDialog.resize(300, 400);
    QVBoxLayout* layout = new QVBoxLayout(&listDialog);
    QListWidget* listWidget = new QListWidget(&listDialog);
    layout->addWidget(listWidget);

    std::string batches_root = UTF8ToGBK(current_store_path + "\\batches");
    if (fs::exists(batches_root)) {
        for (const auto& entry : fs::directory_iterator(batches_root)) {
            if (entry.is_directory()) {
                std::string name_gbk = entry.path().filename().string();
                wchar_t wbuf[MAX_PATH];
                MultiByteToWideChar(CP_ACP, 0, name_gbk.c_str(), -1, wbuf, MAX_PATH);
                listWidget->addItem(QString::fromStdString(WStringToUTF8(wbuf)));
            }
        }
    }

    //  解决 Windows Socket 冲突报错
    QObject::connect(listWidget, &QListWidget::itemDoubleClicked, [=](QListWidgetItem* item){
        QString batchName = item->text();
        QString xlsxPath = QString::fromStdString(current_store_path) + "/batches/" + batchName + "/肾表.xlsx";
        QDesktopServices::openUrl(QUrl::fromLocalFile(xlsxPath));
    });

    listDialog.exec();
}
void AdminDialog::on_btnManage_clicked()
{
    // 在打开管理界面前，强制让后台从硬盘读取数据
    load_store_status();
    aggregate_all_batches();
    qDebug() << "当前共加载人数:" << global_stats.size();

    ManageDialog manageDialog(this);
    manageDialog.exec();
}

