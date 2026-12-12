# 世界时钟 (iOS)

SwiftUI,iOS 15+,iPhone / iPad。NTP 校时(24 个国家/地区服务器,默认自动)、23 个城市(含夏令时)、每 10 分钟自动更新。

## 方式一:在 Mac 上用 Xcode(15 及以上)
1. `brew install xcodegen`,在本目录运行 `xcodegen generate`,得到 `WorldClock.xcodeproj`。
2. 用 Xcode 打开,在 Signing & Capabilities 里选你的 Apple ID(Team),Bundle Identifier 已设为 com.hanyeguguang.worldclock,如被占用请改成唯一值。
3. 连接 iPhone,点 Run 即可安装(免费账号 7 天有效)。

没有 xcodegen:Xcode 里 File > New > Project > iOS App(SwiftUI),把 `WorldClock/` 里的 4 个 .swift 文件和 `Assets.xcassets` 拖进去,删掉模板自带的同名文件即可。

## 方式二:没有 Mac,用 GitHub 云端编译 .ipa
1. 把本目录整个上传为 GitHub 仓库(含隐藏的 `.github` 文件夹)。
2. 仓库 Actions 页 > Build IPA > Run workflow,几分钟后在 Artifacts 下载 `WorldClock-unsigned.ipa`。
3. 该 .ipa **未签名**,不能直接安装。用 AltStore、Sideloadly 或 TrollStore 等工具以你的 Apple ID 重新签名后安装(免费账号 7 天需续签)。
