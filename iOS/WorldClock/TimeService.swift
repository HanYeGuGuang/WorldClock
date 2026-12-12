import Foundation
import SwiftUI

struct NtpServer: Identifiable {
    let name: String
    let host: String
    var id: String { host }
}

let ntpServers: [NtpServer] = [
    NtpServer(name: "中国 · 阿里云", host: "ntp.aliyun.com"),
    NtpServer(name: "中国 · 国家授时中心", host: "ntp.ntsc.ac.cn"),
    NtpServer(name: "中国 · NTP 池", host: "cn.pool.ntp.org"),
    NtpServer(name: "中国香港 · NTP 池", host: "hk.pool.ntp.org"),
    NtpServer(name: "中国台湾 · NTP 池", host: "tw.pool.ntp.org"),
    NtpServer(name: "日本 · NICT", host: "ntp.nict.jp"),
    NtpServer(name: "韩国 · NTP 池", host: "kr.pool.ntp.org"),
    NtpServer(name: "新加坡 · NTP 池", host: "sg.pool.ntp.org"),
    NtpServer(name: "印度 · NTP 池", host: "in.pool.ntp.org"),
    NtpServer(name: "俄罗斯 · NTP 池", host: "ru.pool.ntp.org"),
    NtpServer(name: "德国 · PTB", host: "ptbtime1.ptb.de"),
    NtpServer(name: "英国 · NTP 池", host: "uk.pool.ntp.org"),
    NtpServer(name: "法国 · NTP 池", host: "fr.pool.ntp.org"),
    NtpServer(name: "美国 · NIST", host: "time.nist.gov"),
    NtpServer(name: "美国 · Google", host: "time.google.com"),
    NtpServer(name: "美国 · Apple", host: "time.apple.com"),
    NtpServer(name: "美国 · Cloudflare", host: "time.cloudflare.com"),
    NtpServer(name: "美国 · 微软 Windows", host: "time.windows.com"),
    NtpServer(name: "加拿大 · NTP 池", host: "ca.pool.ntp.org"),
    NtpServer(name: "澳大利亚 · NTP 池", host: "au.pool.ntp.org"),
    NtpServer(name: "新西兰 · NTP 池", host: "nz.pool.ntp.org"),
    NtpServer(name: "巴西 · NTP 池", host: "br.pool.ntp.org"),
    NtpServer(name: "南非 · NTP 池", host: "za.pool.ntp.org"),
    NtpServer(name: "全球 · NTP 池", host: "pool.ntp.org"),
]
/// “自动”模式依次尝试的服务器下标
let ntpAutoOrder = [0, 1, 17, 16, 14, 23]

/// 管理 NTP 校时:偏差、状态文字、自动与手动同步。
@MainActor
final class TimeService: ObservableObject {
    @Published private(set) var offset: TimeInterval = 0
    @Published private(set) var status = "等待同步…"
    @Published private(set) var statusKind: StatusKind = .info
    @Published private(set) var isSyncing = false

    enum StatusKind { case info, ok, error }
    private var hasSynced = false

    /// 校准后的当前时间
    var now: Date { Date().addingTimeInterval(offset) }

    /// selection: 0 = 自动,i>0 = servers[i-1]
    func sync(selection: Int) {
        guard !isSyncing else { return }
        isSyncing = true
        status = "正在同步…"
        statusKind = .info

        let hosts: [(String, Double)]
        if selection == 0 {
            hosts = ntpAutoOrder.map { (ntpServers[$0].name + "|" + ntpServers[$0].host, 2.5) }
        } else {
            let s = ntpServers[selection - 1]
            hosts = [(s.name + "|" + s.host, 5)]
        }

        Task.detached(priority: .utility) { [weak self] in
            var found: (name: String, result: NtpResult)?
            for (label, timeout) in hosts {
                let parts = label.split(separator: "|", maxSplits: 1).map(String.init)
                if let r = NtpClient.query(host: parts[1], timeout: timeout) {
                    found = (parts[0], r)
                    break
                }
            }
            await self?.finish(found)
        }
    }

    private func finish(_ found: (name: String, result: NtpResult)?) {
        isSyncing = false
        if let f = found {
            offset = f.result.offset
            hasSynced = true
            let f2 = DateFormatter()
            f2.dateFormat = "HH:mm:ss"
            let ms = Int((f.result.offset * 1000).rounded())
            let dl = Int((f.result.delay * 1000).rounded())
            status = "已同步:\(f.name)\n设备时钟偏差 \(ms >= 0 ? "+" : "")\(ms) ms · 延迟 \(dl) ms · 更新于 \(f2.string(from: Date()))"
            statusKind = .ok
        } else if hasSynced {
            status = "同步失败(网络或服务器不可用),沿用上次校准结果"
            statusKind = .error
        } else {
            status = "同步失败(未联网或 UDP 123 端口被拦截),当前使用设备系统时间"
            statusKind = .error
        }
    }
}
