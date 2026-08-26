//
// main.cpp - 程序入口
// 控制台循环菜单模式（DSH.md §6）：欢迎页 -> 登录 -> 角色主菜单 -> 循环
//
#include <iostream>

#include "config.h"
#include "system.h"
#include "utils.h"

// ==================== 菜单打印 ====================
static void printWelcome() {
    utils::clearScreen();
    utils::printMenuHeader(cfg::kProjectName + "  " + cfg::kVersion);
    utils::printDivider();
    std::cout << "提示：内置测试账号" << std::endl;
    std::cout << "  学生：2023001001 / 123456" << std::endl;
    std::cout << "  运营：op0001 / op123456" << std::endl;
    std::cout << "  管理员：admin / admin123" << std::endl;
    utils::printDivider();
}

static void printStudentMenu() {
    utils::clearScreen();
    utils::printMenuHeader("普通学生用户");
    std::cout << " 1  浏览全部商品" << std::endl;
    std::cout << " 2  按分类/关键词检索商品" << std::endl;
    std::cout << " 3  查看商品详情" << std::endl;
    std::cout << " 4  发布闲置商品" << std::endl;
    std::cout << " 5  编辑我的商品" << std::endl;
    std::cout << " 6  下架我的商品" << std::endl;
    std::cout << " 7  我的订单查询" << std::endl;
    std::cout << " 8  订单进度跟踪" << std::endl;
    std::cout << " 9  购买商品（下单）" << std::endl;
    std::cout << "10  申请售后" << std::endl;
    std::cout << "11  交易口碑评分" << std::endl;
    std::cout << "12  价格区间智能筛选" << std::endl;
    std::cout << "13  相似商品推荐" << std::endl;
    std::cout << "14  修改个人资料" << std::endl;
    std::cout << "15  重置登录密码" << std::endl;
    std::cout << "16  浏览平台公告" << std::endl;
    std::cout << " 0  退出登录" << std::endl;
    utils::printDivider();
}

static void printOperatorMenu() {
    utils::clearScreen();
    utils::printMenuHeader("平台运营商户");
    std::cout << " 1  商品录入（批量）" << std::endl;
    std::cout << " 2  订单录入（批量）" << std::endl;
    std::cout << " 3  商品审核" << std::endl;
    std::cout << " 4  商品修改" << std::endl;
    std::cout << " 5  商品下架/删除" << std::endl;
    std::cout << " 6  订单状态管理" << std::endl;
    std::cout << " 7  发货确认" << std::endl;
    std::cout << " 8  售后响应与处理" << std::endl;
    std::cout << " 9  商品分类管理" << std::endl;
    std::cout << "10  价格规则/发布规范配置" << std::endl;
    std::cout << "11  交易数据统计" << std::endl;
    std::cout << "12  报表导出" << std::endl;
    std::cout << " 0  退出登录" << std::endl;
    utils::printDivider();
}

// ==================== 运营：订单状态管理子菜单（V1.3 状态机） ====================
static void runOrderStatusMenu(TradeSystem& sys) {
    for (;;) {
        utils::clearScreen();
        utils::printMenuHeader("订单状态管理");
        std::cout << " 1  支付确认（待付款 → 待发货）" << std::endl;
        std::cout << " 2  发货确认（待发货 → 已完成）" << std::endl;
        std::cout << " 3  售后处理（售后中 → 已完成）" << std::endl;
        std::cout << " 4  订单信息修改（通用）" << std::endl;
        std::cout << " 0  返回上级菜单" << std::endl;
        utils::printDivider();
        int choice = utils::readInt("请选择操作：", 0, 4);
        switch (choice) {
            case 0: return;
            case 1: sys.payOrder(); break;
            case 2: sys.shipOrder(); break;
            case 3: sys.processAfterSale(); break;
            case 4: sys.updateOrder(); break;
            default: break;
        }
    }
}

static void printAdminMenu() {
    utils::clearScreen();
    utils::printMenuHeader("系统管理员");
    std::cout << " 1  新增用户账号" << std::endl;
    std::cout << " 2  注销用户账号" << std::endl;
    std::cout << " 3  重置账号密码" << std::endl;
    std::cout << " 4  商户资质审核" << std::endl;
    std::cout << " 5  运营账号权限管理" << std::endl;
    std::cout << " 6  全局数据监控" << std::endl;
    std::cout << " 7  年度/学期统计分析" << std::endl;
    std::cout << " 8  品类占比/流转趋势分析" << std::endl;
    std::cout << " 9  系统公告发布" << std::endl;
    std::cout << "10  数据异常检查" << std::endl;
    std::cout << " 0  退出登录" << std::endl;
    utils::printDivider();
}

// ==================== 数据统计子菜单（运营 11 / 管理员 7） ====================
static void runStatMenu(TradeSystem& sys) {
    for (;;) {
        utils::clearScreen();
        utils::printMenuHeader("交易数据统计");
        std::cout << " 1  指定时间段统计（订单量/交易额/转化率）" << std::endl;
        std::cout << " 2  品类销量分布与交易额占比" << std::endl;
        std::cout << " 3  每日/每周下单时段分布" << std::endl;
        std::cout << " 4  用户交易活跃度分析" << std::endl;
        std::cout << " 5  闲置商品上架核销率" << std::endl;
        std::cout << " 0  返回上级菜单" << std::endl;
        utils::printDivider();
        int choice = utils::readInt("请选择操作：", 0, 5);
        switch (choice) {
            case 0: return;
            case 1: sys.statByTimeRange(); break;
            case 2: sys.statCategoryShare(); break;
            case 3: sys.statDailyWeeklyDistribution(); break;
            case 4: sys.statUserActivity(); break;
            case 5: {
                utils::printTitle("闲置商品上架核销率");
                std::cout << "上架核销率：" << utils::formatPrice(sys.statShelfRate()) << "%"
                          << std::endl;
                utils::pause();
                break;
            }
            default: break;
        }
    }
}

// ==================== 学生菜单分发 ====================
static void runStudentMenu(TradeSystem& sys) {
    for (;;) {
        printStudentMenu();
        int choice = utils::readInt("请选择操作：", 0, 16);
        switch (choice) {
            case 0: sys.logout(); return;
            case 1: sys.showAllProducts(); break;
            case 2: sys.queryProduct(); break;
            case 3: sys.queryProduct(); break;          // 详情复用查询定位
            case 4: sys.addProduct(); break;
            case 5: sys.updateProduct(); break;
            case 6: sys.offShelfMyProduct(); break;     // 下架我的商品
            case 7: sys.queryOrder(); break;
            case 8: sys.queryOrder(); break;            // 进度跟踪复用查询
            case 9: sys.buyProduct(); break;            // 购买商品（下单）
            case 10: sys.requestAfterSale(); break;     // 申请售后
            case 11: sys.rateTransaction(); break;      // 交易口碑评分（V1.4）
            case 12: sys.filterByPriceRange(); break;   // 价格区间智能筛选（V1.4）
            case 13: {
                // 相似商品推荐（V1.4）
                std::string pid = utils::readLine("输入参考商品编号：");
                sys.recommendSimilar(pid);
                break;
            }
            case 14: sys.updateUser(); break;
            case 15: {
                // 交互式密码重置（登录权限验证扩展）
                std::string oldP = utils::readLine("原密码：");
                std::string newP1 = utils::readLine("新密码：");
                std::string newP2 = utils::readLine("确认新密码：");
                if (newP1 != newP2) {
                    std::cout << "两次输入的新密码不一致，重置失败。" << std::endl;
                } else if (sys.changePassword(oldP, newP1)) {
                    std::cout << "密码重置成功。" << std::endl;
                } else {
                    std::cout << "原密码错误，重置失败。" << std::endl;
                }
                break;
            }
            case 16: sys.listAnnouncements(); break;
            default: break;
        }
        utils::pause();
    }
}

// ==================== 运营菜单分发 ====================
static void runOperatorMenu(TradeSystem& sys) {
    for (;;) {
        printOperatorMenu();
        int choice = utils::readInt("请选择操作：", 0, 12);
        switch (choice) {
            case 0: sys.logout(); return;
            case 1: sys.addProduct(); break;
            case 2: sys.addOrder(); break;
            case 3: sys.reviewProduct(); break;         // 商品审核（V1.3）
            case 4: sys.updateProduct(); break;
            case 5: sys.deleteProduct(); break;
            case 6: runOrderStatusMenu(sys); break;     // 订单状态管理（V1.3）
            case 7: sys.shipOrder(); break;             // 发货确认（V1.3）
            case 8: sys.processAfterSale(); break;      // 售后处理（V1.3）
            case 9: sys.manageCategory(); break;
            case 10: sys.editPlatformConfig(); break;
            case 11: runStatMenu(sys); break;
            case 12: sys.exportReport(); break;
            default: break;
        }
        utils::pause();
    }
}

// ==================== 管理员：数据监控子菜单（含专项查询与排序） ====================
static void runAdminMonitor(TradeSystem& sys) {
    for (;;) {
        utils::clearScreen();
        utils::printMenuHeader("全局数据监控 / 专项查询");
        std::cout << " 1  完整展示所有商品" << std::endl;
        std::cout << " 2  完整展示全部交易订单" << std::endl;
        std::cout << " 3  热销商品 TOP10" << std::endl;
        std::cout << " 4  待审核商品查询" << std::endl;
        std::cout << " 5  未支付订单查询" << std::endl;
        std::cout << " 6  已下架闲置商品查询" << std::endl;
        std::cout << " 7  售后中订单筛选" << std::endl;
        std::cout << " 8  用户信息查询" << std::endl;
        std::cout << " 9  商品排序浏览" << std::endl;
        std::cout << "10  订单排序浏览" << std::endl;
        std::cout << " 0  返回上级菜单" << std::endl;
        utils::printDivider();
        int choice = utils::readInt("请选择操作：", 0, 10);
        switch (choice) {
            case 0: return;
            case 1: sys.showAllProducts(); break;
            case 2: sys.showAllOrders(); break;
            case 3: sys.queryTop10Hot(); break;
            case 4: sys.queryPendingProducts(); break;
            case 5: sys.queryUnpaidOrders(); break;
            case 6: sys.queryOffShelfProducts(); break;
            case 7: sys.queryAfterSaleOrders(); break;
            case 8: sys.queryUser(); break;
            case 9: {
                utils::printTitle("商品排序浏览");
                std::cout << "1 按发布时间（早→晚）  2 按成交销量（高→低）" << std::endl;
                int s = utils::readInt("请选择：", 1, 2);
                if (s == 1) sys.sortByPublishTime();
                else sys.sortBySales();
                return; // 排序结果展示完直接返回主菜单（避免双重 pause）
            }
            case 10:
                sys.sortByOrderTime();
                return; // 同上
            default: break;
        }
        utils::pause();
    }
}

// ==================== 管理员菜单分发 ====================
static void runAdminMenu(TradeSystem& sys) {
    for (;;) {
        printAdminMenu();
        int choice = utils::readInt("请选择操作：", 0, 10);
        switch (choice) {
            case 0: sys.logout(); return;
            case 1: sys.addUser(); break;
            case 2: sys.deleteUser(); break;
            case 3: sys.updateUser(); break;
            case 4: sys.updateUser(); break;            // 商户审核复用修改（V1.3 细化）
            case 5: sys.manageCategory(); break;        // 权限管理 V1.3 细化
            case 6: runAdminMonitor(sys); break;        // 全局数据监控 + 专项查询 + 排序
            case 7: runStatMenu(sys); break;            // 年度/学期统计分析
            case 8: sys.statCategoryShare(); break;     // 品类占比/流转趋势分析
            case 9: sys.publishAnnouncement(); break;
            case 10: sys.checkDataAnomaly(); break;
            default: break;
        }
        utils::pause();
    }
}

// ==================== 登录流程 ====================
// 返回 true 表示本次登录流程正常结束（可回到登录界面）；
// 返回 false 表示连续登录失败超过次数上限，程序应退出。
static bool runLogin(TradeSystem& sys) {
    for (int attempt = 1; attempt <= cfg::kMaxLoginAttempts; ++attempt) {
        utils::clearScreen();
        utils::printMenuHeader("用户登录（输入 0 退出系统）");
        std::string id  = utils::readLine("账号：");
        if (id == "0") {
            return false; // 用户选择退出系统
        }
        std::string pwd = utils::readLine("密码：");
        if (sys.login(id, pwd)) {
            std::cout << "登录成功！欢迎 " << sys.currentUser()->name << "（"
                      << roleToZh(sys.currentUser()->role) << "）" << std::endl;
            utils::pause();
            switch (sys.currentUser()->role) {
                case Role::Student:  runStudentMenu(sys);  break;
                case Role::Operator: runOperatorMenu(sys); break;
                case Role::Admin:    runAdminMenu(sys);    break;
            }
            return true; // 退出登录后回到登录界面
        }
        std::cout << "账号或密码错误（第 " << attempt << "/" << cfg::kMaxLoginAttempts
                  << " 次）" << std::endl;
        utils::pause();
    }
    std::cout << "连续登录失败超过 " << cfg::kMaxLoginAttempts << " 次，程序退出。" << std::endl;
    return false;
}

// ==================== 主入口 ====================
int main(int argc, char* argv[]) {
    utils::initConsole();

    // 解析命令行参数：--data-dir <path>（测试时指定隔离数据目录）
    std::string dataDir;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--data-dir" && i + 1 < argc) {
            dataDir = argv[++i];
        }
    }

    TradeSystem sys(dataDir);
    if (!sys.loadAll()) {
        std::cout << "警告：部分数据文件加载失败，已使用空数据启动。" << std::endl;
    }

    printWelcome();
    utils::pause();

    bool running = true;
    while (running) {
        running = runLogin(sys);
        if (running) {
            std::cout << "已退出登录。" << std::endl;
        }
    }
    std::cout << "程序已退出，感谢使用！" << std::endl;
    return 0;
}
