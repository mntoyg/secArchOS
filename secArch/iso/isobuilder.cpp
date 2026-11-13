#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <filesystem>
#include <system_error>
#include <cstdlib>
#include <cctype>
#include <unistd.h>
#include <sys/stat.h>

namespace fs = std::filesystem;

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

const fs::path RELENG = "/usr/share/archiso/configs/releng";
const fs::path WORK_DIR = "/tmp/secarch-work";

fs::path ROOT;

void log_info(const std::string& m)    { std::cout << CYAN   << "[*] " << RESET << m << "\n"; }
void log_ok(const std::string& m)      { std::cout << GREEN  << "[+] " << RESET << m << "\n"; }
void log_warn(const std::string& m)    { std::cout << YELLOW << "[!] " << RESET << m << "\n"; }
void log_err(const std::string& m)     { std::cerr << RED    << "[x] " << RESET << m << "\n"; }
void log_section(const std::string& m) { std::cout << "\n" << BOLD << CYAN << "== " << m << " ==" << RESET << "\n\n"; }

int run_cmd(const std::string& cmd) { return std::system(cmd.c_str()); }

bool is_root() { return geteuid() == 0; }

std::string shell_quote(const std::string& s) {
    std::string out = "'";
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    out += "'";
    return out;
}

bool starts_with(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
}

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) b++;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) e--;
    return s.substr(b, e - b);
}

std::vector<std::string> read_lines(const fs::path& path) {
    std::vector<std::string> lines;
    std::ifstream f(path);
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    return lines;
}

bool write_lines(const fs::path& path, const std::vector<std::string>& lines) {
    std::ofstream f(path);
    if (!f.is_open()) return false;
    for (const auto& l : lines) f << l << "\n";
    return true;
}

bool find_root() {
    std::error_code ec;
    fs::path cwd = fs::current_path(ec);
    if (!ec && fs::exists(cwd / "iso" / "packages.x86_64", ec)) { ROOT = cwd; return true; }
    fs::path exe = fs::read_symlink("/proc/self/exe", ec);
    if (!ec) {
        fs::path cand = exe.parent_path().parent_path();
        if (fs::exists(cand / "iso" / "packages.x86_64", ec)) { ROOT = cand; return true; }
    }
    return false;
}

fs::path iso_src()     { return ROOT / "iso"; }
fs::path profile_dir() { return ROOT / "build" / "iso-profile"; }
fs::path out_dir()     { return ROOT / "build" / "iso-out"; }
fs::path repo_db()     { return ROOT / "repo" / "secarch.db.tar.gz"; }

std::string find_iso() {
    std::error_code ec;
    std::vector<std::string> isos;
    if (!fs::exists(out_dir(), ec)) return "";
    for (const auto& e : fs::directory_iterator(out_dir(), ec))
        if (e.path().extension() == ".iso") isos.push_back(e.path().string());
    if (isos.empty()) return "";
    std::sort(isos.begin(), isos.end());
    return isos.back();
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ___ ____   ___    ____        _ _     _
 |_ _/ ___| / _ \  | __ ) _   _(_) | __| | ___ _ __
  | |\___ \| | | | |  _ \| | | | | |/ _` |/ _ \ '__|
  | | ___) | |_| | | |_) | |_| | | | (_| |  __/ |
 |___|____/ \___/  |____/ \__,_|_|_|\__,_|\___|_|
              SecArch ISO Builder v1.1
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << "  --prepare       สร้าง archiso profile จาก releng + iso/ overlay ที่ build/iso-profile\n"
              << "  --build         build ISO (ต้องใช้ root, ต้องมี archiso)\n"
              << "  --flash <dev>   เขียน ISO ลง USB (ระบุทั้งดิสก์ เช่น /dev/sdb)\n"
              << "  --clean         ลบ profile, work และ output\n"
              << "  --info          แสดงข้อมูล profile\n"
              << "  --help          แสดง help\n\n";
}

bool patch_profiledef(const fs::path& profile) {
    fs::path file = profile / "profiledef.sh";
    std::vector<std::string> lines = read_lines(file);
    if (lines.empty()) return false;

    int replaced = 0;
    for (auto& l : lines) {
        if (starts_with(l, "iso_name=")) {
            l = "iso_name=\"secarch\""; replaced++;
        } else if (starts_with(l, "iso_label=")) {
            l = R"X(iso_label="SECARCH_$(date --date="@${SOURCE_DATE_EPOCH:-$(date +%s)}" +%Y%m)")X"; replaced++;
        } else if (starts_with(l, "iso_publisher=")) {
            l = "iso_publisher=\"SecArch Project\""; replaced++;
        } else if (starts_with(l, "iso_application=")) {
            l = "iso_application=\"SecArch Security Live ISO\""; replaced++;
        }
    }
    if (replaced != 4) log_warn("profiledef.sh ของ releng ต่างจากที่คาด — แก้ได้ " + std::to_string(replaced) + "/4 ค่า");
    return write_lines(file, lines);
}

std::vector<std::string> package_names(const fs::path& file) {
    std::vector<std::string> names;
    for (const auto& raw : read_lines(file)) {
        std::string l = trim(raw);
        if (l.empty() || l[0] == '#') continue;
        names.push_back(l);
    }
    return names;
}

bool merge_packages(const fs::path& profile, bool with_secarch_repo) {
    std::vector<std::string> merged;
    std::set<std::string> seen;
    auto add = [&](const std::string& n) { if (seen.insert(n).second) merged.push_back(n); };

    for (const auto& n : package_names(profile / "packages.x86_64")) add(n);
    for (const auto& n : package_names(iso_src() / "packages.x86_64")) add(n);
    if (with_secarch_repo) add("secarch-tools");

    log_info("packages รวม " + std::to_string(merged.size()) + " รายการ");
    return write_lines(profile / "packages.x86_64", merged);
}

bool patch_pacman_conf(const fs::path& profile, bool with_secarch_repo) {
    fs::path file = profile / "pacman.conf";
    std::vector<std::string> lines = read_lines(file);
    if (lines.empty()) return false;
    if (with_secarch_repo) {
        std::error_code ec;
        fs::path repo = fs::absolute(ROOT / "repo", ec);
        lines.push_back("");
        lines.push_back("[secarch]");
        lines.push_back("SigLevel = Optional TrustedOnly");
        lines.push_back("Server = file://" + repo.string());
    }
    return write_lines(file, lines);
}

void copy_overlay(const fs::path& profile) {
    fs::path overlay = iso_src() / "airootfs";
    fs::path target = profile / "airootfs";
    std::error_code ec;

    if (fs::exists(overlay, ec)) {
        run_cmd("cp -a " + shell_quote(overlay.string() + "/.") + " " + shell_quote(target.string() + "/"));
        log_ok("overlay: iso/airootfs");
    }

    const std::vector<std::string> dotfiles = {".bashrc", ".vimrc", ".tmux.conf"};
    for (const auto& d : dotfiles) {
        fs::path src = ROOT / "desktop" / "dotfiles" / d;
        if (!fs::exists(src, ec) || fs::file_size(src, ec) == 0) continue;
        for (const char* sub : {"root", "etc/skel"}) {
            fs::create_directories(target / sub, ec);
            fs::copy_file(src, target / sub / d, fs::copy_options::overwrite_existing, ec);
        }
    }
    log_ok("overlay: dotfiles (root, /etc/skel)");
}

bool prepare_profile() {
    log_section("Preparing ISO Profile");

    std::error_code ec;
    if (!fs::exists(RELENG / "profiledef.sh", ec)) {
        log_err("ไม่พบ archiso releng profile — ติดตั้งด้วย: pacman -S archiso");
        return false;
    }

    fs::path profile = profile_dir();
    fs::remove_all(profile, ec);
    fs::create_directories(profile, ec);
    if (run_cmd("cp -a " + shell_quote(RELENG.string() + "/.") + " " + shell_quote(profile.string() + "/")) != 0) {
        log_err("คัดลอก releng profile ไม่สำเร็จ");
        return false;
    }
    log_ok("คัดลอก releng profile -> " + profile.string());

    bool with_repo = fs::exists(repo_db(), ec);
    if (with_repo) log_ok("พบ repo/secarch.db.tar.gz — จะรวม secarch-tools เข้า ISO");
    else log_warn("ยังไม่มี repo/secarch.db.tar.gz — ISO จะไม่มี secarch-tools (รัน build-pkg --build secarch-tools และ --add-repo secarch-tools ก่อน)");

    if (!patch_profiledef(profile)) { log_err("แก้ profiledef.sh ไม่สำเร็จ"); return false; }
    log_ok("profiledef.sh");
    if (!merge_packages(profile, with_repo)) { log_err("เขียน packages.x86_64 ไม่สำเร็จ"); return false; }
    log_ok("packages.x86_64 (releng + iso/packages.x86_64)");
    if (!patch_pacman_conf(profile, with_repo)) { log_err("แก้ pacman.conf ไม่สำเร็จ"); return false; }
    log_ok("pacman.conf");

    copy_overlay(profile);

    log_info("Profile พร้อมแล้ว — รัน --build เพื่อสร้าง ISO");
    return true;
}

bool build_iso() {
    if (!is_root()) { log_err("ต้องรันด้วย root"); return false; }
    log_section("Building SecArch ISO");

    if (run_cmd("command -v mkarchiso >/dev/null 2>&1") != 0) {
        log_err("ไม่พบ mkarchiso — ติดตั้งด้วย: pacman -S archiso");
        return false;
    }

    std::error_code ec;
    if (!fs::exists(profile_dir() / "profiledef.sh", ec)) {
        log_warn("ยังไม่มี profile — เตรียมให้ก่อน");
        if (!prepare_profile()) return false;
    }

    fs::remove_all(WORK_DIR, ec);
    fs::create_directories(out_dir(), ec);
    log_info("กำลัง build ISO (ใช้เวลานาน)...");

    int ret = run_cmd("mkarchiso -v -w " + shell_quote(WORK_DIR.string()) +
                      " -o " + shell_quote(out_dir().string()) +
                      " " + shell_quote(profile_dir().string()));
    if (ret != 0) {
        log_err("Build ISO ล้มเหลว");
        return false;
    }

    std::string iso = find_iso();
    if (iso.empty()) {
        log_err("mkarchiso จบแต่ไม่พบไฟล์ .iso ใน " + out_dir().string());
        return false;
    }
    log_ok("Build สำเร็จ: " + iso);
    return true;
}

bool valid_device_path(const std::string& d) {
    if (!starts_with(d, "/dev/") || d.size() <= 5) return false;
    if (d.find("..") != std::string::npos) return false;
    return std::all_of(d.begin() + 5, d.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '-' || c == '_' || c == '/';
    });
}

bool is_block_device(const std::string& d) {
    struct stat st;
    return stat(d.c_str(), &st) == 0 && S_ISBLK(st.st_mode);
}

bool is_partition(const std::string& d) {
    std::error_code ec;
    return fs::exists(fs::path("/sys/class/block") / fs::path(d).filename() / "partition", ec);
}

bool is_mounted(const std::string& dev) {
    std::ifstream f("/proc/mounts");
    std::string line;
    while (std::getline(f, line)) {
        std::string src = line.substr(0, line.find(' '));
        if (src == dev) return true;
        if (!starts_with(src, dev)) continue;
        std::string rest = src.substr(dev.size());
        if (!rest.empty() && rest[0] == 'p') rest.erase(0, 1);
        if (!rest.empty() && std::all_of(rest.begin(), rest.end(), [](unsigned char c) { return std::isdigit(c); }))
            return true;
    }
    return false;
}

bool flash_usb(const std::string& device) {
    if (!is_root()) { log_err("ต้องรันด้วย root"); return false; }

    if (!valid_device_path(device)) { log_err("path อุปกรณ์ไม่ถูกต้อง: " + device); return false; }
    if (!is_block_device(device))   { log_err(device + " ไม่ใช่ block device"); return false; }
    if (is_partition(device))       { log_err(device + " เป็น partition — ระบุทั้งดิสก์ เช่น /dev/sdb"); return false; }
    if (is_mounted(device))         { log_err(device + " (หรือ partition ของมัน) ถูก mount อยู่ — ปฏิเสธเพื่อความปลอดภัย"); return false; }

    std::string iso = find_iso();
    if (iso.empty()) { log_err("ไม่พบ ISO — รัน --build ก่อน"); return false; }

    log_section("Flash USB");
    run_cmd("lsblk -o NAME,SIZE,MODEL,TRAN " + shell_quote(device));
    log_warn("ข้อมูลทั้งหมดใน " + device + " จะถูกลบ");
    std::cout << "พิมพ์ path อุปกรณ์ (" << device << ") ซ้ำเพื่อยืนยัน: ";
    std::string answer;
    std::getline(std::cin, answer);
    if (answer != device) { log_warn("ไม่ตรงกัน — ยกเลิก"); return false; }

    int ret = run_cmd("dd if=" + shell_quote(iso) + " of=" + shell_quote(device) +
                      " bs=4M status=progress oflag=sync conv=fsync");
    if (ret != 0) { log_err("เขียน ISO ล้มเหลว"); return false; }
    run_cmd("sync");
    log_ok("เขียน ISO สำเร็จ");
    return true;
}

void clean_build() {
    std::error_code ec;
    fs::remove_all(profile_dir(), ec);
    fs::remove_all(out_dir(), ec);
    fs::remove_all(WORK_DIR, ec);
    log_ok("Clean สำเร็จ");
}

void show_info() {
    log_section("ISO Profile Info");
    std::error_code ec;
    std::cout << "  Project : " << ROOT.string() << "\n"
              << "  Overlay : " << iso_src().string() << "\n"
              << "  Profile : " << profile_dir().string() << "\n"
              << "  Work    : " << WORK_DIR.string() << "\n"
              << "  Output  : " << out_dir().string() << "\n\n";
    if (fs::exists(RELENG, ec)) log_ok("archiso releng: พร้อม");
    else log_warn("ไม่พบ archiso releng (pacman -S archiso)");
    if (fs::exists(repo_db(), ec)) log_ok("secarch repo: พร้อม");
    else log_warn("ยังไม่มี secarch repo (build-pkg --build secarch-tools && --add-repo secarch-tools)");
    std::string iso = find_iso();
    if (!iso.empty()) log_ok("ISO: " + iso);
    else log_warn("ยังไม่มี ISO — รัน --build");
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }
    std::string arg = argv[1];
    if (arg == "--help" || arg == "-h") { print_help(argv[0]); return 0; }

    if (!find_root()) {
        log_err("ไม่พบโฟลเดอร์โปรเจกต์ (iso/packages.x86_64) — รันจาก secArch/ หรือใช้ bin/isobuilder ใน secArch/");
        return 1;
    }

    if (arg == "--prepare") return prepare_profile() ? 0 : 1;
    if (arg == "--build")   return build_iso() ? 0 : 1;
    if (arg == "--clean")   { clean_build(); return 0; }
    if (arg == "--info")    { show_info(); return 0; }
    if (arg == "--flash") {
        if (argc < 3) { log_err("ระบุ device: --flash /dev/sdb"); return 1; }
        return flash_usb(argv[2]) ? 0 : 1;
    }
    log_err("ไม่รู้จัก option: " + arg);
    return 1;
}
