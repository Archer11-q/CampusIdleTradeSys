//
// models.cpp - 枚举 <-> 字符串 映射实现
// 落盘标识为英文小写（可读、可手工编辑），展示为中文
//
#include "models.h"

#include <algorithm>

// ==================== Role ====================
std::string roleToStr(Role r) {
    switch (r) {
        case Role::Student:  return "student";
        case Role::Operator: return "operator";
        case Role::Admin:    return "admin";
    }
    return "student";
}

std::string roleToZh(Role r) {
    switch (r) {
        case Role::Student:  return "学生";
        case Role::Operator: return "平台运营";
        case Role::Admin:    return "系统管理员";
    }
    return "学生";
}

Role roleFromStr(const std::string& s) {
    if (s == "operator") return Role::Operator;
    if (s == "admin")    return Role::Admin;
    return Role::Student;
}

// ==================== Category ====================
std::string categoryToStr(Category c) {
    switch (c) {
        case Category::Digital:  return "digital";
        case Category::Books:    return "books";
        case Category::Daily:    return "daily";
        case Category::Sports:   return "sports";
        case Category::Postgrad: return "postgrad";
        case Category::Other:    return "other";
    }
    return "other";
}

std::string categoryToZh(Category c) {
    switch (c) {
        case Category::Digital:  return "数码";
        case Category::Books:    return "书籍";
        case Category::Daily:    return "生活用品";
        case Category::Sports:   return "运动器材";
        case Category::Postgrad: return "考研资料";
        case Category::Other:    return "其他";
    }
    return "其他";
}

Category categoryFromStr(const std::string& s) {
    if (s == "digital")  return Category::Digital;
    if (s == "books")    return Category::Books;
    if (s == "daily")    return Category::Daily;
    if (s == "sports")   return Category::Sports;
    if (s == "postgrad") return Category::Postgrad;
    return Category::Other;
}

std::vector<std::string> allCategoriesZh() {
    return {"数码", "书籍", "生活用品", "运动器材", "考研资料", "其他"};
}

// ==================== Condition ====================
std::string conditionToStr(Condition c) {
    switch (c) {
        case Condition::BrandNew:   return "brandnew";
        case Condition::Nine:       return "nine";
        case Condition::Eight:      return "eight";
        case Condition::Seven:      return "seven";
        case Condition::SixOrBelow: return "sixorbelow";
    }
    return "eight";
}

std::string conditionToZh(Condition c) {
    switch (c) {
        case Condition::BrandNew:   return "全新";
        case Condition::Nine:       return "9成新";
        case Condition::Eight:      return "8成新";
        case Condition::Seven:      return "7成新";
        case Condition::SixOrBelow: return "6成新及以下";
    }
    return "8成新";
}

Condition conditionFromStr(const std::string& s) {
    if (s == "brandnew")   return Condition::BrandNew;
    if (s == "nine")       return Condition::Nine;
    if (s == "seven")      return Condition::Seven;
    if (s == "sixorbelow") return Condition::SixOrBelow;
    return Condition::Eight;
}

// ==================== ProductStatus ====================
std::string productStatusToStr(ProductStatus s) {
    switch (s) {
        case ProductStatus::Pending:  return "pending";
        case ProductStatus::OnSale:   return "onsale";
        case ProductStatus::Sold:     return "sold";
        case ProductStatus::OffShelf: return "offshelf";
    }
    return "pending";
}

std::string productStatusToZh(ProductStatus s) {
    switch (s) {
        case ProductStatus::Pending:  return "待审核";
        case ProductStatus::OnSale:   return "上架";
        case ProductStatus::Sold:     return "已售出";
        case ProductStatus::OffShelf: return "下架";
    }
    return "待审核";
}

ProductStatus productStatusFromStr(const std::string& s) {
    if (s == "onsale")   return ProductStatus::OnSale;
    if (s == "sold")     return ProductStatus::Sold;
    if (s == "offshelf") return ProductStatus::OffShelf;
    return ProductStatus::Pending;
}

// ==================== PayStatus ====================
std::string payStatusToStr(PayStatus p) {
    return (p == PayStatus::Paid) ? "paid" : "unpaid";
}

std::string payStatusToZh(PayStatus p) {
    return (p == PayStatus::Paid) ? "已支付" : "未支付";
}

PayStatus payStatusFromStr(const std::string& s) {
    return (s == "paid") ? PayStatus::Paid : PayStatus::Unpaid;
}

// ==================== OrderFulfillStatus ====================
std::string fulfillStatusToStr(OrderFulfillStatus f) {
    switch (f) {
        case OrderFulfillStatus::PendingPay:  return "pendingpay";
        case OrderFulfillStatus::PendingShip: return "pendingship";
        case OrderFulfillStatus::Done:        return "done";
        case OrderFulfillStatus::AfterSale:   return "aftersale";
    }
    return "pendingpay";
}

std::string fulfillStatusToZh(OrderFulfillStatus f) {
    switch (f) {
        case OrderFulfillStatus::PendingPay:  return "待付款";
        case OrderFulfillStatus::PendingShip: return "待发货";
        case OrderFulfillStatus::Done:        return "已完成";
        case OrderFulfillStatus::AfterSale:   return "售后中";
    }
    return "待付款";
}

OrderFulfillStatus fulfillStatusFromStr(const std::string& s) {
    if (s == "pendingship") return OrderFulfillStatus::PendingShip;
    if (s == "done")        return OrderFulfillStatus::Done;
    if (s == "aftersale")   return OrderFulfillStatus::AfterSale;
    return OrderFulfillStatus::PendingPay;
}
