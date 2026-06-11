# ComtradeOfflineAnalysis 开发工作流

## 概述

本文档定义了从 Windows 修改代码到麒麟系统编译运行的完整工作流程。每次修改程序前必须先读取此文件。

---

## 1. SSH 连接信息

| 项目 | 值 |
|------|-----|
| 主机 | `172.17.75.127` |
| 端口 | `22` |
| 用户名 | `clea` |
| 密码 | `Coslight123` |
| SSH 工具 | `plink.exe` (PuTTY) |
| SCP 工具 | `pscp.exe` (PuTTY) |

### 工具路径

```
D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe
D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe
```

---

## 2. 麒麟系统环境

### 项目路径

| 项目 | 路径 |
|------|------|
| 源码目录 | `/home/clea/projects/ComtradeOfflineAnalysis/` |
| Qt 路径 | `/home/clea/Qt5.13.0/` |
| qmake 路径 | `/home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake` |
| 编译器 | `clang++` (`/usr/bin/clang++`) |

### 重要目录结构

```
/home/clea/projects/
├── ComtradeOfflineAnalysis/     # 主项目目录（.pro 文件所在）
│   ├── ComtradeOfflineAnalysis.pro
│   ├── realtimemonitor.cpp      # 实时监视模块
│   ├── main.cpp
│   └── ...
├── comtradeanalysis/
│   └── comtradeofflineanalysis/  # Qt Creator 构建目录（备用）
└── package/                     # 打包目录
```

---

## 3. 项目文档结构

| 文档 | 路径 | 用途 |
|------|------|------|
| **工作流文档** | `WORKFLOW.md` | 开发流程、SSH 配置、编译命令 |
| **协议规范** | `ComtradeOfflineAnalysis/实时监视协议规范.md` | 服务端开发、测试人员参考 |
| **设计文档** | `实时波形显示优化设计方案.md` | 架构设计参考 |

---

## 4. 标准工作流

### 步骤 1：修改本地代码
在 Windows 本地修改 `ComtradeOfflineAnalysis` 目录下的源文件。

### 步骤 2：读取本文件
**必须执行** - 读取当前目录下的 `WORKFLOW.md` 获取最新配置。

### 步骤 3：上传修改的文件到麒麟
使用 `pscp.exe` 上传单个或多个文件：

**上传单个文件：**
```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\realtimemonitor.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/realtimemonitor.cpp'
```

**上传多个文件（使用通配符）：**
```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 -r "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\*.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/'
```

### 步骤 4：在麒麟系统编译
```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe -batch -pw Coslight123 clea@172.17.75.127 "cd /home/clea/projects/ComtradeOfflineAnalysis && /home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake ComtradeOfflineAnalysis.pro -spec linux-clang && make -j2"'
```

### 步骤 5：验证编译结果
```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe -batch -pw Coslight123 clea@172.17.75.127 "ls -la /home/clea/projects/ComtradeOfflineAnalysis/ComtradeOfflineAnalysis"'
```

---

## 5. 快速命令模板

### 测试 SSH 连接
```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe -batch -pw Coslight123 clea@172.17.75.127 "echo connected && uname -a"'
```

### 清理并重新编译
```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe -batch -pw Coslight123 clea@172.17.75.127 "cd /home/clea/projects/ComtradeOfflineAnalysis && make clean && /home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake ComtradeOfflineAnalysis.pro -spec linux-clang && make -j2"'
```

### 查看麒麟系统 Qt 环境信息
```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe -batch -pw Coslight123 clea@172.17.75.127 "/home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake --version"'
```

---

## 6. 实时监视模块开发指南

### 6.1 核心文件

| 文件 | 功能 |
|------|------|
| `realtimemonitor.h` | 头文件，定义 UI 组件、数据结构、接口 |
| `realtimemonitor.cpp` | 实现文件，WebSocket 通信、数据处理、绘图逻辑 |
| `websocketmanager.h/cpp` | WebSocket 连接管理，重连机制 |
| `实时监视协议规范.md` | 服务端开发协议文档（必读） |

### 6.2 WebSocket 连接

- 连接地址：`ws://172.17.76.155:9003`
- 协议：JSON over WebSocket
- 详细协议见 `ComtradeOfflineAnalysis/实时监视协议规范.md`

### 6.3 开发要点

---

## 7. 规则与注意事项

### 强制规则
1. **每次修改前必读** - 修改任何 `.cpp` 或 `.h` 文件前，必须先读取此文件
2. **先上传后编译** - 必须先完成文件上传，再执行编译命令
3. **使用 `-batch` 参数** - plink/pscp 必须加 `-batch` 参数避免交互提示
4. **检查编译错误** - 编译后检查输出是否有 `error:` 字样
5. **备份重要修改** - 重大修改前建议在麒麟上备份原文件
6. **程序修改必须部署验证** - 每次修改 `.cpp`、`.h`、`.ui`、`.pro` 或资源文件后，必须上传到麒麟 `/home/clea/projects/ComtradeOfflineAnalysis/` 并执行 qmake + make，直到编译成功且可执行文件更新；纯文档修改除外

### 编码注意事项
- 源文件编码：`UTF-8`
- 中文注释：保持 UTF-8 编码
- Windows 路径中的中文：在 pscp 命令中使用双引号包裹

### 常见问题

| 问题 | 解决方法 |
|------|---------|
| `Access denied` | 确认密码正确，检查是否有空格 |
| `Cannot find file` | 确认麒麟上的文件路径 |
| `Cannot run compiler 'g++'` | 使用 `-spec linux-clang` 参数 |
| `qmake: not found` | 确认 qmake 路径为 `/home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake` |

---

## 8. 版本历史

| 日期 | 修改内容 | 负责人 |
|------|---------|--------|
| 2026-05-09 | 初始文档，定义 SSH 连接和编译流程 | Agent |
| 2026-05-09 | 添加文档结构说明、实时监视模块开发指南 | Agent |
| 2026-05-09 | 添加参数配置界面优化说明（表格列宽修复、样式统一） | Agent |
| 2026-05-10 | ~~添加Kafka模块通道批量增加功能（已移除）~~ | Agent |
| 2026-05-10 | 列宽优化、斑马线样式、界面布局统一 | Agent |
| 2026-05-10 | 修复对话框中文输入法支持问题 | Agent |
| 2026-05-10 | 修复列宽手动调节功能，改为Interactive模式 | Agent |
| 2026-05-10 | 移除Kafka参数配置子Tab特殊样式，统一界面风格 | Agent |
| 2026-05-10 | 所有列都改为Interactive模式，支持拖动调节列宽 | Agent |
| 2026-05-10 | 三个模块表头样式统一加粗，列宽调整保证文字完整显示 | Agent |
| 2026-05-10 | 实现电压/电流/开关量三个模块的CSV导入导出功能，含严格验证规则 | Agent |
| 2026-05-11 | 移除过时的第10节Kafka模块通道批量增加功能，替换为CSV导入导出功能说明 | Agent |
| 2026-05-11 | 变压器配置新增电流分支一次/二次额定电流配置项，保存到TransformerConfigTable，生成判据时channel_fields包含分支额定电流 | Agent |
| 2026-05-12 | 1. 为电流/电压模块通道配置表新增一次值转换系数字段(primary_conversion_coefficient)<br>2. 电压/电流模块通道配置界面增加一次值转换系数输入控件<br>3. 电压/电流模块通道配置界面的转换系数顺序调整为：一次值转换系数在前，二次值转换系数在后<br>4. 电压/电流/开关量模块通道配置界面增加右键菜单，支持添加/编辑/删除/导入/导出 | Agent |
| 2026-05-12 | 1. 一次元件配置界面右键菜单增加删除选项<br>2. 电压/电流/开关量模块通道配置界面右键菜单增加图标（添加/编辑/删除/导入/导出） | Agent |
| 2026-05-19 | 实时监视模块新增 RMS 有效值曲线显示功能：工具栏新增"数据类型"下拉框（采样值/有效值），有效值模式下显示 RMS 曲线；新增 rms 消息解析；更新"实时监视通道标识重构方案.md"（新增第9节 RMS 扩展协议说明，面向服务端开发人员和测试人员） | Agent |
| 2026-06-02 | 明确程序修改后的强制部署验证规则：上传到麒麟 `/home/clea/projects/ComtradeOfflineAnalysis/`，执行 qmake + make -j2，检查无 `error:` 并确认可执行文件更新 | Codex |

---

## 9. 参数配置界面优化 (2026-05-09)

### 9.1 修改的文件清单

| 文件 | 修改内容 |
|------|---------|
| `ConfigWidgets/configstylehelper.h` | **新建** - 统一样式定义 |
| `ConfigWidgets/voltageanalogconfigwidget.cpp` | 列宽优化、斑马线、按钮样式 |
| `ConfigWidgets/currentanalogconfigwidget.cpp` | 列宽优化、斑马线、按钮样式 |
| `ConfigWidgets/digitalchannelconfigwidget.cpp` | 列宽优化、斑马线、按钮样式 |
| `ConfigWidgets/voltagemoduleconfigwidget.cpp` | 列宽优化、斑马线、按钮样式 |
| `ConfigWidgets/currentmoduleconfigwidget.cpp` | 列宽优化、斑马线、按钮样式 |
| `ConfigWidgets/digitalmoduleconfigwidget.cpp` | 列宽优化、斑马线、按钮样式 |
| `ConfigWidgets/systemconfigwidget.cpp` | GroupBox样式、输入框样式、按钮样式 |
| `ConfigWidgets/configmainwindow.cpp` | Tab页样式统一 |

### 9.2 上传所有配置相关文件

```bash
# 上传ConfigWidgets目录下所有修改的文件
pscp.exe -batch -pw Coslight123 configstylehelper.h clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/
pscp.exe -batch -pw Coslight123 voltageanalogconfigwidget.cpp clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/
pscp.exe -batch -pw Coslight123 currentanalogconfigwidget.cpp clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/
pscp.exe -batch -pw Coslight123 digitalchannelconfigwidget.cpp clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/
pscp.exe -batch -pw Coslight123 voltagemoduleconfigwidget.cpp clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/
pscp.exe -batch -pw Coslight123 currentmoduleconfigwidget.cpp clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/
pscp.exe -batch -pw Coslight123 digitalmoduleconfigwidget.cpp clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/
pscp.exe -batch -pw Coslight123 systemconfigwidget.cpp clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/
pscp.exe -batch -pw Coslight123 configmainwindow.cpp clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/
```

### 9.3 编译命令

```bash
# 清理并重新编译
plink.exe -batch -pw Coslight123 clea@172.17.75.127 "cd /home/clea/projects/ComtradeOfflineAnalysis && make clean && /home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake ComtradeOfflineAnalysis.pro -spec linux-clang && make -j2"
```

### 9.4 优化说明

**问题**: 表格最后一列太长，使用 `setStretchLastSection(true)` 导致。

**解决方案**:
1. 禁用最后一列自动拉伸：`setStretchLastSection(false)`
2. 只读列使用 `Fixed` 模式固定宽度
3. 判据列使用 `Stretch` 模式均匀分布
4. 添加斑马线和按钮统一样式

---

## 10. CSV 导入导出功能 (2026-05-10)

### 10.1 功能概述

电压/电流/开关量模块配置均支持 CSV 格式的导入导出功能。

### 10.2 修改的文件

| 文件 | 修改内容 |
|------|---------|
| `voltageanalogconfigwidget.cpp` | 添加 CSV 导入导出 |
| `currentanalogconfigwidget.cpp` | 添加 CSV 导入导出 |
| `digitalchannelconfigwidget.cpp` | 添加 CSV 导入导出 |

### 10.3 验证规则

- 全局ID：正整数
- 通道名称：非空字符串
- 通道号：正整数
- 相别：在有效值范围内（电压:ABC/N/Uab/Ubc/Uca；电流:ABC/N；开关量:ABC/N）
- Kafka Topic名称：非空
- Kafka通道号：正整数

---

## 11. 附加说明

### Qt Creator 构建配置（备用）
如果你在麒麟系统上使用 Qt Creator，可以：
1. 打开 Qt Creator
2. 选择项目 `/home/clea/projects/ComtradeOfflineAnalysis/`
3. Kit 配置：使用 `Linux clang` 套件
4. qmake 路径：`/home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake`

### 运行编译后的程序
```bash
cd /home/clea/projects/ComtradeOfflineAnalysis/
./ComtradeOfflineAnalysis
```

---

## 12. 变压器配置电流分支额定电流功能 (2026-05-11)

### 12.1 功能概述

变压器配置的高压侧、中压侧、低压侧各电流分支新增"一次额定电流"和"二次额定电流"配置项。

### 12.2 数据库变更

**表**: `TransformerConfigTable`

新增字段（通过 ALTER TABLE 自动添加）：

| 字段名 | 类型 | 默认值 | 说明 |
|--------|------|--------|------|
| `hv_branch1_primary_current` | REAL | 1000 | 高压侧分支1一次额定电流(A) |
| `hv_branch1_secondary_current` | REAL | 5 | 高压侧分支1二次额定电流(A) |
| `hv_branch2_primary_current` | REAL | 1000 | 高压侧分支2一次额定电流(A) |
| `hv_branch2_secondary_current` | REAL | 5 | 高压侧分支2二次额定电流(A) |
| `mv_branch1_primary_current` | REAL | 1000 | 中压侧分支1一次额定电流(A) |
| `mv_branch1_secondary_current` | REAL | 5 | 中压侧分支1二次额定电流(A) |
| `mv_branch2_primary_current` | REAL | 1000 | 中压侧分支2一次额定电流(A) |
| `mv_branch2_secondary_current` | REAL | 5 | 中压侧分支2二次额定电流(A) |
| `lv_branch1_primary_current` | REAL | 1000 | 低压侧分支1一次额定电流(A) |
| `lv_branch1_secondary_current` | REAL | 5 | 低压侧分支1二次额定电流(A) |
| `lv_branch2_primary_current` | REAL | 1000 | 低压侧分支2一次额定电流(A) |
| `lv_branch2_secondary_current` | REAL | 5 | 低压侧分支2二次额定电流(A) |
| `lv_branch3_primary_current` | REAL | 1000 | 低压侧分支3一次额定电流(A) |
| `lv_branch3_secondary_current` | REAL | 5 | 低压侧分支3二次额定电流(A) |

### 12.3 判据 channel_fields 结构

生成 `JudgmentTypeDefinitionTable` 判据时，每个电流分支的 JSON 对象中新增 `primary_current` 和 `secondary_current` 字段：

```json
{
  "hv_side": {
    "current": {
      "branch1": {
        "direction": 0,
        "primary_current": 1000,
        "secondary_current": 5,
        "phase_A": <channel_id>,
        "phase_B": <channel_id>,
        "phase_C": <channel_id>
      },
      "branch2": { ... }
    }
  }
}
```

### 12.4 修改的文件

| 文件 | 修改内容 |
|------|---------|
| `ConfigWidgets/transformerconfigdialog.h` | BranchControls结构体新增primaryCurrentSpin、secondaryCurrentSpin |
| `ConfigWidgets/transformerconfigdialog.cpp` | createHv/Mv/LvBranchGroups新增额定电流SpinBox；getData/setData新增字段读写 |
| `Database/databasemanager.cpp` | createTransformerConfigTable新增ALTER TABLE列；save/loadTransformerConfig新增字段；syncTransformerJudgmentConfigs SELECT和buildChannelFields新增分支额定电流 |

### 12.5 上传命令

```bash
# 上传变压器配置相关文件
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\transformerconfigdialog.h" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/transformerconfigdialog.h'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\transformerconfigdialog.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/transformerconfigdialog.cpp'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\Database\databasemanager.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/Database/databasemanager.cpp'
```

### 12.6 编译命令

```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe -batch -pw Coslight123 clea@172.17.75.127 "cd /home/clea/projects/ComtradeOfflineAnalysis && /home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake ComtradeOfflineAnalysis.pro -spec linux-clang && make -j2"'
```

---

## 13. 一次值转换系数与右键菜单功能 (2026-05-12)

### 13.1 功能概述

1. 电压/电流模块通道配置新增"一次值转换系数"字段
2. 三个模块通道配置界面（电压/电流/开关量）增加右键菜单

### 13.2 数据库变更

**表**: `CurrentModuleChannelConfigTable`

新增字段：
| 字段名 | 类型 | 默认值 | 说明 |
|--------|------|--------|------|
| `primary_conversion_coefficient` | REAL | 1.0 | 一次值转换系数 |

**表**: `VoltageModuleChannelConfigTable`

新增字段：
| 字段名 | 类型 | 默认值 | 说明 |
|--------|------|--------|------|
| `primary_conversion_coefficient` | REAL | 1.0 | 一次值转换系数 |

### 13.3 界面变更

1. **转换系数顺序调整**：表格列和对话框中，一次值转换系数在前，二次值转换系数在后
2. **右键菜单**：三个模块表格均支持右键菜单，包含添加/编辑/删除/导入/导出

### 13.4 修改的文件

| 文件 | 修改内容 |
|------|---------|
| `Database/databasemanager.h` | 结构体新增primaryConversionCoefficient字段 |
| `Database/databasemanager.cpp` | CREATE TABLE新增字段、ALTER TABLE迁移、SELECT/INSERT/UPDATE |
| `ConfigWidgets/voltagemoduleconfigwidget.h` | 新增onContextMenuRequested槽 |
| `ConfigWidgets/voltagemoduleconfigwidget.cpp` | 表头/列宽/loadConfigs/对话框顺序、右键菜单实现 |
| `ConfigWidgets/currentmoduleconfigwidget.h` | 新增onContextMenuRequested槽 |
| `ConfigWidgets/currentmoduleconfigwidget.cpp` | 表头/列宽/loadConfigs/对话框顺序、右键菜单实现 |
| `ConfigWidgets/digitalmoduleconfigwidget.h` | 新增onContextMenuRequested槽 |
| `ConfigWidgets/digitalmoduleconfigwidget.cpp` | 右键菜单实现 |

### 13.5 上传命令

```bash
# 上传数据库相关文件
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\Database\databasemanager.h" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/Database/databasemanager.h'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\Database\databasemanager.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/Database/databasemanager.cpp'

# 上传配置界面文件
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\voltagemoduleconfigwidget.h" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/voltagemoduleconfigwidget.h'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\voltagemoduleconfigwidget.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/voltagemoduleconfigwidget.cpp'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\currentmoduleconfigwidget.h" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/currentmoduleconfigwidget.h'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\currentmoduleconfigwidget.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/currentmoduleconfigwidget.cpp'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\digitalmoduleconfigwidget.h" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/digitalmoduleconfigwidget.h'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\digitalmoduleconfigwidget.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/digitalmoduleconfigwidget.cpp'
```

### 13.6 编译命令

```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe -batch -pw Coslight123 clea@172.17.75.127 "cd /home/clea/projects/ComtradeOfflineAnalysis && /home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake ComtradeOfflineAnalysis.pro -spec linux-clang && make -j2"'
```

---

## 14. 右键菜单功能增强 (2026-05-12)

### 14.1 功能概述

1. 一次元件配置界面右键菜单增加删除选项
2. 电压/电流/开关量模块通道配置界面右键菜单增加图标

### 14.2 修改的文件

| 文件 | 修改内容 |
|------|---------|
| `ConfigWidgets/primarycomponentwidget.cpp` | 右键菜单增加删除选项（红色X图标） |
| `ConfigWidgets/voltagemoduleconfigwidget.h` | 新增QPixmap/QPainter头文件 |
| `ConfigWidgets/voltagemoduleconfigwidget.cpp` | 右键菜单增加图标（添加/编辑/删除/导入/导出） |
| `ConfigWidgets/currentmoduleconfigwidget.h` | 新增QPixmap/QPainter头文件 |
| `ConfigWidgets/currentmoduleconfigwidget.cpp` | 右键菜单增加图标 |
| `ConfigWidgets/digitalmoduleconfigwidget.h` | 新增QPixmap/QPainter头文件 |
| `ConfigWidgets/digitalmoduleconfigwidget.cpp` | 右键菜单增加图标 |

### 14.3 上传命令

```bash
# 上传一次元件配置界面文件
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\primarycomponentwidget.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/primarycomponentwidget.cpp'

# 上传配置界面文件
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\voltagemoduleconfigwidget.h" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/voltagemoduleconfigwidget.h'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\voltagemoduleconfigwidget.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/voltagemoduleconfigwidget.cpp'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\currentmoduleconfigwidget.h" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/currentmoduleconfigwidget.h'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\currentmoduleconfigwidget.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/currentmoduleconfigwidget.cpp'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\digitalmoduleconfigwidget.h" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/digitalmoduleconfigwidget.h'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\ConfigWidgets\digitalmoduleconfigwidget.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/ConfigWidgets/digitalmoduleconfigwidget.cpp'
```

### 14.4 编译命令

```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe -batch -pw Coslight123 clea@172.17.75.127 "cd /home/clea/projects/ComtradeOfflineAnalysis && /home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake ComtradeOfflineAnalysis.pro -spec linux-clang && make -j2"'
```

---

## 15. RMS 有效值曲线显示功能 (2026-05-19)

### 15.1 功能概述

实时监视模块工具栏新增"数据类型"下拉框，支持切换采样值/有效值两种显示模式。切换时子图结构不变，只切换曲线数据来源。

### 15.2 修改的文件

| 文件 | 修改内容 |
|------|---------|
| `realtimemonitor.h` | 新增 `DataDisplayMode` 枚举；`m_dataTypeCombo`；`m_dataDisplayMode`；`m_rmsDataBuffer`/`m_rmsMaxTime`；`processRms()`/`onDataTypeChanged()` 声明 |
| `realtimemonitor.cpp` | 工具栏下拉框；rms 消息解析；updatePlots 分支逻辑；RMS 缓冲区同步清理 |

### 15.3 上传命令

```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\realtimemonitor.h" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/realtimemonitor.h'
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\pscp.exe -batch -pw Coslight123 "D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\ComtradeOfflineAnalysis\realtimemonitor.cpp" clea@172.17.75.127:/home/clea/projects/ComtradeOfflineAnalysis/realtimemonitor.cpp'
```

### 15.4 编译命令

```bash
cmd /c 'D:\new-comtrade\故障录波资料\comtradeanalysis-kylin\comtradeofflineanalysis\plink.exe -batch -pw Coslight123 clea@172.17.75.127 "cd /home/clea/projects/ComtradeOfflineAnalysis && /home/clea/Qt5.13.0/5.13.0/gcc_64/bin/qmake ComtradeOfflineAnalysis.pro -spec linux-clang && make -j2"'
```

### 15.5 服务端 rms 消息格式

详见 `实时监视通道标识重构方案.md` 第 9 节（V2.1 协议扩展）。

---

*本文档由 Agent 自动生成，请勿手动修改版本历史以外的内容*
