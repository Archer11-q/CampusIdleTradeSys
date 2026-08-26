//
// utils.h - 工具层（DSH.md §9 校验规则统一实现处）
// 时间校验、字符串工具、类型安全输入、菜单打印、控制台编码
//
#ifndef CAMPUS_IDLE_TRADE_UTILS_H
#define CAMPUS_IDLE_TRADE_UTILS_H

#include <string>
#include <vector>

namespace utils {

// ---- 控制台编码 ----
// Windows 下将控制台代码页切换为 UTF-8（65001），避免中文乱码；其他平台无操作。
void initConsole();
// 清屏：Windows 用 cls，Linux/macOS 用 clear
void clearScreen();

// ---- 时间工具 ----
// 校验时间字符串格式：YYYY-MM-DD HH:MM（含月/日/时/分合法性）
bool isValidTime(const std::string& t);
// 获取当前本地时间，格式 YYYY-MM-DD HH:MM
std::string nowTime();

// ---- 字符串工具 ----
std::string trim(const std::string& s);
std::string toLower(const std::string& s);
// 将字符串按分隔符拆分
std::vector<std::string> split(const std::string& s, char delim);
// 字符串是否包含（忽略大小写，用于模糊查询）
bool containsIgnoreCase(const std::string& haystack, const std::string& needle);
// 数字格式化：保留两位小数输出
std::string formatPrice(double v);

// ---- 类型安全输入（读整行 -> 解析 -> 失败重输，杜绝残留换行死循环）----
// 读取一行（去除首尾空白）
std::string readLine(const std::string& prompt);
// 读取整数，范围 [min,max]，失败自动重输
int readInt(const std::string& prompt, int min, int max);
// 读取浮点数，范围 [min,max]，失败自动重输
double readDouble(const std::string& prompt, double min, double max);
// 读取浮点数：直接回车返回 defaultValue，其余同 readDouble
double readDoubleOrDefault(const std::string& prompt, double min, double max, double defaultValue);
// 读取确认：输入指定关键字返回 true（提示语自定义，默认 CONFIRM）
bool readConfirm(const std::string& prompt, const std::string& keyword);
// 按任意键继续
void pause();

// ---- 菜单/界面打印 ----
void printTitle(const std::string& title);      // 分隔线 + 居中标题
void printDivider();                            // 分隔线
void printMenuHeader(const std::string& title); // 菜单头（含程序名）
void printEmpty();                              // 空行

// ---- 文件路径 ----
// 定位数据目录：从当前工作目录逐级向上查找含 data/ 的目录（兼容从 build/ 运行）
// 找不到则返回相对路径 "data"。确保目录存在。
std::string locateDataDir();
// 拼接路径：dir + "/" + filename
std::string joinPath(const std::string& dir, const std::string& file);

} // namespace utils

#endif // CAMPUS_IDLE_TRADE_UTILS_H
