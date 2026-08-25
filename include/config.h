//
// config.h - 全局常量与配置
// 项目：校园二手物品交易平台管理系统 CampusIdleTradeSys
// 依据：docs/DSH.md（开发用设计文档，不推送 GitHub）
//
#ifndef CAMPUS_IDLE_TRADE_CONFIG_H
#define CAMPUS_IDLE_TRADE_CONFIG_H

#include <string>

namespace cfg {

// ---- 程序版本 ----
inline const std::string kVersion      = "V1.0.0";
inline const std::string kProjectName  = "校园二手物品交易平台管理系统";
inline const std::string kCompetition  = "2026年第四届大学生信息系统创新大赛 - C++编程巅峰赛";

// ---- 数据文件目录与文件名 ----
inline const std::string kDataDir        = "data";
inline const std::string kReportsDir     = "reports";
inline const std::string kUserFile       = "users.txt";
inline const std::string kProductFile    = "products.txt";
inline const std::string kOrderFile      = "orders.txt";
inline const std::string kCategoryFile   = "categories.txt";
inline const std::string kAnnounceFile   = "announcements.txt";
inline const std::string kConfigFile     = "config.txt";

// ---- 报表文件名 ----
inline const std::string kStatReportFile    = "stat_report.txt";
inline const std::string kTop10ReportFile   = "top10_report.txt";
inline const std::string kUnfinishedFile    = "unfinished_orders.txt";

// ---- 删除确认指令 ----
inline const std::string kConfirmWord = "CONFIRM";

// ---- 登录失败次数上限 ----
inline const int kMaxLoginAttempts = 3;

} // namespace cfg

#endif // CAMPUS_IDLE_TRADE_CONFIG_H
