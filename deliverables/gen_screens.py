#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
生成设计说明文档的"功能页快照"：运行程序各功能，捕获控制台输出为文本。
输出到 deliverables/screens/*.txt
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "build", "CampusIdleTradeSys")
OUT = os.path.join(ROOT, "deliverables", "screens")
os.makedirs(OUT, exist_ok=True)

# (文件名, 说明, 输入序列)
SCENES = [
    ("01_welcome_login", "欢迎页与登录", "\n"),
    ("02_student_menu", "学生主菜单", "\n2023001001\n123456\n\n"),
    ("03_operator_menu", "运营主菜单", "\nop0001\nop123456\n\n"),
    ("04_admin_menu", "管理员主菜单", "\nadmin\nadmin123\n\n"),
    ("05_browse_products", "浏览全部商品", "\n2023001001\n123456\n\n1\n\n"),
    ("06_query_product", "商品多条件查询", "\n2023001001\n123456\n\n2\n2\n数学\n0\n\n"),
    ("07_buy_product", "购买商品下单", "\n2023002001\n123456\n\n9\nP2026005\n\n1\n\n"),
    ("08_admin_monitor", "数据监控子菜单", "\nadmin\nadmin123\n\n6\n"),
    ("09_top10", "热销商品TOP10", "\nadmin\nadmin123\n\n6\n3\n\n"),
    ("10_pending_products", "待审核商品", "\nadmin\nadmin123\n\n6\n4\n\n"),
    ("11_unpaid_orders", "未支付订单", "\nadmin\nadmin123\n\n6\n5\n\n"),
    ("12_offshelf_products", "已下架商品", "\nadmin\nadmin123\n\n6\n6\n\n"),
    ("13_aftersale_orders", "售后中订单", "\nadmin\nadmin123\n\n6\n7\n\n"),
    ("14_stat_menu", "统计子菜单", "\nadmin\nadmin123\n\n7\n"),
    ("15_stat_time_range", "时段统计", "\nadmin\nadmin123\n\n7\n1\n2026-03-01 00:00\n2026-04-30 23:59\n\n"),
    ("16_stat_category", "品类占比统计", "\nadmin\nadmin123\n\n7\n2\n\n"),
    ("17_stat_daily_weekly", "每日每周时段分布", "\nadmin\nadmin123\n\n7\n3\n\n"),
    ("18_stat_activity", "用户活跃度分析", "\nadmin\nadmin123\n\n7\n4\n\n"),
    ("19_sort_products", "商品排序浏览", "\nadmin\nadmin123\n\n6\n9\n1\n\n"),
    ("20_sort_orders", "订单排序浏览", "\nadmin\nadmin123\n\n6\n10\n\n"),
    ("21_review_product", "商品审核", "\nop0001\nop123456\n\n3\n"),
    ("22_category_manage", "商品分类管理", "\nop0001\nop123456\n\n9\n"),
    ("23_config_manage", "平台规则配置", "\nop0001\nop123456\n\n10\n"),
    ("24_rate_transaction", "交易口碑评分", "\n2023002001\n123456\n\n11\nO2026001\n5\n好评\n\n"),
    ("25_price_filter", "价格区间筛选", "\n2023001001\n123456\n\n12\n20\n100\n\n"),
    ("26_recommend", "相似商品推荐", "\n2023001001\n123456\n\n13\nP2026001\n\n"),
    ("27_anomaly_check", "数据异常检查", "\nadmin\nadmin123\n\n10\n\n"),
    ("28_announcements", "平台公告", "\n2023001001\n123456\n\n16\n\n"),
    ("29_export_report", "报表导出", "\nop0001\nop123456\n\n12\n\n"),
]

def main():
    for name, desc, inp in SCENES:
        try:
            proc = subprocess.run(
                [EXE],
                input=inp,
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=30,
            )
        except Exception as e:  # noqa: BLE001
            print(f"FAIL {name}: {e}")
            continue
        out = proc.stdout
        # 截取关键部分（跳过欢迎页重复内容，保留最后 120 行）
        lines = out.splitlines()
        # 去掉空行前后重复的菜单
        text = "\n".join(lines)
        with open(os.path.join(OUT, name + ".txt"), "w", encoding="utf-8") as f:
            f.write(f"# {name} - {desc}\n")
            f.write("```\n")
            f.write(text)
            f.write("\n```\n")
        print(f"OK   {name}")
    print("done")

if __name__ == "__main__":
    main()
