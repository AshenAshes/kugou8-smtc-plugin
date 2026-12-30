# 酷狗音乐 8 SMTC 插件

> 写在前面的话：
> 
> 为什么还在用这么老的版本？
> 1. 旧时代的残党无法接受酷狗9.0版本后网易云like的UI风格，我说歌单和歌词就应该显示在同一页有没有懂的？
> 2. 8.0版本的超重低音音效找不到代餐，后面几个版本把这个音效改了，难听得要死

这是一个专用于酷狗音乐 `8.3.97.21592` 的 32 位进程内插件。插件随酷狗自动加载，将当前歌曲、歌手、封面和播放状态发布到 Windows System Media Transport Controls（SMTC），供其他程序读取，并支持通过 SMTC 播放、暂停、切换上一首和下一首。

本项目不修改酷狗可执行文件，也不包含或分发酷狗及 Windows 的原始二进制文件。

## 功能

- 发布实时歌名、歌手、播放和暂停状态。
- 歌手为空或仅含空白时，向 SMTC 显示为“未知歌手”，用于兼容对空歌手处理不完善的读取程序；不修改歌曲文件、酷狗歌单或封面查找使用的原始信息。
- 发布歌曲已播放时间和总时长，供 NekoTrak 的“显示歌曲进度”等功能读取。
  每 500 毫秒读取酷狗时间控件，精度为秒。正常播放时每个新的进度秒值只同步一次。暂停、继续和明显跳转时及时同步。
  切歌或时间不可用时清除旧进度，不自行累计时间。不支持通过 SMTC 拖动进度。
- 发布酷狗本地缓存中的歌曲封面。
- 响应 SMTC 的播放、暂停、上一首和下一首命令。
- 每 5 秒检查一次主进程线程总数。达到 96 时将常规进度同步降至约每 5 秒一次，回落至 85 或以下时恢复正常频率。达到 120 时暂停向系统发布更新，回落至 95 或以下时恢复发布。其他模块引起的线程增长也可能触发保护。
- 由酷狗主 UI 线程执行原生按钮回调，避免从插件工作线程直接操作界面对象。
- 多个酷狗进程通过共享内存协作，仅由播放进程创建 SMTC 会话。
- 过滤切歌期间的空文本、缓冲提示和其他中间状态。
- 缓存 WASAPI 音频会话并限制全进程内存扫描频率。
- 日志达到约 2 MiB 后自动轮转。

## 兼容性

当前版本：**0.4.12**（本地测试版）。

### Legacy 时间与本地预览

插件在两个酷狗进程共享的映射中维护连续的 UTF-16 时间文本，例如 `00:53/04:50`。数据来自酷狗控件，不自行累加。超过一小时使用 `HH:MM:SS`。切换歌曲且时间尚未匹配时清空。NekoTrak 1.6.0 Build 27732770 的 legacy 接口实测能读取进度和总时长，仍可能把播放判为暂停，导致内置音乐栏为空。

在 Windows PowerShell 5.1 运行 `powershell.exe -NoProfile -File .\legacy\Get-KuGouLegacy.ps1` 可查看当前歌曲。脚本只读本地映射，不需要调试端口，不更改或发送状态。暂停、时间缺失、音频状态未知、映射不存在或快照超过 3 秒时无输出。脚本直接运行和 NekoTrak 执行自定义命令是两个独立环节。

映射 `Local\KuGouSmtcPlugin.Metadata.v2` 中的预览数据按小端存储。时间从字节 1034 开始（20 个 WCHAR），序号、毫秒计时和播放标志分别位于 1076、1080、1084（各 4 字节），标题从 1088 开始（512 个 WCHAR）。读取端只接受两次读取序号相同且为偶数的快照。两个目录应使用相同版本的 DLL。

本版修复资源不足时的异常终止和异常路径句柄泄漏，并限制封面处理内存：

- SMTC 控制完成回调中的异常会被捕获，初始化分配失败也不会通过 `noexcept` 终止酷狗进程。
- 读取封面和枚举模块采用自动释放句柄，分配失败也能关闭已打开的句柄。
- JPEG、PNG 和 WebP 源封面编码大小不得超过 32 MiB，任意边不得超过 4096 像素，总像素不得超过 16 Mi；提交的封面最长边限制为 512 像素。WebP 在解码时直接缩小输出。
- 检测到内存或系统资源不足后，停止本首歌曲的封面重试；下一首歌重新尝试。已准备封面的缓存键包含源文件大小及修改时间。

这些修改修复了代码中可复现的问题，尚不能据此认定它们就是某次历史闪退的原因。

仅支持：

- 酷狗音乐：`8.3.97.21592`
- `KuGou.exe` SHA-256：`0BD20B6497B75A5DD2F560D7A4E6D82D4EFE2689E6A763965964A48718B5CBB2`
- Windows 10 或 Windows 11
- 32 位酷狗进程

插件使用了该版本酷狗的固定内部结构和函数地址。其他版本即使能够启动，也可能出现控制失效、界面异常或崩溃，请勿混用。

## 下载

从仓库的 [Releases](https://github.com/AshenAshes/kugou8-smtc-plugin/releases) 页面下载 `version.dll`。

Release 的自定义附件只有插件本体 `version.dll`。GitHub 自动显示的 Source code ZIP/TAR 是对应版本的源码归档，不是安装包。

## 安装

1. 完全退出酷狗，包括系统托盘中的酷狗进程。
2. 将下载的 `version.dll` 分别复制到以下两个目录：

   ```text
   C:\Program Files (x86)\KuGou\KGMusic
   C:\Program Files (x86)\KuGou\KGMusic\8.3.97.21592
   ```

3. 启动酷狗并播放音乐，然后在 Windows 媒体面板中检查歌曲信息。

这里的 `version.dll` 是代理 DLL：Windows 会优先从酷狗目录加载它，插件再通过系统目录的绝对路径加载并转发到 Windows 原版 `version.dll`。不需要复制或修改系统 DLL。

如果上述目录原本存在不是本插件的同名文件，请先备份，不要直接覆盖。

## 卸载

1. 完全退出酷狗及其托盘进程。
2. 从上述两个目录删除插件的 `version.dll`。
3. 如果安装前备份过其他同名文件，将备份恢复到原位置。

## 日志与排查

日志位置：

```text
%APPDATA%\KuGou8\SmtcPlugin.log
```

通常对应：

```text
C:\Users\你的用户名\AppData\Roaming\KuGou8\SmtcPlugin.log
```

上一份轮转日志为同目录下的 `SmtcPlugin.log.old`。

正常运行时通常可以看到：

```text
Process role: SMTC publisher
Process role: metadata provider
SMTC session initialized
SMTC metadata updated: 歌手 - 歌名
SMTC cover updated
SMTC status: Playing
SMTC control queued to KuGou UI thread
SMTC control executed: Play/Pause/Previous/Next
```

暂停后保留最后一首歌曲的标题属于正常行为，播放状态会单独变为 `Paused`。彻底关闭歌曲或酷狗后，会话才会停止或消失。

## 从源码构建

需要：

- Visual Studio 2022 Build Tools
- “使用 C++ 的桌面开发”组件和 Windows 10/11 SDK
- CMake
- PowerShell 7

在仓库根目录执行：

```powershell
./build.ps1
./test.ps1
```

生成的插件位于：

```text
build\Win32\Release\version.dll
```

自动化测试验证 DLL 转发、元数据及时间解析、共享内存、运行策略、封面处理、SMTC 主机和控制策略；还会在独立测试进程中注入内存分配失败及 SMTC 错误，检查异常隔离、句柄释放和封面重试停止。封面测试使用有效图像，覆盖尺寸限制、缩小及源文件替换后的缓存更新。故障测试使用本仓库构建的空 DLL，不加载酷狗资源。与真实酷狗界面的播放控制、切歌、封面、进度及长期稳定性仍需人工验证。

验证歌曲进度时，在 NekoTrak 中开启“显示歌曲进度”，检查正常播放、暂停/继续、
向前/向后拖动、切换长短不同的歌曲以及最小化酷狗后的时间显示。
NekoTrak 的显示刷新间隔由它自身的性能配置决定。

## 项目结构

```text
src/                         插件源码
tests/                       自动化测试和人工诊断工具源码
third_party/libwebp/         固定版本的 libwebp 源码
.github/workflows/build.yml  GitHub Actions 工作流
build.ps1                    Win32 Release 构建脚本
test.ps1                     测试入口
validate-workflow.ps1        Actions Artifact 契约检查
resource.rc                  DLL 版本资源
version.def                  version.dll 导出表
```

## 第三方组件

封面解码使用 Google libwebp，其许可文本位于 [`third_party/libwebp/COPYING`](third_party/libwebp/COPYING)。

本仓库不会上传酷狗程序、酷狗资源文件、Windows 系统 DLL、个人日志或本机构建产物。
