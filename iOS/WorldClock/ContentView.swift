import SwiftUI

struct CityZone: Identifiable {
    let name: String
    let zoneID: String
    var id: String { zoneID }
}

private let cities: [CityZone] = [
    CityZone(name: "北京", zoneID: "Asia/Shanghai"),
    CityZone(name: "东京", zoneID: "Asia/Tokyo"),
    CityZone(name: "首尔", zoneID: "Asia/Seoul"),
    CityZone(name: "新加坡", zoneID: "Asia/Singapore"),
    CityZone(name: "曼谷", zoneID: "Asia/Bangkok"),
    CityZone(name: "新德里", zoneID: "Asia/Kolkata"),
    CityZone(name: "迪拜", zoneID: "Asia/Dubai"),
    CityZone(name: "莫斯科", zoneID: "Europe/Moscow"),
    CityZone(name: "伊斯坦布尔", zoneID: "Europe/Istanbul"),
    CityZone(name: "开罗", zoneID: "Africa/Cairo"),
    CityZone(name: "约翰内斯堡", zoneID: "Africa/Johannesburg"),
    CityZone(name: "伦敦", zoneID: "Europe/London"),
    CityZone(name: "巴黎", zoneID: "Europe/Paris"),
    CityZone(name: "柏林", zoneID: "Europe/Berlin"),
    CityZone(name: "纽约", zoneID: "America/New_York"),
    CityZone(name: "芝加哥", zoneID: "America/Chicago"),
    CityZone(name: "丹佛", zoneID: "America/Denver"),
    CityZone(name: "洛杉矶", zoneID: "America/Los_Angeles"),
    CityZone(name: "檀香山", zoneID: "Pacific/Honolulu"),
    CityZone(name: "圣保罗", zoneID: "America/Sao_Paulo"),
    CityZone(name: "悉尼", zoneID: "Australia/Sydney"),
    CityZone(name: "奥克兰", zoneID: "Pacific/Auckland"),
    CityZone(name: "协调世界时 UTC", zoneID: "UTC"),
]

/// 格式化器缓存:每秒要格式化几十次,避免反复创建 DateFormatter
private var formatterCache: [String: DateFormatter] = [:]
private func formatter(_ pattern: String, zone: TimeZone?) -> DateFormatter {
    let key = pattern + "|" + (zone?.identifier ?? "local")
    if let f = formatterCache[key] { return f }
    let f = DateFormatter()
    f.locale = Locale(identifier: "zh_CN")
    f.dateFormat = pattern
    if let zone { f.timeZone = zone }
    formatterCache[key] = f
    return f
}

private func offsetLabel(_ zone: TimeZone, at date: Date) -> String {
    let secs = zone.secondsFromGMT(for: date)
    let sign = secs < 0 ? "-" : "+"
    let a = abs(secs)
    return String(format: "UTC%@%02d:%02d", sign, a / 3600, (a % 3600) / 60)
}

struct ContentView: View {
    @StateObject private var service = TimeService()
    @AppStorage("server") private var selection = 0
    @Environment(\.scenePhase) private var scenePhase

    private let autoSync = Timer.publish(every: 600, on: .main, in: .common).autoconnect()

    var body: some View {
        NavigationView {
            TimelineView(.periodic(from: Date(), by: 1)) { _ in
                let now = service.now
                List {
                    Section {
                        VStack(alignment: .leading, spacing: 4) {
                            Text("本机当前时间").font(.footnote).foregroundColor(.secondary)
                            Text(formatter("HH:mm:ss", zone: nil).string(from: now))
                                .font(.system(size: 48, weight: .bold, design: .monospaced))
                                .minimumScaleFactor(0.6).lineLimit(1)
                            Text(formatter("yyyy年M月d日 EEEE", zone: nil).string(from: now) + "  " + TimeZone.current.identifier)
                                .font(.subheadline).foregroundColor(.secondary)
                        }
                        .padding(.vertical, 4)
                    }

                    Section(header: Text("时钟服务器 (NTP)")) {
                        Picker("时间源", selection: $selection) {
                            Text("自动(依次尝试)").tag(0)
                            ForEach(Array(ntpServers.enumerated()), id: \.offset) { i, s in
                                Text("\(s.name)  \(s.host)").tag(i + 1)
                            }
                        }
                        Text(service.status)
                            .font(.footnote)
                            .foregroundColor(service.statusKind == .ok ? .green : (service.statusKind == .error ? .red : .secondary))
                        Button(service.isSyncing ? "正在同步…" : "立即同步") {
                            service.sync(selection: selection)
                        }
                        .disabled(service.isSyncing)
                    }

                    Section(header: Text("世界各地")) {
                        ForEach(cities) { city in
                            let zone = TimeZone(identifier: city.zoneID) ?? TimeZone(secondsFromGMT: 0)!
                            HStack {
                                VStack(alignment: .leading, spacing: 2) {
                                    Text(city.name).font(.headline)
                                    Text(formatter("M月d日 EEE", zone: zone).string(from: now) + "  " + offsetLabel(zone, at: now))
                                        .font(.caption).foregroundColor(.secondary)
                                }
                                Spacer()
                                Text(formatter("HH:mm:ss", zone: zone).string(from: now))
                                    .font(.system(size: 26, weight: .bold, design: .monospaced))
                            }
                            .padding(.vertical, 2)
                        }
                    }
                }
            }
            .navigationTitle("世界时钟")
            .navigationBarTitleDisplayMode(.inline)
        }
        .navigationViewStyle(.stack)
        .onAppear { service.sync(selection: selection) }
        .onChange(of: selection) { _ in service.sync(selection: selection) }
        .onChange(of: scenePhase) { phase in
            if phase == .active { service.sync(selection: selection) }
        }
        .onReceive(autoSync) { _ in service.sync(selection: selection) }
    }
}
