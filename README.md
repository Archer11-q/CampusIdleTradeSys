# CampusIdleTradeSys 校园二手物品交易平台管理系统

2026年第四届大学生信息系统创新大赛 —— C语言/C++编程巅峰赛（C++赛道 · 决赛）参赛项目。

## 项目简介

基于 C++17 的控制台校园二手交易平台管理系统，实现商品发布、分类管理、订单流转、
用户管控、交易审核、数据统计、文件持久化存储一体化管理。

- 三种角色：普通学生用户、平台运营商户、系统管理员
- 数据持久化：文本文件存储（`data/` 目录）
- 开发蓝本：`docs/DSH.md`（开发用设计文档，**不推送 GitHub**）

## 构建与运行

### 环境要求

- CMake >= 3.16
- 支持 C++17 的编译器（GCC / MinGW / MSVC / CLang）

### Linux / WSL 构建

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/CampusIdleTradeSys
```

### Windows / CLion

直接用 CLion 打开本目录，选择工具链（MinGW 或 WSL）后构建运行即可。

## 内置测试账号（首次运行自动生成）

| 角色 | 账号 | 密码 |
|---|---|---|
| 普通学生 | 2023001001 | 123456 |
| 平台运营 | op0001 | op123456 |
| 系统管理员 | admin | admin123 |

## 目录结构

```
├── CMakeLists.txt
├── include/          # 头文件（config/models/utils/system）
├── src/              # 实现（main/models/utils/system）
├── data/             # 数据文件（运行时读写）
├── reports/          # 报表导出目录
└── docs/             # 设计文档 DSH.md（不推送）
```

## 版本规划

| 版本 | 内容 | 状态 |
|---|---|---|
| V1.0 | 工程骨架：CMake、工具层、数据结构、菜单框架、登录、load/save | 当前 |
| V1.1 | 商品/用户/订单录入、查询、展示 | 规划中 |
| V1.2 | 修改、删除、排序、统计、报表导出 | 规划中 |
| V1.3 | 业务流转：审核、状态机、分类管理、公告 | 规划中 |
| V1.4 | 加分扩展功能 | 规划中 |
| V1.5 | 测试加固 | 规划中 |
| V1.6 | 决赛交付物 | 规划中 |
