//
// system.h - 核心类 TradeSystem 声明（对应 DSH.md §5）
//
#ifndef CAMPUS_IDLE_TRADE_SYSTEM_H
#define CAMPUS_IDLE_TRADE_SYSTEM_H

#include <string>
#include <vector>

#include "models.h"

class TradeSystem {
private:
    // ---- 数据成员（DSH.md §5）----
    std::vector<User>         users_;
    std::vector<Product>      products_;
    std::vector<Order>        orders_;
    std::vector<CategoryInfo> categories_;
    std::vector<Announcement> announcements_;
    PlatformConfig            config_;
    User*                     currentUser_ = nullptr; // 当前登录用户

    std::string dataDir_; // 数据目录（启动时定位）

    // ---- 内部辅助 ----
    bool userExists(const std::string& id) const;
    bool productExists(const std::string& id) const;
    bool orderExists(const std::string& id) const;
    User*    findUser(const std::string& id);
    Product* findProduct(const std::string& id);
    Order*   findOrder(const std::string& id);
    const User*    findUser(const std::string& id) const;
    const Product* findProduct(const std::string& id) const;
    const Order*   findOrder(const std::string& id) const;
    // 初始化默认分类与默认配置
    void initCategories();
    void initConfig();
    // 若用户表为空，写入内置种子账号（三角色各一），便于测试
    void seedDefaultUsers();

    // ---- 文件读写内部实现（单文件）----
    bool loadUsers();
    bool loadProducts();
    bool loadOrders();
    bool loadCategories();
    bool loadAnnouncements();
    bool loadConfig();
    bool saveUsers() const;
    bool saveProducts() const;
    bool saveOrders() const;
    bool saveCategories() const;
    bool saveAnnouncements() const;
    bool saveConfig() const;

public:
    // dataDir 为空时自动定位正式数据目录；测试时传入 test/data 实现数据隔离
    explicit TradeSystem(const std::string& dataDir = "");

    // ---- 文件读写（DSH.md §2.2-F / §8）----
    bool loadAll();   // 从 data/ 加载全部数据
    bool saveAll();   // 全量写回 data/
    bool exportReport(); // 导出报表（V1.2 起实现，V1.0 占位）

    // ---- 登录与权限（DSH.md §6.1）----
    bool login(const std::string& id, const std::string& pwd);
    void logout();
    bool hasPermission(Role required) const;
    bool changePassword(const std::string& oldPwd, const std::string& newPwd);

    // ---- 当前登录用户信息 ----
    User* currentUser();
    const User* currentUser() const;
    bool isLoggedIn() const;

    // ---- 录入（批量，自动校验）V1.1 起实现 ----
    void addUser();
    void addProduct();
    void addOrder();

    // ---- 查询 ----
    void queryProduct();
    void queryOrder();
    void queryUser();
    void queryTop10Hot();
    void queryPendingProducts();
    void queryUnpaidOrders();
    void queryOffShelfProducts();
    void queryAfterSaleOrders();
    void showFullRecord(const Order& o) const;

    // ---- 修改 ----
    void updateUser();
    void updateProduct();
    void updateOrder();

    // ---- V1.3 业务流转（商品/订单状态机，DSH.md §7）----
    void reviewProduct();      // 商品审核：待审核 → 上架/驳回删除
    void buyProduct();         // 学生购买：下单（待付款），可选立即支付
    void payOrder();           // 支付确认：待付款 → 待发货（商品联动已售出）
    void shipOrder();          // 发货确认：待发货 → 已完成
    void requestAfterSale();   // 买家申请售后：已完成 → 售后中
    void processAfterSale();   // 运营售后处理：售后中 → 已完成（记录处理结果）
    void offShelfMyProduct();  // 学生下架自己的商品：上架 → 下架

    // ---- 删除（先定位 -> 展示 -> 输入确认指令）----
    void deleteUser();
    void deleteProduct();
    void deleteOrder();

    // ---- 排序 ----
    void sortByPublishTime();
    void sortBySales();
    void sortByOrderTime();

    // ---- 统计（含函数重载）----
    void statByTimeRange();
    double calcConversionRate();
    double calcConversionRate(const std::string& category);
    void statCategoryShare();
    void statDailyWeeklyDistribution();
    double statShelfRate();   // 返回上架核销率（%），供统计与报表复用
    void statUserActivity();

    // ---- 分类 / 规则 / 公告 ----
    void manageCategory();
    void editPlatformConfig();
    void publishAnnouncement();
    void listAnnouncements() const;

    // ---- 加分扩展 ----
    void recommendSimilar(const std::string& productId);
    bool autoScreenIllegal(Product& p);
    void rateTransaction();
    void filterByPriceRange();
    void checkDataAnomaly();

    // ---- 展示（V1.0 已实现的基础展示）----
    void showAllProducts() const;  // 完整展示所有二手商品（列表）
    void showAllOrders() const;    // 完整展示全部交易订单（列表）
};

#endif // CAMPUS_IDLE_TRADE_SYSTEM_H
