#include "backend.h"

// ================= 全局数据存储器 =================
// 在这里进行实际的定义和初始化（注意：不要加 extern）
std::map<std::string, std::map<std::string, int>> global_stats;
std::map<std::string, double> global_prices;
std::map<std::string, std::string> global_status;
std::map<std::string, std::map<std::string, std::string>> user_goods_status;

std::string exe_dir;
std::string current_store_path = "";
std::string current_store_name = "";

// ================= 编码转换核心 =================
std::string UTF8ToGBK(const std::string& str) {
    if (str.empty()) return "";
    int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, NULL, 0);
    wchar_t* wstr = new wchar_t[len];
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, wstr, len);
    len = WideCharToMultiByte(CP_ACP, 0, wstr, -1, NULL, 0, NULL, NULL);
    char* gbk_str = new char[len];
    WideCharToMultiByte(CP_ACP, 0, wstr, -1, gbk_str, len, NULL, NULL);
    std::string res(gbk_str);
    delete[] wstr; delete[] gbk_str;
    return res;
}

std::string WStringToUTF8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
    char* utf8_str = new char[len];
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, utf8_str, len, NULL, NULL);
    std::string res(utf8_str);
    delete[] utf8_str;
    return res;
}

std::string get_exe_dir() {
    wchar_t buffer[MAX_PATH];
    GetModuleFileNameW(NULL, buffer, MAX_PATH);
    std::string res = WStringToUTF8(buffer);
    std::string::size_type pos = res.find_last_of("\\/");
    return res.substr(0, pos);
}

std::string extract_stem(const std::string& filepath) {
    size_t pos = filepath.find_last_of("\\/");
    std::string filename = (pos != std::string::npos) ? filepath.substr(pos + 1) : filepath;
    size_t dot_pos = filename.find_last_of('.');
    return (dot_pos != std::string::npos) ? filename.substr(0, dot_pos) : filename;
}

std::string clean_path(std::string path) {
    path.erase(0, path.find_first_not_of(" \t\r\n"));
    path.erase(path.find_last_not_of(" \t\r\n") + 1);
    if (path.length() >= 2) {
        if ((path.front() == '"' && path.back() == '"') || (path.front() == '"' && path.back() == '"')) {
            path = path.substr(1, path.length() - 2);
        }
    }
    return path;
}

void clear_global_data() {
    global_stats.clear();
    global_prices.clear();
    global_status.clear();
    user_goods_status.clear();
}

// ================= 本地状态数据读写 =================
void load_store_status() {
    global_status.clear();
    user_goods_status.clear();

    std::string status_file = UTF8ToGBK(current_store_path + "\\global_status.txt");
    std::ifstream fin(status_file);
    if (fin.is_open()) {
        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty()) continue;
            size_t pos = line.find('|');
            if (pos != std::string::npos) global_status[line.substr(0, pos)] = line.substr(pos + 1);
        }
    }

    std::string user_status_file = UTF8ToGBK(current_store_path + "\\user_goods_status.txt");
    std::ifstream fin2(user_status_file);
    if (fin2.is_open()) {
        std::string line;
        while (std::getline(fin2, line)) {
            if (line.empty()) continue;
            size_t p1 = line.find('|'); size_t p2 = line.find('|', p1 + 1);
            if (p1 != std::string::npos && p2 != std::string::npos) {
                user_goods_status[line.substr(0, p1)][line.substr(p1 + 1, p2 - p1 - 1)] = line.substr(p2 + 1);
            }
        }
    }
}

void save_store_status() {
    std::string status_file = UTF8ToGBK(current_store_path + "\\global_status.txt");
    std::ofstream fout(status_file);
    for (const auto& p : global_status) fout << p.first << "|" << p.second << "\n";
    fout.close();

    std::string user_status_file = UTF8ToGBK(current_store_path + "\\user_goods_status.txt");
    std::ofstream fout2(user_status_file);
    for (const auto& person : user_goods_status) {
        for (const auto& good : person.second) {
            fout2 << person.first << "|" << good.first << "|" << good.second << "\n";
        }
    }
}

// ================= 批次文件保存与全局聚合 =================
void save_batch_data(const std::string& batch_name, const std::map<std::string, double>& prices, const std::map<std::string, std::map<std::string, int>>& stats) {
    std::string batch_path = UTF8ToGBK(current_store_path + "\\batches\\" + batch_name);
    if (!fs::exists(batch_path)) fs::create_directories(batch_path);

    std::ofstream fout(batch_path + "\\data.txt");
    for (const auto& p : prices) fout << "[PRICE]" << p.first << "|" << p.second << "\n";
    for (const auto& person : stats) {
        for (const auto& item : person.second) {
            fout << "[BUY]" << person.first << "|" << item.first << "|" << item.second << "\n";
        }
    }
}

void aggregate_all_batches() {
    global_stats.clear(); global_prices.clear();
    std::string batches_root = UTF8ToGBK(current_store_path + "\\batches");
    if (!fs::exists(batches_root)) return;

    for (const auto& entry : fs::directory_iterator(batches_root)) {
        if (entry.is_directory()) {
            std::string batch_name_gbk = entry.path().filename().string();
            wchar_t wbuf[MAX_PATH];
            MultiByteToWideChar(CP_ACP, 0, batch_name_gbk.c_str(), -1, wbuf, MAX_PATH);
            std::string batch_name_utf8 = WStringToUTF8(wbuf);

            std::string data_file = entry.path().string() + "\\data.txt";
            std::ifstream fin(data_file);
            if (!fin.is_open()) continue;

            std::map<std::string, double> current_batch_prices;
            std::vector<std::tuple<std::string, std::string, int>> current_batch_buys;

            std::string line;
            while (std::getline(fin, line)) {
                if (line.empty()) continue;
                if (line.substr(0, 7) == "[PRICE]") {
                    std::string content = line.substr(7); size_t pos = content.find('|');
                    if (pos != std::string::npos) current_batch_prices[content.substr(0, pos)] = std::stod(content.substr(pos + 1));
                }
                else if (line.substr(0, 5) == "[BUY]") {
                    std::string content = line.substr(5); size_t p1 = content.find('|'); size_t p2 = content.find('|', p1 + 1);
                    if (p1 != std::string::npos && p2 != std::string::npos) {
                        current_batch_buys.push_back(std::make_tuple(content.substr(0, p1), content.substr(p1 + 1, p2 - p1 - 1), std::stoi(content.substr(p2 + 1))));
                    }
                }
            }

            for (auto& buy : current_batch_buys) {
                std::string person = std::get<0>(buy);
                std::string good = std::get<1>(buy);
                int cnt = std::get<2>(buy);
                std::string combined_good = "[" + batch_name_utf8 + "] " + good;

                global_stats[person][combined_good] += cnt;
                if (current_batch_prices.count(good)) global_prices[combined_good] = current_batch_prices[good];
            }
        }
    }

    for (const auto& person : global_stats) {
        for (const auto& item : person.second) {
            if (user_goods_status[person.first].find(item.first) == user_goods_status[person.first].end()) {
                user_goods_status[person.first][item.first] = "未排发";
            }
        }
    }
    save_store_status();
}

// ================= Excel 解析 =================
TableData parse_excel(const std::string& input_filename) {
    TableData data;
    std::string gbk_path = UTF8ToGBK(input_filename);
    FILE* test_file = fopen(gbk_path.c_str(), "rb");
    if (!test_file) return data;
    fclose(test_file);

    xlsxioreader read_handle = xlsxioread_open(gbk_path.c_str());
    if (!read_handle) return data;
    xlsxioreadersheet sheet_handle = xlsxioread_sheet_open(read_handle, NULL, XLSXIOREAD_SKIP_NONE);
    if (!sheet_handle) { xlsxioread_close(read_handle); return data; }

    std::vector<std::vector<std::string>> all_rows;
    const char* cell_value = nullptr;
    while (xlsxioread_sheet_next_row(sheet_handle)) {
        std::vector<std::string> row_cells;
        while ((cell_value = xlsxioread_sheet_next_cell(sheet_handle)) != nullptr) {
            row_cells.push_back(cell_value ? cell_value : "");
        }
        bool isEmpty = true;
        for (const auto& c : row_cells) { if (!c.empty()) { isEmpty = false; break; } }
        if (!isEmpty) all_rows.push_back(row_cells);
    }
    xlsxioread_sheet_close(sheet_handle); xlsxioread_close(read_handle);
    if (all_rows.size() < 2) return data;

    int price_row_idx = -1, max_num_count = 0;
    size_t scan_limit = std::min(all_rows.size(), (size_t)5);
    for (size_t r = 0; r < scan_limit; ++r) {
        int numCount = 0;
        for (size_t c = 1; c < all_rows[r].size(); ++c) {
            try { if (!all_rows[r][c].empty()) { (void)std::stod(all_rows[r][c]); numCount++; } }
            catch (...) {}
        }
        if (numCount > max_num_count) { max_num_count = numCount; price_row_idx = (int)r; }
    }

    if (price_row_idx != -1 && max_num_count > 0) {
        int data_start_index = price_row_idx + 1;
        size_t col_offset = 1;
        int header_row_idx = price_row_idx - 1;
        size_t max_cols = all_rows[price_row_idx].size();
        if (header_row_idx >= 0 && all_rows[header_row_idx].size() > max_cols) max_cols = all_rows[header_row_idx].size();

        for (size_t i = col_offset; i < max_cols; ++i) {
            std::string h = "";
            if (header_row_idx >= 0 && i < all_rows[header_row_idx].size()) h = all_rows[header_row_idx][i];
            data.headers.push_back(h.empty() ? ("Item_" + std::to_string(i)) : h);
        }

        for (size_t i = col_offset; i < all_rows[price_row_idx].size(); ++i) {
            std::string good_name = data.headers[i - col_offset];
            try { data.prices[good_name] = std::stod(all_rows[price_row_idx][i]); }
            catch (...) { data.prices[good_name] = 0.0; }
        }

        for (size_t r = data_start_index; r < all_rows.size(); ++r) {
            const auto& row = all_rows[r];
            for (size_t i = 0; i < data.headers.size(); ++i) {
                size_t col_idx = i + col_offset;
                if (col_idx < row.size()) {
                    std::string person = row[col_idx];
                    person.erase(0, person.find_first_not_of(" \t\r\n"));
                    person.erase(person.find_last_not_of(" \t\r\n") + 1);
                    if (!person.empty()) data.stats[person][data.headers[i]]++;
                }
            }
        }
    }
    return data;
}

// ================= Excel 导出 =================
void export_summary() {
    std::string output_filename = current_store_path + "\\Summary.xlsx";
    std::string gbk_out_path = UTF8ToGBK(output_filename);

    xlsxiowriter write_handle = xlsxiowrite_open(gbk_out_path.c_str(), "Sheet1");
    if (!write_handle) return;

    xlsxiowrite_next_row(write_handle);
    xlsxiowrite_add_cell_string(write_handle, "cn");
    xlsxiowrite_add_cell_string(write_handle, "\xE5\x88\xB6\xE5\x93\x81");
    xlsxiowrite_add_cell_string(write_handle, "zfb");
    xlsxiowrite_add_cell_string(write_handle, "wx");
    xlsxiowrite_add_cell_string(write_handle, "cn");

    std::map<std::string, std::map<std::string, int>> export_stats;
    std::map<std::string, double> export_prices;

    for (const auto& pair_person : global_stats) {
        for (const auto& pair_item : pair_person.second) {
            std::string good_with_batch = pair_item.first;
            int cnt = pair_item.second;
            std::string pure_good = good_with_batch;
            size_t pos = pure_good.find("] ");
            if (pos != std::string::npos && pure_good.front() == '[') pure_good = pure_good.substr(pos + 2);

            export_stats[pair_person.first][pure_good] += cnt;
            if (export_prices.find(pure_good) == export_prices.end() && global_prices.count(good_with_batch)) {
                export_prices[pure_good] = global_prices[good_with_batch];
            }
        }
    }

    double grand_total = 0.0;

    for (const auto& pair_person : export_stats) {
        double total = 0.0; std::string detail_str;
        for (const auto& pair_item : pair_person.second) {
            std::string good = pair_item.first;
            int cnt = pair_item.second;
            total += (export_prices.count(good) ? export_prices[good] : 0.0) * cnt;
            if (!detail_str.empty()) detail_str += ", ";
            detail_str += good + " x" + std::to_string(cnt);
        }

        total = std::round(total * 100.0) / 100.0;
        grand_total += total;
        int fee_tier = static_cast<int>(std::ceil(total / 100.0));
        double wx = std::round((total + (fee_tier * 0.1)) * 100.0) / 100.0;

        std::stringstream ss_zfb, ss_wx;
        ss_zfb << std::fixed << std::setprecision(2) << total;
        ss_wx << std::fixed << std::setprecision(2) << wx;

        xlsxiowrite_next_row(write_handle);
        xlsxiowrite_add_cell_string(write_handle, pair_person.first.c_str());
        xlsxiowrite_add_cell_string(write_handle, detail_str.c_str());
        xlsxiowrite_add_cell_string(write_handle, ss_zfb.str().c_str());
        xlsxiowrite_add_cell_string(write_handle, ss_wx.str().c_str());
        xlsxiowrite_add_cell_string(write_handle, pair_person.first.c_str());
    }

    grand_total = std::round(grand_total * 100.0) / 100.0;
    std::stringstream ss_grand;
    ss_grand << std::fixed << std::setprecision(2) << grand_total;
    xlsxiowrite_next_row(write_handle);
    xlsxiowrite_add_cell_string(write_handle, "");
    xlsxiowrite_add_cell_string(write_handle, ss_grand.str().c_str());
    xlsxiowrite_add_cell_string(write_handle, "");
    xlsxiowrite_add_cell_string(write_handle, "");

    xlsxiowrite_close(write_handle);
}

void export_single_batch(const std::string& batch_name, const TableData& data) {
    std::string output_filename = current_store_path + "\\batches\\" + batch_name + "\\肾表.xlsx";
    std::string gbk_out_path = UTF8ToGBK(output_filename);

    xlsxiowriter write_handle = xlsxiowrite_open(gbk_out_path.c_str(), "Sheet1");
    if (!write_handle) return;

    xlsxiowrite_next_row(write_handle);
    xlsxiowrite_add_cell_string(write_handle, "cn");
    xlsxiowrite_add_cell_string(write_handle, "\xE5\x88\xB6\xE5\x93\x81");
    xlsxiowrite_add_cell_string(write_handle, "zfb");
    xlsxiowrite_add_cell_string(write_handle, "wx");
    xlsxiowrite_add_cell_string(write_handle, "cn");

    double grand_total = 0.0;

    for (const auto& pair_person : data.stats) {
        double total = 0.0; std::string detail_str;
        for (const auto& pair_item : pair_person.second) {
            std::string good = pair_item.first;
            int cnt = pair_item.second;
            double price = data.prices.count(good) ? data.prices.at(good) : 0.0;
            total += price * cnt;
            if (!detail_str.empty()) detail_str += ", ";
            detail_str += good + " x" + std::to_string(cnt);
        }

        total = std::round(total * 100.0) / 100.0;
        grand_total += total;
        int fee_tier = static_cast<int>(std::ceil(total / 100.0));
        double wx = std::round((total + (fee_tier * 0.1)) * 100.0) / 100.0;

        std::stringstream ss_zfb, ss_wx;
        ss_zfb << std::fixed << std::setprecision(2) << total;
        ss_wx << std::fixed << std::setprecision(2) << wx;

        xlsxiowrite_next_row(write_handle);
        xlsxiowrite_add_cell_string(write_handle, pair_person.first.c_str());
        xlsxiowrite_add_cell_string(write_handle, detail_str.c_str());
        xlsxiowrite_add_cell_string(write_handle, ss_zfb.str().c_str());
        xlsxiowrite_add_cell_string(write_handle, ss_wx.str().c_str());
        xlsxiowrite_add_cell_string(write_handle, pair_person.first.c_str());
    }

    grand_total = std::round(grand_total * 100.0) / 100.0;
    std::stringstream ss_grand;
    ss_grand << std::fixed << std::setprecision(2) << grand_total;
    xlsxiowrite_next_row(write_handle);
    xlsxiowrite_add_cell_string(write_handle, "合计");
    xlsxiowrite_add_cell_string(write_handle, "");
    xlsxiowrite_add_cell_string(write_handle, ss_grand.str().c_str());
    xlsxiowrite_add_cell_string(write_handle, "");
    xlsxiowrite_add_cell_string(write_handle, "");

    xlsxiowrite_close(write_handle);
}


bool import_excel_to_batch(const std::string& filepath, const std::string& batch_name) {
    TableData newTable = parse_excel(filepath);
    if (newTable.prices.empty()) { return false; }

    std::string final_batch_name = batch_name;
    // ★ 删掉原来这里的 fs::exists 和 fs::remove_all 判断

    save_batch_data(final_batch_name, newTable.prices, newTable.stats);
    export_single_batch(final_batch_name, newTable);

    aggregate_all_batches();
    export_summary();

    return true;
}

std::vector<std::string> get_all_stores() {
    std::vector<std::string> stores;
    std::string data_root = exe_dir + "\\data";
    std::string data_root_gbk = UTF8ToGBK(data_root);
    if (fs::exists(data_root_gbk)) {
        for (const auto& entry : fs::directory_iterator(data_root_gbk)) {
            if (entry.is_directory()) {
                std::string name_gbk = entry.path().filename().string();
                wchar_t wbuf[MAX_PATH];
                MultiByteToWideChar(CP_ACP, 0, name_gbk.c_str(), -1, wbuf, MAX_PATH);
                stores.push_back(WStringToUTF8(wbuf));
            }
        }
    }
    return stores;
}

// 获取某人的所有制品和对应状态 (如果没状态，默认"未排发")
std::map<std::string, std::string> get_user_goods(const std::string& person_name) {
    std::map<std::string, std::string> result;
    if (global_stats.find(person_name) != global_stats.end()) {
        for (const auto& item : global_stats[person_name]) {
            std::string status = "未排发";
            if (user_goods_status[person_name].find(item.first) != user_goods_status[person_name].end()) {
                status = user_goods_status[person_name][item.first];
            }
            result[item.first] = status;
        }
    }
    return result;
}

// 批量更新状态
void update_user_goods_status(const std::string& person_name, const std::vector<std::string>& goods, const std::string& new_status) {
    for (const auto& good : goods) {
        user_goods_status[person_name][good] = new_status;
    }
    save_store_status(); // 保存到本地 txt
}

// 一键清理所有已排发
void clear_all_dispatched_goods() {
    for (auto& person : user_goods_status) {
        for (auto it = person.second.begin(); it != person.second.end(); ) {
            if (it->second == "已排发") {
                it = person.second.erase(it); // 删除该记录
            } else {
                ++it;
            }
        }
    }
    save_store_status();
}

std::vector<UserQueryResult> query_user_across_stores(const std::string& user_cn) {
    std::vector<UserQueryResult> results;
    std::string data_root = exe_dir + "\\data";
    std::string data_root_gbk = UTF8ToGBK(data_root);

    if (!fs::exists(data_root_gbk)) return results;

    // 遍历所有谷团
    for (const auto& entry : fs::directory_iterator(data_root_gbk)) {
        if (entry.is_directory()) {
            std::string store_name_gbk = entry.path().filename().string();
            wchar_t wbuf[MAX_PATH];
            MultiByteToWideChar(CP_ACP, 0, store_name_gbk.c_str(), -1, wbuf, MAX_PATH);
            std::string store_name_utf8 = WStringToUTF8(wbuf);

            // 暂时保存当前全局状态，查询完恢复（防止污染主界面状态）
            std::string old_path = current_store_path;
            std::map<std::string, std::map<std::string, int>> old_stats = global_stats;
            std::map<std::string, std::map<std::string, std::string>> old_status = user_goods_status;

            // 切换到目标谷团加载数据
            current_store_path = data_root + "\\" + store_name_utf8;
            load_store_status();
            aggregate_all_batches();

            // 查找该用户
            if (global_stats.find(user_cn) != global_stats.end()) {
                for (const auto& pair_item : global_stats[user_cn]) {
                    std::string good = pair_item.first;
                    int cnt = pair_item.second;
                    std::string status = "未排发";
                    if (user_goods_status[user_cn].count(good)) {
                        status = user_goods_status[user_cn][good];
                    }
                    results.push_back({store_name_utf8, good, cnt, status});
                }
            }

            // 恢复当前全局状态
            current_store_path = old_path;
            global_stats = old_stats;
            user_goods_status = old_status;
        }
    }
    return results;
}