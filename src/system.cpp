//
// system.cpp - 核心类 TradeSystem 实现
// V1.0：数据加载/保存、登录权限、基础展示、菜单框架占位
//
#include "system.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

#include "config.h"
#include "utils.h"

namespace fs = std::filesystem;

// ==================== 构造与初始化 ====================
TradeSystem::TradeSystem(const std::string& dataDir) {
    dataDir_ = dataDir.empty() ? utils::locateDataDir() : dataDir;
    fs::create_directories(dataDir_);
    fs::create_directories(utils::joinPath(dataDir_, "..")); // 确保项目根存在
    fs::create_directories(cfg::kReportsDir);
    initCategories();
    initConfig();
}

void TradeSystem::initCategories() {
    categories_.clear();
    categories_.push_back({categoryToStr(Category::Digital),  "数码电子产品：手机、电脑、耳机等", true});
    categories_.push_back({categoryToStr(Category::Books),    "教材教辅、课外读物", true});
    categories_.push_back({categoryToStr(Category::Daily),    "生活用品：台灯、收纳、衣物等", true});
    categories_.push_back({categoryToStr(Category::Sports),   "运动器材：球拍、哑铃、瑜伽垫等", true});
    categories_.push_back({categoryToStr(Category::Postgrad), "考研资料、笔记、真题", true});
    categories_.push_back({categoryToStr(Category::Other),    "其他闲置物品", true});
}

void TradeSystem::initConfig() {
    config_.maxPrice = 5000.0;
    config_.minPrice = 0.0;
    config_.publishRules = "发布规范：商品信息须真实有效，禁止虚假宣传与违禁品交易。";
    config_.bannedWords = {"赌博", "毒品", "枪支", "管制刀具", "假币", "发票"};
}

// ==================== 内部辅助 ====================
bool TradeSystem::userExists(const std::string& id) const {
    return std::any_of(users_.begin(), users_.end(),
                       [&](const User& u) { return u.accountId == id; });
}

bool TradeSystem::productExists(const std::string& id) const {
    return std::any_of(products_.begin(), products_.end(),
                       [&](const Product& p) { return p.productId == id; });
}

bool TradeSystem::orderExists(const std::string& id) const {
    return std::any_of(orders_.begin(), orders_.end(),
                       [&](const Order& o) { return o.orderId == id; });
}

User* TradeSystem::findUser(const std::string& id) {
    for (auto& u : users_) {
        if (u.accountId == id) return &u;
    }
    return nullptr;
}

Product* TradeSystem::findProduct(const std::string& id) {
    for (auto& p : products_) {
        if (p.productId == id) return &p;
    }
    return nullptr;
}

Order* TradeSystem::findOrder(const std::string& id) {
    for (auto& o : orders_) {
        if (o.orderId == id) return &o;
    }
    return nullptr;
}

const User* TradeSystem::findUser(const std::string& id) const {
    for (const auto& u : users_) {
        if (u.accountId == id) return &u;
    }
    return nullptr;
}

const Product* TradeSystem::findProduct(const std::string& id) const {
    for (const auto& p : products_) {
        if (p.productId == id) return &p;
    }
    return nullptr;
}

const Order* TradeSystem::findOrder(const std::string& id) const {
    for (const auto& o : orders_) {
        if (o.orderId == id) return &o;
    }
    return nullptr;
}

void TradeSystem::seedDefaultUsers() {
    // 内置种子账号：三角色各一（便于测试与演示）
    std::string now = utils::nowTime();
    users_.push_back({"2023001001", "张三", "123456", Role::Student,
                      "13800000001", "zhangsan@stu.edu.cn", now, true, 5.0});
    users_.push_back({"op0001", "运营小张", "op123456", Role::Operator,
                      "13900000002", "op@campus.com", now, true, 5.0});
    users_.push_back({"admin", "管理员", "admin123", Role::Admin,
                      "13700000003", "admin@campus.com", now, true, 5.0});
    saveUsers();
}

// ==================== 文件读写 ====================
bool TradeSystem::loadAll() {
    bool ok = true;
    ok = loadUsers() && ok;
    ok = loadProducts() && ok;
    ok = loadOrders() && ok;
    ok = loadCategories() && ok;
    ok = loadAnnouncements() && ok;
    ok = loadConfig() && ok;

    // 首次运行：用户表为空时写入种子账号
    if (users_.empty()) {
        seedDefaultUsers();
    }
    if (categories_.empty()) {
        initCategories();
        saveCategories();
    }
    return ok;
}

bool TradeSystem::saveAll() {
    bool ok = true;
    ok = saveUsers() && ok;
    ok = saveProducts() && ok;
    ok = saveOrders() && ok;
    ok = saveCategories() && ok;
    ok = saveAnnouncements() && ok;
    ok = saveConfig() && ok;
    return ok;
}

bool TradeSystem::exportReport() {
    std::cout << "报表导出功能将在后续版本（V1.2）实现。" << std::endl;
    utils::pause();
    return true;
}

// ---- 单文件读写 ----
static std::string sanitizeField(const std::string& s) {
    // 字段内不允许出现分隔符 '|'，写入时替换为空格，读取不受影响
    std::string r = s;
    std::replace(r.begin(), r.end(), '|', ' ');
    return r;
}

bool TradeSystem::loadUsers() {
    std::string path = utils::joinPath(dataDir_, cfg::kUserFile);
    std::ifstream in(path);
    if (!in) return false; // 文件不存在视为空数据
    users_.clear();
    std::string line;
    // 跳过首行表头
    std::getline(in, line);
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto f = utils::split(line, '|');
        if (f.size() < 9) continue;
        User u;
        u.accountId    = f[0];
        u.name         = f[1];
        u.password     = f[2];
        u.role         = roleFromStr(f[3]);
        u.phone        = f[4];
        u.email        = f[5];
        u.registerTime = f[6];
        u.active       = (f[7] == "1");
        try { u.creditScore = std::stod(f[8]); } catch (...) { u.creditScore = 5.0; }
        users_.push_back(u);
    }
    return true;
}

bool TradeSystem::loadProducts() {
    std::string path = utils::joinPath(dataDir_, cfg::kProductFile);
    std::ifstream in(path);
    if (!in) return false;
    products_.clear();
    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto f = utils::split(line, '|');
        if (f.size() < 11) continue;
        Product p;
        p.productId     = f[0];
        p.publisherId   = f[1];
        p.publisherName = f[2];
        p.name          = f[3];
        p.category      = categoryFromStr(f[4]);
        p.condition     = conditionFromStr(f[5]);
        try { p.price = std::stod(f[6]); } catch (...) { p.price = 0.0; }
        p.publishTime   = f[7];
        p.status        = productStatusFromStr(f[8]);
        try { p.salesCount = std::stoi(f[9]); } catch (...) { p.salesCount = 0; }
        p.remark        = f[10];
        products_.push_back(p);
    }
    return true;
}

bool TradeSystem::loadOrders() {
    std::string path = utils::joinPath(dataDir_, cfg::kOrderFile);
    std::ifstream in(path);
    if (!in) return false;
    orders_.clear();
    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto f = utils::split(line, '|');
        if (f.size() < 10) continue;
        Order o;
        o.orderId       = f[0];
        o.productId     = f[1];
        o.buyerId       = f[2];
        o.buyerName     = f[3];
        o.orderTime     = f[4];
        try { o.amount = std::stod(f[5]); } catch (...) { o.amount = 0.0; }
        o.payStatus     = payStatusFromStr(f[6]);
        o.fulfillStatus = fulfillStatusFromStr(f[7]);
        o.afterSaleInfo = f[8];
        o.remark        = f[9];
        orders_.push_back(o);
    }
    return true;
}

bool TradeSystem::loadCategories() {
    std::string path = utils::joinPath(dataDir_, cfg::kCategoryFile);
    std::ifstream in(path);
    if (!in) return false;
    categories_.clear();
    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto f = utils::split(line, '|');
        if (f.size() < 3) continue;
        CategoryInfo c;
        c.name        = f[0];
        c.description = f[1];
        c.enabled     = (f[2] == "1");
        categories_.push_back(c);
    }
    return true;
}

bool TradeSystem::loadAnnouncements() {
    std::string path = utils::joinPath(dataDir_, cfg::kAnnounceFile);
    std::ifstream in(path);
    if (!in) return false;
    announcements_.clear();
    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto f = utils::split(line, '|');
        if (f.size() < 5) continue;
        Announcement a;
        a.id          = f[0];
        a.title       = f[1];
        a.content     = f[2];
        a.publishTime = f[3];
        a.publisher   = f[4];
        announcements_.push_back(a);
    }
    return true;
}

bool TradeSystem::loadConfig() {
    std::string path = utils::joinPath(dataDir_, cfg::kConfigFile);
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    if (std::getline(in, line)) {
        auto f = utils::split(line, '|');
        if (f.size() >= 3) {
            try { config_.maxPrice = std::stod(f[0]); } catch (...) {}
            try { config_.minPrice = std::stod(f[1]); } catch (...) {}
            config_.publishRules = f[2];
        }
    }
    // 读取禁售词（每行一个，'#' 开头为注释）
    config_.bannedWords.clear();
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        config_.bannedWords.push_back(utils::trim(line));
    }
    if (config_.bannedWords.empty()) {
        config_.bannedWords = {"赌博", "毒品", "枪支", "管制刀具", "假币", "发票"};
    }
    return true;
}

bool TradeSystem::saveUsers() const {
    std::string path = utils::joinPath(dataDir_, cfg::kUserFile);
    std::ofstream out(path);
    if (!out) return false;
    out << "accountId|name|password|role|phone|email|registerTime|active|creditScore" << std::endl;
    for (const auto& u : users_) {
        out << u.accountId << '|' << sanitizeField(u.name) << '|' << u.password << '|'
            << roleToStr(u.role) << '|' << sanitizeField(u.phone) << '|'
            << sanitizeField(u.email) << '|' << u.registerTime << '|'
            << (u.active ? 1 : 0) << '|' << u.creditScore << std::endl;
    }
    return true;
}

bool TradeSystem::saveProducts() const {
    std::string path = utils::joinPath(dataDir_, cfg::kProductFile);
    std::ofstream out(path);
    if (!out) return false;
    out << "productId|publisherId|publisherName|name|category|condition|price|publishTime|status|salesCount|remark"
        << std::endl;
    for (const auto& p : products_) {
        out << p.productId << '|' << p.publisherId << '|' << sanitizeField(p.publisherName)
            << '|' << sanitizeField(p.name) << '|' << categoryToStr(p.category) << '|'
            << conditionToStr(p.condition) << '|' << p.price << '|' << p.publishTime << '|'
            << productStatusToStr(p.status) << '|' << p.salesCount << '|'
            << sanitizeField(p.remark) << std::endl;
    }
    return true;
}

bool TradeSystem::saveOrders() const {
    std::string path = utils::joinPath(dataDir_, cfg::kOrderFile);
    std::ofstream out(path);
    if (!out) return false;
    out << "orderId|productId|buyerId|buyerName|orderTime|amount|payStatus|fulfillStatus|afterSaleInfo|remark"
        << std::endl;
    for (const auto& o : orders_) {
        out << o.orderId << '|' << o.productId << '|' << o.buyerId << '|'
            << sanitizeField(o.buyerName) << '|' << o.orderTime << '|' << o.amount << '|'
            << payStatusToStr(o.payStatus) << '|' << fulfillStatusToStr(o.fulfillStatus)
            << '|' << sanitizeField(o.afterSaleInfo) << '|' << sanitizeField(o.remark)
            << std::endl;
    }
    return true;
}

bool TradeSystem::saveCategories() const {
    std::string path = utils::joinPath(dataDir_, cfg::kCategoryFile);
    std::ofstream out(path);
    if (!out) return false;
    out << "name|description|enabled" << std::endl;
    for (const auto& c : categories_) {
        out << c.name << '|' << sanitizeField(c.description) << '|' << (c.enabled ? 1 : 0)
            << std::endl;
    }
    return true;
}

bool TradeSystem::saveAnnouncements() const {
    std::string path = utils::joinPath(dataDir_, cfg::kAnnounceFile);
    std::ofstream out(path);
    if (!out) return false;
    out << "id|title|content|publishTime|publisher" << std::endl;
    for (const auto& a : announcements_) {
        out << a.id << '|' << sanitizeField(a.title) << '|' << sanitizeField(a.content)
            << '|' << a.publishTime << '|' << a.publisher << std::endl;
    }
    return true;
}

bool TradeSystem::saveConfig() const {
    std::string path = utils::joinPath(dataDir_, cfg::kConfigFile);
    std::ofstream out(path);
    if (!out) return false;
    out << config_.maxPrice << '|' << config_.minPrice << '|'
        << sanitizeField(config_.publishRules) << std::endl;
    out << "# 禁售词库（每行一个）" << std::endl;
    for (const auto& w : config_.bannedWords) {
        out << w << std::endl;
    }
    return true;
}

// ==================== 登录与权限 ====================
bool TradeSystem::login(const std::string& id, const std::string& pwd) {
    User* u = findUser(id);
    if (!u || !u->active) return false;
    if (u->password != pwd) return false;
    currentUser_ = u;
    return true;
}

void TradeSystem::logout() {
    currentUser_ = nullptr;
}

bool TradeSystem::hasPermission(Role required) const {
    if (!currentUser_) return false;
    // 管理员可访问一切；运营可访问学生+运营；学生仅学生
    if (currentUser_->role == Role::Admin) return true;
    if (currentUser_->role == Role::Operator) {
        return required == Role::Operator || required == Role::Student;
    }
    return required == Role::Student;
}

bool TradeSystem::changePassword(const std::string& oldPwd, const std::string& newPwd) {
    if (!currentUser_) return false;
    if (currentUser_->password != oldPwd) return false;
    currentUser_->password = newPwd;
    saveUsers();
    return true;
}

User* TradeSystem::currentUser() { return currentUser_; }
const User* TradeSystem::currentUser() const { return currentUser_; }
bool TradeSystem::isLoggedIn() const { return currentUser_ != nullptr; }

// ==================== 基础展示（V1.0 已实现） ====================
void TradeSystem::showAllProducts() const {
    if (products_.empty()) {
        std::cout << "（暂无商品数据）" << std::endl;
        return;
    }
    std::cout << "商品编号 | 名称 | 分类 | 新旧 | 标价 | 发布时间 | 状态 | 销量 | 发布人" << std::endl;
    utils::printDivider();
    for (const auto& p : products_) {
        std::cout << p.productId << " | " << p.name << " | " << categoryToZh(p.category)
                  << " | " << conditionToZh(p.condition) << " | " << utils::formatPrice(p.price)
                  << " | " << p.publishTime << " | " << productStatusToZh(p.status)
                  << " | " << p.salesCount << " | " << p.publisherName << std::endl;
    }
}

void TradeSystem::showAllOrders() const {
    if (orders_.empty()) {
        std::cout << "（暂无订单数据）" << std::endl;
        return;
    }
    std::cout << "订单ID | 商品编号 | 买家 | 下单时间 | 金额 | 支付 | 履约状态 | 备注" << std::endl;
    utils::printDivider();
    for (const auto& o : orders_) {
        std::cout << o.orderId << " | " << o.productId << " | " << o.buyerName
                  << " | " << o.orderTime << " | " << utils::formatPrice(o.amount)
                  << " | " << payStatusToZh(o.payStatus) << " | "
                  << fulfillStatusToZh(o.fulfillStatus) << " | " << o.remark << std::endl;
    }
}

void TradeSystem::showFullRecord(const Order& o) const {
    const Product* p = findProduct(o.productId);
    std::cout << "===== 核心完整记录 =====" << std::endl;
    if (p) {
        std::cout << "商品编号：" << p->productId << "  发布人：" << p->publisherName
                  << "（" << p->publisherId << "）" << std::endl;
        std::cout << "商品名称：" << p->name << "  分类：" << categoryToZh(p->category)
                  << "  新旧：" << conditionToZh(p->condition) << std::endl;
        std::cout << "商品标价：" << utils::formatPrice(p->price)
                  << "  发布时间：" << p->publishTime
                  << "  商品状态：" << productStatusToZh(p->status) << std::endl;
    } else {
        std::cout << "商品编号：" << o.productId << "（关联商品不存在或已删除）" << std::endl;
    }
    std::cout << "订单ID：" << o.orderId << "  购买人：" << o.buyerName << "（" << o.buyerId << "）"
              << std::endl;
    std::cout << "下单时间：" << o.orderTime << "  交易金额：" << utils::formatPrice(o.amount)
              << std::endl;
    std::cout << "支付状态：" << payStatusToZh(o.payStatus)
              << "  履约状态：" << fulfillStatusToZh(o.fulfillStatus) << std::endl;
    if (!o.remark.empty()) std::cout << "交易备注：" << o.remark << std::endl;
    if (!o.afterSaleInfo.empty()) std::cout << "售后信息：" << o.afterSaleInfo << std::endl;
    std::cout << "========================" << std::endl;
}

// ==================== 占位实现（后续版本填充） ====================
static void notImplemented(const std::string& feature) {
    std::cout << "【" << feature << "】功能将在后续版本实现（见 DSH.md §12 版本规划）。" << std::endl;
    utils::pause();
}

void TradeSystem::addUser()                 { notImplemented("用户录入"); }
void TradeSystem::addProduct()              { notImplemented("商品录入"); }
void TradeSystem::addOrder()                { notImplemented("订单录入"); }
void TradeSystem::queryProduct()            { notImplemented("商品查询"); }
void TradeSystem::queryOrder()              { notImplemented("订单查询"); }
void TradeSystem::queryUser()               { notImplemented("用户查询"); }
void TradeSystem::queryTop10Hot()           { notImplemented("热销商品TOP10"); }
void TradeSystem::queryPendingProducts()    { notImplemented("待审核商品查询"); }
void TradeSystem::queryUnpaidOrders()       { notImplemented("未支付订单查询"); }
void TradeSystem::queryOffShelfProducts()   { notImplemented("已下架商品查询"); }
void TradeSystem::queryAfterSaleOrders()    { notImplemented("售后中订单查询"); }
void TradeSystem::updateUser()              { notImplemented("用户信息修改"); }
void TradeSystem::updateProduct()           { notImplemented("商品信息修改"); }
void TradeSystem::updateOrder()             { notImplemented("订单信息修改"); }
void TradeSystem::deleteUser()              { notImplemented("用户删除"); }
void TradeSystem::deleteProduct()           { notImplemented("商品删除"); }
void TradeSystem::deleteOrder()             { notImplemented("订单删除"); }
void TradeSystem::sortByPublishTime()       { notImplemented("按发布时间排序"); }
void TradeSystem::sortBySales()             { notImplemented("按销量排序"); }
void TradeSystem::sortByOrderTime()         { notImplemented("按下单时间排序"); }
void TradeSystem::statByTimeRange()         { notImplemented("时段统计"); }
double TradeSystem::calcConversionRate() { return 0.0; }
double TradeSystem::calcConversionRate(const std::string&) { return 0.0; }
void TradeSystem::statCategoryShare()       { notImplemented("品类占比统计"); }
void TradeSystem::statDailyWeeklyDistribution() { notImplemented("时段分布统计"); }
void TradeSystem::statShelfRate()           { notImplemented("上架核销率统计"); }
void TradeSystem::statUserActivity()        { notImplemented("用户活跃度分析"); }
void TradeSystem::manageCategory()          { notImplemented("分类管理"); }
void TradeSystem::editPlatformConfig()      { notImplemented("平台规则配置"); }
void TradeSystem::publishAnnouncement()     { notImplemented("公告发布"); }
void TradeSystem::listAnnouncements() const {
    if (announcements_.empty()) {
        std::cout << "（暂无公告）" << std::endl;
        return;
    }
    for (const auto& a : announcements_) {
        std::cout << "[" << a.id << "] " << a.title << "  " << a.publishTime
                  << " 发布人：" << a.publisher << std::endl;
        std::cout << "  " << a.content << std::endl;
        utils::printDivider();
    }
}
void TradeSystem::recommendSimilar(const std::string&) { notImplemented("相似商品推荐"); }
bool TradeSystem::autoScreenIllegal(Product&) { return false; }
void TradeSystem::rateTransaction()         { notImplemented("交易口碑评分"); }
void TradeSystem::filterByPriceRange()      { notImplemented("价格区间筛选"); }
void TradeSystem::checkDataAnomaly()        { notImplemented("数据异常检查"); }
