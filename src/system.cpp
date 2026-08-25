//
// system.cpp - 核心类 TradeSystem 实现
// V1.0：数据加载/保存、登录权限、基础展示、菜单框架占位
//
#include "system.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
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
    utils::printTitle("报表导出（reports/ 目录）");
    fs::create_directories(cfg::kReportsDir);

    // 1. 统计分析结果
    {
        std::string path = utils::joinPath(cfg::kReportsDir, cfg::kStatReportFile);
        std::ofstream out(path);
        if (!out) {
            std::cout << "导出失败：" << path << std::endl;
            utils::pause();
            return false;
        }
        out << "校园二手物品交易平台 - 统计分析报表" << std::endl;
        out << "导出时间：" << utils::nowTime() << std::endl;
        out << "----------------------------------------" << std::endl;
        out << "商品总数：" << products_.size() << std::endl;
        out << "订单总数：" << orders_.size() << std::endl;
        out << "用户总数：" << users_.size() << std::endl;
        out << "全平台商品成交转化率：" << utils::formatPrice(calcConversionRate()) << "%" << std::endl;
        out << "闲置商品上架核销率：" << utils::formatPrice(statShelfRate()) << "%" << std::endl;
        out << std::endl << "各品类销量与交易额占比：" << std::endl;
        for (const auto& cat : allCategoriesZh()) {
            int sales = 0;
            double amt = 0.0;
            for (const auto& o : orders_) {
                if (o.payStatus != PayStatus::Paid) continue;
                const Product* p = findProduct(o.productId);
                if (p && categoryToZh(p->category) == cat) {
                    ++sales;
                    amt += o.amount;
                }
            }
            out << "  " << cat << "：销量=" << sales << "，交易额=" << utils::formatPrice(amt)
                << std::endl;
        }
    }

    // 2. 热销商品 TOP10
    {
        std::string path = utils::joinPath(cfg::kReportsDir, cfg::kTop10ReportFile);
        std::ofstream out(path);
        if (!out) {
            std::cout << "导出失败：" << path << std::endl;
            utils::pause();
            return false;
        }
        out << "校园二手物品交易平台 - 热销商品 TOP10" << std::endl;
        out << "导出时间：" << utils::nowTime() << std::endl;
        out << "----------------------------------------" << std::endl;
        std::vector<Product> sorted = products_;
        std::sort(sorted.begin(), sorted.end(), [](const Product& a, const Product& b) {
            if (a.salesCount != b.salesCount) return a.salesCount > b.salesCount;
            return a.price > b.price;
        });
        int n = std::min(10, static_cast<int>(sorted.size()));
        if (n == 0) {
            out << "（暂无商品数据）" << std::endl;
        } else {
            for (int i = 0; i < n; ++i) {
                out << (i + 1) << ". " << sorted[i].productId << " " << sorted[i].name
                    << " 销量=" << sorted[i].salesCount
                    << " 标价=" << utils::formatPrice(sorted[i].price) << std::endl;
            }
        }
    }

    // 3. 未完成订单列表
    {
        std::string path = utils::joinPath(cfg::kReportsDir, cfg::kUnfinishedFile);
        std::ofstream out(path);
        if (!out) {
            std::cout << "导出失败：" << path << std::endl;
            utils::pause();
            return false;
        }
        out << "校园二手物品交易平台 - 未完成订单列表" << std::endl;
        out << "导出时间：" << utils::nowTime() << std::endl;
        out << "----------------------------------------" << std::endl;
        bool any = false;
        for (const auto& o : orders_) {
            if (o.fulfillStatus == OrderFulfillStatus::Done) continue;
            any = true;
            out << o.orderId << " | 商品=" << o.productId << " | 买家=" << o.buyerName
                << " | " << o.orderTime << " | " << utils::formatPrice(o.amount)
                << " | 支付=" << payStatusToZh(o.payStatus)
                << " | 履约=" << fulfillStatusToZh(o.fulfillStatus) << std::endl;
        }
        if (!any) out << "（所有订单均已完成）" << std::endl;
    }

    std::cout << "已导出 3 份报表：" << std::endl;
    std::cout << "  " << cfg::kStatReportFile << std::endl;
    std::cout << "  " << cfg::kTop10ReportFile << std::endl;
    std::cout << "  " << cfg::kUnfinishedFile << std::endl;
    utils::pause();
    return true;
}

// ---- 单文件读写 ----
static std::string sanitizeField(const std::string& s) {
    // 字段内不允许出现分隔符 '|' 与换行（避免破坏 | 分隔格式），写入时替换
    std::string r = s;
    std::replace(r.begin(), r.end(), '|', ' ');
    std::replace(r.begin(), r.end(), '\n', ' ');
    std::replace(r.begin(), r.end(), '\r', ' ');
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

// ==================== V1.1：批量录入（含校验） ====================

// 分类菜单选择
static Category chooseCategory() {
    std::cout << "商品分类：1 数码  2 书籍  3 生活用品  4 运动器材  5 考研资料  6 其他" << std::endl;
    int c = utils::readInt("请选择分类：", 1, 6);
    switch (c) {
        case 1: return Category::Digital;
        case 2: return Category::Books;
        case 3: return Category::Daily;
        case 4: return Category::Sports;
        case 5: return Category::Postgrad;
        default: return Category::Other;
    }
}

// 新旧程度菜单选择
static Condition chooseCondition() {
    std::cout << "新旧程度：1 全新  2 9成新  3 8成新  4 7成新  5 6成新及以下" << std::endl;
    int c = utils::readInt("请选择新旧程度：", 1, 5);
    switch (c) {
        case 1: return Condition::BrandNew;
        case 2: return Condition::Nine;
        case 3: return Condition::Eight;
        case 4: return Condition::Seven;
        default: return Condition::SixOrBelow;
    }
}

// 时间输入：直接回车用当前时间
static std::string inputTimeOrDefault(const std::string& prompt) {
    for (;;) {
        std::string t = utils::readLine(prompt);
        if (t.empty()) return utils::nowTime();
        if (utils::isValidTime(t)) return t;
        std::cout << "时间格式应为 YYYY-MM-DD HH:MM，请重新输入。" << std::endl;
    }
}

// 时间输入（可选）：回车返回空串（用于查询"不限"条件）
static std::string inputTimeOptional(const std::string& prompt) {
    for (;;) {
        std::string t = utils::readLine(prompt);
        if (t.empty()) return "";
        if (utils::isValidTime(t)) return t;
        std::cout << "时间格式应为 YYYY-MM-DD HH:MM，请重新输入。" << std::endl;
    }
}

void TradeSystem::addUser() {
    if (!hasPermission(Role::Admin)) {
        std::cout << "权限不足：仅系统管理员可新增用户账号。" << std::endl;
        utils::pause();
        return;
    }
    utils::printTitle("用户账号录入（批量，输入 0 结束）");
    int count = 0;
    for (;;) {
        std::string id = utils::readLine("账号（学号/运营号/管理员号）：");
        if (id == "0") break;
        if (id.empty()) { std::cout << "账号不能为空。" << std::endl; continue; }
        if (userExists(id)) {
            std::cout << "账号 " << id << " 已存在，请重新输入。" << std::endl;
            continue;
        }
        std::string name = utils::readLine("姓名：");
        if (name.empty()) { std::cout << "姓名不能为空。" << std::endl; continue; }
        std::string pwd = utils::readLine("密码：");
        if (pwd.empty()) { std::cout << "密码不能为空。" << std::endl; continue; }
        std::cout << "角色：1 学生  2 平台运营  3 系统管理员" << std::endl;
        int r = utils::readInt("请选择角色：", 1, 3);
        Role role = (r == 2) ? Role::Operator : (r == 3) ? Role::Admin : Role::Student;
        std::string phone = utils::readLine("联系电话（可直接回车跳过）：");
        std::string email = utils::readLine("邮箱（可直接回车跳过）：");
        User u;
        u.accountId = id;
        u.name = name;
        u.password = pwd;
        u.role = role;
        u.phone = phone;
        u.email = email;
        u.registerTime = utils::nowTime();
        u.active = true;
        u.creditScore = 5.0;
        users_.push_back(u);
        ++count;
        std::cout << "已录入 " << count << " 条。" << std::endl;
    }
    if (count > 0) {
        saveAll();
        std::cout << "用户录入完成，共 " << count << " 条，已保存。" << std::endl;
    } else {
        std::cout << "未录入任何数据。" << std::endl;
    }
    utils::pause();
}

void TradeSystem::addProduct() {
    if (!hasPermission(Role::Student)) {
        std::cout << "权限不足：仅学生用户与平台运营可发布/录入商品。" << std::endl;
        utils::pause();
        return;
    }
    utils::printTitle("商品录入（批量，输入 0 结束）");
    int count = 0;
    for (;;) {
        std::string id = utils::readLine("商品编号（如 P2026001）：");
        if (id == "0") break;
        if (id.empty()) { std::cout << "商品编号不能为空。" << std::endl; continue; }
        if (productExists(id)) {
            std::cout << "商品编号 " << id << " 已存在，请重新输入。" << std::endl;
            continue;
        }
        std::string name = utils::readLine("商品名称：");
        if (name.empty()) { std::cout << "商品名称不能为空。" << std::endl; continue; }
        Category cat = chooseCategory();
        Condition cond = chooseCondition();
        double price = utils::readDouble("商品标价：", config_.minPrice, config_.maxPrice);
        std::string pubTime = inputTimeOrDefault("发布时间（回车用当前时间）：");

        Product p;
        p.productId = id;
        p.name = name;
        p.category = cat;
        p.condition = cond;
        p.price = price;
        p.publishTime = pubTime;
        p.remark = utils::readLine("商品描述/备注（可直接回车跳过）：");
        // 违规词自动筛查（加分扩展，V1.4 完善）：命中则拒绝录入
        if (autoScreenIllegal(p)) {
            std::cout << "【拦截】商品名称/描述命中禁售词库，疑似违规商品，录入被拒绝。" << std::endl;
            continue;
        }
        // 学生发布默认待审核；运营录入默认上架
        if (currentUser_->role == Role::Student) {
            p.publisherId = currentUser_->accountId;
            p.publisherName = currentUser_->name;
            p.status = ProductStatus::Pending;
        } else {
            std::string pubId = utils::readLine("发布人学号：");
            const User* pub = findUser(pubId);
            if (!pub || pub->role != Role::Student) {
                std::cout << "发布人学号不存在或不是学生账号，请重新录入该商品。" << std::endl;
                continue;
            }
            p.publisherId = pub->accountId;
            p.publisherName = pub->name;
            p.status = ProductStatus::OnSale;
        }
        p.salesCount = 0;
        products_.push_back(p);
        ++count;
        std::cout << "已录入 " << count << " 条。" << std::endl;
    }
    if (count > 0) {
        saveAll();
        std::cout << "商品录入完成，共 " << count << " 条，已保存。" << std::endl;
    } else {
        std::cout << "未录入任何数据。" << std::endl;
    }
    utils::pause();
}

void TradeSystem::addOrder() {
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可录入订单。" << std::endl;
        utils::pause();
        return;
    }
    utils::printTitle("订单录入（批量，输入 0 结束）");
    int count = 0;
    for (;;) {
        std::string id = utils::readLine("订单ID（如 O2026001）：");
        if (id == "0") break;
        if (id.empty()) { std::cout << "订单ID不能为空。" << std::endl; continue; }
        if (orderExists(id)) {
            std::cout << "订单ID " << id << " 已存在，请重新输入。" << std::endl;
            continue;
        }
        std::string pid = utils::readLine("商品编号：");
        const Product* p = findProduct(pid);
        if (!p) {
            std::cout << "商品编号 " << pid << " 不存在，请重新录入该订单。" << std::endl;
            continue;
        }
        std::string bid = utils::readLine("购买人学号：");
        const User* buyer = findUser(bid);
        if (!buyer || buyer->role != Role::Student) {
            std::cout << "购买人学号不存在或不是学生账号，请重新录入该订单。" << std::endl;
            continue;
        }

        Order o;
        o.orderId = id;
        o.productId = pid;
        o.buyerId = buyer->accountId;
        o.buyerName = buyer->name;
        double defaultAmount = p->price;
        o.amount = utils::readDoubleOrDefault(
            "交易金额（回车用商品标价 " + utils::formatPrice(defaultAmount) + "）：",
            config_.minPrice, config_.maxPrice, defaultAmount);
        o.orderTime = inputTimeOrDefault("下单时间（回车用当前时间）：");
        std::cout << "支付状态：1 已支付  2 未支付" << std::endl;
        int pay = utils::readInt("请选择支付状态：", 1, 2);
        o.payStatus = (pay == 1) ? PayStatus::Paid : PayStatus::Unpaid;
        std::cout << "履约状态：1 待付款  2 待发货  3 已完成  4 售后中" << std::endl;
        int fl = utils::readInt("请选择履约状态：", 1, 4);
        switch (fl) {
            case 1: o.fulfillStatus = OrderFulfillStatus::PendingPay; break;
            case 2: o.fulfillStatus = OrderFulfillStatus::PendingShip; break;
            case 3: o.fulfillStatus = OrderFulfillStatus::Done; break;
            default: o.fulfillStatus = OrderFulfillStatus::AfterSale; break;
        }
        o.afterSaleInfo = "";
        o.remark = utils::readLine("交易备注（可直接回车跳过）：");
        orders_.push_back(o);
        ++count;
        std::cout << "已录入 " << count << " 条。" << std::endl;
    }
    if (count > 0) {
        saveAll();
        std::cout << "订单录入完成，共 " << count << " 条，已保存。" << std::endl;
    } else {
        std::cout << "未录入任何数据。" << std::endl;
    }
    utils::pause();
}

// ==================== V1.1：多条件查询 ====================

void TradeSystem::queryProduct() {
    utils::printTitle("商品查询（多条件组合，可逐项叠加）");
    bool byId = false;       std::string qId;
    bool byName = false;     std::string qName;
    bool byPub = false;      std::string qPub;
    bool byCat = false;      Category qCat = Category::Other;
    bool byTime = false;     std::string qT1, qT2;
    bool byPrice = false;    double qP1 = 0, qP2 = 0;

    for (;;) {
        std::cout << "选择条件：1 商品编号  2 名称模糊  3 发布人学号  4 分类  5 时间范围  6 价格区间  0 开始查询"
                  << std::endl;
        int c = utils::readInt("请选择：", 0, 6);
        if (c == 0) break;
        switch (c) {
            case 1: byId = true;  qId = utils::readLine("商品编号："); break;
            case 2: byName = true; qName = utils::readLine("商品名称关键词："); break;
            case 3: byPub = true;  qPub = utils::readLine("发布人学号："); break;
            case 4: byCat = true;  qCat = chooseCategory(); break;
            case 5: {
                byTime = true;
                qT1 = inputTimeOptional("起始时间（YYYY-MM-DD HH:MM，回车不限）：");
                if (qT1.empty()) { qT1 = "0000-01-01 00:00"; }
                qT2 = inputTimeOptional("截止时间（YYYY-MM-DD HH:MM，回车不限）：");
                if (qT2.empty()) { qT2 = "9999-12-31 23:59"; }
                break;
            }
            case 6: {
                byPrice = true;
                qP1 = utils::readDouble("最低价：", config_.minPrice, config_.maxPrice);
                qP2 = utils::readDouble("最高价：", qP1, config_.maxPrice);
                break;
            }
            default: break;
        }
    }

    std::vector<const Product*> hits;
    for (const auto& p : products_) {
        if (byId && p.productId != qId) continue;
        if (byName && !utils::containsIgnoreCase(p.name, qName)) continue;
        if (byPub && p.publisherId != qPub) continue;
        if (byCat && p.category != qCat) continue;
        if (byTime && (p.publishTime < qT1 || p.publishTime > qT2)) continue;
        if (byPrice && (p.price < qP1 || p.price > qP2)) continue;
        hits.push_back(&p);
    }

    if (hits.empty()) {
        std::cout << "未找到符合条件的商品。" << std::endl;
    } else {
        std::cout << "共找到 " << hits.size() << " 件商品：" << std::endl;
        std::cout << "商品编号 | 名称 | 分类 | 新旧 | 标价 | 发布时间 | 状态 | 发布人" << std::endl;
        utils::printDivider();
        for (const auto* p : hits) {
            std::cout << p->productId << " | " << p->name << " | " << categoryToZh(p->category)
                      << " | " << conditionToZh(p->condition) << " | " << utils::formatPrice(p->price)
                      << " | " << p->publishTime << " | " << productStatusToZh(p->status)
                      << " | " << p->publisherName << std::endl;
        }
    }
    utils::pause();
}

void TradeSystem::queryOrder() {
    utils::printTitle("订单查询（多条件组合，可逐项叠加）");
    bool byId = false;       std::string qId;
    bool byPid = false;      std::string qPid;
    bool byBuyer = false;    std::string qBuyer;
    bool byTime = false;     std::string qT1, qT2;
    bool byAmount = false;   double qA1 = 0, qA2 = 0;

    for (;;) {
        std::cout << "选择条件：1 订单ID  2 商品编号  3 购买人学号  4 下单时间范围  5 金额区间  0 开始查询"
                  << std::endl;
        int c = utils::readInt("请选择：", 0, 5);
        if (c == 0) break;
        switch (c) {
            case 1: byId = true;  qId = utils::readLine("订单ID："); break;
            case 2: byPid = true; qPid = utils::readLine("商品编号："); break;
            case 3: byBuyer = true; qBuyer = utils::readLine("购买人学号："); break;
            case 4: {
                byTime = true;
                qT1 = inputTimeOptional("起始时间（回车不限）：");
                if (qT1.empty()) { qT1 = "0000-01-01 00:00"; }
                qT2 = inputTimeOptional("截止时间（回车不限）：");
                if (qT2.empty()) { qT2 = "9999-12-31 23:59"; }
                break;
            }
            case 5: {
                byAmount = true;
                qA1 = utils::readDouble("最低金额：", config_.minPrice, config_.maxPrice);
                qA2 = utils::readDouble("最高金额：", qA1, config_.maxPrice);
                break;
            }
            default: break;
        }
    }

    std::vector<const Order*> hits;
    for (const auto& o : orders_) {
        if (byId && o.orderId != qId) continue;
        if (byPid && o.productId != qPid) continue;
        if (byBuyer && o.buyerId != qBuyer) continue;
        if (byTime && (o.orderTime < qT1 || o.orderTime > qT2)) continue;
        if (byAmount && (o.amount < qA1 || o.amount > qA2)) continue;
        hits.push_back(&o);
    }

    if (hits.empty()) {
        std::cout << "未找到符合条件的订单。" << std::endl;
    } else {
        std::cout << "共找到 " << hits.size() << " 笔订单：" << std::endl;
        std::cout << "订单ID | 商品编号 | 买家 | 下单时间 | 金额 | 支付 | 履约状态" << std::endl;
        utils::printDivider();
        for (const auto* o : hits) {
            std::cout << o->orderId << " | " << o->productId << " | " << o->buyerName
                      << " | " << o->orderTime << " | " << utils::formatPrice(o->amount)
                      << " | " << payStatusToZh(o->payStatus) << " | "
                      << fulfillStatusToZh(o->fulfillStatus) << std::endl;
        }
    }
    utils::pause();
}

void TradeSystem::queryUser() {
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可查询用户信息。" << std::endl;
        utils::pause();
        return;
    }
    utils::printTitle("用户查询");
    std::cout << "查询方式：1 按账号  2 按姓名模糊  3 按角色" << std::endl;
    int c = utils::readInt("请选择：", 1, 3);
    std::string qId, qName;
    Role qRole = Role::Student;
    bool byRole = false;
    if (c == 1) {
        qId = utils::readLine("账号：");
    } else if (c == 2) {
        qName = utils::readLine("姓名关键词：");
    } else {
        byRole = true;
        std::cout << "角色：1 学生  2 平台运营  3 系统管理员" << std::endl;
        int r = utils::readInt("请选择角色：", 1, 3);
        qRole = (r == 2) ? Role::Operator : (r == 3) ? Role::Admin : Role::Student;
    }

    std::vector<const User*> hits;
    for (const auto& u : users_) {
        if (c == 1 && u.accountId != qId) continue;
        if (c == 2 && !utils::containsIgnoreCase(u.name, qName)) continue;
        if (byRole && u.role != qRole) continue;
        hits.push_back(&u);
    }

    if (hits.empty()) {
        std::cout << "未找到符合条件的用户。" << std::endl;
    } else {
        std::cout << "共找到 " << hits.size() << " 个用户：" << std::endl;
        std::cout << "账号 | 姓名 | 角色 | 电话 | 邮箱 | 注册时间 | 状态" << std::endl;
        utils::printDivider();
        for (const auto* u : hits) {
            std::cout << u->accountId << " | " << u->name << " | " << roleToZh(u->role)
                      << " | " << u->phone << " | " << u->email << " | " << u->registerTime
                      << " | " << (u->active ? "有效" : "已注销") << std::endl;
        }
    }
    utils::pause();
}

// ==================== V1.1：专项查询 ====================

void TradeSystem::queryTop10Hot() {
    utils::printTitle("热销商品 TOP10");
    std::vector<Product> sorted = products_;
    std::sort(sorted.begin(), sorted.end(), [](const Product& a, const Product& b) {
        if (a.salesCount != b.salesCount) return a.salesCount > b.salesCount;
        return a.price > b.price; // 销量相同按标价降序（DSH.md §10）
    });
    int n = std::min(10, static_cast<int>(sorted.size()));
    if (n == 0) {
        std::cout << "暂无商品数据。" << std::endl;
    } else {
        std::cout << "排名 | 商品编号 | 名称 | 销量 | 标价 | 发布人" << std::endl;
        utils::printDivider();
        for (int i = 0; i < n; ++i) {
            const auto& p = sorted[i];
            std::cout << (i + 1) << " | " << p.productId << " | " << p.name << " | "
                      << p.salesCount << " | " << utils::formatPrice(p.price)
                      << " | " << p.publisherName << std::endl;
        }
    }
    utils::pause();
}

void TradeSystem::queryPendingProducts() {
    utils::printTitle("待审核商品");
    bool any = false;
    for (const auto& p : products_) {
        if (p.status == ProductStatus::Pending) {
            any = true;
            std::cout << p.productId << " | " << p.name << " | " << categoryToZh(p.category)
                      << " | " << utils::formatPrice(p.price) << " | 发布人：" << p.publisherName
                      << std::endl;
        }
    }
    if (!any) std::cout << "（没有待审核商品）" << std::endl;
    utils::pause();
}

void TradeSystem::queryUnpaidOrders() {
    utils::printTitle("未支付订单");
    bool any = false;
    for (const auto& o : orders_) {
        if (o.payStatus == PayStatus::Unpaid) {
            any = true;
            std::cout << o.orderId << " | 商品：" << o.productId << " | 买家：" << o.buyerName
                      << " | " << o.orderTime << " | " << utils::formatPrice(o.amount) << std::endl;
        }
    }
    if (!any) std::cout << "（没有未支付订单）" << std::endl;
    utils::pause();
}

void TradeSystem::queryOffShelfProducts() {
    utils::printTitle("已下架闲置商品");
    bool any = false;
    for (const auto& p : products_) {
        if (p.status == ProductStatus::OffShelf) {
            any = true;
            std::cout << p.productId << " | " << p.name << " | " << categoryToZh(p.category)
                      << " | " << utils::formatPrice(p.price) << " | 发布人：" << p.publisherName
                      << std::endl;
        }
    }
    if (!any) std::cout << "（没有已下架商品）" << std::endl;
    utils::pause();
}

void TradeSystem::queryAfterSaleOrders() {
    utils::printTitle("售后中订单");
    bool any = false;
    for (const auto& o : orders_) {
        if (o.fulfillStatus == OrderFulfillStatus::AfterSale) {
            any = true;
            std::cout << o.orderId << " | 商品：" << o.productId << " | 买家：" << o.buyerName
                      << " | " << utils::formatPrice(o.amount) << std::endl;
            if (!o.afterSaleInfo.empty()) {
                std::cout << "  售后信息：" << o.afterSaleInfo << std::endl;
            }
        }
    }
    if (!any) std::cout << "（没有售后中订单）" << std::endl;
    utils::pause();
}

// ==================== V1.3：业务流转（商品/订单状态机，DSH.md §7） ====================

// 生成下一个订单ID（O + 当前年份 + 4位序号）
static std::string nextOrderId(const std::vector<Order>& orders) {
    std::string prefix = "O";
    int maxSeq = 0;
    for (const auto& o : orders) {
        const std::string& id = o.orderId;
        if (id.size() >= 4 && id[0] == 'O') {
            try { maxSeq = std::max(maxSeq, std::stoi(id.substr(1))); } catch (...) {}
        }
    }
    char buf[32];
    std::snprintf(buf, sizeof(buf), "O%04d", maxSeq + 1);
    return std::string(buf);
}

void TradeSystem::reviewProduct() {
    utils::printTitle("商品审核（待审核 → 上架/驳回删除）");
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可审核商品。" << std::endl;
        utils::pause();
        return;
    }
    // 列出待审核商品
    std::vector<const Product*> pending;
    for (const auto& p : products_) {
        if (p.status == ProductStatus::Pending) pending.push_back(&p);
    }
    if (pending.empty()) {
        std::cout << "（没有待审核商品）" << std::endl;
        utils::pause();
        return;
    }
    std::cout << "待审核商品：" << std::endl;
    for (const auto* p : pending) {
        std::cout << p->productId << " | " << p->name << " | " << categoryToZh(p->category)
                  << " | " << utils::formatPrice(p->price) << " | 发布人：" << p->publisherName
                  << std::endl;
    }
    std::string id = utils::readLine("输入要审核的商品编号（0 返回）：");
    if (id == "0") return;
    Product* p = findProduct(id);
    if (!p || p->status != ProductStatus::Pending) {
        std::cout << "该商品不存在或不在待审核状态。" << std::endl;
        utils::pause();
        return;
    }
    std::cout << "审核操作：1 审核通过（上架）  2 驳回删除" << std::endl;
    int c = utils::readInt("请选择：", 1, 2);
    if (c == 1) {
        p->status = ProductStatus::OnSale;
        saveAll();
        std::cout << "商品 " << p->productId << " 已审核通过并上架。" << std::endl;
    } else {
        if (!utils::readConfirm("驳回将删除该商品，输入 CONFIRM 确认：", cfg::kConfirmWord)) {
            std::cout << "已取消驳回。" << std::endl;
        } else {
            products_.erase(std::remove_if(products_.begin(), products_.end(),
                                           [&](const Product& x) { return x.productId == id; }),
                            products_.end());
            saveAll();
            std::cout << "商品 " << id << " 已驳回删除。" << std::endl;
        }
    }
    utils::pause();
}

void TradeSystem::buyProduct() {
    utils::printTitle("购买商品（下单）");
    if (!hasPermission(Role::Student)) {
        std::cout << "权限不足：仅学生用户可购买商品。" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入要购买的商品编号（0 返回）：");
    if (id == "0") return;
    Product* p = findProduct(id);
    if (!p) {
        std::cout << "商品不存在。" << std::endl;
        utils::pause();
        return;
    }
    if (p->status != ProductStatus::OnSale) {
        std::cout << "该商品当前状态为「" << productStatusToZh(p->status) << "」，不可购买。" << std::endl;
        utils::pause();
        return;
    }
    if (p->publisherId == currentUser_->accountId) {
        std::cout << "不能购买自己发布的商品。" << std::endl;
        utils::pause();
        return;
    }
    Order o;
    o.orderId = nextOrderId(orders_);
    o.productId = p->productId;
    o.buyerId = currentUser_->accountId;
    o.buyerName = currentUser_->name;
    o.orderTime = utils::nowTime();
    o.amount = p->price;
    o.payStatus = PayStatus::Unpaid;
    o.fulfillStatus = OrderFulfillStatus::PendingPay;
    o.afterSaleInfo = "";
    o.remark = utils::readLine("订单备注（可直接回车跳过）：");
    orders_.push_back(o);
    Order& saved = orders_.back();   // 引用容器内副本，后续修改需作用于它
    std::cout << "下单成功！订单号：" << saved.orderId << "，金额："
              << utils::formatPrice(saved.amount) << " 元（待付款）" << std::endl;
    // 是否立即支付（状态机：待付款 → 待发货）
    std::cout << "是否立即支付？1 立即支付  2 稍后支付" << std::endl;
    int c = utils::readInt("请选择：", 1, 2);
    if (c == 1) {
        saved.payStatus = PayStatus::Paid;
        saved.fulfillStatus = OrderFulfillStatus::PendingShip;
        p->status = ProductStatus::Sold;   // 商品联动：已售出
        p->salesCount += 1;                // 销量 +1
        std::cout << "支付成功！订单进入「待发货」状态。" << std::endl;
    }
    saveAll();
    utils::pause();
}

void TradeSystem::payOrder() {
    utils::printTitle("订单支付确认（待付款 → 待发货）");
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可确认支付。" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入待付款订单ID（0 返回）：");
    if (id == "0") return;
    Order* o = findOrder(id);
    if (!o || o->fulfillStatus != OrderFulfillStatus::PendingPay) {
        std::cout << "订单不存在或不在待付款状态。" << std::endl;
        utils::pause();
        return;
    }
    o->payStatus = PayStatus::Paid;
    o->fulfillStatus = OrderFulfillStatus::PendingShip;
    Product* p = findProduct(o->productId);
    if (p) {
        p->status = ProductStatus::Sold;   // 商品联动：已售出
        p->salesCount += 1;
    }
    saveAll();
    std::cout << "订单 " << id << " 已确认支付，进入「待发货」；关联商品已售出。" << std::endl;
    utils::pause();
}

void TradeSystem::shipOrder() {
    utils::printTitle("发货确认（待发货 → 已完成）");
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可确认发货。" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入待发货订单ID（0 返回）：");
    if (id == "0") return;
    Order* o = findOrder(id);
    if (!o || o->fulfillStatus != OrderFulfillStatus::PendingShip) {
        std::cout << "订单不存在或不在待发货状态。" << std::endl;
        utils::pause();
        return;
    }
    o->fulfillStatus = OrderFulfillStatus::Done;
    saveAll();
    std::cout << "订单 " << id << " 已确认发货，状态更新为「已完成」。" << std::endl;
    utils::pause();
}

void TradeSystem::requestAfterSale() {
    utils::printTitle("交易售后申请");
    if (!hasPermission(Role::Student)) {
        std::cout << "权限不足：仅学生用户可发起售后。" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入订单ID（0 返回）：");
    if (id == "0") return;
    Order* o = findOrder(id);
    if (!o || o->buyerId != currentUser_->accountId) {
        std::cout << "订单不存在或不是您的订单。" << std::endl;
        utils::pause();
        return;
    }
    if (o->fulfillStatus != OrderFulfillStatus::Done) {
        std::cout << "仅「已完成」订单可申请售后（当前：" << fulfillStatusToZh(o->fulfillStatus)
                  << "）。" << std::endl;
        utils::pause();
        return;
    }
    std::string reason = utils::readLine("请描述售后原因：");
    o->fulfillStatus = OrderFulfillStatus::AfterSale;
    o->afterSaleInfo = "售后申请：" + reason + "（" + utils::nowTime() + "）";
    saveAll();
    std::cout << "售后申请已提交，订单进入「售后中」，等待平台处理。" << std::endl;
    utils::pause();
}

void TradeSystem::processAfterSale() {
    utils::printTitle("售后响应与处理（售后中 → 已完成）");
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可处理售后。" << std::endl;
        utils::pause();
        return;
    }
    bool any = false;
    for (const auto& o : orders_) {
        if (o.fulfillStatus == OrderFulfillStatus::AfterSale) {
            any = true;
            std::cout << o.orderId << " | 商品=" << o.productId << " | 买家=" << o.buyerName
                      << " | " << utils::formatPrice(o.amount) << std::endl;
            if (!o.afterSaleInfo.empty()) {
                std::cout << "  售后信息：" << o.afterSaleInfo << std::endl;
            }
        }
    }
    if (!any) {
        std::cout << "（没有售后中订单）" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入要处理的售后订单ID（0 返回）：");
    if (id == "0") return;
    Order* o = findOrder(id);
    if (!o || o->fulfillStatus != OrderFulfillStatus::AfterSale) {
        std::cout << "订单不存在或不在售后中状态。" << std::endl;
        utils::pause();
        return;
    }
    std::string result = utils::readLine("填写处理结果（如：同意退款/换货/维修）：");
    o->afterSaleInfo += "\n处理结果：" + result + "（" + utils::nowTime() + "）";
    o->fulfillStatus = OrderFulfillStatus::Done;
    saveAll();
    std::cout << "售后已处理完成，订单恢复为「已完成」。处理结果：" << result << std::endl;
    utils::pause();
}

void TradeSystem::offShelfMyProduct() {
    utils::printTitle("下架我的商品");
    if (!currentUser_ || currentUser_->role != Role::Student) {
        std::cout << "权限不足：仅学生用户可下架自己发布的商品。" << std::endl;
        utils::pause();
        return;
    }
    bool any = false;
    for (const auto& p : products_) {
        if (p.publisherId == currentUser_->accountId &&
            (p.status == ProductStatus::OnSale || p.status == ProductStatus::Pending)) {
            any = true;
            std::cout << p.productId << " | " << p.name << " | " << utils::formatPrice(p.price)
                      << " | " << productStatusToZh(p.status) << std::endl;
        }
    }
    if (!any) {
        std::cout << "（您没有可下架的在售/待审核商品）" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入要下架的商品编号（0 返回）：");
    if (id == "0") return;
    Product* p = findProduct(id);
    if (!p || p->publisherId != currentUser_->accountId) {
        std::cout << "商品不存在或不是您发布的。" << std::endl;
        utils::pause();
        return;
    }
    if (p->status == ProductStatus::Sold) {
        std::cout << "已售出商品不可下架。" << std::endl;
        utils::pause();
        return;
    }
    p->status = ProductStatus::OffShelf;
    saveAll();
    std::cout << "商品 " << id << " 已下架。" << std::endl;
    utils::pause();
}

// ==================== V1.2：信息修改（先定位 → 展示 → 编辑） ====================

void TradeSystem::updateUser() {
    utils::printTitle("用户信息修改");
    User* target = nullptr;
    if (currentUser_ && currentUser_->role == Role::Student) {
        // 学生只能修改自己的资料
        target = currentUser_;
        std::cout << "当前用户：" << target->name << "（" << target->accountId << "）" << std::endl;
    } else {
        std::string id = utils::readLine("输入要修改的用户账号：");
        target = findUser(id);
        if (!target) {
            std::cout << "未找到用户 " << id << "。" << std::endl;
            utils::pause();
            return;
        }
    }
    for (;;) {
        std::cout << "当前资料：姓名=" << target->name << " 电话=" << target->phone
                  << " 邮箱=" << target->email << " 密码=" << target->password << std::endl;
        std::cout << "选择修改项：1 姓名  2 电话  3 邮箱  4 登录密码  0 完成" << std::endl;
        int c = utils::readInt("请选择：", 0, 4);
        if (c == 0) break;
        switch (c) {
            case 1: target->name = utils::readLine("新姓名："); break;
            case 2: target->phone = utils::readLine("新电话："); break;
            case 3: target->email = utils::readLine("新邮箱："); break;
            case 4: {
                std::string p1 = utils::readLine("新密码：");
                std::string p2 = utils::readLine("确认新密码：");
                if (p1.empty() || p1 != p2) {
                    std::cout << "密码为空或不一致，未修改。" << std::endl;
                } else {
                    target->password = p1;
                    std::cout << "密码已更新。" << std::endl;
                }
                break;
            }
            default: break;
        }
        saveAll();
        std::cout << "已保存。" << std::endl;
    }
    utils::pause();
}

void TradeSystem::updateProduct() {
    utils::printTitle("商品信息修改");
    std::string id = utils::readLine("输入要修改的商品编号：");
    Product* p = findProduct(id);
    if (!p) {
        std::cout << "未找到商品 " << id << "。" << std::endl;
        utils::pause();
        return;
    }
    // 学生只能修改自己发布的商品
    if (currentUser_ && currentUser_->role == Role::Student &&
        p->publisherId != currentUser_->accountId) {
        std::cout << "权限不足：只能修改自己发布的商品。" << std::endl;
        utils::pause();
        return;
    }
    for (;;) {
        std::cout << "商品：" << p->productId << " " << p->name
                  << " 分类=" << categoryToZh(p->category)
                  << " 新旧=" << conditionToZh(p->condition)
                  << " 标价=" << utils::formatPrice(p->price)
                  << " 状态=" << productStatusToZh(p->status)
                  << " 发布时间=" << p->publishTime << std::endl;
        std::cout << "选择修改项：1 标价  2 新旧程度  3 商品分类  4 商品状态  5 发布时间  6 补录备注  0 完成"
                  << std::endl;
        int c = utils::readInt("请选择：", 0, 6);
        if (c == 0) break;
        switch (c) {
            case 1: p->price = utils::readDouble("新标价：", config_.minPrice, config_.maxPrice); break;
            case 2: p->condition = chooseCondition(); break;
            case 3: p->category = chooseCategory(); break;
            case 4: {
                std::cout << "状态：1 待审核  2 上架  3 已售出  4 下架" << std::endl;
                int s = utils::readInt("请选择状态：", 1, 4);
                p->status = (s == 2) ? ProductStatus::OnSale
                           : (s == 3) ? ProductStatus::Sold
                           : (s == 4) ? ProductStatus::OffShelf
                                      : ProductStatus::Pending;
                break;
            }
            case 5: p->publishTime = inputTimeOrDefault("新发布时间（回车用当前时间）："); break;
            case 6: p->remark = utils::readLine("补录交易备注："); break;
            default: break;
        }
        saveAll();
        std::cout << "已保存。" << std::endl;
    }
    utils::pause();
}

void TradeSystem::updateOrder() {
    utils::printTitle("订单信息修改");
    std::string id = utils::readLine("输入要修改的订单ID：");
    Order* o = findOrder(id);
    if (!o) {
        std::cout << "未找到订单 " << id << "。" << std::endl;
        utils::pause();
        return;
    }
    showFullRecord(*o);
    for (;;) {
        std::cout << "选择修改项：1 支付状态  2 履约状态  3 售后处理  4 补录备注  0 完成" << std::endl;
        int c = utils::readInt("请选择：", 0, 4);
        if (c == 0) break;
        switch (c) {
            case 1: {
                std::cout << "支付状态：1 已支付  2 未支付" << std::endl;
                int pay = utils::readInt("请选择：", 1, 2);
                o->payStatus = (pay == 1) ? PayStatus::Paid : PayStatus::Unpaid;
                break;
            }
            case 2: {
                std::cout << "履约状态：1 待付款  2 待发货  3 已完成  4 售后中" << std::endl;
                int fl = utils::readInt("请选择：", 1, 4);
                switch (fl) {
                    case 1: o->fulfillStatus = OrderFulfillStatus::PendingPay; break;
                    case 2: o->fulfillStatus = OrderFulfillStatus::PendingShip; break;
                    case 3: o->fulfillStatus = OrderFulfillStatus::Done; break;
                    default: o->fulfillStatus = OrderFulfillStatus::AfterSale; break;
                }
                break;
            }
            case 3: o->afterSaleInfo = utils::readLine("填写售后处理记录："); break;
            case 4: o->remark = utils::readLine("补录交易备注："); break;
            default: break;
        }
        saveAll();
        std::cout << "已保存。" << std::endl;
    }
    utils::pause();
}

// ==================== V1.2：删除（先定位 → 展示 → CONFIRM 确认） ====================

void TradeSystem::deleteUser() {
    utils::printTitle("用户删除（废弃账号清理）");
    if (!hasPermission(Role::Admin)) {
        std::cout << "权限不足：仅系统管理员可删除用户账号。" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入要删除的用户账号：");
    User* u = findUser(id);
    if (!u) {
        std::cout << "未找到用户 " << id << "。" << std::endl;
        utils::pause();
        return;
    }
    if (u->accountId == currentUser_->accountId) {
        std::cout << "不能删除当前登录账号。" << std::endl;
        utils::pause();
        return;
    }
    std::cout << "即将删除用户：" << u->accountId << " " << u->name
              << "（" << roleToZh(u->role) << "）" << std::endl;
    // 关联检查
    int prodCount = 0, orderCount = 0;
    for (const auto& p : products_) if (p.publisherId == id) ++prodCount;
    for (const auto& o : orders_) if (o.buyerId == id) ++orderCount;
    if (prodCount > 0 || orderCount > 0) {
        std::cout << "警告：该用户名下还有 " << prodCount << " 件商品、"
                  << orderCount << " 笔订单。" << std::endl;
    }
    if (!utils::readConfirm("输入 CONFIRM 确认删除，其他任意键取消：", cfg::kConfirmWord)) {
        std::cout << "已取消删除。" << std::endl;
        utils::pause();
        return;
    }
    // 同步删除名下商品与订单
    products_.erase(std::remove_if(products_.begin(), products_.end(),
                                   [&](const Product& p) { return p.publisherId == id; }),
                    products_.end());
    orders_.erase(std::remove_if(orders_.begin(), orders_.end(),
                                 [&](const Order& o) { return o.buyerId == id; }),
                  orders_.end());
    users_.erase(std::remove_if(users_.begin(), users_.end(),
                                [&](const User& x) { return x.accountId == id; }),
                 users_.end());
    saveAll();
    std::cout << "用户及其名下商品、订单已删除。" << std::endl;
    utils::pause();
}

void TradeSystem::deleteProduct() {
    utils::printTitle("商品删除（违规商品下架删除）");
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可删除商品。" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入要删除的商品编号：");
    Product* p = findProduct(id);
    if (!p) {
        std::cout << "未找到商品 " << id << "。" << std::endl;
        utils::pause();
        return;
    }
    std::cout << "即将删除商品：" << p->productId << " " << p->name
              << " 状态=" << productStatusToZh(p->status)
              << " 标价=" << utils::formatPrice(p->price) << std::endl;
    // 关联检查：相关订单
    int orderCount = 0;
    for (const auto& o : orders_) if (o.productId == id) ++orderCount;
    if (orderCount > 0) {
        std::cout << "警告：该商品关联 " << orderCount << " 笔订单，删除将同时作废这些订单。"
                  << std::endl;
    }
    if (!utils::readConfirm("输入 CONFIRM 确认删除，其他任意键取消：", cfg::kConfirmWord)) {
        std::cout << "已取消删除。" << std::endl;
        utils::pause();
        return;
    }
    orders_.erase(std::remove_if(orders_.begin(), orders_.end(),
                                 [&](const Order& o) { return o.productId == id; }),
                  orders_.end());
    products_.erase(std::remove_if(products_.begin(), products_.end(),
                                   [&](const Product& x) { return x.productId == id; }),
                    products_.end());
    saveAll();
    std::cout << "商品及其关联订单已删除。" << std::endl;
    utils::pause();
}

void TradeSystem::deleteOrder() {
    utils::printTitle("订单删除（无效订单作废）");
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可删除订单。" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入要删除的订单ID：");
    Order* o = findOrder(id);
    if (!o) {
        std::cout << "未找到订单 " << id << "。" << std::endl;
        utils::pause();
        return;
    }
    showFullRecord(*o);
    if (!utils::readConfirm("输入 CONFIRM 确认作废删除，其他任意键取消：", cfg::kConfirmWord)) {
        std::cout << "已取消删除。" << std::endl;
        utils::pause();
        return;
    }
    orders_.erase(std::remove_if(orders_.begin(), orders_.end(),
                                 [&](const Order& x) { return x.orderId == id; }),
                  orders_.end());
    saveAll();
    std::cout << "订单已删除。" << std::endl;
    utils::pause();
}

// ==================== V1.2：排序（DSH.md §2.2-E） ====================

void TradeSystem::sortByPublishTime() {
    utils::printTitle("按商品发布时间排序（早→晚）");
    std::vector<Product> sorted = products_;
    std::sort(sorted.begin(), sorted.end(), [](const Product& a, const Product& b) {
        if (a.publishTime != b.publishTime) return a.publishTime < b.publishTime;
        return a.productId < b.productId;
    });
    for (const auto& p : sorted) {
        std::cout << p.productId << " | " << p.name << " | " << utils::formatPrice(p.price)
                  << " | " << p.publishTime << " | " << productStatusToZh(p.status) << std::endl;
    }
    utils::pause();
}

void TradeSystem::sortBySales() {
    utils::printTitle("按商品成交销量排序（高→低，相同按标价高→低）");
    std::vector<Product> sorted = products_;
    std::sort(sorted.begin(), sorted.end(), [](const Product& a, const Product& b) {
        if (a.salesCount != b.salesCount) return a.salesCount > b.salesCount;
        return a.price > b.price; // 并列规则（DSH.md §10）
    });
    for (const auto& p : sorted) {
        std::cout << p.productId << " | " << p.name << " | 销量=" << p.salesCount
                  << " | 标价=" << utils::formatPrice(p.price)
                  << " | " << productStatusToZh(p.status) << std::endl;
    }
    utils::pause();
}

void TradeSystem::sortByOrderTime() {
    utils::printTitle("按订单下单时间排序（新→旧，相同按订单ID升序）");
    std::vector<Order> sorted = orders_;
    std::sort(sorted.begin(), sorted.end(), [](const Order& a, const Order& b) {
        if (a.orderTime != b.orderTime) return a.orderTime > b.orderTime;
        return a.orderId < b.orderId; // 并列规则（DSH.md §10）
    });
    for (const auto& o : sorted) {
        std::cout << o.orderId << " | 商品=" << o.productId << " | 买家=" << o.buyerName
                  << " | " << o.orderTime << " | " << utils::formatPrice(o.amount)
                  << " | " << fulfillStatusToZh(o.fulfillStatus) << std::endl;
    }
    utils::pause();
}

// ==================== V1.2：统计分析（DSH.md §2.2-D，含函数重载） ====================

// 辅助：解析时间字符串为分钟数（用于时段计算），格式 YYYY-MM-DD HH:MM
static long long toMinutes(const std::string& t) {
    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    std::sscanf(t.c_str(), "%d-%d-%d %d:%d", &y, &mo, &d, &h, &mi);
    return (static_cast<long long>(y) * 12 * 31 + mo) * 31 * 24 * 60 + d * 24 * 60 + h * 60 + mi;
}

void TradeSystem::statByTimeRange() {
    utils::printTitle("指定时间段统计");
    std::string t1 = utils::readLine("起始时间（YYYY-MM-DD HH:MM，回车不限）：");
    std::string t2 = utils::readLine("截止时间（YYYY-MM-DD HH:MM，回车不限）：");
    if (t1.empty()) t1 = "0000-01-01 00:00";
    if (t2.empty()) t2 = "9999-12-31 23:59";
    long long b = toMinutes(t1), e = toMinutes(t2);

    int orderCnt = 0;
    double totalAmount = 0.0;
    for (const auto& o : orders_) {
        long long t = toMinutes(o.orderTime);
        if (t >= b && t <= e) {
            ++orderCnt;
            if (o.payStatus == PayStatus::Paid) totalAmount += o.amount;
        }
    }
    std::cout << "时间段：" << t1 << " ~ " << t2 << std::endl;
    std::cout << "订单总量：" << orderCnt << " 笔" << std::endl;
    std::cout << "交易总额（已支付）：" << utils::formatPrice(totalAmount) << " 元" << std::endl;
    std::cout << "全平台商品成交转化率：" << utils::formatPrice(calcConversionRate()) << "%" << std::endl;
    std::cout << "闲置商品上架核销率：" << utils::formatPrice(statShelfRate()) << "%" << std::endl;
    utils::pause();
}

// 重载1：单类商品成交转化率
double TradeSystem::calcConversionRate(const std::string& category) {
    int total = 0, sold = 0;
    for (const auto& p : products_) {
        if (categoryToZh(p.category) == category || categoryToStr(p.category) == category) {
            ++total;
            if (p.status == ProductStatus::Sold) ++sold;
        }
    }
    if (total == 0) return 0.0;
    return static_cast<double>(sold) / total * 100.0;
}

// 重载2：全平台平均成交转化率
double TradeSystem::calcConversionRate() {
    int total = 0, sold = 0;
    for (const auto& p : products_) {
        ++total;
        if (p.status == ProductStatus::Sold) ++sold;
    }
    if (total == 0) return 0.0;
    return static_cast<double>(sold) / total * 100.0;
}

// 上架核销率：已售出商品数 ÷ 曾上架（非待审核）商品总数
double TradeSystem::statShelfRate() {
    int listed = 0, sold = 0;
    for (const auto& p : products_) {
        if (p.status == ProductStatus::Pending) continue; // 待审核未上架
        ++listed;
        if (p.status == ProductStatus::Sold) ++sold;
    }
    if (listed == 0) return 0.0;
    return static_cast<double>(sold) / listed * 100.0;
}

void TradeSystem::statCategoryShare() {
    utils::printTitle("品类销量分布与交易额占比");
    // 分类 -> {销量, 交易额}
    std::map<std::string, std::pair<int, double>> stat;
    int totalSales = 0;
    double totalAmount = 0.0;
    for (const auto& o : orders_) {
        if (o.payStatus != PayStatus::Paid) continue;
        const Product* p = findProduct(o.productId);
        if (!p) continue;
        std::string cat = categoryToZh(p->category);
        stat[cat].first += 1;                       // 订单笔数近似销量
        stat[cat].second += o.amount;
        totalSales += 1;
        totalAmount += o.amount;
    }
    for (const auto& cat : allCategoriesZh()) {
        auto it = stat.find(cat);
        int sales = it != stat.end() ? it->second.first : 0;
        double amt = it != stat.end() ? it->second.second : 0.0;
        double salesPct = totalSales > 0 ? static_cast<double>(sales) / totalSales * 100.0 : 0.0;
        double amtPct = totalAmount > 0 ? amt / totalAmount * 100.0 : 0.0;
        std::cout << cat << "：销量=" << sales
                  << "（" << utils::formatPrice(salesPct) << "%），交易额="
                  << utils::formatPrice(amt) << "（" << utils::formatPrice(amtPct) << "%）"
                  << std::endl;
    }
    std::cout << "合计：销量=" << totalSales << "，交易额=" << utils::formatPrice(totalAmount)
              << std::endl;
    utils::pause();
}

void TradeSystem::statDailyWeeklyDistribution() {
    utils::printTitle("每日/每周下单时段分布");
    std::map<int, int> hourly;   // 0-23
    std::map<int, int> weekly;   // 1-7（周一~周日）
    for (const auto& o : orders_) {
        int h = 0, wd = 0;
        std::sscanf(o.orderTime.c_str(), "%*d-%*d-%*d %d:%*d", &h);
        // 用订单时间算出星期几（简化：仅用于分布展示）
        int y = 0, mo = 0, d = 0;
        std::sscanf(o.orderTime.c_str(), "%d-%d-%d", &y, &mo, &d);
        if (y < 1900 || mo < 1 || mo > 12 || d < 1 || d > 31) {
            continue; // 非法日期跳过，避免 mktime 异常
        }
        std::tm tm{}; tm.tm_year = y - 1900; tm.tm_mon = mo - 1; tm.tm_mday = d;
        std::time_t tt = std::mktime(&tm);
        if (tt == static_cast<std::time_t>(-1)) continue; // mktime 失败
        std::tm* lt = std::localtime(&tt);
        if (!lt) continue; // localtime 失败
        wd = lt->tm_wday == 0 ? 7 : lt->tm_wday; // 周日记为7
        ++hourly[h];
        ++weekly[wd];
    }
    std::cout << "每日时段分布（0-23时）：" << std::endl;
    for (int h = 0; h < 24; ++h) {
        if (hourly[h] > 0) {
            std::cout << "  " << h << "时：" << hourly[h] << " 笔" << std::endl;
        }
    }
    if (hourly.empty()) std::cout << "  （无订单数据）" << std::endl;
    std::cout << "每周分布（1=周一 ... 7=周日）：" << std::endl;
    for (int w = 1; w <= 7; ++w) {
        if (weekly[w] > 0) {
            std::cout << "  周" << w << "：" << weekly[w] << " 笔" << std::endl;
        }
    }
    if (weekly.empty()) std::cout << "  （无订单数据）" << std::endl;
    // 平均单场成交率（简化：已售出/上架总数）
    std::cout << "平台平均单场商品成交率：" << utils::formatPrice(calcConversionRate()) << "%"
              << std::endl;
    utils::pause();
}

void TradeSystem::statUserActivity() {
    utils::printTitle("用户交易活跃度分析");
    std::map<std::string, std::pair<std::string, std::pair<int, double>>> stat; // 学号->{姓名,{订单数,总额}}
    for (const auto& o : orders_) {
        stat[o.buyerId].first = o.buyerName;
        stat[o.buyerId].second.first += 1;
        if (o.payStatus == PayStatus::Paid) stat[o.buyerId].second.second += o.amount;
    }
    if (stat.empty()) {
        std::cout << "（无订单数据）" << std::endl;
        utils::pause();
        return;
    }
    for (const auto& kv : stat) {
        std::cout << kv.second.first << "（" << kv.first << "）：订单 " << kv.second.second.first
                  << " 笔，交易额 " << utils::formatPrice(kv.second.second.second) << " 元"
                  << std::endl;
    }
    utils::pause();
}

// ==================== 分类 / 规则 / 公告 ====================

void TradeSystem::manageCategory() {
    utils::printTitle("商品分类管理");
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可管理分类。" << std::endl;
        utils::pause();
        return;
    }
    for (;;) {
        std::cout << "当前分类（名称 | 说明 | 状态）：" << std::endl;
        for (const auto& c : categories_) {
            std::cout << "  " << c.name << " | " << c.description << " | "
                      << (c.enabled ? "启用" : "停用") << std::endl;
        }
        std::cout << "操作：1 新增分类  2 修改分类说明  3 启停用分类  0 返回" << std::endl;
        int c = utils::readInt("请选择：", 0, 3);
        if (c == 0) break;
        if (c == 1) {
            std::string name = utils::readLine("分类名（英文标识，如 digital）：");
            if (name.empty()) { std::cout << "分类名不能为空。" << std::endl; continue; }
            bool exists = false;
            for (const auto& x : categories_) if (x.name == name) exists = true;
            if (exists) { std::cout << "分类已存在。" << std::endl; continue; }
            std::string desc = utils::readLine("分类说明：");
            categories_.push_back({name, desc, true});
            saveAll();
            std::cout << "已新增分类 " << name << "。" << std::endl;
        } else if (c == 2) {
            std::string name = utils::readLine("输入要修改的分类名：");
            for (auto& x : categories_) {
                if (x.name == name) {
                    x.description = utils::readLine("新说明：");
                    saveAll();
                    std::cout << "已更新。" << std::endl;
                    break;
                }
            }
        } else if (c == 3) {
            std::string name = utils::readLine("输入要启停用的分类名：");
            for (auto& x : categories_) {
                if (x.name == name) {
                    x.enabled = !x.enabled;
                    saveAll();
                    std::cout << "分类 " << name << " 已"
                              << (x.enabled ? "启用" : "停用") << "。" << std::endl;
                    break;
                }
            }
        }
    }
    utils::pause();
}

void TradeSystem::editPlatformConfig() {
    utils::printTitle("平台基础规则配置");
    if (!hasPermission(Role::Operator)) {
        std::cout << "权限不足：仅平台运营与系统管理员可配置平台规则。" << std::endl;
        utils::pause();
        return;
    }
    for (;;) {
        std::cout << "当前配置：" << std::endl;
        std::cout << "  标价下限：" << utils::formatPrice(config_.minPrice) << " 元" << std::endl;
        std::cout << "  标价上限：" << utils::formatPrice(config_.maxPrice) << " 元" << std::endl;
        std::cout << "  发布规范：" << config_.publishRules << std::endl;
        std::cout << "  禁售词库：" << config_.bannedWords.size() << " 个" << std::endl;
        std::cout << "操作：1 修改标价上限  2 修改标价下限  3 修改发布规范  4 管理禁售词库  0 返回"
                  << std::endl;
        int c = utils::readInt("请选择：", 0, 4);
        if (c == 0) break;
        if (c == 1) {
            double v = utils::readDouble("新标价上限：", 0.0, 1000000.0);
            if (v < config_.minPrice) {
                std::cout << "上限不能低于下限。" << std::endl;
            } else {
                config_.maxPrice = v;
                saveAll();
                std::cout << "已更新。" << std::endl;
            }
        } else if (c == 2) {
            double v = utils::readDouble("新标价下限：", 0.0, 1000000.0);
            if (v > config_.maxPrice) {
                std::cout << "下限不能高于上限。" << std::endl;
            } else {
                config_.minPrice = v;
                saveAll();
                std::cout << "已更新。" << std::endl;
            }
        } else if (c == 3) {
            config_.publishRules = utils::readLine("新发布规范：");
            saveAll();
            std::cout << "已更新。" << std::endl;
        } else if (c == 4) {
            std::cout << "当前禁售词：" << std::endl;
            for (const auto& w : config_.bannedWords) std::cout << "  " << w << std::endl;
            std::cout << "操作：1 新增词  2 删除词  0 返回" << std::endl;
            int s = utils::readInt("请选择：", 0, 2);
            if (s == 1) {
                std::string w = utils::readLine("新增禁售词：");
                if (!w.empty()) {
                    config_.bannedWords.push_back(w);
                    saveAll();
                    std::cout << "已新增禁售词：" << w << std::endl;
                }
            } else if (s == 2) {
                std::string w = utils::readLine("要删除的禁售词：");
                config_.bannedWords.erase(
                    std::remove(config_.bannedWords.begin(), config_.bannedWords.end(), w),
                    config_.bannedWords.end());
                saveAll();
            }
        }
    }
    utils::pause();
}

void TradeSystem::publishAnnouncement() {
    utils::printTitle("系统公告发布");
    if (!hasPermission(Role::Admin)) {
        std::cout << "权限不足：仅系统管理员可发布公告。" << std::endl;
        utils::pause();
        return;
    }
    std::string title = utils::readLine("公告标题：");
    if (title.empty()) {
        std::cout << "标题不能为空。" << std::endl;
        utils::pause();
        return;
    }
    std::string content = utils::readLine("公告内容：");
    char buf[32];
    std::snprintf(buf, sizeof(buf), "A%04zu", announcements_.size() + 1);
    Announcement a;
    a.id = buf;
    a.title = title;
    a.content = content;
    a.publishTime = utils::nowTime();
    a.publisher = currentUser_ ? currentUser_->accountId : "";
    announcements_.push_back(a);
    saveAll();
    std::cout << "公告 [" << a.id << "] 已发布。" << std::endl;
    utils::pause();
}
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
void TradeSystem::recommendSimilar(const std::string& productId) {
    utils::printTitle("智能相似商品推荐");
    const Product* base = findProduct(productId);
    if (!base) {
        std::cout << "商品 " << productId << " 不存在。" << std::endl;
        utils::pause();
        return;
    }
    std::cout << "参考商品：" << base->productId << " " << base->name
              << "（分类=" << categoryToZh(base->category) << "，标价="
              << utils::formatPrice(base->price) << "）" << std::endl;
    utils::printDivider();
    // 相似度打分：同分类 +50，名称/备注关键词重合加分
    struct Score { const Product* p; int score; };
    std::vector<Score> ranked;
    for (const auto& p : products_) {
        if (p.productId == base->productId) continue;     // 排除自身
        if (p.status != ProductStatus::OnSale) continue;  // 仅推荐在售商品
        int score = 0;
        if (p.category == base->category) score += 50;
        // 名称关键词重合（按空格/中文切分简化为子串匹配）
        if (utils::containsIgnoreCase(p.name, base->name) ||
            utils::containsIgnoreCase(base->name, p.name)) {
            score += 30;
        }
        // 价格接近（±30% 内）
        if (base->price > 0 && std::abs(p.price - base->price) / base->price <= 0.3) {
            score += 20;
        }
        if (score > 0) ranked.push_back({&p, score});
    }
    std::sort(ranked.begin(), ranked.end(), [](const Score& a, const Score& b) {
        if (a.score != b.score) return a.score > b.score;
        return a.p->productId < b.p->productId;
    });
    if (ranked.empty()) {
        std::cout << "暂无相似商品推荐。" << std::endl;
    } else {
        int n = std::min(5, static_cast<int>(ranked.size()));
        for (int i = 0; i < n; ++i) {
            const Product& p = *ranked[i].p;
            std::cout << (i + 1) << ". " << p.productId << " " << p.name
                      << " | " << categoryToZh(p.category) << " | "
                      << utils::formatPrice(p.price) << " | 相似度 " << ranked[i].score
                      << " 分 | 发布人 " << p.publisherName << std::endl;
        }
    }
    utils::pause();
}

bool TradeSystem::autoScreenIllegal(Product& p) {
    // 违规商品自动筛查（加分扩展）：检查名称与备注是否命中禁售词库
    for (const auto& w : config_.bannedWords) {
        if (utils::containsIgnoreCase(p.name, w) || utils::containsIgnoreCase(p.remark, w)) {
            return true;
        }
    }
    return false;
}

void TradeSystem::rateTransaction() {
    utils::printTitle("交易口碑评分");
    if (!hasPermission(Role::Student)) {
        std::cout << "权限不足：仅学生用户可评分。" << std::endl;
        utils::pause();
        return;
    }
    std::string id = utils::readLine("输入要评分的订单ID（0 返回）：");
    if (id == "0") return;
    Order* o = findOrder(id);
    if (!o || o->buyerId != currentUser_->accountId) {
        std::cout << "订单不存在或不是您的订单。" << std::endl;
        utils::pause();
        return;
    }
    if (o->fulfillStatus != OrderFulfillStatus::Done) {
        std::cout << "仅「已完成」订单可评分（当前：" << fulfillStatusToZh(o->fulfillStatus)
                  << "）。" << std::endl;
        utils::pause();
        return;
    }
    int score = utils::readInt("评分（1~5 星）：", 1, 5);
    std::string comment = utils::readLine("评价内容（可直接回车跳过）：");
    // 记录评价到订单备注（补录交易评价）
    std::string rec = "口碑评价：" + std::to_string(score) + "星 " + comment + "（" +
                      utils::nowTime() + "）";
    if (!o->remark.empty()) o->remark += " | ";
    o->remark += rec;
    // 更新卖家（商品发布人）信用分：简单取历史评分均值
    const Product* p = findProduct(o->productId);
    double sellerScore = 5.0;
    if (p) {
        User* seller = findUser(p->publisherId);
        if (seller) {
            // 统计该卖家所有已完成订单中的评分
            int totalScore = 0, cnt = 0;
            for (const auto& x : orders_) {
                if (x.productId != p->productId) continue;
                if (x.remark.find("口碑评价：") == std::string::npos) continue;
                size_t pos = x.remark.find("口碑评价：");
                if (pos != std::string::npos) {
                    char c = pos + 8 < x.remark.size() ? x.remark[pos + 8] : '0';
                    if (c >= '1' && c <= '5') {
                        totalScore += (c - '0');
                        ++cnt;
                    }
                }
            }
            if (cnt > 0) {
                seller->creditScore = static_cast<double>(totalScore) / cnt;
                sellerScore = seller->creditScore;
            }
        }
    }
    saveAll();
    std::cout << "评分成功！评价已记录，卖家信用分更新为 "
              << utils::formatPrice(sellerScore) << "。" << std::endl;
    std::cout << "评价内容：" << rec << std::endl;
    utils::pause();
}

void TradeSystem::filterByPriceRange() {
    utils::printTitle("按价格区间智能筛选");
    double p1 = utils::readDouble("最低价：", config_.minPrice, config_.maxPrice);
    double p2 = utils::readDouble("最高价：", p1, config_.maxPrice);
    std::vector<const Product*> hits;
    for (const auto& p : products_) {
        if (p.status != ProductStatus::OnSale) continue;   // 仅筛选在售
        if (p.price >= p1 && p.price <= p2) hits.push_back(&p);
    }
    if (hits.empty()) {
        std::cout << "在 " << utils::formatPrice(p1) << "~" << utils::formatPrice(p2)
                  << " 元区间内暂无在售商品。" << std::endl;
    } else {
        std::cout << "共 " << hits.size() << " 件在售商品在 "
                  << utils::formatPrice(p1) << "~" << utils::formatPrice(p2) << " 元区间："
                  << std::endl;
        for (const auto* p : hits) {
            std::cout << p->productId << " | " << p->name << " | " << categoryToZh(p->category)
                      << " | " << utils::formatPrice(p->price) << " | 发布人 "
                      << p->publisherName << std::endl;
        }
    }
    utils::pause();
}

void TradeSystem::checkDataAnomaly() {
    utils::printTitle("数据异常自动提示");
    int issues = 0;

    // 1. 编号冲突/重复（理论上加载已去重，双保险）
    // 2. 商品编号格式异常（非 P 开头）
    for (const auto& p : products_) {
        if (p.productId.empty() || p.productId[0] != 'P') {
            std::cout << "[异常] 商品编号格式异常：" << p.productId << std::endl;
            ++issues;
        }
        // 价格异常：超出配置范围
        if (p.price < config_.minPrice || p.price > config_.maxPrice) {
            std::cout << "[异常] 商品 " << p.productId << " 价格 "
                      << utils::formatPrice(p.price) << " 超出平台规则 ["
                      << utils::formatPrice(config_.minPrice) << ", "
                      << utils::formatPrice(config_.maxPrice) << "]" << std::endl;
            ++issues;
        }
        // 价格异常：标价为 0 且在售
        if (p.price == 0.0 && p.status == ProductStatus::OnSale) {
            std::cout << "[提示] 商品 " << p.productId << " 标价为 0 元且在售，请核实。"
                      << std::endl;
            ++issues;
        }
    }
    // 3. 订单金额与商品标价不一致（超过 ±50%）
    for (const auto& o : orders_) {
        const Product* p = findProduct(o.productId);
        if (p && p->price > 0 && std::abs(o.amount - p->price) / p->price > 0.5) {
            std::cout << "[异常] 订单 " << o.orderId << " 金额 " << utils::formatPrice(o.amount)
                      << " 与商品标价 " << utils::formatPrice(p->price) << " 偏差过大。"
                      << std::endl;
            ++issues;
        }
        // 已支付但履约仍为待付款
        if (o.payStatus == PayStatus::Paid &&
            o.fulfillStatus == OrderFulfillStatus::PendingPay) {
            std::cout << "[异常] 订单 " << o.orderId << " 已支付但履约状态仍为待付款。"
                      << std::endl;
            ++issues;
        }
    }
    // 4. 用户账号格式异常（学生应为纯数字学号）
    for (const auto& u : users_) {
        if (u.role == Role::Student) {
            bool digit = !u.accountId.empty();
            for (char c : u.accountId) if (!std::isdigit(static_cast<unsigned char>(c))) digit = false;
            if (!digit) {
                std::cout << "[提示] 学生账号 " << u.accountId << " 非纯数字学号格式。"
                          << std::endl;
                ++issues;
            }
        }
    }
    if (issues == 0) {
        std::cout << "未发现数据异常，系统数据健康。" << std::endl;
    } else {
        std::cout << "共发现 " << issues << " 处异常/提示，请及时处理。" << std::endl;
    }
    utils::pause();
}
