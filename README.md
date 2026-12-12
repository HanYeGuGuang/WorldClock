# WorldClock 世界时钟

跨平台世界时钟：通过各国 NTP 授时服务器校准时间（断网自动回退系统时间），显示 13 个城市的当前时间与日期，每秒刷新。

- **Android**：纯 Java 实现，不依赖任何第三方库，工程在仓库根目录
- **iOS**：SwiftUI，iOS 15+，工程在 [`iOS/`](https://github.com/HanYeGuGuang/WorldClock/tree/main/iOS)
- **Linux**：C 写的终端界面，静态链接单文件无运行时依赖，工程在 [`Linux/`](https://github.com/HanYeGuGuang/WorldClock/tree/main/Linux)
- **Windows**：纯 Win32 桌面程序，无 CRT、无运行库依赖，Win7 及以上直接双击运行，工程在 [`Windows/`](https://github.com/HanYeGuGuang/WorldClock/tree/main/Windows)

## 功能

- 本机时间大字显示（含时区 ID）
- 13 个城市/地区的时间与日期：北京、东京、首尔、新加坡、迪拜、莫斯科、伦敦、巴黎、纽约、芝加哥、洛杉矶、悉尼、奥克兰
- 每个城市显示 `UTC±HH:MM` 偏移，自动跟随夏令时
- NTP 网络校时：内置 23~24 个授时服务器（Linux / Windows 端 24 个），可手动选择，启动时校时并每 10 分钟自动重校
- 状态栏显示当前使用的服务器、时差与网络延迟；校时失败不影响使用
- 深色界面，三端均为原生实现，无第三方依赖

## 下载安装

### Android

安装包和源码包都在 [Releases](https://github.com/HanYeGuGuang/WorldClock/releases/latest) 页面，仓库里不存二进制文件。

最新版本 **v2.0**：

- `WorldClock-2.0-debug.apk` — 安装包（debug 签名，可直接安装，141 KB）
- `WorldClock-2.0-source.zip` — Android 工程源码压缩包（含 gradlew，176 KB）

下载直链：

```text
https://github.com/HanYeGuGuang/WorldClock/releases/download/v2.0/WorldClock-2.0-debug.apk
https://github.com/HanYeGuGuang/WorldClock/releases/download/v2.0/WorldClock-2.0-source.zip
```

安装：把 APK 传到手机后点击安装（需允许「安装未知来源应用」），或用 adb：

```bash
adb install -r WorldClock-2.0-debug.apk
```

> **注意**：v2.0 的包名已从 `com.example.worldclock` 改为 `com.hanyeguguang.worldclock`，两个版本会被系统视为两个不同应用。装过 v1.x 的机器请先卸载旧版，否则桌面会出现两个「世界时钟」。

### iOS

Release 里已经放了一份云端编译好的 **未签名** ipa：

```text
https://github.com/HanYeGuGuang/WorldClock/releases/download/v2.0/WorldClock-2.0-unsigned.ipa
```

- `WorldClock-2.0-unsigned.ipa` —— arm64、iOS 15+、bundleId `com.hanyeguguang.worldclock`、版本 2.0 (2)，2.8 MB
- 未签名意味着**不能直接双击安装**：需要用一个普通 Apple ID 自己签一次（**不需要付费开发者账号**，免费 Apple ID 即可，签出来的应用 7 天有效，到期重签）

#### 方式一：Sideloadly（Windows / Mac 电脑 + 数据线，最通用）

1. 电脑装 [Sideloadly](https://sideloadly.io/)，iPhone 用数据线连电脑，手机上点「信任此电脑」。
2. 把 `WorldClock-2.0-unsigned.ipa` 拖进 Sideloadly，`Apple ID` 一栏填自己的 Apple ID（会走一次双重认证；密码只在你本机用于申请描述文件，不会保存到别处）。
3. 点 **Start**，等提示 Done。
4. 手机上打开「设置 → 通用 → VPN与设备管理」，点你的 Apple ID → **信任**。
5. 回桌面即可打开「世界时钟」。7 天后打不开时，重复第 2 步重新签一次即可。

#### 方式二：AltStore（电脑装 AltServer，可自动续签）

电脑装 AltServer、手机装 AltStore，在 AltStore 里用 Apple ID 登录后添加这个 ipa。同一 Wi-Fi 下 AltStore 会定期帮你自动续签，不用每 7 天手动操作。

#### 方式三：TrollStore（完全免签，有系统版本门槛）

仅支持 iOS 14.0–16.6.1（及部分 17.0）等特定版本：装好 TrollStore 后把 ipa 导入安装，永久有效、不联网验证。系统版本不在范围内则用不了这条。

#### 免费 Apple ID 签名的几点限制

- 同时最多 3 个自签应用，每个 7 天有效；卸载重签会清掉应用数据（本应用无业务数据，影响可忽略）
- 签名时手机/电脑需能连上 Apple 服务器（Sideloadly 会替你申请 7 天有效的描述文件）
- 证书被系统吊销时（极少见）重新签一次即可恢复

想自己出包，有两条路：

1. **Mac + Xcode**：在 `iOS/` 目录执行 `brew install xcodegen && xcodegen generate`，用 Xcode 打开 `WorldClock.xcodeproj`，在 Signing & Capabilities 里选自己的 Apple ID（Team），连上 iPhone 点 Run 即可。
2. **没有 Mac**：仓库自带 GitHub Actions 工作流 [`build-ipa.yml`](https://github.com/HanYeGuGuang/WorldClock/blob/main/.github/workflows/build-ipa.yml)（`runs-on: macos-15`），在 Actions 页手动 Run workflow，跑完从本次运行的 Artifacts 下载 `WorldClock-ipa`。

### Linux

Release 里直接提供静态链接的 x86-64 可执行文件：

```text
https://github.com/HanYeGuGuang/WorldClock/releases/download/v2.0/WorldClock-2.0-linux-x86_64
```

```bash
chmod +x WorldClock-2.0-linux-x86_64
./WorldClock-2.0-linux-x86_64            # 交互界面：r 同步、s/S 切换时间源、a 自动、↑↓ 滚动、q 退出
./WorldClock-2.0-linux-x86_64 --once     # 校时后输出一次即退出
./WorldClock-2.0-linux-x86_64 --no-sync  # 不联网，只用本机时间
./WorldClock-2.0-linux-x86_64 --list     # 列出全部 NTP 服务器编号
./WorldClock-2.0-linux-x86_64 --help     # 完整用法
```

单文件、无运行时依赖，任意 x86-64 Linux 发行版直接跑；Arm 机器请在本地 `Linux/` 里重新 `./build.sh` 编译。

### Windows

Release 里提供 64 位与 32 位两个单文件 exe（无 CRT、无运行库，Win7 及以上直接双击运行）：

```text
https://github.com/HanYeGuGuang/WorldClock/releases/download/v2.0/WorldClock-2.0-windows-x64.exe
https://github.com/HanYeGuGuang/WorldClock/releases/download/v2.0/WorldClock-2.0-windows-x86.exe
```

- `WorldClock-2.0-windows-x64.exe` —— 64 位系统用（约 138 KB）
- `WorldClock-2.0-windows-x86.exe` —— 32 位系统 / 老机器用（约 137 KB）

双击打开即用；右键属性里能看到文件版本 2.0.0.0。程序不写注册表安装项、不落盘缓存，只读取系统时区数据。

## 权限说明

- `android.permission.INTERNET` / iOS 本地网络 UDP / Linux 与 Windows 的 UDP 123 —— 仅用于向 NTP 服务器请求时间；无网络时自动使用系统时间，应用照常运行
- 无其它权限，不采集、不上传任何数据

## 编译

### Android

环境要求：JDK 17+、Android SDK（platform 34、build-tools 34.0.0）。

```bash
# 在项目根目录（含 build.gradle 的目录）创建 local.properties
echo "sdk.dir=/path/to/Android/Sdk" > local.properties
./gradlew assembleDebug
# 产物：app/build/outputs/apk/debug/app-debug.apk
```

也可以直接用 Android Studio 打开本仓库（File → Open），等待 Gradle Sync 完成后点击运行。

### iOS

环境要求：macOS 14 + Xcode 15+、XcodeGen。

```bash
cd iOS
brew install xcodegen
xcodegen generate
open WorldClock.xcodeproj   # 或改用下方命令行打包
```

命令行出未签名 ipa：

```bash
xcodebuild -project WorldClock.xcodeproj -scheme WorldClock \
  -configuration Release -sdk iphoneos -destination 'generic/platform=iOS' \
  -derivedDataPath build \
  CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY="" build
mkdir -p Payload && cp -R build/Build/Products/Release-iphoneos/WorldClock.app Payload/
zip -qr WorldClock-unsigned.ipa Payload
```

### Linux

环境要求：gcc + glibc 静态库（`libc.a`，Debian/Ubuntu 上是 `apt install build-essential libc6-dev`）。

```bash
cd Linux
./build.sh     # gcc -O2 -static -pthread -o worldclock worldclock.c，产物 1.2 MB，已 strip
```

### Windows

不用 MSVC，用 clang + lld-link 直接出 PE，不链接 CRT。环境要求（Linux 或 macOS 上交叉编译即可）：

```bash
sudo apt install clang lld llvm python3    # 需要 clang、lld-link、llvm-dlltool、llvm-rc
cd Windows
./build.sh x64     # 64 位 → build/x64/WorldClock.exe
./build.sh x86     # 32 位 → build/x86/WorldClock.exe（默认也是 x86）
```

`gen_defs.py` 按需生成 kernel32/user32/gdi32/advapi32/ws2_32/comctl32 六个导入库（`.def` → `.lib`），`app.rc` 里嵌入图标与 VERSIONINFO（文件版本 2.0.0.0），`app.manifest` 声明 Win7~Win11 兼容与 Common Controls 6。`test_core.c` 是核心算法自测，可本地 `gcc -o test_core test_core.c && ./test_core` 验证 NTP 偏差与延迟计算。

## 工程结构

```text
build.gradle                 根构建脚本（AGP 8.5.2）
settings.gradle              仓库与模块声明
gradle.properties            JVM 参数、AndroidX 开关
gradlew / gradlew.bat        Gradle Wrapper 启动脚本
gradle/wrapper/              wrapper jar 与配置
app/build.gradle             应用模块：applicationId / SDK 版本 / Java 17
app/src/main/AndroidManifest.xml
app/src/main/java/com/hanyeguguang/worldclock/MainActivity.java   界面、城市列表、自动校时调度
app/src/main/java/com/hanyeguguang/worldclock/NtpClient.java      SNTP 客户端（UDP 123）
app/src/main/res/mipmap-*/   启动图标（48~192 px）

iOS/project.yml              XcodeGen 工程描述（bundleId、版本、iOS 15+）
iOS/WorldClock/WorldClockApp.swift   应用入口（SwiftUI App）
iOS/WorldClock/ContentView.swift     界面、23 城市列表、自动校时调度
iOS/WorldClock/TimeService.swift     时区与城市时间格式化
iOS/WorldClock/NtpClient.swift       SNTP 客户端（UDP 123）
iOS/WorldClock/Assets.xcassets       AppIcon 1024px 图标与资源目录
iOS/.github/workflows/build-ipa.yml  iOS 目录自带的打包工作流
.github/workflows/build-ipa.yml      仓库级工作流：在 iOS/ 里编译出未签名 ipa

Linux/worldclock.c           主程序：终端界面、NTP 同步线程、时区渲染、按键处理
Linux/core.h                 平台无关核心：二进制长除法、NTP 报文解析、时间戳换算
Linux/build.sh               静态编译脚本（gcc -O2 -static -pthread + strip）

Windows/main.c               Win32 主程序：窗口、自绘城市列表、NTP 线程、时区渲染
Windows/win.h                手写 Win32 API 声明（不用 windows.h，免 SDK 依赖）
Windows/core.h               与 Linux 共用的平台无关核心
Windows/app.rc / app.ico     图标资源与 VERSIONINFO（文件版本 2.0.0.0）
Windows/app.manifest         Win7~Win11 兼容声明 + Common Controls 6
Windows/gen_defs.py          从 win.h 用法生成 6 个系统 DLL 的 .def 导入库描述
Windows/build.sh             clang + lld-link 交叉构建（x64 / x86）
Windows/test_core.c          核心算法自测（NTP 偏差与延迟）
```

## 技术要点

- `NtpClient`（两端实现一致）：发送 48 字节 SNTP 请求，读取服务器接收/发送时间戳（含 2036 年纪元回绕处理），用 `((t1-t0)+(t2-t3))/2` 算时差、`(t3-t0)-(t2-t1)` 算往返延迟；校验响应 mode 与 stratum，异常一律返回 null
- 时间显示：Android 用 `Handler` 对齐整秒刷新，iOS 用 `TimelineView` / 定时器刷新；另有一条 10 分钟周期的自动校时任务，退到后台停止、回前台恢复
- 校时服务器选择保存在本地（Android `SharedPreferences` / iOS `UserDefaults`），默认「自动」（按列表顺序逐个尝试直到成功）
- 界面全代码构建，无 XML 布局、无 Storyboard
- Linux 端用 `core.h` 里的纯整数实现替代 `__aulldiv` 等编译器运行库，配合 `-static` 做到真正无依赖；时区靠 `setenv("TZ") + tzset()` 走系统 zoneinfo，自动跟随夏令时；用 `pthread` 后台校时，`poll` + 原始模式终端做按键与整秒刷新
- Windows 端更极端：`-ffreestanding -fno-builtin`、自备 `memset/memcpy`、`/nodefaultlib`，只导入 kernel32/user32/gdi32/advapi32/ws2_32/comctl32，进程内无任何 CRT；时区数据读注册表 `HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Time Zones`，同样自动跟随夏令时
- Android：`minSdk 21`、`targetSdk 34`、`compileSdk 34`、`versionCode 3`、`versionName 2.0`
- iOS：`iOS 15.0+`、`MARKETING_VERSION 2.0`、`CURRENT_PROJECT_VERSION 2`、bundleId `com.hanyeguguang.worldclock`、arm64 单架构、未签名 ipa 2.8 MB
- Linux：C89/C99 兼容写法、`-O2 -static -pthread`、x86-64 单文件 1.2 MB、23 城市 + UTC 行
- Windows：PE32 / PE32+ GUI 子系统、要求 6.01（Win7+）、x64 138 KB / x86 137 KB、文件版本 2.0.0.0

## 版本历史

- **v2.0**（2026-12-12）：包名迁移为 `com.hanyeguguang.worldclock`（Android 需卸载旧版）；新增 iOS SwiftUI 端（含 XcodeGen 工程、云端打包工作流与未签名 ipa）；新增 Linux 终端版（C，静态单文件）；新增 Windows 纯 Win32 桌面版（x64 + x86，无 CRT）；城市时间、NTP 校时与自动同步逻辑重写，刷新与失败回退更稳定
- **v1.1**（2026-12-11）：新增 NTP 网络校时、服务器选择与 10 分钟自动同步；新增 INTERNET 权限
- **v1.0**（2026-12-11）：首个版本，纯本地时区换算

## 许可

个人练习项目，可自由使用与修改。