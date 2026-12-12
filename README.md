# 世界时钟 WorldClock

纯本地世界时钟，覆盖 Android / iOS / Windows / Linux / Web 五个平台，联网仅用于 NTP 校时。

包名 / Bundle ID：`com.hanyeguguang.worldclock`

## 下载安装

- `WorldClock-2.0-debug.apk` — Android 安装包，142 KB，debug 签名，minSdk 21，versionCode 2
- `WorldClock-2.0-source.zip` — 全平台源码合集压缩包

```text
https://github.com/HanYeGuGuang/WorldClock/releases/download/v2.0/WorldClock-2.0-debug.apk
https://github.com/HanYeGuGuang/WorldClock/releases/download/v2.0/WorldClock-2.0-source.zip
```

```bash
adb install -r WorldClock-2.0-debug.apk
```

## 平台目录

| 目录 | 说明 |
| --- | --- |
| `app/`、`build.gradle`、`settings.gradle` | Android（Java + NTP 校时），`./gradlew assembleDebug` 或 Build > Build APK |
| `iOS/` | SwiftUI 工程 + XcodeGen 配置 + GitHub Actions 打 ipa 脚本，见 `iOS/README.md` |
| `Windows/` | Win32 C 程序，Windows 7+，clang + lld-link 交叉编译，见 `build.sh` |
| `Linux/` | 终端版 C 程序，静态编译：`./build.sh` |
| `Web/` | 单文件 HTML，各平台浏览器通用 |

## 功能

- 多城市时间一屏对比，含时差、日期差
- NTP 校时（SNTP），可切换 NTP 服务器，支持定时自动同步
- 不申请多余权限，Android 版仅需 `INTERNET`

## 版本历史

- **v2.0**（2026-12-12）：改为全平台源码合集，包名迁移到 `com.hanyeguguang.worldclock`，新增 iOS/Windows/Linux/Web 实现
- **v1.1**（2026-12-11）：新增 NTP 校时，可选择服务器、10 分钟自动同步
- **v1.0**（2026-12-11）：首个版本，13 个城市时区对比