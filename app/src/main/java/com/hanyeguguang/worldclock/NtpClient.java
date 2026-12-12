package com.hanyeguguang.worldclock;

import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;

/**
 * 最小化的 SNTP 客户端(UDP 123 端口),无任何第三方依赖。
 * 返回"服务器时间 - 手机系统时间"的偏差,用于校正显示的时间。
 */
public final class NtpClient {

    /** 1900-01-01 到 1970-01-01 的秒数 */
    private static final long NTP_EPOCH_OFFSET = 2208988800L;

    public static final class Result {
        public long offsetMs;   // 服务器时间 - 本机时间
        public long delayMs;    // 网络往返延迟
        public String server;   // 显示名称(由调用方填写)
    }

    private NtpClient() {}

    /** 查询失败(超时、被拦截、无网络、响应异常)时返回 null。 */
    public static Result query(String host, int timeoutMs) {
        DatagramSocket socket = null;
        try {
            socket = new DatagramSocket();
            socket.setSoTimeout(timeoutMs);
            InetAddress addr = InetAddress.getByName(host);

            byte[] buf = new byte[48];
            buf[0] = 0x1B; // LI=0, VN=3, Mode=3(client)

            DatagramPacket req = new DatagramPacket(buf, buf.length, addr, 123);
            long t0 = System.currentTimeMillis();
            socket.send(req);

            DatagramPacket resp = new DatagramPacket(new byte[48], 48);
            socket.receive(resp);
            long t3 = System.currentTimeMillis();

            byte[] b = resp.getData();
            if (resp.getLength() < 48) return null;
            int mode = b[0] & 0x07;
            int stratum = b[1] & 0xFF;
            if (mode != 4 && mode != 5) return null;  // 必须是服务器应答
            if (stratum == 0) return null;            // Kiss-o'-Death,拒绝服务

            long t1 = readTimestamp(b, 32); // 服务器接收时间
            long t2 = readTimestamp(b, 40); // 服务器发送时间
            if (t2 == 0) return null;

            Result r = new Result();
            r.offsetMs = ((t1 - t0) + (t2 - t3)) / 2;
            r.delayMs = Math.max(0, (t3 - t0) - (t2 - t1));
            return r;
        } catch (Exception e) {
            return null;
        } finally {
            if (socket != null) socket.close();
        }
    }

    private static long readTimestamp(byte[] b, int off) {
        long sec = read32(b, off);
        long frac = read32(b, off + 4);
        if (sec == 0 && frac == 0) return 0;
        // 最高位为 0 表示已进入 2036 年之后的新纪元
        if ((sec & 0x80000000L) == 0) sec += 1L << 32;
        return (sec - NTP_EPOCH_OFFSET) * 1000L + (frac * 1000L >> 32);
    }

    private static long read32(byte[] b, int off) {
        return ((b[off] & 0xFFL) << 24) | ((b[off + 1] & 0xFFL) << 16)
                | ((b[off + 2] & 0xFFL) << 8) | (b[off + 3] & 0xFFL);
    }
}
