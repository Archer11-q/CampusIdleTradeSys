//
// models.h - 数据结构定义（对应 DSH.md §4）
// 实体分离存储：User / Product / Order，展示时经 showFullRecord 拼接核心完整记录
//
#ifndef CAMPUS_IDLE_TRADE_MODELS_H
#define CAMPUS_IDLE_TRADE_MODELS_H

#include <string>
#include <vector>

// ==================== 枚举定义 ====================

// 角色
enum class Role {
    Student,   // 普通学生用户
    Operator,  // 平台运营商户
    Admin      // 系统管理员
};

// 商品分类（初始内置，可由运营分类管理增改）
enum class Category {
    Digital,   // 数码
    Books,     // 书籍
    Daily,     // 生活用品
    Sports,    // 运动器材
    Postgrad,  // 考研资料
    Other      // 其他
};

// 商品新旧程度
enum class Condition {
    BrandNew,   // 全新
    Nine,       // 9成新
    Eight,      // 8成新
    Seven,      // 7成新
    SixOrBelow  // 6成新及以下
};

// 商品状态
enum class ProductStatus {
    Pending,   // 待审核
    OnSale,    // 上架
    Sold,      // 已售出
    OffShelf   // 下架
};

// 支付状态
enum class PayStatus {
    Paid,      // 已支付
    Unpaid     // 未支付
};

// 订单履约状态
enum class OrderFulfillStatus {
    PendingPay,   // 待付款
    PendingShip,  // 待发货
    Done,         // 已完成
    AfterSale     // 售后中
};

// ==================== 枚举 <-> 字符串 映射 ====================
// 落盘使用英文标识（可读、可手工编辑）；展示使用中文。
// 相关函数声明于 utils.h，实现于 utils.cpp。

std::string roleToStr(Role r);                    // 落盘：student/operator/admin
std::string roleToZh(Role r);                     // 展示：学生/运营/管理员
Role roleFromStr(const std::string& s);

std::string categoryToStr(Category c);
std::string categoryToZh(Category c);
Category categoryFromStr(const std::string& s);
std::vector<std::string> allCategoriesZh();       // 所有分类中文名（菜单展示用）

std::string conditionToStr(Condition c);
std::string conditionToZh(Condition c);
Condition conditionFromStr(const std::string& s);

std::string productStatusToStr(ProductStatus s);
std::string productStatusToZh(ProductStatus s);
ProductStatus productStatusFromStr(const std::string& s);

std::string payStatusToStr(PayStatus p);
std::string payStatusToZh(PayStatus p);
PayStatus payStatusFromStr(const std::string& s);

std::string fulfillStatusToStr(OrderFulfillStatus f);
std::string fulfillStatusToZh(OrderFulfillStatus f);
OrderFulfillStatus fulfillStatusFromStr(const std::string& s);

// ==================== 实体结构体 ====================

// 用户（DSH.md §4.2）
struct User {
    std::string accountId;     // 账号（学号/运营号/管理员号），唯一
    std::string name;          // 姓名
    std::string password;      // 登录密码
    Role        role;          // 角色
    std::string phone;         // 联系电话
    std::string email;         // 邮箱
    std::string registerTime;  // 注册时间 YYYY-MM-DD HH:MM
    bool        active = true; // 是否有效
    double      creditScore = 5.0; // 交易口碑评分 0~5
};

// 商品（DSH.md §4.3，对应核心记录字段 1~9）
struct Product {
    std::string  productId;     // 商品编号，唯一
    std::string  publisherId;   // 发布人学号
    std::string  publisherName; // 发布人姓名
    std::string  name;          // 商品名称
    Category     category;      // 商品分类
    Condition    condition;     // 新旧程度
    double       price;         // 商品标价（>=0）
    std::string  publishTime;   // 发布时间 YYYY-MM-DD HH:MM
    ProductStatus status;       // 商品状态
    int          salesCount = 0; // 累计成交销量
    std::string  remark;        // 商品描述与交易备注
};

// 订单（DSH.md §4.4，对应核心记录字段 10~17）
struct Order {
    std::string  orderId;       // 订单ID，唯一
    std::string  productId;     // 关联商品编号
    std::string  buyerId;       // 购买人学号
    std::string  buyerName;     // 购买人姓名
    std::string  orderTime;     // 下单时间 YYYY-MM-DD HH:MM
    double       amount;        // 交易金额（>=0）
    PayStatus    payStatus;     // 支付状态
    OrderFulfillStatus fulfillStatus; // 订单履约状态
    std::string  afterSaleInfo; // 售后申请与处理记录
    std::string  remark;        // 交易备注（支持补录）
};

// 分类管理（DSH.md §4.5）
struct CategoryInfo {
    std::string name;        // 分类名（与 Category 枚举对应）
    std::string description; // 分类说明
    bool        enabled = true; // 是否启用
};

// 公告（DSH.md §4.5）
struct Announcement {
    std::string id;           // 公告ID
    std::string title;        // 标题
    std::string content;      // 内容
    std::string publishTime;  // 发布时间
    std::string publisher;    // 发布人账号
};

// 平台基础规则配置（DSH.md §4.5）
struct PlatformConfig {
    double   maxPrice = 5000.0;              // 商品标价上限
    double   minPrice = 0.0;                 // 商品标价下限
    std::vector<std::string> bannedWords;    // 禁售词库（违规筛查加分项）
    std::string publishRules = "发布规范：商品信息须真实有效，禁止虚假宣传与违禁品交易。";
};

#endif // CAMPUS_IDLE_TRADE_MODELS_H
