//
// utils.cpp - 工具层实现（DSH.md §9）
//
#include "utils.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace utils {

// ==================== 控制台编码 ====================
void initConsole() {
#ifdef _WIN32
    // 切换控制台代码页为 UTF-8，避免中文乱码
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    // 启用虚拟终端序列（可选，美化输出；失败不影响运行）
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
#endif
    // Linux/其他平台无需处理
}

void clearScreen() {
#ifdef _WIN32
    if (std::system("cls") != 0) { /* 忽略 */ }
#else
    if (std::system("clear") != 0) { /* 忽略 */ }
#endif
}

// ==================== 时间工具 ====================
bool isValidTime(const std::string& t) {
    // 格式：YYYY-MM-DD HH:MM
    if (t.size() != 16) return false;
    if (t[4] != '-' || t[7] != '-' || t[10] != ' ' || t[13] != ':') return false;
    for (int i = 0; i < 16; ++i) {
        if (i == 4 || i == 7 || i == 10 || i == 13) continue;
        if (!std::isdigit(static_cast<unsigned char>(t[i]))) return false;
    }
    int year  = std::stoi(t.substr(0, 4));
    int month = std::stoi(t.substr(5, 2));
    int day   = std::stoi(t.substr(8, 2));
    int hour  = std::stoi(t.substr(11, 2));
    int min   = std::stoi(t.substr(14, 2));
    if (month < 1 || month > 12) return false;
    if (hour < 0 || hour > 23 || min < 0 || min > 59) return false;
    // 每月天数
    static const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    // 闰年2月
    if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))) {
        maxDay = 29;
    }
    if (day < 1 || day > maxDay) return false;
    return true;
}

std::string nowTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &tt);
#else
    localtime_r(&tt, &local);
#endif
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d",
                  local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
                  local.tm_hour, local.tm_min);
    return std::string(buf);
}

// ==================== 字符串工具 ====================
std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

std::string toLower(const std::string& s) {
    std::string r = s;
    std::transform(r.begin(), r.end(), r.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return r;
}

std::vector<std::string> split(const std::string& s, char delim) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == delim) {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    out.push_back(cur);
    return out;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    return toLower(haystack).find(toLower(needle)) != std::string::npos;
}

std::string formatPrice(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << v;
    return oss.str();
}

// ==================== 类型安全输入 ====================
static void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

std::string readLine(const std::string& prompt) {
    if (!prompt.empty()) std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        // 输入流结束（EOF/管道关闭）：干净退出，避免后续读取死循环
        std::cout << std::endl;
        std::exit(0);
    }
    return trim(line);
}

int readInt(const std::string& prompt, int min, int max) {
    for (;;) {
        std::string line = readLine(prompt);
        if (line.empty()) continue;
        std::istringstream iss(line);
        int v = 0;
        char extra = 0;
        if (iss >> v && !(iss >> extra) && v >= min && v <= max) {
            return v;
        }
        std::cout << "输入无效，请输入 " << min << "~" << max << " 之间的整数：" << std::endl;
    }
}

double readDouble(const std::string& prompt, double min, double max) {
    for (;;) {
        std::string line = readLine(prompt);
        if (line.empty()) continue;
        std::istringstream iss(line);
        double v = 0.0;
        char extra = 0;
        if (iss >> v && !(iss >> extra) && v >= min && v <= max) {
            return v;
        }
        std::cout << "输入无效，请输入 " << utils::formatPrice(min) << "~"
                  << utils::formatPrice(max) << " 之间的数值：" << std::endl;
    }
}

double readDoubleOrDefault(const std::string& prompt, double min, double max,
                           double defaultValue) {
    for (;;) {
        std::string line = readLine(prompt);
        if (line.empty()) return defaultValue;
        std::istringstream iss(line);
        double v = 0.0;
        char extra = 0;
        if (iss >> v && !(iss >> extra) && v >= min && v <= max) {
            return v;
        }
        std::cout << "输入无效，请输入 " << utils::formatPrice(min) << "~"
                  << utils::formatPrice(max) << " 之间的数值（回车使用默认值 "
                  << utils::formatPrice(defaultValue) << "）：" << std::endl;
    }
}

bool readConfirm(const std::string& prompt, const std::string& keyword) {
    std::string line = readLine(prompt);
    return toLower(trim(line)) == toLower(keyword);
}

void pause() {
    std::cout << "按回车键继续...";
    std::string dummy;
    std::getline(std::cin, dummy);
}

// ==================== 菜单/界面打印 ====================
void printDivider() {
    std::cout << "================================================================" << std::endl;
}

void printTitle(const std::string& title) {
    printDivider();
    std::cout << title << std::endl;
    printDivider();
}

void printMenuHeader(const std::string& title) {
    printDivider();
    std::cout << "  " << title << std::endl;
    printDivider();
}

void printEmpty() {
    std::cout << std::endl;
}

// ==================== 文件路径 ====================
std::string locateDataDir() {
    // 从当前目录向上查找含 data/ 的目录（兼容从 build/ 或项目根目录运行）
    fs::path cur = fs::current_path();
    for (;;) {
        fs::path candidate = cur / "data";
        if (fs::exists(candidate)) {
            return candidate.string();
        }
        if (!cur.has_parent_path() || cur == cur.parent_path()) break;
        cur = cur.parent_path();
    }
    // 找不到则使用相对路径（程序会尝试创建）
    return "data";
}

std::string joinPath(const std::string& dir, const std::string& file) {
    return dir + "/" + file;
}

} // namespace utils
