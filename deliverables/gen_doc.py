#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
生成决赛《设计说明文档》HTML，随后由 gen_pdf.ps1 用 Edge 无头模式转 PDF。
内容：项目概述、功能结构、数据结构与类设计、业务流程、功能页快照、测试说明。
"""
import os
import html

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCREENS = os.path.join(ROOT, "deliverables", "screens")
OUT_HTML = os.path.join(ROOT, "deliverables", "设计说明文档.html")

# 功能页快照清单：(标题, 文件名, 说明)
SNAPSHOTS = [
    ("欢迎页与登录界面", "01_welcome_login.txt", "系统启动欢迎页与登录界面，支持账号密码登录（含 3 次失败锁定）。"),
    ("普通学生用户主菜单", "02_student_menu.txt", "学生功能：浏览/检索商品、发布/编辑/下架闲置、购买、订单查询、售后、评分、价格筛选、相似推荐等。"),
    ("平台运营主菜单", "03_operator_menu.txt", "运营功能：商品录入/审核/修改/删除、订单录入/状态管理、分类管理、规则配置、统计、报表导出。"),
    ("系统管理员主菜单", "04_admin_menu.txt", "管理员功能：账号管理、全局数据监控、统计分析、品类分析、公告发布、数据异常检查。"),
    ("浏览全部商品", "05_browse_products.txt", "完整展示所有二手商品（编号/名称/分类/新旧/标价/状态/销量/发布人）。"),
    ("商品多条件组合查询", "06_query_product.txt", "按编号、名称模糊、发布人学号、分类、时间范围、价格区间等条件叠加查询。"),
    ("购买商品下单", "07_buy_product.txt", "学生购买在售商品，生成订单并可立即支付，商品联动为已售出、销量+1。"),
    ("全局数据监控子菜单", "08_admin_monitor.txt", "数据监控子菜单：完整展示、专项查询、排序浏览。"),
    ("热销商品 TOP10", "09_top10.txt", "按成交销量降序排行（并列按标价降序）。"),
    ("待审核商品查询", "10_pending_products.txt", "列出待审核商品，供运营审核。"),
    ("未支付订单查询", "11_unpaid_orders.txt", "筛选未支付订单。"),
    ("已下架闲置商品查询", "12_offshelf_products.txt", "筛选已下架商品。"),
    ("售后中订单筛选", "13_aftersale_orders.txt", "筛选售后中订单。"),
    ("交易数据统计子菜单", "14_stat_menu.txt", "统计子菜单：时段统计、品类占比、时段分布、活跃度、核销率。"),
    ("指定时间段统计", "15_stat_time_range.txt", "指定时间段内订单总量、交易总额、成交转化率、上架核销率。"),
    ("品类销量与交易额占比", "16_stat_category.txt", "各分类销量与交易额占比分析。"),
    ("每日/每周下单时段分布", "17_stat_daily_weekly.txt", "每日（0-23时）与每周（周一至周日）下单分布、平均单场成交率。"),
    ("用户交易活跃度分析", "18_stat_activity.txt", "各买家订单数与交易额统计。"),
    ("商品排序浏览", "19_sort_products.txt", "按发布时间早到晚、按成交销量高到低排序（并列规则符合题目）。"),
    ("订单排序浏览", "20_sort_orders.txt", "按订单下单时间新到旧排序（相同按订单ID升序）。"),
    ("商品审核", "21_review_product.txt", "待审核商品审核通过上架或驳回删除（CONFIRM 确认）。"),
    ("商品分类管理", "22_category_manage.txt", "分类新增、修改说明、启停用。"),
    ("平台基础规则配置", "23_config_manage.txt", "标价上下限、发布规范、禁售词库管理。"),
    ("交易口碑评分", "24_rate_transaction.txt", "对已完成订单评分 1-5 星，卖家信用分联动更新。"),
    ("价格区间智能筛选", "25_price_filter.txt", "按价格区间筛选在售商品（加分功能）。"),
    ("智能相似商品推荐", "26_recommend.txt", "按分类/名称/价格三维相似度推荐（加分功能）。"),
    ("数据异常自动提示", "27_anomaly_check.txt", "检查编号格式、价格越界、金额偏差、支付履约不一致等（加分功能）。"),
    ("平台公告", "28_announcements.txt", "展示管理员发布的平台公告。"),
    ("报表导出", "29_export_report.txt", "导出统计分析、热销TOP10、未完成订单三份报表。"),
]

def load_screen(fname):
    path = os.path.join(SCREENS, fname)
    with open(path, "r", encoding="utf-8") as f:
        return f.read()

def main():
    parts = []
    parts.append("""<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<title>校园二手物品交易平台管理系统 - 设计说明文档</title>
<style>
body { font-family: "Microsoft YaHei", "SimSun", sans-serif; margin: 40px 60px; font-size: 14px; line-height: 1.7; color: #222; }
h1 { text-align: center; font-size: 22px; border-bottom: 3px solid #2c6fbb; padding-bottom: 12px; }
h2 { font-size: 18px; color: #2c6fbb; border-left: 5px solid #2c6fbb; padding-left: 10px; margin-top: 36px; }
h3 { font-size: 15px; color: #333; margin-top: 22px; }
table { border-collapse: collapse; width: 100%; margin: 10px 0; }
th, td { border: 1px solid #999; padding: 6px 10px; text-align: left; }
th { background: #eef4fb; }
pre { background: #f6f8fa; border: 1px solid #ddd; padding: 10px; font-size: 12px; overflow-x: auto; white-space: pre-wrap; word-break: break-all; }
.pagebreak { page-break-before: always; }
.center { text-align: center; }
.small { font-size: 12px; color: #666; }
</style>
</head>
<body>
<h1>校园二手物品交易平台管理系统<br><span class="small">设计说明文档（第四届大学生信息系统创新大赛 · C++赛道决赛）</span></h1>
""")

    # 一、项目概述
    parts.append("""
<h2>一、项目概述</h2>
<p>本系统面向高校校园二手物品交易场景，基于 C++17 实现的控制台管理系统，实现<b>商品发布、分类管理、订单流转、用户管控、交易审核、数据统计、文件持久化存储</b>一体化管理，规范校园二手交易全流程。系统划分为<b>普通学生用户、平台运营商户、系统管理员</b>三种角色，各角色独立功能菜单，由主函数以控制台循环菜单模式驱动。</p>
<h3>技术方案</h3>
<table>
<tr><th>项目</th><th>选型</th><th>说明</th></tr>
<tr><td>语言标准</td><td>C++17</td><td>std::sort + lambda、std::vector 等现代特性</td></tr>
<tr><td>构建系统</td><td>CMake</td><td>跨平台工程管理</td></tr>
<tr><td>界面</td><td>控制台循环菜单</td><td>主函数 do-while 循环，操作后重新显示菜单</td></tr>
<tr><td>数据存储</td><td>文本文件（| 分隔）</td><td>data/ 目录，UTF-8 编码，全量读写</td></tr>
<tr><td>报表导出</td><td>文本报表</td><td>reports/ 目录生成三份报表</td></tr>
</table>
""")

    # 二、核心数据结构
    parts.append("""
<h2>二、核心数据结构设计</h2>
<p>系统以 <b>User / Product / Order</b> 三大实体为核心，实体分离存储，展示时经 showFullRecord 拼接出包含题目要求的 <b>17 项字段的完整数据记录</b>。</p>
<h3>2.1 用户 User</h3>
<pre>
struct User {
    std::string accountId;     // 账号（学号/运营号/管理员号），唯一
    std::string name;          // 姓名
    std::string password;      // 登录密码
    Role        role;          // 角色：学生/运营/管理员
    std::string phone;         // 联系电话
    std::string email;         // 邮箱
    std::string registerTime;  // 注册时间 YYYY-MM-DD HH:MM
    bool        active;        // 是否有效
    double      creditScore;   // 交易口碑评分 0~5
};
</pre>
<h3>2.2 商品 Product（对应核心记录字段 1~9）</h3>
<pre>
struct Product {
    std::string  productId;     // 商品编号，唯一
    std::string  publisherId;   // 发布人学号
    std::string  publisherName; // 发布人姓名
    std::string  name;          // 商品名称
    Category     category;      // 分类：数码/书籍/生活用品/运动器材/考研资料/其他
    Condition    condition;     // 新旧：全新/9成新/8成新/7成新/6成新及以下
    double       price;         // 商品标价（>=0，自动校验）
    std::string  publishTime;   // 发布时间 YYYY-MM-DD HH:MM
    ProductStatus status;       // 待审核/上架/已售出/下架
    int          salesCount;    // 累计成交销量
    std::string  remark;        // 商品描述与交易备注
};
</pre>
<h3>2.3 订单 Order（对应核心记录字段 10~17）</h3>
<pre>
struct Order {
    std::string  orderId;       // 订单ID，唯一
    std::string  productId;     // 关联商品编号
    std::string  buyerId;       // 购买人学号
    std::string  buyerName;     // 购买人姓名
    std::string  orderTime;     // 下单时间
    double       amount;        // 交易金额
    PayStatus    payStatus;     // 已支付/未支付
    OrderFulfillStatus fulfillStatus; // 待付款/待发货/已完成/售后中
    std::string  afterSaleInfo; // 售后申请与处理记录
    std::string  remark;        // 交易备注（支持补录）
};
</pre>
<h3>2.4 辅助结构</h3>
<pre>
struct CategoryInfo { std::string name; std::string description; bool enabled; }; // 分类管理
struct Announcement { std::string id, title, content, publishTime, publisher; };  // 公告
struct PlatformConfig { double maxPrice, minPrice; vector&lt;string&gt; bannedWords; string publishRules; }; // 平台规则
</pre>
""")

    # 三、核心类设计
    parts.append("""
<h2>三、核心类设计（TradeSystem）</h2>
<p>系统核心为 <b>TradeSystem 类</b>，包含商品/用户/订单/分类/公告/配置数据成员，以及<b>信息录入、修改、删除、查询、统计、排序、文件读写</b>等成员方法，主函数通过调用该类成员方法完成全部业务操作。</p>
<pre>
class TradeSystem {
private:
    std::vector&lt;User&gt; users_;  std::vector&lt;Product&gt; products_;
    std::vector&lt;Order&gt; orders_; std::vector&lt;CategoryInfo&gt; categories_;
    std::vector&lt;Announcement&gt; announcements_;  PlatformConfig config_;
    User* currentUser_;   // 当前登录用户
public:
    // 文件读写
    bool loadAll(); bool saveAll(); bool exportReport();
    // 登录与权限
    bool login(id, pwd); void logout(); bool hasPermission(Role) const; bool changePassword(...);
    // 录入（批量，自动校验）
    void addUser(); void addProduct(); void addOrder();
    // 查询（多条件 + 专项）
    void queryProduct(); void queryOrder(); void queryUser();
    void queryTop10Hot(); void queryPendingProducts(); void queryUnpaidOrders();
    void queryOffShelfProducts(); void queryAfterSaleOrders();
    void showFullRecord(const Order&amp;) const;
    // 修改 / 删除（先定位 → 展示 → CONFIRM 确认）
    void updateUser(); void updateProduct(); void updateOrder();
    void deleteUser(); void deleteProduct(); void deleteOrder();
    // 业务流转（状态机）
    void reviewProduct(); void buyProduct(); void payOrder(); void shipOrder();
    void requestAfterSale(); void processAfterSale(); void offShelfMyProduct();
    // 排序
    void sortByPublishTime(); void sortBySales(); void sortByOrderTime();
    // 统计（含函数重载）
    void statByTimeRange();
    double calcConversionRate();                        // 重载1：全平台平均
    double calcConversionRate(const std::string&amp;);     // 重载2：单类商品
    void statCategoryShare(); void statDailyWeeklyDistribution();
    double statShelfRate(); void statUserActivity();
    // 分类 / 规则 / 公告
    void manageCategory(); void editPlatformConfig(); void publishAnnouncement(); void listAnnouncements() const;
    // 加分扩展
    void recommendSimilar(id); bool autoScreenIllegal(Product&amp;); void rateTransaction();
    void filterByPriceRange(); void checkDataAnomaly();
};
</pre>
<h3>函数重载说明（题目要求）</h3>
<table>
<tr><th>重载形式</th><th>计算口径</th></tr>
<tr><td>calcConversionRate(category)</td><td>单类成交转化率 = 该类已售出商品数 ÷ 该类商品总数 × 100%</td></tr>
<tr><td>calcConversionRate()</td><td>全平台平均成交转化率 = 全平台已售出商品数 ÷ 全平台商品总数 × 100%</td></tr>
</table>
""")

    # 四、业务流程
    parts.append("""
<h2>四、系统业务逻辑流程</h2>
<h3>4.1 商品状态机</h3>
<pre>
待审核 ──审核通过──▶ 上架 ──售出（订单完成支付）──▶ 已售出
  │                     │
  │审核驳回/删除         │ 运营/本人下架
  ▼                     ▼
（删除或驳回）         下架 ──重新上架──▶ 上架
</pre>
<h3>4.2 订单状态机</h3>
<pre>
待付款 ──买家支付──▶ 待发货 ──运营发货确认──▶ 已完成
   │                     │                      │
   │未支付/作废          │                    买家申请售后
   ▼                     ▼                      ▼
（无效订单作废）       售后中 ◀──处理中──    售后中（响应并处理）
                                          └─处理完成→已完成/退款记录
</pre>
<h3>4.3 删除确认流程（防误操作）</h3>
<pre>
选择删除 → 输入检索条件 → 展示候选记录（完整字段）
   → 文字提示「确认删除该记录？输入 CONFIRM 确认，其他任意键取消」
   → 输入确认指令 → 执行删除（同步更新关联数据 + saveAll）
</pre>
<h3>4.4 完整业务闭环</h3>
<p>学生发布闲置（待审核）→ 运营审核上架 → 其他学生浏览/检索/购买下单（可立即支付）→ 运营支付确认/发货确认 → 订单已完成 → 买家可申请售后 → 运营处理售后恢复完成。全过程商品与订单状态联动（如支付后商品置为已售出、销量+1）。</p>
""")

    # 五、功能页快照
    parts.append('<h2 class="pagebreak">五、系统功能页展示（控制台运行实况）</h2>')
    parts.append('<p class="small">以下为系统实际运行时的控制台输出截图（文本快照，均基于内置演示数据）。</p>')
    for title, fname, desc in SNAPSHOTS:
        parts.append(f"<h3>{title}</h3>")
        parts.append(f'<p class="small">{desc}</p>')
        parts.append("<pre>" + html.escape(load_screen(fname)) + "</pre>")

    # 六、测试说明
    parts.append("""
<h2>六、测试说明</h2>
<p>系统内置自动化测试（test/ 目录，Python 标准库驱动，共 64 条用例），覆盖：三角色登录、增删改查、多条件与专项查询、排序、统计（含函数重载）、报表导出、业务闭环（购买/支付/发货/售后）、加分功能、边界场景（空数据、0元与上限价格、非法输入、登录锁定等）。内置演示数据：18 用户、20 商品（覆盖 6 分类/5 新旧/4 状态）、20 订单（覆盖 4 履约状态）、2 条公告。</p>
""")

    parts.append("</body></html>")

    with open(OUT_HTML, "w", encoding="utf-8") as f:
        f.write("\n".join(parts))
    print("HTML generated:", OUT_HTML)

if __name__ == "__main__":
    main()
