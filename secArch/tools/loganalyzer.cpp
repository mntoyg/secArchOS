#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <iomanip>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <ctime>
#include <filesystem>
#include <regex>

namespace fs = std::filesystem;

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

struct SshEvent {
    long long   ts      = 0;
    std::string ip;
    std::string user;
    std::string pid;
    std::string method;
    bool        success = false;
    bool        weak    = false;
};

struct SshData {
    std::vector<SshEvent>       events;
    std::map<std::string, size_t> weak_by_key;
    std::set<std::string>       seen_keys;
    size_t                      lines      = 0;
    size_t                      sshd_lines = 0;
    size_t                      no_time    = 0;
};

struct Options {
    std::string source;
    std::string since       = "7 days ago";
    bool        journal     = false;
    long long   window      = 300;
    int         threshold   = 10;
    int         spray_users = 5;
    int         success_after = 5;
};

struct Alert {
    std::string rule;
    std::string technique;
    std::string severity;
    std::string ip;
    std::string detail;
    int         failures = 0;
    int         users    = 0;
    long long   first    = 0;
    long long   last     = 0;
};

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██╗      ██████╗  ██████╗
  ██║     ██╔═══██╗██╔════╝
  ██║     ██║   ██║██║  ███╗
  ██║     ██║   ██║██║   ██║
  ███████╗╚██████╔╝╚██████╔╝
  ╚══════╝ ╚═════╝  ╚═════╝
    SecArch Log Analyzer v1.1
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "SSH detection (journald หรือไฟล์ log):\n" << RESET
              << "  --auth | --ssh | --bruteforce   ตรวจ SSH brute force, password spraying, success-after-failures\n"
              << "  --journal            อ่านจาก journald (journalctl -t sshd -t sshd-session)\n"
              << "  --source <file|->    อ่านจากไฟล์ หรือ stdin (-) แทน journald\n"
              << "  --since <expr>       ช่วงเวลาของ journalctl (default: \"7 days ago\")\n"
              << "  --window <sec>       หน้าต่างเวลา (default: 300)\n"
              << "  --threshold <n>      จำนวน failures ในหน้าต่างเวลาที่ถือว่า brute force (default: 10)\n"
              << "  --spray-users <n>    จำนวน username ต่างกันจาก IP เดียวที่ถือว่า spraying (default: 5)\n"
              << "  --success-after <n>  จำนวน failures ก่อน login สำเร็จที่ถือว่าน่าสงสัย (default: 5)\n"
              << "  (ไม่ระบุ --source/--journal: ใช้ /var/log/auth.log ถ้ามี ไม่เช่นนั้นใช้ journald)\n"
              << "  exit code: 0 = ไม่พบ alert, 2 = พบ alert, 1 = error\n\n"
              << BOLD << "General:\n" << RESET
              << "  --file <log>         วิเคราะห์ไฟล์ log ที่กำหนด\n"
              << "  --syslog             วิเคราะห์ /var/log/syslog\n"
              << "  --top-ips [log]      แสดง top IPs ที่เชื่อมต่อมา\n"
              << "  --errors             แสดงเฉพาะ errors และ warnings จาก /var/log/syslog\n"
              << "  --watch <log>        monitor log แบบ realtime\n"
              << "  --help               แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  sudo " << prog << " --auth --journal --since \"24 hours ago\"\n"
              << "  " << prog << " --auth --source sshd.log --threshold 20\n"
              << "  journalctl -t sshd -t sshd-session -o short-iso | " << prog << " --auth --source -\n\n";
}

void print_separator() { std::cout << CYAN << std::string(60, '-') << RESET << "\n"; }

std::vector<std::string> read_lines(const std::string& path) {
    std::vector<std::string> lines;
    std::ifstream file(path);
    if (!file.is_open()) return lines;
    std::string line;
    while (std::getline(file, line)) lines.push_back(line);
    return lines;
}

std::string shell_quote(const std::string& s) {
    std::string out = "'";
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    out += "'";
    return out;
}

bool parse_positive(const std::string& s, long long& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    long long v = std::strtoll(s.c_str(), &end, 10);
    if (*end != '\0' || v <= 0) return false;
    out = v;
    return true;
}

long long days_from_civil(long long y, int m, int d) {
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    long long yoe = y - era * 400;
    long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

int digits(const std::string& s, size_t pos, size_t len) {
    if (pos + len > s.size()) return -1;
    int v = 0;
    for (size_t i = pos; i < pos + len; i++) {
        if (s[i] < '0' || s[i] > '9') return -1;
        v = v * 10 + (s[i] - '0');
    }
    return v;
}

long long parse_timestamp(const std::string& s) {
    int y = digits(s, 0, 4);
    if (y > 0 && s.size() >= 19 && s[4] == '-' && s[7] == '-' && (s[10] == 'T' || s[10] == ' ')) {
        int mo = digits(s, 5, 2), d = digits(s, 8, 2);
        int h = digits(s, 11, 2), mi = digits(s, 14, 2), se = digits(s, 17, 2);
        if (mo < 1 || mo > 12 || d < 1 || d > 31 || h < 0 || mi < 0 || se < 0) return -1;
        size_t p = 19;
        if (p < s.size() && s[p] == '.') {
            p++;
            while (p < s.size() && s[p] >= '0' && s[p] <= '9') p++;
        }
        long long off = 0;
        if (p < s.size() && (s[p] == '+' || s[p] == '-')) {
            int sign = (s[p] == '+') ? 1 : -1;
            int oh = digits(s, p + 1, 2);
            int om = -1;
            if (oh >= 0) {
                size_t q = p + 3;
                if (q < s.size() && s[q] == ':') q++;
                om = digits(s, q, 2);
            }
            if (oh >= 0 && om >= 0) off = sign * (oh * 3600LL + om * 60LL);
        }
        return days_from_civil(y, mo, d) * 86400 + h * 3600LL + mi * 60LL + se - off;
    }

    static const char* months[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    if (s.size() >= 15 && s[3] == ' ' && s[6] == ' ' && s[9] == ':' && s[12] == ':') {
        int mo = 0;
        for (int i = 0; i < 12; i++) if (s.compare(0, 3, months[i]) == 0) mo = i + 1;
        int d  = (s[4] == ' ') ? digits(s, 5, 1) : digits(s, 4, 2);
        int h  = digits(s, 7, 2), mi = digits(s, 10, 2), se = digits(s, 13, 2);
        if (mo == 0 || d < 1 || h < 0 || mi < 0 || se < 0) return -1;
        std::time_t now = std::time(nullptr);
        std::tm g = *std::gmtime(&now);
        int year = g.tm_year + 1900;
        long long ts = days_from_civil(year, mo, d) * 86400 + h * 3600LL + mi * 60LL + se;
        if (ts > static_cast<long long>(now) + 86400) ts = days_from_civil(year - 1, mo, d) * 86400 + h * 3600LL + mi * 60LL + se;
        return ts;
    }
    return -1;
}

std::string fmt_time(long long ts) {
    if (ts <= 0) return "-";
    std::time_t t = static_cast<std::time_t>(ts);
    std::tm g = *std::gmtime(&t);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &g);
    return buf;
}

bool valid_ip(const std::string& ip) {
    if (ip.empty() || ip.size() > 45) return false;
    bool sep = false;
    for (char c : ip) {
        if (c == '.' || c == ':') sep = true;
        else if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
    }
    return sep;
}

bool user_from_ip(const std::string& s, size_t pos, std::string& user, std::string& ip) {
    if (s.compare(pos, 13, "invalid user ") == 0) pos += 13;
    size_t sp = s.find(' ', pos);
    if (sp == std::string::npos) return false;
    user = s.substr(pos, sp - pos);
    if (s.compare(sp, 6, " from ") != 0) return false;
    pos = sp + 6;
    size_t e = s.find(' ', pos);
    ip = (e == std::string::npos) ? s.substr(pos) : s.substr(pos, e - pos);
    return !user.empty() && valid_ip(ip);
}

bool user_ip_plain(const std::string& s, size_t pos, std::string& user, std::string& ip) {
    size_t sp = s.find(' ', pos);
    if (sp == std::string::npos) return false;
    user = s.substr(pos, sp - pos);
    size_t e = s.find(' ', sp + 1);
    ip = (e == std::string::npos) ? s.substr(sp + 1) : s.substr(sp + 1, e - sp - 1);
    return !user.empty() && valid_ip(ip);
}

bool parse_sshd_line(const std::string& line, SshEvent& ev) {
    size_t tag = line.find("sshd");
    if (tag == std::string::npos) return false;
    size_t msg = line.find(": ", tag);
    if (msg == std::string::npos) return false;

    ev = SshEvent();
    size_t br = line.find('[', tag);
    size_t be = line.find(']', tag);
    if (br != std::string::npos && be != std::string::npos && br < be && be < msg)
        ev.pid = line.substr(br + 1, be - br - 1);

    std::string m = line.substr(msg + 2);

    bool failed   = m.compare(0, 7, "Failed ") == 0;
    bool accepted = m.compare(0, 9, "Accepted ") == 0;
    if (failed || accepted) {
        size_t start = failed ? 7 : 9;
        size_t sp = m.find(' ', start);
        if (sp == std::string::npos) return false;
        ev.method = m.substr(start, sp - start);
        if (m.compare(sp, 5, " for ") != 0) return false;
        if (failed && ev.method == "none") return false;
        ev.success = accepted;
        return user_from_ip(m, sp + 5, ev.user, ev.ip);
    }

    if (m.compare(0, 13, "Invalid user ") == 0) {
        ev.weak = true;
        ev.method = "invalid-user";
        return user_from_ip(m, 13, ev.user, ev.ip);
    }

    static const char* preauth[] = {"Connection closed by authenticating user ", "Disconnected from authenticating user "};
    for (const char* p : preauth) {
        size_t n = std::strlen(p);
        if (m.compare(0, n, p) == 0 && m.find("[preauth]") != std::string::npos) {
            ev.weak = true;
            ev.method = "preauth-close";
            return user_ip_plain(m, n, ev.user, ev.ip);
        }
    }
    return false;
}

void add_event(SshData& d, const SshEvent& ev) {
    std::string key = ev.pid.empty() ? std::string() : ev.pid + "|" + ev.ip;
    if (!ev.success && !key.empty()) {
        if (ev.weak) {
            if (d.seen_keys.count(key)) return;
        } else {
            auto it = d.weak_by_key.find(key);
            if (it != d.weak_by_key.end()) {
                SshEvent& w = d.events[it->second];
                w.weak   = false;
                w.method = ev.method;
                w.user   = ev.user;
                d.weak_by_key.erase(it);
                d.seen_keys.insert(key);
                return;
            }
        }
    }
    if (ev.weak && !key.empty()) d.weak_by_key[key] = d.events.size();
    if (!key.empty()) d.seen_keys.insert(key);
    d.events.push_back(ev);
}

bool read_line(FILE* fp, std::string& out) {
    out.clear();
    char buf[4096];
    while (std::fgets(buf, sizeof(buf), fp)) {
        out += buf;
        if (!out.empty() && out.back() == '\n') {
            out.pop_back();
            if (!out.empty() && out.back() == '\r') out.pop_back();
            return true;
        }
    }
    return !out.empty();
}

bool safe_since(const std::string& s) {
    if (s.empty() || s.size() > 64) return false;
    for (char c : s)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != ' ' && c != '-' && c != ':' && c != '+' && c != '.') return false;
    return true;
}

bool load_ssh(const Options& o, SshData& d, std::string& desc) {
    FILE* fp = nullptr;
    bool  piped = false;

    if (o.source == "-") {
        fp = stdin;
        desc = "stdin";
    } else if (!o.source.empty()) {
        fp = std::fopen(o.source.c_str(), "r");
        desc = o.source;
        if (!fp) { std::cerr << RED << "[x] " << RESET << "ไม่สามารถอ่านไฟล์: " << o.source << "\n"; return false; }
    } else if (!o.journal && fs::exists("/var/log/auth.log")) {
        fp = std::fopen("/var/log/auth.log", "r");
        desc = "/var/log/auth.log";
        if (!fp) { std::cerr << RED << "[x] " << RESET << "ไม่สามารถอ่านไฟล์: /var/log/auth.log (ลองใช้ sudo)\n"; return false; }
    } else {
        if (!safe_since(o.since)) {
            std::cerr << RED << "[x] " << RESET << "--since มีอักขระที่ไม่อนุญาต\n";
            return false;
        }
        std::string cmd = "journalctl -t sshd -t sshd-session -o short-iso --no-pager -q --since \"" + o.since + "\" 2>/dev/null";
        fp = popen(cmd.c_str(), "r");
        desc = "journald (since " + o.since + ")";
        piped = true;
        if (!fp) { std::cerr << RED << "[x] " << RESET << "เรียก journalctl ไม่สำเร็จ\n"; return false; }
    }

    std::string line;
    long long last_ts = 0;
    while (read_line(fp, line)) {
        d.lines++;
        if (line.find("sshd") == std::string::npos) continue;
        SshEvent ev;
        if (!parse_sshd_line(line, ev)) continue;
        d.sshd_lines++;
        long long ts = parse_timestamp(line);
        if (ts < 0) { d.no_time++; ts = last_ts; }
        else last_ts = ts;
        ev.ts = ts;
        add_event(d, ev);
    }

    if (piped) {
        int rc = pclose(fp);
        if (rc != 0 && d.lines == 0) {
            std::cerr << RED << "[x] " << RESET << "journalctl ล้มเหลว (ต้องมี systemd-journald และสิทธิ์อ่าน)\n";
            return false;
        }
    } else if (fp != stdin) {
        std::fclose(fp);
    }
    return true;
}

int severity_rank(const std::string& s) { return s == "HIGH" ? 0 : 1; }

std::vector<Alert> detect_ssh_alerts(const SshData& d, const Options& o) {
    struct IpData {
        std::vector<const SshEvent*> fails;
        std::vector<const SshEvent*> succ;
    };
    std::map<std::string, IpData> by_ip;
    for (const auto& e : d.events) {
        if (e.success) by_ip[e.ip].succ.push_back(&e);
        else           by_ip[e.ip].fails.push_back(&e);
    }

    auto by_time = [](const SshEvent* a, const SshEvent* b) { return a->ts < b->ts; };
    std::vector<Alert> alerts;

    for (auto& [ip, ipd] : by_ip) {
        auto& f = ipd.fails;
        std::stable_sort(f.begin(), f.end(), by_time);
        std::stable_sort(ipd.succ.begin(), ipd.succ.end(), by_time);

        std::map<std::string, int> win_users;
        size_t i = 0;
        int peak_f = 0, peak_f_users = 0, peak_u = 0, peak_u_fails = 0;
        long long pf_first = 0, pf_last = 0, pu_first = 0, pu_last = 0;

        for (size_t j = 0; j < f.size(); j++) {
            win_users[f[j]->user]++;
            while (f[j]->ts - f[i]->ts > o.window) {
                auto it = win_users.find(f[i]->user);
                if (--it->second == 0) win_users.erase(it);
                i++;
            }
            int cnt = static_cast<int>(j - i + 1);
            int du  = static_cast<int>(win_users.size());
            if (cnt > peak_f) { peak_f = cnt; peak_f_users = du; pf_first = f[i]->ts; pf_last = f[j]->ts; }
            if (du > peak_u)  { peak_u = du; peak_u_fails = cnt; pu_first = f[i]->ts; pu_last = f[j]->ts; }
        }

        if (peak_f >= o.threshold) {
            Alert a;
            a.rule = "SSH-BRUTE-01";
            a.technique = "T1110.001";
            a.severity = (peak_f >= o.threshold * 5) ? "HIGH" : "MEDIUM";
            a.ip = ip;
            a.failures = peak_f;
            a.users = peak_f_users;
            a.first = pf_first;
            a.last = pf_last;
            alerts.push_back(a);
        }
        if (peak_u >= o.spray_users) {
            Alert a;
            a.rule = "SSH-SPRAY-01";
            a.technique = "T1110.003";
            a.severity = "MEDIUM";
            a.ip = ip;
            a.failures = peak_u_fails;
            a.users = peak_u;
            a.first = pu_first;
            a.last = pu_last;
            alerts.push_back(a);
        }

        std::set<std::string> reported;
        for (const SshEvent* s : ipd.succ) {
            if (reported.count(s->user)) continue;
            int cnt = 0;
            long long first = s->ts;
            for (const SshEvent* x : f) {
                if (x->ts <= s->ts && s->ts - x->ts <= o.window) {
                    if (cnt == 0 || x->ts < first) first = x->ts;
                    cnt++;
                }
            }
            if (cnt >= o.success_after) {
                reported.insert(s->user);
                Alert a;
                a.rule = "SSH-SUCCESS-AFTER-FAIL-01";
                a.technique = "T1078";
                a.severity = "HIGH";
                a.ip = ip;
                a.failures = cnt;
                a.users = 1;
                a.first = first;
                a.last = s->ts;
                a.detail = "user=" + s->user + " method=" + s->method;
                alerts.push_back(a);
            }
        }
    }

    std::stable_sort(alerts.begin(), alerts.end(), [](const Alert& a, const Alert& b) {
        if (severity_rank(a.severity) != severity_rank(b.severity)) return severity_rank(a.severity) < severity_rank(b.severity);
        return a.failures > b.failures;
    });
    return alerts;
}

void print_alert(const Alert& a, long long window) {
    const std::string& col = (a.severity == "HIGH") ? RED : YELLOW;
    std::cout << "  " << col << BOLD << "[ALERT]" << RESET << " " << a.rule << " " << a.technique << " "
              << col << a.severity << RESET
              << " ip=" << a.ip << " failures=" << a.failures << " users=" << a.users
              << " window=" << window << "s first=" << fmt_time(a.first) << " last=" << fmt_time(a.last);
    if (!a.detail.empty()) std::cout << " " << a.detail;
    std::cout << "\n";
}

int ssh_report(const Options& o) {
    std::cout << "\n" << BOLD << CYAN << "  SSH Detection" << RESET << "\n";
    print_separator();

    SshData d;
    std::string desc;
    if (!load_ssh(o, d, desc)) return 1;

    std::set<std::string> ips, users;
    size_t failed = 0, ok = 0;
    long long t_min = 0, t_max = 0;
    for (const auto& e : d.events) {
        ips.insert(e.ip);
        users.insert(e.user);
        if (e.success) ok++; else failed++;
        if (e.ts > 0) {
            if (t_min == 0 || e.ts < t_min) t_min = e.ts;
            if (e.ts > t_max) t_max = e.ts;
        }
    }

    std::cout << "  Source         : " << desc << "\n";
    std::cout << "  Lines read     : " << d.lines << "\n";
    std::cout << "  SSH auth events: " << d.events.size() << "\n";
    std::cout << "  Failed attempts: " << RED << failed << RESET << "\n";
    std::cout << "  Success logins : " << GREEN << ok << RESET << "\n";
    std::cout << "  Distinct IPs   : " << ips.size() << "   Distinct users: " << users.size() << "\n";
    std::cout << "  Time range     : " << fmt_time(t_min) << " .. " << fmt_time(t_max) << "\n";
    std::cout << "  Thresholds     : failures>=" << o.threshold << " users>=" << o.spray_users
              << " success-after>=" << o.success_after << " window=" << o.window << "s\n\n";

    if (d.no_time > 0)
        std::cout << YELLOW << "[!] " << RESET << "พบ " << d.no_time << " บรรทัดที่อ่าน timestamp ไม่ได้ (ใช้เวลาของบรรทัดก่อนหน้า)\n\n";
    if (d.lines == 0 || d.events.empty()) {
        std::cout << YELLOW << "[!] " << RESET << "ไม่พบ SSH auth events";
        if (d.lines == 0) std::cout << " (ไม่มีข้อมูล: ถ้าอ่าน journald ให้ใช้ sudo หรือเพิ่มผู้ใช้เข้ากลุ่ม systemd-journal)";
        std::cout << "\n\n";
        return 0;
    }

    auto alerts = detect_ssh_alerts(d, o);
    if (alerts.empty()) {
        std::cout << GREEN << "[+] " << RESET << "ไม่พบ SSH brute force, spraying หรือ success-after-failures\n\n";
    } else {
        std::cout << BOLD << "  Alerts: " << alerts.size() << RESET << "\n";
        for (const auto& a : alerts) print_alert(a, o.window);
        std::cout << "\n";
    }

    std::map<std::string, int> fail_ips;
    for (const auto& e : d.events) if (!e.success) fail_ips[e.ip]++;
    if (!fail_ips.empty()) {
        std::vector<std::pair<std::string, int>> sorted(fail_ips.begin(), fail_ips.end());
        std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        std::cout << BOLD << "  Top sources by failed attempts:\n" << RESET;
        int shown = 0;
        for (const auto& [ip, cnt] : sorted) {
            if (++shown > 5) break;
            std::cout << "  " << std::left << std::setw(40) << ip << cnt << "\n";
        }
        std::cout << "\n";
    }

    std::vector<const SshEvent*> succ;
    for (const auto& e : d.events) if (e.success) succ.push_back(&e);
    if (!succ.empty()) {
        std::cout << BOLD << "  Recent successful logins:\n" << RESET;
        size_t start = succ.size() > 5 ? succ.size() - 5 : 0;
        for (size_t i = start; i < succ.size(); i++)
            std::cout << "  " << GREEN << fmt_time(succ[i]->ts) << RESET << " user=" << succ[i]->user
                      << " ip=" << succ[i]->ip << " method=" << succ[i]->method << "\n";
        std::cout << "\n";
    }

    return alerts.empty() ? 0 : 2;
}

void analyze_file(const std::string& path) {
    std::cout << "\n" << BOLD << CYAN << "  Log Analysis: " << path << RESET << "\n";
    print_separator();

    auto lines = read_lines(path);
    if (lines.empty()) {
        std::cerr << RED << "[x] " << RESET << "ไม่สามารถอ่านไฟล์: " << path << "\n";
        std::cerr << YELLOW << "[!] " << RESET << "บน Arch Linux log อยู่ใน journald: ใช้ journalctl แล้วส่งต่อด้วย --file หรือใช้ --auth --journal\n";
        return;
    }

    int errors = 0, warnings = 0, total = lines.size();
    std::map<std::string, int> ip_count;

    std::regex ip_regex(R"(\b(\d{1,3}\.){3}\d{1,3}\b)");

    for (const auto& line : lines) {
        std::string lower = line;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

        if (lower.find("error") != std::string::npos || lower.find("failed") != std::string::npos) errors++;
        if (lower.find("warning") != std::string::npos || lower.find("warn") != std::string::npos) warnings++;

        std::sregex_iterator it(line.begin(), line.end(), ip_regex), end;
        while (it != end) { ip_count[it->str()]++; ++it; }
    }

    std::cout << "\n  " << BOLD << "Summary:\n" << RESET;
    std::cout << "  Total lines  : " << BOLD << total    << RESET << "\n";
    std::cout << "  Errors       : " << RED    << errors   << RESET << "\n";
    std::cout << "  Warnings     : " << YELLOW << warnings << RESET << "\n";

    if (!ip_count.empty()) {
        std::vector<std::pair<std::string,int>> sorted(ip_count.begin(), ip_count.end());
        std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        std::cout << "\n  " << BOLD << "Top IPs:\n" << RESET;
        int shown = 0;
        for (const auto& [ip, cnt] : sorted) {
            if (++shown > 10) break;
            std::cout << "  " << std::left << std::setw(20) << ip << cnt << " times\n";
        }
    }
    std::cout << "\n";
}

void show_errors(const std::string& path) {
    std::cout << "\n" << BOLD << CYAN << "  Errors & Warnings" << RESET << "\n";
    print_separator();

    auto lines = read_lines(path);
    int shown = 0;
    for (const auto& line : lines) {
        std::string lower = line;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        if (lower.find("error") != std::string::npos) {
            std::cout << RED << "  [ERR] " << RESET << line << "\n";
            shown++;
        } else if (lower.find("warning") != std::string::npos || lower.find("warn ") != std::string::npos) {
            std::cout << YELLOW << "  [WRN] " << RESET << line << "\n";
            shown++;
        }
        if (shown >= 50) { std::cout << YELLOW << "\n  ... (แสดงแค่ 50 บรรทัดแรก)\n" << RESET; break; }
    }
    if (shown == 0) std::cout << GREEN << "  ไม่พบ errors หรือ warnings\n" << RESET;
    std::cout << "\n";
}

void watch_log(const std::string& path) {
    if (!fs::exists(path)) {
        std::cerr << RED << "[x] " << RESET << "ไม่พบไฟล์: " << path << "\n";
        return;
    }
    std::cout << "\n" << BOLD << CYAN << "  Watching: " << path << RESET << "\n";
    std::cout << YELLOW << "  กด Ctrl+C เพื่อหยุด\n" << RESET;
    print_separator();
    std::system(("tail -f " + shell_quote(path)).c_str());
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }

    Options o;
    std::string mode, mode_arg;

    auto need_value = [&](int& i, const std::string& name, std::string& out) {
        if (i + 1 >= argc) {
            std::cerr << RED << "[x] " << RESET << "ต้องระบุค่าให้ " << name << "\n";
            return false;
        }
        out = argv[++i];
        return true;
    };

    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        std::string v;
        long long n = 0;

        if (a == "--help" || a == "-h") { print_help(argv[0]); return 0; }
        else if (a == "--auth" || a == "--ssh" || a == "--bruteforce") mode = "ssh";
        else if (a == "--syslog") mode = "syslog";
        else if (a == "--errors") mode = "errors";
        else if (a == "--journal") o.journal = true;
        else if (a == "--source") { if (!need_value(i, a, o.source)) return 1; }
        else if (a == "--since")  { if (!need_value(i, a, o.since))  return 1; }
        else if (a == "--file")   { if (!need_value(i, a, mode_arg)) return 1; mode = "file"; }
        else if (a == "--watch")  { if (!need_value(i, a, mode_arg)) return 1; mode = "watch"; }
        else if (a == "--top-ips") {
            mode = "top";
            if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0) mode_arg = argv[++i];
        }
        else if (a == "--window" || a == "--threshold" || a == "--spray-users" || a == "--success-after") {
            if (!need_value(i, a, v)) return 1;
            if (!parse_positive(v, n)) {
                std::cerr << RED << "[x] " << RESET << a << " ต้องเป็นจำนวนเต็มบวก\n";
                return 1;
            }
            if (a == "--window") o.window = n;
            else if (a == "--threshold") o.threshold = static_cast<int>(n);
            else if (a == "--spray-users") o.spray_users = static_cast<int>(n);
            else o.success_after = static_cast<int>(n);
        }
        else {
            std::cerr << RED << "[x] " << RESET << "ไม่รู้จัก option: " << a << "\n";
            return 1;
        }
    }

    if (mode == "ssh")    return ssh_report(o);
    if (mode == "syslog") { analyze_file("/var/log/syslog"); return 0; }
    if (mode == "errors") { show_errors("/var/log/syslog"); return 0; }
    if (mode == "file")   { analyze_file(mode_arg); return 0; }
    if (mode == "watch")  { watch_log(mode_arg); return 0; }
    if (mode == "top")    { analyze_file(mode_arg.empty() ? "/var/log/auth.log" : mode_arg); return 0; }

    print_help(argv[0]);
    return 0;
}
