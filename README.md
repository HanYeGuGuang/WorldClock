# WorldClock 世界时钟

纯本地运行的 Android 世界时钟：不联网、不申请任何权限，用系统时间 + 内置 IANA 时区库计算各地时间，每秒刷新。

## 功能

- 本机时间大字显示（含时区 ID）
- 13 个城市/地区的时间与日期：北京、东京、首尔、新加坡、迪拜、莫斯科、伦敦、巴黎、纽约、芝加哥、洛杉矶、悉尼、奥克兰
- 每个城市显示 `UTC±HH:MM` 偏移，自动跟随夏令时
- 深色界面，纯 Java 实现，不依赖任何第三方库

## 下载安装

两个文件都放在 [Releases · v1.0](https://github.com/HanYeGuGuang/WorldClock/releases/latest) 页面，仓库里不再存二进制：

- `WorldClock-1.0-debug.apk` — 安装包（debug 签名，可直接安装，136 KB）
- `WorldClock-1.0-source.zip` — 完整工程源码压缩包（与仓库内容一致，126 KB）

下载直链：

```text
https://github.com/HanYeGuGuang/WorldClock/releases/download/v1.0/WorldClock-1.0-debug.apk
https://github.com/HanYeGuGuang/WorldClock/releases/download/v1.0/WorldClock-1.0-source.zip
```

安装：把 APK 传到手机后点击安装（需允许「安装未知来源应用」），或用 adb：

```bash
adb install -r WorldClock-1.0-debug.apk
```

## 编译

环境要求：JDK 17+、Android SDK（platform 34、build-tools 34.0.0）。

```bash
# 在项目根目录（含 build.gradle 的目录）创建 local.properties
echo "sdk.dir=/path/to/Android/Sdk" > local.properties

./gradlew assembleDebug
# 产物：app/build/outputs/apk/debug/app-debug.apk
```

也可以直接用 Android Studio 打开本仓库（File → Open），等待 Gradle Sync 完成后点击运行。

## 工程结构

```
build.gradle                 根构建脚本（AGP 8.5.2）
settings.gradle              仓库与模块声明
gradle.properties            JVM 参数、AndroidX 开关
app/build.gradle             应用模块：applicationId / SDK 版本 / Java 17
app/src/main/AndroidManifest.xml
app/src/main/java/com/example/worldclock/MainActivity.java   全部界面与逻辑
app/src/main/res/mipmap-*/   启动图标（48~192 px）
```

## 技术要点

- `TimeZone` + `SimpleDateFormat` 按城市时区格式化时间，`Handler` 对齐到整秒刷新
- 界面用 `LinearLayout` / `TextView` 代码构建，无 XML 布局，方便单文件阅读
- `minSdk 21`、`targetSdk 34`，`compileSdk 34`

## 许可

个人练习项目，可自由使用与修改。
