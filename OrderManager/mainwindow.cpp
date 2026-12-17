#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "backend.h"
#include "storeselectdialog.h"
#include "admindialog.h"
#include "userquerydialog.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QInputDialog>
#include <QDir>
#include <QDesktopServices>
#include <QUrl>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(ui->btnUser, &QPushButton::clicked, this, &MainWindow::onBtnUserClicked);
    connect(ui->btnAdmin, &QPushButton::clicked, this, &MainWindow::onBtnAdminClicked);
    this->setWindowTitle("多谷团订单管理系统v3.8");
    exe_dir=get_exe_dir();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onBtnAdminClicked()
{
    // 1. 弹出选择谷团窗口
    StoreSelectDialog storeDialog(this);
    if (storeDialog.exec() != QDialog::Accepted) return;

    // 2. 设置全局路径
    current_store_name = storeDialog.selectedStoreName.toStdString();
    current_store_path = exe_dir + "\\data\\" + current_store_name;

    // 确保文件夹存在
    std::string data_root = exe_dir + "\\data";
    if (!fs::exists(UTF8ToGBK(data_root))) fs::create_directories(UTF8ToGBK(data_root));
    if (!fs::exists(UTF8ToGBK(current_store_path))) fs::create_directories(UTF8ToGBK(current_store_path));

    // 3. 弹出管理员控制台
    AdminDialog adminDialog(this);
    adminDialog.exec(); // 阻塞，直到管理员窗口关闭
}

void MainWindow::onBtnUserClicked()
{
    UserQueryDialog queryDialog(this);
    queryDialog.exec();
}

