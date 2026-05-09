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

1. **修改协议** - 先阅读协议规范，确保前后兼容
2. **修改 UI** - 确保麒麟系统字体和分辨率正常显示
3. **性能测试** - 高采样率(1024Hz)多通道时检查 CPU 占用

---

## 7. 规则与注意事项

### 强制规则
1. **每次修改前必读** - 修改任何 `.cpp` 或 `.h` 文件前，必须先读取此文件
2. **先上传后编译** - 必须先完成文件上传，再执行编译命令
3. **使用 `-batch` 参数** - plink/pscp 必须加 `-batch` 参数避免交互提示
4. **检查编译错误** - 编译后检查输出是否有 `error:` 字样
5. **备份重要修改** - 重大修改前建议在麒麟上备份原文件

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

---

## 9. 附加说明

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

*本文档由 Agent 自动生成，请勿手动修改版本历史以外的内容*
