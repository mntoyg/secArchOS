#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <iomanip>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <ctime>
#include <filesystem>
#include <sys/stat.h>

namespace fs = std::filesystem;

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

const std::string DEFAULT_DB = "/var/lib/secarch/persist.baseline";

struct Item {
    std::string  category;
    std::string  path;
    std::string  kind;
    std::string  digest;
    unsigned     mode = 0;
    unsigned     uid  = 0;
};

struct Options {
    std::string root;
    std::string db = DEFAULT_DB;
};

struct Alert {
    std::string rule;
    std::string technique;
    std::string severity;
    std::string change;
    std::string path;
    std::string digest;
    std::string detail;
};

void log_info(const std::string& m) { std::cout << CYAN   << "[*] " << RESET << m << "\n"; }
void log_ok(const std::string& m)   { std::cout << GREEN  << "[+] " << RESET << m << "\n"; }
void log_warn(const std::string& m) { std::cout << YELLOW << "[!] " << RESET << m << "\n"; }
void log_err(const std::string& m)  { std::cerr << RED    << "[x] " << RESET << m << "\n"; }

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██████╗ ███████╗██████╗ ███████╗██╗███████╗████████╗
  ██╔══██╗██╔════╝██╔══██╗██╔════╝██║██╔════╝╚══██╔══╝
  ██████╔╝█████╗  ██████╔╝███████╗██║███████╗   ██║
  ██╔═══╝ ██╔══╝  ██╔══██╗╚════██║██║╚════██║   ██║
  ██║     ███████╗██║  ██║███████║██║███████║   ██║
  ╚═╝     ╚══════╝╚═╝  ╚═╝╚══════╝╚═╝╚══════╝   ╚═╝
      SecArch Persistence Watcher v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " <command> [options]\n\n"
              << BOLD << "Commands:\n" << RESET
              << "  --baseline       บันทึก baseline ของตำแหน่ง persistence (cron, systemd, shell rc, ssh keys)\n"
              << "  --check          เทียบสถานะปัจจุบันกับ baseline แล้วรายงาน added/modified/removed\n"
              << "  --scan           ตรวจ indicator ในทุกไฟล์ปัจจุบัน (ไม่ต้องมี baseline)\n"
              << "  --list           แสดงรายการที่ตรวจพบ\n"
              << "  --help           แสดง help\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --db <file>      ตำแหน่ง baseline (default: " << DEFAULT_DB << ")\n"
              << "  --root <dir>     ตรวจใต้ <dir> แทน / (สำหรับ lab หรือการทดสอบ)\n\n"
              << BOLD << "Rules:\n" << RESET
              << "  PERSIST-CRON-01     T1053.003  cron / anacron\n"
              << "  PERSIST-SYSTEMD-01  T1543.002  systemd units และ timers (/etc, /usr/local, ~/.config)\n"
              << "  PERSIST-SHELLRC-01  T1546.004  shell profile / rc files\n"
              << "  PERSIST-SSHKEY-01   T1098.004  authorized_keys และ ssh rc\n\n"
              << "exit code: 0 = ไม่พบ alert, 2 = พบ alert, 1 = error\n"
              << "บันทึกเฉพาะ path และ SHA-256 ใน baseline (ไม่เก็บเนื้อหาไฟล์) และไม่ส่งข้อมูลออกนอกเครื่อง\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  sudo " << prog << " --baseline\n"
              << "  sudo " << prog << " --check\n"
              << "  " << prog << " --scan --root /mnt/evidence\n\n";
}

const uint32_t SHA_K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

uint32_t rotr(uint32_t x, unsigned n) { return (x >> n) | (x << (32 - n)); }

struct Sha256 {
    uint32_t      h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    unsigned char buf[64] = {0};
    size_t        blen  = 0;
    uint64_t      total = 0;

    void block(const unsigned char* p) {
        uint32_t w[64];
        for (int i = 0; i < 16; i++)
            w[i] = (uint32_t(p[4*i]) << 24) | (uint32_t(p[4*i+1]) << 16) | (uint32_t(p[4*i+2]) << 8) | uint32_t(p[4*i+3]);
        for (int i = 16; i < 64; i++) {
            uint32_t s0 = rotr(w[i-15], 7) ^ rotr(w[i-15], 18) ^ (w[i-15] >> 3);
            uint32_t s1 = rotr(w[i-2], 17) ^ rotr(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; i++) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ (~e & g);
            uint32_t t1 = hh + S1 + ch + SHA_K[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + mj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    void update(const unsigned char* p, size_t n) {
        total += n;
        while (n > 0) {
            size_t take = std::min(n, sizeof(buf) - blen);
            std::memcpy(buf + blen, p, take);
            blen += take; p += take; n -= take;
            if (blen == sizeof(buf)) { block(buf); blen = 0; }
        }
    }

    std::string hex() {
        uint64_t bits = total * 8;
        unsigned char pad = 0x80;
        update(&pad, 1);
        unsigned char zero = 0;
        while (blen != 56) update(&zero, 1);
        unsigned char len[8];
        for (int i = 0; i < 8; i++) len[i] = static_cast<unsigned char>(bits >> (56 - 8 * i));
        update(len, 8);
        char out[65];
        for (int i = 0; i < 8; i++) std::snprintf(out + 8 * i, 9, "%08x", h[i]);
        return std::string(out, 64);
    }
};

std::string hash_file(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f.is_open()) return "unreadable";
    Sha256 sha;
    char chunk[65536];
    while (f.read(chunk, sizeof(chunk)) || f.gcount() > 0)
        sha.update(reinterpret_cast<const unsigned char*>(chunk), static_cast<size_t>(f.gcount()));
    return sha.hex();
}

std::string esc(const std::string& s) {
    std::string o;
    for (unsigned char c : s) {
        if (c == '\\') o += "\\\\";
        else if (c == '\t') o += "\\t";
        else if (c == '\n') o += "\\n";
        else if (c < 0x20 || c == 0x7f) { char b[8]; std::snprintf(b, sizeof(b), "\\x%02x", c); o += b; }
        else o += static_cast<char>(c);
    }
    return o;
}

std::string unesc(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != '\\' || i + 1 >= s.size()) { o += s[i]; continue; }
        char n = s[++i];
        if (n == '\\') o += '\\';
        else if (n == 't') o += '\t';
        else if (n == 'n') o += '\n';
        else if (n == 'x' && i + 2 < s.size()) {
            o += static_cast<char>(std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16));
            i += 2;
        } else o += n;
    }
    return o;
}

std::string mode_str(unsigned m) {
    char b[8];
    std::snprintf(b, sizeof(b), "%04o", m & 07777);
    return b;
}

unsigned owner_of(const std::string& path) {
#ifdef _WIN32
    (void)path;
    return 0;
#else
    struct stat st;
    if (lstat(path.c_str(), &st) != 0) return 0;
    return static_cast<unsigned>(st.st_uid);
#endif
}

std::string rule_for(const std::string& cat) {
    if (cat == "cron")    return "PERSIST-CRON-01";
    if (cat == "systemd") return "PERSIST-SYSTEMD-01";
    if (cat == "shellrc") return "PERSIST-SHELLRC-01";
    return "PERSIST-SSHKEY-01";
}

std::string technique_for(const std::string& cat) {
    if (cat == "cron")    return "T1053.003";
    if (cat == "systemd") return "T1543.002";
    if (cat == "shellrc") return "T1546.004";
    return "T1098.004";
}

void add_path(std::vector<Item>& out, const Options& o, const std::string& cat, const std::string& logical) {
    std::error_code ec;
    fs::path rp = o.root + logical;
    fs::file_status st = fs::symlink_status(rp, ec);
    if (ec) return;
    Item it;
    it.category = cat;
    it.path = logical;
    if (fs::is_symlink(st)) {
        it.kind = "link";
        it.digest = "->" + fs::read_symlink(rp, ec).generic_string();
        it.mode = 0;
    } else if (fs::is_regular_file(st)) {
        it.kind = "file";
        it.digest = hash_file(rp);
        it.mode = static_cast<unsigned>(st.permissions()) & 07777;
    } else {
        return;
    }
    it.uid = owner_of(rp.string());
    out.push_back(it);
}

void add_dir(std::vector<Item>& out, const Options& o, const std::string& cat, const std::string& logical, bool recursive) {
    std::error_code ec;
    fs::path rp = o.root + logical;
    if (!fs::is_directory(rp, ec)) return;
    auto logical_of = [&](const fs::path& p) { return p.generic_string().substr(o.root.size()); };
    if (recursive) {
        fs::recursive_directory_iterator it(rp, fs::directory_options::skip_permission_denied, ec), end;
        for (; !ec && it != end; it.increment(ec))
            add_path(out, o, cat, logical_of(it->path()));
    } else {
        fs::directory_iterator it(rp, fs::directory_options::skip_permission_denied, ec), end;
        for (; !ec && it != end; it.increment(ec))
            add_path(out, o, cat, logical_of(it->path()));
    }
}

std::vector<std::string> list_homes(const Options& o) {
    std::vector<std::string> homes;
    std::error_code ec;
    if (fs::is_directory(fs::path(o.root + "/root"), ec)) homes.push_back("/root");
    fs::path base = o.root + "/home";
    if (!fs::is_directory(base, ec)) return homes;
    fs::directory_iterator it(base, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (fs::is_directory(fs::symlink_status(it->path(), e2)) && !fs::is_symlink(fs::symlink_status(it->path(), e2)))
            homes.push_back("/home/" + it->path().filename().string());
    }
    std::sort(homes.begin(), homes.end());
    return homes;
}

std::vector<Item> collect(const Options& o) {
    std::vector<Item> out;
    auto homes = list_homes(o);

    add_path(out, o, "cron", "/etc/crontab");
    add_path(out, o, "cron", "/etc/anacrontab");
    for (const char* d : {"/etc/cron.d", "/etc/cron.hourly", "/etc/cron.daily", "/etc/cron.weekly", "/etc/cron.monthly"})
        add_dir(out, o, "cron", d, false);
    add_dir(out, o, "cron", "/var/spool/cron", true);

    for (const char* d : {"/etc/systemd/system", "/etc/systemd/user", "/usr/local/lib/systemd/system", "/usr/local/lib/systemd/user"})
        add_dir(out, o, "systemd", d, true);
    for (const auto& h : homes) add_dir(out, o, "systemd", h + "/.config/systemd/user", true);

    for (const char* f : {"/etc/profile", "/etc/bash.bashrc", "/etc/bash.bash_logout", "/etc/environment"})
        add_path(out, o, "shellrc", f);
    add_dir(out, o, "shellrc", "/etc/profile.d", false);
    add_dir(out, o, "shellrc", "/etc/zsh", false);
    for (const auto& h : homes)
        for (const char* f : {".bashrc", ".bash_profile", ".bash_login", ".bash_logout", ".profile",
                              ".zshrc", ".zshenv", ".zprofile", ".zlogin", ".zlogout"})
            add_path(out, o, "shellrc", h + "/" + f);

    add_path(out, o, "sshkey", "/etc/ssh/sshrc");
    for (const auto& h : homes)
        for (const char* f : {".ssh/authorized_keys", ".ssh/authorized_keys2", ".ssh/rc"})
            add_path(out, o, "sshkey", h + "/" + f);

    std::sort(out.begin(), out.end(), [](const Item& a, const Item& b) { return a.path < b.path; });
    out.erase(std::unique(out.begin(), out.end(), [](const Item& a, const Item& b) { return a.path == b.path; }), out.end());
    return out;
}

std::vector<std::string> scan_item(const Options& o, const Item& it) {
    std::vector<std::string> found;
    if (it.kind != "file") return found;

    if (it.mode & 0002) found.push_back("world-writable");

    std::ifstream f(fs::path(o.root + it.path), std::ios::binary);
    if (!f.is_open()) return found;
    std::string data(65536, '\0');
    f.read(&data[0], static_cast<std::streamsize>(data.size()));
    data.resize(static_cast<size_t>(f.gcount()));
    std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    static const std::vector<std::pair<std::string, std::string>> patterns = {
        {"dev-tcp", "/dev/tcp/"}, {"dev-udp", "/dev/udp/"},
        {"nc-exec", "nc -e"}, {"nc-exec", "ncat -e"},
        {"bash-interactive", "bash -i"}, {"mkfifo", "mkfifo"},
        {"base64-decode", "base64 -d"}, {"base64-decode", "base64 --decode"},
        {"python-socket", "import socket"},
        {"shm-path", "/dev/shm/"},
        {"tmp-execstart", "execstart=/tmp/"}, {"tmp-execstart", "execstart=/var/tmp/"}
    };
    std::set<std::string> hits;
    for (const auto& [label, needle] : patterns)
        if (data.find(needle) != std::string::npos) hits.insert(label);

    std::istringstream ss(data);
    std::string line;
    while (std::getline(ss, line)) {
        bool fetch = line.find("curl ") != std::string::npos || line.find("wget ") != std::string::npos;
        bool pipe_sh = line.find("| sh") != std::string::npos || line.find("|sh") != std::string::npos ||
                       line.find("| bash") != std::string::npos || line.find("|bash") != std::string::npos;
        if (fetch && pipe_sh) hits.insert("pipe-to-shell");
    }
    for (const auto& h : hits) found.push_back(h);
    return found;
}

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string out;
    for (size_t i = 0; i < v.size(); i++) { if (i) out += sep; out += v[i]; }
    return out;
}

bool save_baseline(const Options& o, const std::vector<Item>& items) {
    std::error_code ec;
    fs::path db(o.db);
    if (db.has_parent_path()) fs::create_directories(db.parent_path(), ec);
    if (ec) { log_err("สร้างโฟลเดอร์ไม่ได้: " + db.parent_path().string() + " (ต้องใช้ root หรือระบุ --db)"); return false; }

    std::string tmp = o.db + ".tmp";
    {
        std::ofstream f(tmp, std::ios::trunc);
        if (!f.is_open()) { log_err("เขียนไฟล์ไม่ได้: " + tmp + " (ต้องใช้ root หรือระบุ --db)"); return false; }
        f << "secarch-persist-baseline\t1\t" << std::time(nullptr) << "\n";
        for (const auto& it : items)
            f << it.category << "\t" << esc(it.path) << "\t" << it.kind << "\t" << esc(it.digest) << "\t"
              << mode_str(it.mode) << "\t" << it.uid << "\n";
        if (!f.good()) { log_err("เขียน baseline ไม่สำเร็จ"); return false; }
    }
    fs::permissions(tmp, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, ec);
    fs::rename(tmp, o.db, ec);
    if (ec) { log_err("บันทึก baseline ไม่สำเร็จ: " + ec.message()); return false; }
    return true;
}

bool load_baseline(const Options& o, std::map<std::string, Item>& out) {
    std::ifstream f(o.db);
    if (!f.is_open()) { log_err("ไม่พบ baseline: " + o.db + " (รัน --baseline ก่อน)"); return false; }
    std::string line;
    if (!std::getline(f, line) || line.rfind("secarch-persist-baseline\t1\t", 0) != 0) {
        log_err("รูปแบบ baseline ไม่ถูกต้อง: " + o.db);
        return false;
    }
    while (std::getline(f, line)) {
        std::vector<std::string> p;
        std::stringstream ss(line);
        std::string tok;
        while (std::getline(ss, tok, '\t')) p.push_back(tok);
        if (p.size() != 6) { log_err("baseline เสียหาย: " + line); return false; }
        Item it;
        it.category = p[0];
        it.path     = unesc(p[1]);
        it.kind     = p[2];
        it.digest   = unesc(p[3]);
        it.mode     = static_cast<unsigned>(std::strtoul(p[4].c_str(), nullptr, 8));
        it.uid      = static_cast<unsigned>(std::strtoul(p[5].c_str(), nullptr, 10));
        out[it.path] = it;
    }
    return true;
}

std::string short_digest(const std::string& d) {
    if (d.rfind("->", 0) == 0) return d;
    return d.substr(0, 12);
}

Alert make_alert(const Item& it, const std::string& change, const std::vector<std::string>& detail, const std::vector<std::string>& findings) {
    Alert a;
    a.rule = rule_for(it.category);
    a.technique = technique_for(it.category);
    a.change = change;
    a.path = it.path;
    a.digest = short_digest(it.digest);
    std::vector<std::string> d = detail;
    for (const auto& x : findings) d.push_back(x == "world-writable" ? x : "indicator:" + x);
    a.detail = join(d, ";");
    if (!findings.empty()) a.severity = "HIGH";
    else if (change == "removed") a.severity = "LOW";
    else a.severity = "MEDIUM";
    return a;
}

int severity_rank(const std::string& s) { return s == "HIGH" ? 0 : (s == "MEDIUM" ? 1 : 2); }

void print_alerts(std::vector<Alert>& alerts) {
    std::stable_sort(alerts.begin(), alerts.end(), [](const Alert& a, const Alert& b) {
        return severity_rank(a.severity) < severity_rank(b.severity);
    });
    for (const auto& a : alerts) {
        const std::string& col = (a.severity == "HIGH") ? RED : (a.severity == "MEDIUM" ? YELLOW : CYAN);
        std::cout << "  " << col << BOLD << "[ALERT]" << RESET << " " << a.rule << " " << a.technique << " " << col << a.severity << RESET
                  << " change=" << a.change << " path=" << esc(a.path) << " sha256=" << a.digest;
        if (!a.detail.empty()) std::cout << " detail=" << a.detail;
        std::cout << "\n";
    }
}

std::string summary(const std::vector<Item>& items) {
    std::map<std::string, int> c;
    for (const auto& it : items) c[it.category]++;
    return "cron=" + std::to_string(c["cron"]) + " systemd=" + std::to_string(c["systemd"]) +
           " shellrc=" + std::to_string(c["shellrc"]) + " sshkey=" + std::to_string(c["sshkey"]);
}

int cmd_baseline(const Options& o) {
    auto items = collect(o);
    if (!save_baseline(o, items)) return 1;
    log_ok("บันทึก baseline " + std::to_string(items.size()) + " รายการ (" + summary(items) + ")");
    log_info("ไฟล์: " + o.db);
    return 0;
}

int cmd_list(const Options& o) {
    auto items = collect(o);
    std::cout << "\n" << BOLD << CYAN << "  Persistence Inventory" << RESET << "\n" << CYAN << std::string(70, '-') << RESET << "\n";
    for (const auto& it : items)
        std::cout << "  " << std::left << std::setw(9) << it.category << std::setw(14) << short_digest(it.digest)
                  << mode_str(it.mode) << "  " << esc(it.path) << "\n";
    std::cout << "\n  " << items.size() << " รายการ (" << summary(items) << ")\n\n";
    return 0;
}

int cmd_scan(const Options& o) {
    auto items = collect(o);
    std::vector<Alert> alerts;
    for (const auto& it : items) {
        auto findings = scan_item(o, it);
        if (!findings.empty()) alerts.push_back(make_alert(it, "present", {}, findings));
    }
    std::cout << "\n" << BOLD << CYAN << "  Persistence Scan" << RESET << "\n" << CYAN << std::string(60, '-') << RESET << "\n";
    log_info("ตรวจ " + std::to_string(items.size()) + " รายการ (" + summary(items) + ")");
    if (alerts.empty()) {
        log_ok("ไม่พบ indicator ในตำแหน่ง persistence");
        std::cout << "\n";
        return 0;
    }
    print_alerts(alerts);
    std::cout << "\n";
    return 2;
}

int cmd_check(const Options& o) {
    std::map<std::string, Item> base;
    if (!load_baseline(o, base)) return 1;

    auto items = collect(o);
    std::map<std::string, const Item*> cur;
    for (const auto& it : items) cur[it.path] = &it;

    std::vector<Alert> alerts;
    for (const auto& it : items) {
        auto b = base.find(it.path);
        if (b == base.end()) {
            alerts.push_back(make_alert(it, "added", {"new-file"}, scan_item(o, it)));
            continue;
        }
        std::vector<std::string> d;
        if (b->second.kind != it.kind || b->second.digest != it.digest) d.push_back("content-changed");
        if (b->second.mode != it.mode) d.push_back("mode:" + mode_str(b->second.mode) + ">" + mode_str(it.mode));
        if (b->second.uid != it.uid) d.push_back("owner:" + std::to_string(b->second.uid) + ">" + std::to_string(it.uid));
        if (!d.empty()) alerts.push_back(make_alert(it, "modified", d, scan_item(o, it)));
    }
    for (const auto& [path, b] : base)
        if (!cur.count(path)) alerts.push_back(make_alert(b, "removed", {}, {}));

    std::cout << "\n" << BOLD << CYAN << "  Persistence Check" << RESET << "\n" << CYAN << std::string(60, '-') << RESET << "\n";
    log_info("baseline: " + std::to_string(base.size()) + " รายการ, ปัจจุบัน: " + std::to_string(items.size()) + " รายการ");
    if (alerts.empty()) {
        log_ok("ไม่พบการเปลี่ยนแปลงจาก baseline");
        std::cout << "\n";
        return 0;
    }
    std::cout << BOLD << "  Alerts: " << alerts.size() << RESET << "\n";
    print_alerts(alerts);
    log_info("ถ้าการเปลี่ยนแปลงถูกต้อง ให้รัน --baseline ใหม่หลังตรวจสอบแล้ว");
    std::cout << "\n";
    return 2;
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }

    Options o;
    std::string cmd;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--help" || a == "-h") { print_help(argv[0]); return 0; }
        else if (a == "--baseline" || a == "--check" || a == "--scan" || a == "--list") cmd = a;
        else if ((a == "--db" || a == "--root") && i + 1 < argc) {
            std::string v = argv[++i];
            if (a == "--db") o.db = v;
            else {
                while (v.size() > 1 && v.back() == '/') v.pop_back();
                o.root = (v == "/") ? "" : v;
            }
        }
        else { log_err("ไม่รู้จัก option: " + a); return 1; }
    }

    if (!o.root.empty()) {
        std::error_code ec;
        if (!fs::is_directory(fs::path(o.root), ec)) { log_err("ไม่พบโฟลเดอร์ --root: " + o.root); return 1; }
    }

    if (cmd == "--baseline") return cmd_baseline(o);
    if (cmd == "--check")    return cmd_check(o);
    if (cmd == "--scan")     return cmd_scan(o);
    if (cmd == "--list")     return cmd_list(o);

    print_help(argv[0]);
    return 0;
}
