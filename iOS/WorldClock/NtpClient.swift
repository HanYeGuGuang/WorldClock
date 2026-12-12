import Foundation

/// 最小化的 SNTP 客户端(UDP 123),使用 BSD socket,无第三方依赖。
struct NtpResult {
    let offset: TimeInterval   // 服务器时间 - 本机时间(秒)
    let delay: TimeInterval    // 网络往返延迟(秒)
}

enum NtpClient {
    /// 阻塞调用,请在后台线程使用。失败(超时/被拦截/应答异常)返回 nil。
    static func query(host: String, timeout: TimeInterval = 3) -> NtpResult? {
        var hints = addrinfo()
        hints.ai_family = AF_INET
        hints.ai_socktype = Int32(SOCK_DGRAM)
        var res: UnsafeMutablePointer<addrinfo>?
        guard getaddrinfo(host, "123", &hints, &res) == 0, let ai = res else { return nil }
        defer { freeaddrinfo(res) }

        let fd = socket(ai.pointee.ai_family, ai.pointee.ai_socktype, ai.pointee.ai_protocol)
        guard fd >= 0 else { return nil }
        defer { close(fd) }

        var tv = timeval(tv_sec: Int(timeout), tv_usec: __darwin_suseconds_t((timeout - timeout.rounded(.down)) * 1_000_000))
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))

        var request = [UInt8](repeating: 0, count: 48)
        request[0] = 0x1B                                   // LI=0, VN=3, Mode=3(client)

        let t0 = Date().timeIntervalSince1970
        let sent = request.withUnsafeBytes { buf in
            sendto(fd, buf.baseAddress, 48, 0, ai.pointee.ai_addr, ai.pointee.ai_addrlen)
        }
        guard sent == 48 else { return nil }

        var response = [UInt8](repeating: 0, count: 128)
        let n = recv(fd, &response, response.count, 0)
        let t3 = Date().timeIntervalSince1970
        guard n >= 48 else { return nil }

        let mode = response[0] & 0x07
        guard mode == 4 || mode == 5 else { return nil }    // 必须是服务器应答
        guard (response[0] >> 6) != 3 else { return nil }   // 服务器未同步
        guard response[1] != 0 else { return nil }          // Kiss-o'-Death

        guard let t1 = timestamp(response, at: 32), let t2 = timestamp(response, at: 40) else { return nil }
        let offset = ((t1 - t0) + (t2 - t3)) / 2
        let delay = max(0, (t3 - t0) - (t2 - t1))
        return NtpResult(offset: offset, delay: delay)
    }

    /// NTP 时间戳 -> Unix 秒。全 0 视为无效。
    private static func timestamp(_ b: [UInt8], at i: Int) -> TimeInterval? {
        func be32(_ o: Int) -> UInt64 {
            (UInt64(b[o]) << 24) | (UInt64(b[o + 1]) << 16) | (UInt64(b[o + 2]) << 8) | UInt64(b[o + 3])
        }
        var sec = be32(i)
        let frac = be32(i + 4)
        if sec == 0 && frac == 0 { return nil }
        if sec & 0x8000_0000 == 0 { sec += 1 << 32 }        // 2036 年之后的新纪元
        return TimeInterval(sec) - 2_208_988_800 + TimeInterval(frac) / 4_294_967_296
    }
}
