/* 世界时钟 for Linux —— 终端界面,NTP 校时,IANA 时区(含夏令时)。
   静态编译后无任何运行时依赖。构建: ./build.sh  */
#define _GNU_SOURCE
#include <errno.h>
#include <netdb.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include "core.h"

typedef struct { const char *name, *host; } Server;
static const Server SERVERS[] = {
    {"中国 · 阿里云", "ntp.aliyun.com"},        {"中国 · 国家授时中心", "ntp.ntsc.ac.cn"},
    {"中国 · NTP 池", "cn.pool.ntp.org"},        {"中国香港 · NTP 池", "hk.pool.ntp.org"},
    {"中国台湾 · NTP 池", "tw.pool.ntp.org"},    {"日本 · NICT", "ntp.nict.jp"},
    {"韩国 · NTP 池", "kr.pool.ntp.org"},        {"新加坡 · NTP 池", "sg.pool.ntp.org"},
    {"印度 · NTP 池", "in.pool.ntp.org"},        {"俄罗斯 · NTP 池", "ru.pool.ntp.org"},
    {"德国 · PTB", "ptbtime1.ptb.de"},           {"英国 · NTP 池", "uk.pool.ntp.org"},
    {"法国 · NTP 池", "fr.pool.ntp.org"},        {"美国 · NIST", "time.nist.gov"},
    {"美国 · Google", "time.google.com"},        {"美国 · Apple", "time.apple.com"},
    {"美国 · Cloudflare", "time.cloudflare.com"}, {"美国 · 微软 Windows", "time.windows.com"},
    {"加拿大 · NTP 池", "ca.pool.ntp.org"},      {"澳大利亚 · NTP 池", "au.pool.ntp.org"},
    {"新西兰 · NTP 池", "nz.pool.ntp.org"},      {"巴西 · NTP 池", "br.pool.ntp.org"},
    {"南非 · NTP 池", "za.pool.ntp.org"},        {"全球 · NTP 池", "pool.ntp.org"},
};
#define NSERVERS ((int)(sizeof(SERVERS) / sizeof(SERVERS[0])))
static const int AUTO_ORDER[] = {0, 1, 17, 16, 14, 23};
#define NAUTO ((int)(sizeof(AUTO_ORDER) / sizeof(AUTO_ORDER[0])))

typedef struct { const char *name, *tz; } City;
static const City CITIES[] = {
    {"北京", "Asia/Shanghai"},      {"东京", "Asia/Tokyo"},        {"首尔", "Asia/Seoul"},
    {"新加坡", "Asia/Singapore"},   {"曼谷", "Asia/Bangkok"},      {"新德里", "Asia/Kolkata"},
    {"迪拜", "Asia/Dubai"},         {"莫斯科", "Europe/Moscow"},   {"伊斯坦布尔", "Europe/Istanbul"},
    {"开罗", "Africa/Cairo"},       {"约翰内斯堡", "Africa/Johannesburg"}, {"伦敦", "Europe/London"},
    {"巴黎", "Europe/Paris"},       {"柏林", "Europe/Berlin"},     {"纽约", "America/New_York"},
    {"芝加哥", "America/Chicago"},  {"丹佛", "America/Denver"},    {"洛杉矶", "America/Los_Angeles"},
    {"檀香山", "Pacific/Honolulu"}, {"圣保罗", "America/Sao_Paulo"}, {"悉尼", "Australia/Sydney"},
    {"奥克兰", "Pacific/Auckland"}, {"协调世界时 UTC", "UTC"},
};
#define NCITIES ((int)(sizeof(CITIES) / sizeof(CITIES[0])))
static const char* WEEK[] = {"日", "一", "二", "三", "四", "五", "六"};

/* ---------- 状态 ---------- */
static i64 g_offset = 0;                 /* 100ns:NTP 时间 - 本机时间 */
static int g_sel = 0, g_synced = 0, g_statusOk = 0, g_scroll = 0, g_color = 1;
static char g_status[256] = "正在同步…";
static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static volatile int g_syncing = 0, g_done = 0;
static struct { int ok, server; i64 off, delay; } g_res;
static struct termios g_old; static int g_raw = 0;
static char* g_origTZ = NULL;

static u64 now_ticks(void) {
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    return ((u64)ts.tv_sec + 11644473600ULL) * 10000000ULL + (u64)ts.tv_nsec / 100;
}

/* ---------- DNS(内置,避免静态 glibc 的 getaddrinfo 依赖运行时 NSS 库) ---------- */
#include <arpa/inet.h>
#include <netinet/in.h>
static int dns_skip_name(const u8* b, int len, int p) {
    while (p < len) {
        int c = b[p];
        if (c == 0) return p + 1;
        if ((c & 0xC0) == 0xC0) return p + 2 <= len ? p + 2 : -1;
        p += c + 1;
    }
    return -1;
}
static int dns_query_a(const char* ns, const char* host, struct in_addr* out) {
    u8 q[300], r[1500]; size_t n = 0;
    u8 id0 = (u8)(rand() & 255), id1 = (u8)(rand() & 255);
    memset(q, 0, sizeof q); q[0] = id0; q[1] = id1; q[2] = 1; q[5] = 1; n = 12;
    const char* p = host;
    while (*p) {
        const char* dot = strchr(p, '.'); size_t l = dot ? (size_t)(dot - p) : strlen(p);
        if (l == 0 || l > 63 || n + l + 6 > sizeof q) return 0;
        q[n++] = (u8)l; memcpy(q + n, p, l); n += l; p += l; if (*p == '.') p++;
    }
    q[n++] = 0; q[n++] = 0; q[n++] = 1; q[n++] = 0; q[n++] = 1;       /* QTYPE=A QCLASS=IN */
    int s = socket(AF_INET, SOCK_DGRAM, 0); if (s < 0) return 0;
    struct timeval tv = {2, 0}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    struct sockaddr_in sa; memset(&sa, 0, sizeof sa); sa.sin_family = AF_INET; sa.sin_port = htons(53);
    if (inet_pton(AF_INET, ns, &sa.sin_addr) != 1) { close(s); return 0; }
    int ok = 0;
    if (sendto(s, q, n, 0, (struct sockaddr*)&sa, sizeof sa) == (ssize_t)n) {
        int len = (int)recv(s, r, sizeof r, 0);
        if (len >= 12 && r[0] == id0 && r[1] == id1 && (r[3] & 15) == 0) {
            int qd = (r[4] << 8) | r[5], an = (r[6] << 8) | r[7], pos = 12;
            for (int i = 0; i < qd && pos > 0; i++) { pos = dns_skip_name(r, len, pos); if (pos > 0) pos += 4; }
            for (int i = 0; i < an && pos > 0 && pos + 10 <= len; i++) {
                pos = dns_skip_name(r, len, pos); if (pos < 0 || pos + 10 > len) break;
                int type = (r[pos] << 8) | r[pos + 1], rdl = (r[pos + 8] << 8) | r[pos + 9]; pos += 10;
                if (pos + rdl > len) break;
                if (type == 1 && rdl == 4) { memcpy(out, r + pos, 4); ok = 1; break; }
                pos += rdl;
            }
        }
    }
    close(s); return ok;
}
static int resolve_host(const char* host, struct in_addr* out) {
    if (inet_pton(AF_INET, host, out) == 1) return 1;
    FILE* f = fopen("/etc/resolv.conf", "r"); int tried = 0;
    if (f) {
        char line[256], ns[64];
        while (tried < 3 && fgets(line, sizeof line, f))
            if (sscanf(line, "nameserver %63s", ns) == 1) { tried++; if (dns_query_a(ns, host, out)) { fclose(f); return 1; } }
        fclose(f);
    }
    struct addrinfo hints, *ai = NULL;                               /* 备用:hosts 文件、mDNS 等 */
    memset(&hints, 0, sizeof hints); hints.ai_family = AF_INET; hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(host, NULL, &hints, &ai) == 0 && ai) {
        *out = ((struct sockaddr_in*)ai->ai_addr)->sin_addr; freeaddrinfo(ai); return 1;
    }
    return 0;
}

/* ---------- NTP ---------- */
static const char* g_custom_host = NULL; static int g_custom_port = 123;
static int ntp_query(const char* host, int timeout_ms, i64* off, i64* delay) {
    struct sockaddr_in sa; memset(&sa, 0, sizeof sa); sa.sin_family = AF_INET; sa.sin_port = htons((uint16_t)g_custom_port);
    if (!resolve_host(host, &sa.sin_addr)) return 0;
    int s = socket(AF_INET, SOCK_DGRAM, 0), ok = 0;
    if (s < 0) return 0;
    struct timeval tv = {timeout_ms / 1000, (timeout_ms % 1000) * 1000};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    u8 req[48] = {0x1B}, resp[128];
    u64 t0 = now_ticks();
    if (sendto(s, req, 48, 0, (struct sockaddr*)&sa, sizeof sa) == 48) {
        ssize_t n = recvfrom(s, resp, sizeof resp, 0, NULL, NULL);
        u64 t3 = now_ticks();
        if (n >= 48) ok = ntp_compute(resp, (int)n, t0, t3, off, delay);
    }
    close(s);
    return ok;
}

static int do_sync(int sel, i64* off, i64* delay, int* used) {
    if (g_custom_host) { *used = NSERVERS; return ntp_query(g_custom_host, 3000, off, delay); }
    if (sel == 0) {
        for (int i = 0; i < NAUTO; i++)
            if (ntp_query(SERVERS[AUTO_ORDER[i]].host, 2500, off, delay)) { *used = AUTO_ORDER[i]; return 1; }
        return 0;
    }
    if (ntp_query(SERVERS[sel - 1].host, 5000, off, delay)) { *used = sel - 1; return 1; }
    return 0;
}

static const char* srv_name(int i) { return i >= NSERVERS ? "自定义服务器" : SERVERS[i].name; }
static void* sync_thread(void* arg) {
    i64 off = 0, dl = 0; int used = -1;
    int ok = do_sync((int)(intptr_t)arg, &off, &dl, &used);
    pthread_mutex_lock(&g_mu);
    g_res.ok = ok; g_res.off = off; g_res.delay = dl; g_res.server = used; g_done = 1;
    pthread_mutex_unlock(&g_mu);
    return NULL;
}

static void start_sync(void) {
    if (g_syncing) return;
    pthread_t t; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    g_syncing = 1; g_statusOk = 0; snprintf(g_status, sizeof g_status, "正在同步…");
    if (pthread_create(&t, &at, sync_thread, (void*)(intptr_t)g_sel) != 0) g_syncing = 0;
    pthread_attr_destroy(&at);
}

static void apply_result(void) {
    pthread_mutex_lock(&g_mu);
    int ok = g_res.ok, srv = g_res.server; i64 off = g_res.off, dl = g_res.delay;
    g_done = 0; pthread_mutex_unlock(&g_mu);
    g_syncing = 0;
    if (ok) {
        g_offset = off; g_synced = 1;
        i64 ms = ticks_to_ms(off);
        time_t t = (time_t)(now_ticks() / 10000000ULL - 11644473600ULL); struct tm tm; localtime_r(&t, &tm);
        snprintf(g_status, sizeof g_status, "已同步:%s · 本机时钟偏差 %+lld ms · 延迟 %lld ms · 更新于 %02d:%02d:%02d",
                 srv_name(srv), (long long)ms, (long long)ticks_to_ms(dl), tm.tm_hour, tm.tm_min, tm.tm_sec);
        g_statusOk = 1;
    } else {
        snprintf(g_status, sizeof g_status, g_synced ? "同步失败(网络或服务器不可用),沿用上次校准结果"
                                                      : "同步失败(未联网或 UDP 123 被拦截),当前使用本机系统时间");
        g_statusOk = 2;
    }
}

/* ---------- 配置 ---------- */
static void cfg_path(char* out, size_t n) {
    const char *x = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
    if (x && *x) snprintf(out, n, "%s/worldclock", x);
    else if (h && *h) snprintf(out, n, "%s/.config/worldclock", h);
    else out[0] = 0;
}
static void cfg_load(void) {
    char p[512]; cfg_path(p, sizeof p); if (!p[0]) return;
    FILE* f = fopen(p, "r"); if (!f) return;
    int v; if (fscanf(f, "server=%d", &v) == 1 && v >= 0 && v <= NSERVERS) g_sel = v;
    fclose(f);
}
static void cfg_save(void) {
    char p[512]; cfg_path(p, sizeof p); if (!p[0]) return;
    char d[512]; snprintf(d, sizeof d, "%s", p); char* sl = strrchr(d, '/');
    if (sl) { *sl = 0; mkdir(d, 0755); }
    FILE* f = fopen(p, "w"); if (!f) return;
    fprintf(f, "server=%d\n", g_sel); fclose(f);
}

/* ---------- 文本宽度(中日韩字符占 2 列) ---------- */
static unsigned dec(const unsigned char** pp) {
    const unsigned char* p = *pp; unsigned c = *p++;
    if (c >= 0xF0) { c = ((c & 7) << 18) | ((p[0] & 63) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); p += 3; }
    else if (c >= 0xE0) { c = ((c & 15) << 12) | ((p[0] & 63) << 6) | (p[1] & 63); p += 2; }
    else if (c >= 0xC0) { c = ((c & 31) << 6) | (p[0] & 63); p += 1; }
    *pp = p; return c;
}
static int cpw(unsigned c) {
    return (c >= 0x1100 && (c <= 0x115F || (c >= 0x2E80 && c <= 0xA4CF) || (c >= 0xAC00 && c <= 0xD7A3) ||
            (c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFE30 && c <= 0xFE6F) || (c >= 0xFF00 && c <= 0xFF60) ||
            (c >= 0xFFE0 && c <= 0xFFE6))) ? 2 : 1;
}
/* 复制 s,最多 cols 列;pad 为真时补空格到 cols 列 */
static void fit(char* out, const char* s, int cols, int pad) {
    const unsigned char* p = (const unsigned char*)s; int w = 0; char* o = out;
    while (*p) {
        const unsigned char* q = p; int cw = cpw(dec(&q));
        if (w + cw > cols) break;
        memcpy(o, p, (size_t)(q - p)); o += q - p; w += cw; p = q;
    }
    if (pad) while (w++ < cols) *o++ = ' ';
    *o = 0;
}

/* ---------- 终端 ---------- */
static char* g_frame; static size_t g_flen, g_fcap = 1 << 16;
static void fa(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(g_frame + g_flen, g_fcap - g_flen, fmt, ap); va_end(ap);
    if (n > 0 && g_flen + (size_t)n < g_fcap) g_flen += (size_t)n;
}
#define C(code) (g_color ? code : "")
static void term_restore(void) {
    if (g_raw) {
        const char* s = "\x1b[0m\x1b[?25h\x1b[?1049l";
        if (write(1, s, strlen(s)) < 0) {}
        tcsetattr(0, TCSAFLUSH, &g_old); g_raw = 0;
    }
}
static void on_sig(int s) { (void)s; term_restore(); _exit(0); }
static void term_raw(void) {
    tcgetattr(0, &g_old);
    struct termios t = g_old; t.c_lflag &= ~(tcflag_t)(ICANON | ECHO | ISIG); t.c_iflag &= ~(tcflag_t)(IXON | ICRNL);
    t.c_cc[VMIN] = 0; t.c_cc[VTIME] = 0; tcsetattr(0, TCSAFLUSH, &t); g_raw = 1;
    const char* s = "\x1b[?1049h\x1b[?25l"; if (write(1, s, strlen(s)) < 0) {}
    atexit(term_restore);
    signal(SIGINT, on_sig); signal(SIGTERM, on_sig); signal(SIGHUP, on_sig);
}

/* ---------- 时间格式化 ---------- */
static void set_tz(const char* tz) { setenv("TZ", tz, 1); tzset(); }
static void restore_tz(void) { if (g_origTZ) setenv("TZ", g_origTZ, 1); else unsetenv("TZ"); tzset(); }
static time_t now_corrected(void) {
    i64 t = ((i64)now_ticks() + g_offset) / 10000000 - 11644473600LL;
    return t > 0 ? (time_t)t : 0;
}

static void city_line(char* out, size_t n, int i, time_t t, int cols) {
    struct tm tm; set_tz(CITIES[i].tz); localtime_r(&t, &tm);
    long off = tm.tm_gmtoff; char sign = off < 0 ? '-' : '+'; if (off < 0) off = -off;
    char nm[64], line[256];
    fit(nm, CITIES[i].name, 16, 1);
    snprintf(line, sizeof line, " %s %02d:%02d:%02d  %2d月%2d日 周%s  UTC%c%02ld:%02ld %s", nm, tm.tm_hour, tm.tm_min,
             tm.tm_sec, tm.tm_mon + 1, tm.tm_mday, WEEK[tm.tm_wday % 7], sign, off / 3600, (off % 3600) / 60, tm.tm_zone);
    fit(out, line, cols, 0); (void)n;
}

static void render(void) {
    struct winsize ws = {24, 80, 0, 0}; ioctl(1, TIOCGWINSZ, &ws);
    int cols = ws.ws_col ? ws.ws_col : 80, rows = ws.ws_row ? ws.ws_row : 24;
    time_t t = now_corrected();
    g_flen = 0; fa("\x1b[H");
    char buf[512], l[512];

    restore_tz();
    struct tm lt; localtime_r(&t, &lt);
    snprintf(buf, sizeof buf, " 世界时钟   r 立即同步 · s/S 切换时间源 · a 自动 · ↑↓/PgUp/PgDn 滚动 · q 退出");
    fit(l, buf, cols, 1); fa("%s%s%s\x1b[K\r\n", C("\x1b[7m"), l, C("\x1b[0m"));
    fa("\x1b[K\r\n");
    snprintf(buf, sizeof buf, " 本机时间  %s%02d:%02d:%02d%s   %d年%d月%d日 星期%s   %s (UTC%c%02ld:%02ld)", C("\x1b[1;36m"), lt.tm_hour,
             lt.tm_min, lt.tm_sec, C("\x1b[0m"), lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, WEEK[lt.tm_wday % 7],
             lt.tm_zone, lt.tm_gmtoff < 0 ? '-' : '+', labs(lt.tm_gmtoff) / 3600, (labs(lt.tm_gmtoff) % 3600) / 60);
    fa("%s\x1b[K\r\n", buf);
    if (g_sel == 0) snprintf(buf, sizeof buf, " 时间源:自动(依次尝试常用服务器)");
    else snprintf(buf, sizeof buf, " 时间源:%s  %s", SERVERS[g_sel - 1].name, SERVERS[g_sel - 1].host);
    fit(l, buf, cols, 0); fa("%s%s%s\x1b[K\r\n", C("\x1b[2m"), l, C("\x1b[0m"));
    snprintf(buf, sizeof buf, " %s", g_status); fit(l, buf, cols, 0);
    fa("%s%s%s\x1b[K\r\n", g_statusOk == 1 ? C("\x1b[32m") : (g_statusOk == 2 ? C("\x1b[31m") : C("\x1b[2m")), l, C("\x1b[0m"));
    fa("%s", C("\x1b[2m")); for (int i = 0; i < cols; i++) fa("─"); fa("%s\x1b[K\r\n", C("\x1b[0m"));

    int avail = rows - 6; if (avail < 1) avail = 1;
    int maxs = NCITIES - avail; if (maxs < 0) maxs = 0;
    if (g_scroll > maxs) g_scroll = maxs;
    if (g_scroll < 0) g_scroll = 0;
    for (int k = 0; k < avail; k++) {
        int i = g_scroll + k;
        if (i < NCITIES) { city_line(l, sizeof l, i, t, cols); fa("%s", l); }
        fa("\x1b[K%s", k == avail - 1 ? "" : "\r\n");
    }
    restore_tz();
    if (write(1, g_frame, g_flen) < 0) {}
}

static void print_once(void) {
    time_t t = now_corrected(); char l[512];
    restore_tz(); struct tm lt; localtime_r(&t, &lt);
    printf("本机时间  %02d:%02d:%02d   %d年%d月%d日 星期%s   %s\n%s\n", lt.tm_hour, lt.tm_min, lt.tm_sec, lt.tm_year + 1900,
           lt.tm_mon + 1, lt.tm_mday, WEEK[lt.tm_wday % 7], lt.tm_zone, g_status);
    for (int i = 0; i < NCITIES; i++) { city_line(l, sizeof l, i, t, 200); puts(l); }
    restore_tz();
}

/* 毫秒数:到下一个整秒(按校准后的时间) */
static int ms_to_next_sec(void) {
    i64 t = (i64)now_ticks() + g_offset; int frac = (int)((u64)t % 10000000ULL) / 10000;
    int ms = 1000 - frac; return ms < 15 ? 15 : ms;
}

int main(int argc, char** argv) {
    int once = 0, nosync = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--once")) once = 1;
        else if (!strcmp(argv[i], "--no-sync")) nosync = 1;
        else if (!strcmp(argv[i], "--list")) { for (int k = 0; k < NSERVERS; k++) printf("%2d  %-22s %s\n", k + 1, SERVERS[k].name, SERVERS[k].host); return 0; }
        else if (!strcmp(argv[i], "--host") && i + 1 < argc) g_custom_host = argv[++i];
        else if (!strcmp(argv[i], "--port") && i + 1 < argc) g_custom_port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--server") && i + 1 < argc) { int v = atoi(argv[++i]); if (v >= 0 && v <= NSERVERS) g_sel = v; }
        else { printf("用法: worldclock [--once] [--no-sync] [--server N] [--host 主机 [--port 端口]] [--list]\n  无参数:交互界面(r 同步, s 切换时间源, q 退出)\n  --once     校时后输出一次即退出\n  --no-sync  不联网,只用本机时间\n  --server N 指定 NTP 服务器编号(0=自动,见 --list)\n"); return !strcmp(argv[i], "--help") ? 0 : 1; }
    }
    const char* o = getenv("TZ"); if (o) g_origTZ = strdup(o);
    if (getenv("NO_COLOR")) g_color = 0;
    if (!isatty(1)) once = 1;
    if (g_sel == 0) cfg_load();
    g_frame = malloc(g_fcap);

    if (once) {
        if (!nosync) {
            i64 off = 0, dl = 0; int used = -1;
            if (do_sync(g_sel, &off, &dl, &used)) {
                g_res.ok = 1; g_res.off = off; g_res.delay = dl; g_res.server = used; apply_result();
            } else snprintf(g_status, sizeof g_status, "NTP 同步失败,使用本机系统时间");
        } else snprintf(g_status, sizeof g_status, "未校时,使用本机系统时间");
        print_once(); return 0;
    }

    term_raw();
    if (!nosync) start_sync(); else snprintf(g_status, sizeof g_status, "已禁用校时,使用本机系统时间");
    time_t last_auto = time(NULL);
    for (;;) {
        if (g_done) apply_result();
        if (!nosync && time(NULL) - last_auto >= 600) { last_auto = time(NULL); start_sync(); }
        render();
        struct pollfd pf = {0, POLLIN, 0};
        if (poll(&pf, 1, ms_to_next_sec()) > 0 && (pf.revents & POLLIN)) {
            unsigned char b[16]; ssize_t n = read(0, b, sizeof b);
            if (n == 0) break;                      /* 标准输入关闭 */
            for (ssize_t i = 0; i < n; i++) {
                int c = b[i];
                if (c == 'q' || c == 'Q' || c == 3) return 0;
                else if (c == 'r' || c == 'R') { if (!nosync) { last_auto = time(NULL); start_sync(); } }
                else if (c == 's' || c == '\t') { g_sel = (g_sel + 1) % (NSERVERS + 1); cfg_save(); if (!nosync) start_sync(); }
                else if (c == 'S') { g_sel = (g_sel + NSERVERS) % (NSERVERS + 1); cfg_save(); if (!nosync) start_sync(); }
                else if (c == 'a' || c == 'A') { g_sel = 0; cfg_save(); if (!nosync) start_sync(); }
                else if (c == 'j') g_scroll++;
                else if (c == 'k') g_scroll--;
                else if (c == 27 && i + 2 < n + 0 && b[i + 1] == '[') {
                    int d = b[i + 2]; i += 2;
                    if (d == 'A') g_scroll--; else if (d == 'B') g_scroll++;
                    else if ((d == '5' || d == '6') && i + 1 < n && b[i + 1] == '~') { g_scroll += d == '5' ? -8 : 8; i++; }
                    else if (d == 'H') g_scroll = 0; else if (d == 'F') g_scroll = NCITIES;
                }
            }
        }
    }
    return 0;
}
