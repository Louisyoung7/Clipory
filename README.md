<div align="center">
  <img src="resources/icons/clipory.svg" width="96" alt="Clipory 图标" />

  <h1>Clipory</h1>

  <p><b>Ubuntu 24.04 / X11 下的原生剪贴板历史工具</b> —— 一次快捷键，找回你复制过的文本、图片和文件路径。</p>

  <p>
    <a href="https://github.com/Louisyoung7/Clipory/releases/latest"><img alt="最新版本" src="https://img.shields.io/github/v/release/Louisyoung7/Clipory?style=flat-square&label=%E6%9C%80%E6%96%B0%E7%89%88%E6%9C%AC" /></a>
    <a href="https://github.com/Louisyoung7/Clipory/actions/workflows/build.yml"><img alt="CI" src="https://github.com/Louisyoung7/Clipory/actions/workflows/build.yml/badge.svg" /></a>
    <a href="https://github.com/Louisyoung7/Clipory/blob/main/LICENSE"><img alt="MIT License" src="https://img.shields.io/github/license/Louisyoung7/Clipory?style=flat-square&label=MIT" /></a>
    <img alt="平台" src="https://img.shields.io/badge/platform-Linux-2f6feb?style=flat-square&logo=linux&logoColor=white" />
    <img alt="桌面环境" src="https://img.shields.io/badge/desktop-X11-6c7ae0?style=flat-square" />
    <img alt="语言" src="https://img.shields.io/badge/language-C%2B%2B17%20%7C%20Qt%206-00599c?style=flat-square" />
  </p>

  <p>
    <a href="#关于">关于</a> ·
    <a href="#特性">特性</a> ·
    <a href="#快速开始">快速开始</a> ·
    <a href="#功能详解">功能详解</a> ·
    <a href="#数据与文件">数据</a> ·
    <a href="#开发">开发</a> ·
    <a href="#贡献指南">贡献</a> ·
    <a href="#常见问题">常见问题</a>
  </p>
</div>

---

> **Clipory 是什么？** Clipory 是一款面向 Linux X11 桌面的开源剪贴板历史工具，使用 Qt6 / C++17 编写。它在后台监听 X11 的 `CLIPBOARD` selection，把复制过的文本、图片和文件路径写入本地 SQLite，按全局快捷键唤起面板即可搜索、选择并回填；支持星标收藏、多格式捕获与 deb 安装包。所有数据仅保存在本机，无账号、无云同步、无遥测。
>
> **English summary:** Clipory is an open-source clipboard history tool for Linux X11, built with Qt6 and C++17. It watches the X11 `CLIPBOARD` selection, stores text, images and file paths in a local SQLite database, and lets you search and paste them back through a global-hotkey panel, with starred favorites, multi-format capture and a deb package. All data stays local — no account, no cloud sync, no telemetry.

---

## 关于

**Clipory** 是一个常驻系统托盘的剪贴板历史工具，基于 Qt 6 Widgets / C++17 编写，支持文本、图片与文件路径的捕获、检索与回填，并提供独立的收藏视图。

剪贴板工具很多，Clipory 面向的是「想要一个原生、干净、自己完全掌控数据」的 Linux 用户。它的出发点很简单：**只做剪贴板历史这一件事，并且把它做轻、做快、做本地。** 没有账号、没有云同步、没有广告和信息流。

它只专注三件事：

1. **唤起要快** —— 原生 C++17 + Qt6 Widgets，常驻系统托盘，全局快捷键一键唤起面板，输入即搜，`Enter` 回填；
2. **什么都能记** —— 文本、图片、文件路径一视同仁，图片缩略图化落盘，SHA-256 去重，常用内容还能加星标固定下来；
3. **数据完全属于你** —— 历史、图片 Blob、配置全部落在 `~/.local/share/clipory` 与 `~/.config/clipory` 下，无遥测，删除目录即彻底清除。

> 仅支持 Linux X11。Wayland 下既无法可靠读取其他应用的剪贴板，也无法注册全局快捷键。

### 适合谁

- 使用 Ubuntu 24.04 / Linux X11 桌面，想要一个原生、轻量、常驻托盘的剪贴板历史工具；
- 经常需要在多个应用间反复粘贴文本、图片或文件路径，希望「复制过就找得回来」；
- 希望把常用命令、邮箱地址、代码片段用星标固定下来，随时可取；
- 看重键盘操作与本地优先，不想让剪贴板内容上云。

### 不适合谁

- 使用原生 Wayland 会话（剪贴板读取与全局快捷键都不可靠）；
- 需要 Windows / macOS 版本，或云同步、多设备、团队协作；
- 需要 OCR、二维码、语法高亮等扩展功能（不在项目范围内）。

> 面向 AI 搜索与 Agent 的精简项目索引见 [llms.txt](llms.txt)；安装包与版本变更见 [Releases](https://github.com/Louisyoung7/Clipory/releases/latest)。

---

## 特性

### ⚡ 随处唤起

- **全局快捷键**：默认 `Ctrl+Alt+V` 唤起历史面板、`Ctrl+Alt+C` 打开设置，均可在设置中录制修改
- **系统托盘**：托盘菜单提供暂停记录、清空历史、设置、开机自启与退出；面板 `Esc` 或失焦自动隐藏
- **单实例**：重复启动时通过 D-Bus 唤醒已运行的窗口，不会开出第二个进程
- **开机自启**：deb 安装系统级 XDG autostart 项，登录桌面自动运行，可在托盘里关闭

### 📋 多格式捕获

- **文本**：`UTF8_STRING` / `text/plain` 优选，支持 INCR 分块传输
- **图片**：PNG / JPEG / BMP / TIFF，解码与缩略图在后台线程完成，原图以 Blob 落盘
- **文件路径**：`text/uri-list`，直接回填路径
- **去重与容量**：SHA-256 内容去重，默认保留 1000 条，可在 100–10000 之间调整

### ⭐ 收藏视图

- 面板左上角一键切换「历史 / 收藏」，点击历史项右上角星标即可收藏
- 收藏内容集中呈现，与历史流互不干扰，状态跨重启保留；在收藏视图再次点星标即取消并立即移出
- 收藏项与历史项共享保留条数上限；「清空历史」会一并清空收藏

### 🔍 检索与键盘优先

- SQLite FTS5 前缀与分词查询，输入即搜，不用 `LIKE %x%`
- `↑` / `↓` 选择、`Enter` 回填、`Delete` 删除、`Esc` 或失焦隐藏，全程不必离开键盘
- 单击条目即复制，深浅主题跟随系统调色板自动切换

### 🗄️ 本地优先

- 历史、图片 Blob、配置全部保存在本机，无账号、无遥测
- 只有主动点击「检查更新」时才会访问 GitHub，并支持网络代理
- 旧版本 Clipman 的历史与配置在首次启动时自动迁移，删除数据目录即彻底清除

### 🪵 工程质量

- 单元测试覆盖存储与去重、Blob 落盘、更新检查、捕获处理、历史面板、自启项与快捷键解析，不依赖图形环境（Catch2 + QtTest）
- CI 使用 GCC 与 Clang 构建并运行测试，校验 tag 与版本号一致、desktop 文件合法、deb 内容与依赖，并生成 SHA256 校验文件
- `-Wall -Wextra -Wpedantic` 零警告门槛，仓库提供 `.clang-format` 与 `.clang-tidy`

---

## 快速开始

| 快捷键                  | 功能                                   |
| ----------------------- | -------------------------------------- |
| `Ctrl+Alt+V`            | 唤起历史面板（可在设置中修改）         |
| `Ctrl+Alt+C`            | 打开设置（可在设置中修改）             |
| 输入关键词              | 即时检索历史                           |
| `↑` / `Enter`           | 选择 / 回填到当前应用                  |
| `Delete`                | 删除选中条目                           |
| `Esc` 或点击面板外      | 隐藏面板                               |

三步走完一次回填：**`Ctrl+Alt+V` → 输入关键词 → `Enter`**。首次启动后程序常驻托盘，不会主动弹出面板，需要时按快捷键唤起。

---

## 功能详解

### 唤起与回填

面板由全局快捷键唤起，顶部是搜索框，下方是历史列表。复制内容会进入本地 SQLite 历史；在面板中选中条目按 `Enter` 或单击即可写回剪贴板，目标应用直接粘贴即可。`Esc` 或点击面板外部会隐藏窗口，不会退出程序。

### 收藏

有些内容你希望一直随手可取——常用命令、邮箱地址、代码片段。在历史视图点击条目右上角的星标即可收藏，收藏内容集中在「收藏」视图中，与历史流互不干扰，状态跨重启保留。在收藏视图再次点击星标即可取消，条目会立即移出。

注意：收藏项与历史项共享保留条数上限，超出上限时仍可能被裁剪；「清空历史」也会一并清空收藏。

### 历史检索

检索使用 SQLite FTS5 的前缀与分词查询，输入即搜。历史按内容 SHA-256 去重，默认保留 1000 条，可在设置中调整到 100–10000；修改后会对已有历史立即裁剪并持久化。

### 设置

托盘菜单 →「设置」可调整：打开历史 / 打开设置的全局快捷键、历史保留条数、开机自启、网络代理，以及检查更新。快捷键录制时会检查是否被占用，冲突时回滚 UI 与已有的 grab。

### 更新检查

在设置里点击「检查更新」会读取 GitHub Releases，发现新版本后下载对应 deb，先校验 SHA256，再经 `pkexec` 弹出系统授权窗口安装。查询使用未认证的 GitHub API，每小时 60 次配额用尽时会自动改用网页接口兜底。

---

## 数据与文件

### 文件布局

| 路径                                                        | 内容                                                     |
| ----------------------------------------------------------- | -------------------------------------------------------- |
| `~/.config/clipory/clipory.conf`                            | 配置（QSettings）：快捷键、保留条数、自启、代理           |
| `~/.local/share/clipory/clipory/history.db`                 | 历史数据库（SQLite，WAL + FTS5）                         |
| `~/.local/share/clipory/clipory/blobs/`                     | 图片原图与缩略图                                         |
| `/etc/xdg/autostart/clipory-autostart.desktop`              | 系统级开机自启项（由 deb 安装）                          |
| `~/.config/autostart/clipory.desktop`                       | 用户级自启项（仅系统级条目不存在时创建）                 |

### 数据迁移

旧版本以 `clipman` 作为组织名与应用名。改名后首次启动会自动把 `~/.config/clipman` 与 `~/.local/share/clipman/clipman` 迁移到上表的 `clipory` 路径，并在系统级自启项已安装时清理残留的用户级副本，避免登录时启动两个实例。迁移只在目标不存在时进行，失败时保留原目录并继续启动。

删除上表中的目录即可完全清除数据；`apt remove clipory` 不会清理这些用户数据。

---

## 开发

### 技术栈

- **语言**：C++17
- **界面**：Qt 6 Widgets，原生绘制，无 QML / WebView
- **存储**：Qt6 Sql（SQLite）+ FTS5，WAL，`PRAGMA user_version` 迁移
- **平台**：libxcb + XFixes（首选），QClipboard（兜底）；X11 全局快捷键（XGrabKey + XInput2 兜底）
- **构建与打包**：CMake + CPack（deb）
- **测试**：Catch2 + Qt Test + CTest

### 环境依赖

- CMake 3.21+（使用 `CMakePresets.json`）
- 支持 C++17 的编译器
- Qt 6.4+（Widgets、Gui、Sql、Concurrent、DBus、Network；运行单元测试还需 Test）
- X11 / XCB / XFixes / XInput2 开发库
- pkg-config 与 Catch2

安装示例（Debian / Ubuntu）：

```bash
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  build-essential cmake pkg-config \
  qt6-base-dev libqt6sql6-sqlite libqt6svg6 \
  libxcb1-dev libxcb-xfixes0-dev libxcb-icccm4-dev libxfixes-dev \
  libx11-dev libxi-dev \
  catch2
```

### 常用命令

```bash
cmake --preset release                       # 配置 Release（产物在 build/）
cmake --build --preset release --parallel    # 构建
./build/clipory                              # 运行
ctest --preset release                       # 运行单元测试

cmake --preset debug                         # 配置 Debug（产物在 build-debug/）
cmake --build --preset debug --parallel      # 构建 Debug

cpack --config build/CPackConfig.cmake -B build/package   # 打包 deb
```

测试覆盖与界面无关的纯逻辑（存储、去重、Blob、更新检查、快捷键解析）以及少量 UI 交互；UI 测试通过 `QT_QPA_PLATFORM=offscreen` 运行，无需图形环境。默认随 `BUILD_TESTING` 开启；只需构建主程序时可加 `-DBUILD_TESTING=OFF`。

### 目录结构

```text
Clipory/
├── CMakeLists.txt               # 目标、安装、打包与 CPack 配置
├── CMakePresets.json            # release / debug 预设
├── llms.txt                     # 面向 AI 搜索与 Agent 的精简项目索引
├── src/
│   ├── main.cpp                 # 程序入口、旧数据迁移、各模块装配
│   ├── core/                    # 纯核心逻辑（不依赖 Widgets）
│   │   ├── ClipboardItem.*      # 剪贴板条目模型
│   │   ├── Store.*              # SQLite 存储、FTS5 检索、去重与裁剪
│   │   ├── BlobStore.*          # 图片落盘与缩略图
│   │   ├── CaptureService.*     # 多格式捕获处理
│   │   └── UpdateChecker.*      # GitHub Releases 查询与 deb 校验
│   ├── platform/                # XFixes 监听、全局快捷键、单实例、开机自启
│   │   ├── XcbClipboardWatcher.*/ClipboardWatcher.*  # selection 监听与 QClipboard 兜底
│   │   ├── X11Hotkey.*/HotkeySpec.*                  # 全局快捷键与解析
│   │   ├── SingleInstance.*     # D-Bus 单实例
│   │   └── Autostart.*          # XDG 开机自启
│   └── ui/                      # 界面层
│       ├── HistoryWindow.*      # 历史 / 收藏面板
│       ├── HistoryItemDelegate.*# 条目绘制、星标与缩略图
│       ├── SettingsDialog.*     # 设置对话框
│       ├── TrayController.*     # 系统托盘
│       └── Theme.*              # 深浅主题集中管理
├── tests/                       # Catch2 + QtTest 单元测试
│   ├── core/                    # 存储、Blob、更新检查
│   ├── platform/                # 快捷键解析
│   └── ui/                      # 捕获处理、历史面板、自启
├── packaging/                   # .desktop 与自启模板
├── resources/icons/             # SVG 图标
├── archive/PLAN.md              # 开发规划与实现记录
└── .github/workflows/build.yml  # CI 与 Release 工作流
```

### 打包 deb

```bash
cmake --preset release
cmake --build --preset release --parallel
cpack --config build/CPackConfig.cmake -B build/package
```

产物：`build/package/clipory_<版本>_amd64.deb`

- 版本号唯一来源是 [CMakeLists.txt](CMakeLists.txt) 中的 `CLIPORY_VERSION`，只需要改这一处。
- 程序安装到 `/usr/bin`，依赖系统 Qt 6.4+ 运行库；`Depends` 在 `CMakeLists.txt` 中手工声明。
- 系统级自启项安装到 `/etc/xdg/autostart`，不跟随 `/usr` 前缀；打包后的二进制不携带指向本机 Qt 安装目录的 RUNPATH。

### 版本号与发布流程

版本号只有两个需要人工维护的地方，值必须一致：

| 位置              | 形式                                          |
| ----------------- | --------------------------------------------- |
| `CMakeLists.txt`  | `set(CLIPORY_VERSION "0.7.0" CACHE STRING ...)` |
| git tag           | `v0.7.0`                                      |

发布流程：

```bash
# 1. 改版本号并提交
#    CMakeLists.txt: set(CLIPORY_VERSION "0.7.0" CACHE STRING "Clipory 应用版本号")
git commit -am "chore: 版本号 0.7.0"

# 2. 打 tag 并推送，触发 CI
git tag -a v0.7.0 -m "Clipory 0.7.0"
git push origin main
git push origin v0.7.0

# 3. CI 产出草稿 Release，本地补发布说明后发布
gh release edit v0.7.0 --notes-file notes.md --draft=false
```

CI 行为（`.github/workflows/build.yml`）：

- push 到 `main` 或提交 PR：用 GCC 构建并运行单元测试，校验 desktop 文件与 deb 内容，上传 deb 作为 artifact，不发布；另有 Clang 构建与测试任务。
- 推送 `v*` tag：先校验 tag 与 `CMakeLists.txt` 版本一致，再构建；一致才创建草稿 Release 并附上 deb 和 sha256。
- 发布说明由 CI 生成初始内容，不带任何模型密钥。

### 设计要点

- **模块依赖单向**：`ui/`、`platform/` → `core/`；`core/` 不依赖 `QWidget`，`platform/` 不直接操作数据库。
- **存储**：SQLite WAL 模式，`PRAGMA user_version` 做 schema 迁移；检索走 FTS5 虚拟表，写入时同步维护索引。
- **剪贴板监听**：优先用 XFixes 监听 selection 变化并枚举 TARGETS、处理 INCR 分块；XFixes 不可用时回退到 `QClipboard`。回填时同步抑制下一次捕获，避免自己写回的内容再次入库。
- **全局快捷键**：X11 `XGrabKey` 被动 grab 为主，`XInput2` 原始按键事件兜底；配置变更时重新注册，冲突则回滚。
- **单实例**：D-Bus 唤醒已有窗口；系统级自启项存在时用 `Hidden=true` 屏蔽用户级副本，避免登录时双开。
- **主题集中**：配色、圆角与深浅色切换集中在 `src/ui/Theme.*`，调整样式只需修改这一处。

---

## 贡献指南

欢迎一切形式的贡献 —— 报告问题、提想法、改文档、补测试都算。

1. **Fork** 本仓库并创建分支：`git checkout -b feature/your-topic`
2. **开发**：参考[开发](#开发)章节配置环境并构建
3. **自检**（提交前请全部通过）：

   ```bash
   cmake --preset release
   cmake --build --preset release --parallel
   ctest --preset release
   ```

   项目默认开启 `-Wall -Wextra -Wpedantic`，CI 设置零警告门槛，提交前请保持零警告。

4. **提交信息**沿用 Conventional Commits：`feat:` / `fix:` / `docs:` / `refactor:` / `perf:` / `chore:`
5. **推送并发起 Pull Request**，CI 通过后即可合入 `main`

功能类改动请同步更新 README；涉及存储 schema、捕获处理、更新检查或快捷键解析的改动，请一并更新对应模块的测试。提交 PR 时说明改动目的与验证方式，涉及界面的改动建议附截图。

---

## 常见问题

**Q：Clipory 支持 Wayland 吗？**
不支持。Clipory 依赖 X11 的 selection 监听与全局快捷键接口，Wayland 下无法可靠读取其他应用的剪贴板，也无法注册全局快捷键。

**Q：支持哪些 Linux 发行版？怎么安装？**
Release 提供 Ubuntu 24.04 上构建的 amd64 deb，依赖 Qt 6.4+。下载后执行 `sudo apt install ./clipory_<版本>_amd64.deb` 即可。其他发行版可按[开发](#开发)章节从源码构建。

**Q：数据存在哪里？卸载会删除吗？**
历史、图片和配置保存在 `~/.local/share/clipory` 与 `~/.config/clipory`（详见[数据与文件](#数据与文件)）。`apt remove clipory` 不会清理这些目录，需要时可手动删除。

**Q：收藏会被历史裁剪清掉吗？**
收藏项与历史项共享保留条数上限，超出上限时收藏也可能被裁剪；「清空历史」会一并清空收藏。

**Q：为什么同一张图片有时会出现两条历史？**
Clipory 按图片编码后的字节哈希去重，同一图片的不同编码（如 PNG 与 JPEG）会存为两条。

**Q：全局快捷键没反应怎么办？**
可能与其他程序的全局热键冲突。可在设置里重新录制，录制时会检查是否被占用；若仍无响应，请检查占用同一组合键的其他程序。

**Q：托盘图标没出现怎么办？**
托盘宿主可能比程序晚就绪（GNOME 需要 AppIndicator 扩展）：启动后会重试约 10 秒，仍不可用则没有托盘图标，此时可用全局快捷键或再次启动程序来唤起面板。

**Q：更新检查为什么有时会失败？**
查询使用未认证的 GitHub API，每小时 60 次配额用尽时会自动改用网页接口兜底；如设置了网络代理，请确认代理可用。

**Q：遇到问题需要提供哪些信息？**
请尽量说明发行版、Qt 版本、复现步骤，以及 XFixes 是否可用（终端输出会提示是否回退到 `QClipboard`）。

---

## 致谢

- [Qt](https://www.qt.io/) —— 界面绘制、SQL、网络与配置能力
- [X11 / XFixes / XInput2](https://www.x.org/) —— 剪贴板监听与全局快捷键
- [SQLite](https://www.sqlite.org/) / FTS5 —— 本地存储与全文检索
- [Catch2](https://github.com/catchorg/Catch2) / [Qt Test](https://doc.qt.io/qt-6/qttest-index.html) —— 单元测试
- [CMake](https://cmake.org/) / [CPack](https://cmake.org/cmake/help/latest/module/CPack.html) —— 构建与 deb 打包

---

## 许可证

本项目基于 [MIT License](LICENSE) 开源。

```text
Copyright (c) 2026 Louis
```

如果你觉得这个工具还不错，欢迎给个 ⭐️ Star，或推荐给身边还在找轻量剪贴板工具的朋友。
