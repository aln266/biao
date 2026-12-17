#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS

#ifndef BACKEND_H
#define BACKEND_H

// ================= 引入必要的标准库和系统库 =================
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <algorithm>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <windows.h>
#include <shellapi.h>
#include <xlsxio_read.h>
#include <xlsxio_write.h>

namespace fs = std::filesystem;

// ================= 数据结构 =================
struct TableData {
    std::vector<std::string> headers;
    std::map<std::string, double> prices;
    std::map<std::string, std::map<std::string, int>> stats;
};

// ================= 全局变量 (使用 extern 声明) =================
// 注意：这里的 extern 表示“声明”，告诉编译器这些变量在 backend.cpp 里有具体的定义
extern std::map<std::string, std::map<std::string, int>> global_stats;
extern std::map<std::string, double> global_prices;
extern std::map<std::string, std::string> global_status;
extern std::map<std::string, std::map<std::string, std::string>> user_goods_status;

extern std::string exe_dir;
extern std::string current_store_path;
extern std::string current_store_name;

// ================= 函数声明 =================
// 编码转换与路径工具
std::string UTF8ToGBK(const std::string& str);
std::string WStringToUTF8(const std::wstring& wstr);
std::string get_exe_dir();
std::string extract_stem(const std::string& filepath);
std::string clean_path(std::string path);
std::vector<std::string> get_all_stores();
void clear_global_data();

// 本地状态数据读写
void load_store_status();
void save_store_status();

// 批次文件保存与全局聚合
void save_batch_data(const std::string& batch_name, const std::map<std::string, double>& prices, const std::map<std::string, std::map<std::string, int>>& stats);
void aggregate_all_batches();

// Excel 解析与导出
TableData parse_excel(const std::string& input_filename);
void export_summary();
void export_single_batch(const std::string& batch_name, const TableData& data);
bool import_excel_to_batch(const std::string& filepath, const std::string& batch_name);

// 旧的控制台页面函数（暂时保留声明，但在 Qt 中我们不会调用它们，后续可以删除）
std::string choose_or_create_store(const std::string& data_root);
void admin_page();
void user_page();

// 新增的管理函数
std::map<std::string, std::string> get_user_goods(const std::string& person_name);
void update_user_goods_status(const std::string& person_name, const std::vector<std::string>& goods, const std::string& new_status);
void clear_all_dispatched_goods();

struct UserQueryResult {
    std::string store_name;
    std::string good_name;
    int count;
    std::string status;
};

std::vector<UserQueryResult> query_user_across_stores(const std::string& user_cn);

#endif // BACKEND_H
