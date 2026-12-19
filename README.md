# Clipory

[![build](https://github.com/Louisyoung7/clipman/actions/workflows/build.yml/badge.svg)](https://github.com/Louisyoung7/clipman/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Platform: Linux X11](https://img.shields.io/badge/platform-Linux%20X11-informational)](https://github.com/Louisyoung7/clipman)

> **Ubuntu 24.04 / X11 下的原生剪贴板历史工具** —— 轻量、本地优先、支持收藏。

Clipory 常驻托盘，后台监听 X11 的 `CLIPBOARD` selection，把复制过的文本、图片和文件路径写入本地 SQLite；
按全局快捷键唤起面板，搜索后回车或单击即可回填到当前应用。所有数据仅保存在本机，无账号、无云同步、无遥测。

## 为什么选择 Clipory

剪贴板工具很多，Clipory 面向的是「想要一个原生、干净、自己完全掌控数据」的 Linux 用户：

- **收藏功能，把常用内容固定下来**
  复制内容会不断被滚动淘汰，但有些内容你希望一直随手可取，比如常用命令、邮箱地址、代码片段。
  Clipory 提供独立的「收藏」视图：在历史视图中点击条目右上角的星标即可收藏，
  收藏的内容集中呈现在「收藏」视图中，与历史流互不干扰，收藏状态跨重启保留；
  在收藏视图中再次点击星标即可取消，条目会立即移出，交互即时、结果确定。
  注意：收藏项与历史项共享保留条数上限，超出上限时仍可能被裁剪；「清空历史」也会一并清空收藏。
- **真正的本地优先**：历史、图片 Blob、配置全部落在 `~/.local/share/clipory` 与 `~/.config/clipory` 下，
  无账号、无遥测，只有在你主动点击「检查更新」时才会访问 GitHub；删除目录即彻底清除。
- **原生轻量**：基于 Qt 6 Widgets 与 C++17 实现，不是 Electron 套壳；
  内存占用小、启动快，与系统托盘和 X11 集成自然。
- **多格式一视同仁**：文本、图片、文件路径都能捕获、搜索与回填；图片缩略图化存储，
  避免把大图反复塞进数据库。
- **检索与键盘优先**：SQLite FTS5 前缀与分词检索，输入即搜；
  支持 `↑/↓` 键盘选择和 `Enter` 快速回填，不必离开键盘。
- **可定制**：全局快捷键、历史保留条数（100–10000）、开机自启、网络代理均在设置中调整。
- **可构建、可测试、可审查**：CMake 工程 + Catch2 / QtTest 单元测试 + GitHub Actions 自动构建与 deb 打包，
  代码结构清晰、依赖方向明确，适合自己阅读、修改或二次开发。

## 功能

- **多格式捕获**：文本（`UTF8_STRING` / `text/plain`，支持 INCR 分块）、图片（PNG/JPEG/BMP/TIFF）、文件路径（`text/uri-list`）
- **收藏视图**：面板左上角可切换「历史 / 收藏」，点击历史项右上角星标收藏或取消，收藏状态跨重启保留
- **历史检索**：SQLite FTS5 前缀与分词查询，输入即搜
- **面板交互**：全局快捷键唤起，`↑/↓` 选择，`Enter` 回填，`Delete` 删除，`Esc` 或失焦隐藏，单击即复制
- **去重与容量**：SHA-256 内容去重，默认保留 1000 条，可在 100–10000 之间调整
- **托盘常驻**：暂停记录、清空历史、设置、开机自启、退出
- **单实例**：重复启动时通过 D-Bus 唤醒已运行窗口
- **配置化**：全局快捷键（打开历史 / 打开设置）、保留条数、开机自启、网络代理均可设置
- **深浅主题**：跟随系统明暗调色板自动切换
- **检查更新**：读取 GitHub Releases，下载 deb 前校验 SHA256，经 `pkexec` 安装

## 目录

- [为什么选择 Clipory](#为什么选择-clipory)
- [功能](#功能)
- [系统要求](#系统要求)
- [安装](#安装)
- [从源码构建](#从源码构建)
- [测试](#测试)
- [打包](#打包)
- [使用](#使用)
- [数据与配置](#数据与配置)
- [项目结构](#项目结构)
- [已知限制](#已知限制)
- [贡献](#贡献)
- [持续集成](#持续集成)
- [许可证](#许可证)

## 系统要求

| 项 | 要求 |
| --- | --- |
| 发行版 | Ubuntu 24.04（其他使用 Qt 6.4+ 的 X11 桌面理论上可用） |
| 显示服务 | X11。**不支持 Wayland** |
| Qt | 6.4 及以上 |
| 原生依赖 | libxcb、xcb-xfixes、libxfixes、libx11、libxi |

## 安装

从 [Releases](https://github.com/Louisyoung7/clipman/releases) 下载 deb 包与对应的 `checksums.sha256`，校验后安装：

```bash
sha256sum -c checksums.sha256
sudo apt install ./clipory_<版本>_amd64.deb
```

## 从源码构建

安装依赖：

```bash
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  build-essential cmake pkg-config \
  qt6-base-dev libqt6sql6-sqlite libqt6svg6 \
  libxcb1-dev libxcb-xfixes0-dev libxcb-icccm4-dev libxfixes-dev \
  libx11-dev libxi-dev \
  catch2
```

配置并构建：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

运行：

```bash
./build/clipory
```

不需要测试时，可在配置阶段加 `-DBUILD_TESTING=OFF` 省去 Catch2 依赖。

## 测试

```bash
ctest --test-dir build --output-on-failure
```

`tests/` 使用 Catch2 覆盖 `core/` 与 `platform/` 的纯逻辑，QtTest 覆盖 `ui/` 交互。
仓库同时提供 `.clang-format` 与 `.clang-tidy`，便于统一代码风格与静态检查。

## 打包

```bash
cd build
cpack -G DEB
```

产物为 `clipory_<版本>_amd64.deb`。版本号唯一来源是 [CMakeLists.txt](CMakeLists.txt) 中的 `CLIPORY_VERSION`。

## 使用

| 操作 | 方式 |
| --- | --- |
| 唤起面板 | 默认 `Ctrl+Alt+V`，可在设置中修改 |
| 打开设置 | 默认 `Ctrl+Alt+C`，可在设置中修改；也可通过托盘菜单 → 设置 |
| 搜索 | 唤起后直接输入关键词 |
| 选择 / 回填 | `↑` `↓` 选择，`Enter` 复制，或单击条目 |
| 删除单条 | `Delete` 或右键菜单 |
| 切换视图 | 面板左上角点击「历史」或「收藏」 |
| 收藏 / 取消 | 点击历史项右上角星星：点一下收藏，再点一下取消；收藏视图中取消后该项立即移出 |
| 关闭面板 | `Esc` 或点击面板外 |
| 暂停记录 | 托盘菜单 |
| 设置 | 托盘菜单 → 设置：快捷键、保留条数、自启、代理、检查更新 |

首次启动后程序常驻托盘，开机时不会主动弹出面板，需要时按全局快捷键唤起。deb 包会安装系统级自启项 `/etc/xdg/autostart/clipory-autostart.desktop`，托盘菜单里的「开机自启」开关在系统级条目存在时通过 `Hidden=true` 屏蔽，不再另写用户级条目。

## 数据与配置

| 内容 | 路径 |
| --- | --- |
| 历史数据库 | `~/.local/share/clipory/clipory/history.db` |
| 图片与缩略图 | `~/.local/share/clipory/clipory/blobs/` |
| 配置 | `~/.config/clipory/clipory.conf` |
| 用户级自启项 | `~/.config/autostart/clipory.desktop`（仅系统级条目不存在时创建） |

数据全部保存在本机，删除上述目录即可完全清除。旧版本 Clipman 的历史与配置会在首次启动时自动迁移到上述路径。

## 项目结构

```
src/core/       存储、Blob、捕获处理、更新检查（不依赖 Widgets）
src/platform/   XFixes 监听、全局快捷键、单实例、开机自启
src/ui/         历史面板、星星委托、设置对话框、托盘控制器
tests/          Catch2 + QtTest 单元测试
packaging/      .desktop 与自启模板
resources/      图标
```

依赖方向固定为 `ui/`、`platform/` → `core/`，`core/` 不依赖 `QWidget`，`platform/` 不直接操作数据库。

## 已知限制

- 仅支持 X11；Wayland 下既无法可靠读取其他应用的剪贴板，也无法注册全局快捷键
- 托盘宿主（GNOME 需 AppIndicator 扩展）可能比程序晚就绪：启动后会重试约 10 秒，仍不可用则没有托盘图标，此时只能用全局快捷键或再次启动程序来唤起面板
- INCR 单块传输超时 2 秒，超大内容可能被静默丢弃
- 图片按编码后的字节哈希去重，同一图片的不同编码会存为两条
- 更新检查使用未认证的 GitHub API，每小时 60 次配额用尽时自动改用网页接口兜底

## 贡献

欢迎提交 Issue 和 Pull Request：

1. Fork 本仓库并创建特性分支；
2. 遵循现有的代码风格（可用仓库内的 `.clang-format`）；
3. 为改动补充或更新测试，并确保 `ctest --test-dir build --output-on-failure` 通过；
4. 在 Pull Request 中说明改动动机与验证方式。

## 持续集成

[build.yml](.github/workflows/build.yml) 在 `ubuntu-24.04` 上完成构建、单元测试、deb 打包与 SHA256 校验文件生成。推送 `v*` 标签时，标签名必须与 `CLIPORY_VERSION` 一致，否则构建失败。

## 许可证

本项目采用 [MIT](LICENSE) 许可证。
