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
├── test/             # 自动化测试（见下方「测试」章节）
└── docs/             # 设计文档 DSH.md（不推送）
```

## 测试

自动化测试通过 `test/run_tests.py` 驱动（Python 标准库，无第三方依赖）。

### 运行方法

```bash
# 先构建
cmake -S . -B build && cmake --build build -j

# 运行全部用例
python3 test/run_tests.py

# 只运行指定用例集
python3 test/run_tests.py --case v10_smoke

# 指定可执行文件路径
python3 test/run_tests.py --exe ./build/CampusIdleTradeSys
```

### 设计要点

- **数据隔离**：程序支持 `--data-dir <路径>` 参数，测试用例统一运行在 `test/data/`，不污染正式 `data/`；
- **用例格式**：`test/cases/*.json`，每个用例 = 一段输入序列 + 断言关键词；
- **幂等可重复**：每个用例运行前自动清空 `test/data/`，可反复执行做回归；
- **断言方式**：`expect_contains`（输出必须包含）与 `expect_not_contains`（输出不得包含），另支持 `post_check` 校验生成的数据文件内容；
- **退出码**：全部通过返回 0，有失败返回 1（可用于 CI 或脚本集成）；
- **用例集**：`v10_smoke`（V1.0 冒烟）、后续版本按 `vXX_功能名.json` 递增，覆盖 DSH.md §11 测试矩阵。

## 版本规划

| 版本 | 内容 | 状态 |
|---|---|---|
| V1.0 | 工程骨架：CMake、工具层、数据结构、菜单框架、登录、load/save | ✅ 已完成 |
| V1.1 | 商品/用户/订单录入、查询、专项查询 | ✅ 已完成 |
| V1.2 | 修改、删除、排序、统计（函数重载）、报表导出 | ✅ 已完成 |
| V1.3 | 业务流转：审核、状态机、分类管理、公告 | ✅ 已完成 |
| V1.4 | 六项加分扩展功能 | ✅ 已完成 |
| V1.5 | 测试加固：边界用例、演示数据内置 | ✅ 已完成 |
| V1.6 | 决赛交付物：设计文档 PDF、演示脚本、源码 ZIP | ✅ 已完成 |

## 决赛交付物（deliverables/ 目录）

| 文件 | 说明 |
|---|---|
| `设计说明文档.pdf` | 决赛提交文档：概述、数据结构与类设计、业务流程图、29 个功能页快照、测试说明 |
| `演示视频脚本.md` | ≤10 分钟演示视频逐镜头脚本（含讲解词与操作步骤） |
| `学生姓名-项目文件.zip` | 源码压缩包（**请重命名为你的姓名**） |
| `报名编号-学生姓名.zip` | 最终上传包（含项目 ZIP + 演示视频 MP4 占位，**请重命名并放入录制的视频**） |
| `gen_doc.py` / `gen_screens.py` | 设计文档生成脚本（可重新生成 PDF） |

> 交付物命名规则（题目要求）：`学生姓名-项目文件.zip`、`学生姓名-演示视频.mp4`、最终打包 `报名编号-学生姓名.zip`。
