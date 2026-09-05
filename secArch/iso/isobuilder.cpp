#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <cstdio>

namespace fs = std::filesystem;

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

void log_info(const std::string& m)    { std::cout << GREEN  << "[+] " << RESET << m << "\n"; }
void log_warn(const std::string& m)    { std::cout << YELLOW << "[!] " << RESET << m << "\n"; }
void log_err(const std::string& m)     { std::cerr << RED    << "[x] " << RESET << m << "\n"; }
void log_ok(const std::string& m)      { std::cout << GREEN  << "[v] " << RESET << BOLD << m << RESET << "\n"; }
void log_section(const std::string& m) { std::cout << "\n" << BOLD << CYAN << "== " << m << " ==" << RESET << "\n\n"; }

int run_cmd(const std::string& cmd) { return std::system(cmd.c_str()); }

bool is_root() {
    std::FILE* p = popen("id -u 2>/dev/null", "r");
    if (!p) return false;
    char buf[8] = {};
    std::fgets(buf, sizeof(buf), p);
    pclose(p);
    return buf[0] == '0';
}

bool write_file(const std::string& path, const std::string& content) {
    std::ofstream f(path);
    if (!f.is_open()) return false;
    f << content;
    return true;
}

std::string find_iso() {
    if (!fs::exists("/tmp/secarch-out")) return "";
    for (const auto& e : fs::directory_iterator("/tmp/secarch-out"))
        if (e.path().extension() == ".iso") return e.path().string();
    return "";
}

void print_banner() {
    std::cout << CYAN << BOLD << "SecArch ISO Builder v1.0\n" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << "  --prepare       เตรียม archiso profile\n"
              << "  --build         build ISO\n"
              << "  --flash <dev>   เขียน ISO ลง USB\n"
              << "  --clean         ลบ build artifacts\n"
              << "  --info          แสดงข้อมูล profile\n"
              << "  --help          แสดง help\n\n";
}

void prepare_profile() {
    if (!is_root()) { log_err("ต้องรันด้วย root"); return; }
    log_section("Preparing ISO Profile");

    std::vector<std::string> dirs = {
        "iso/airootfs/etc", "iso/airootfs/root",
        "iso/efiboot/loader/entries", "iso/syslinux"
    };
    for (const auto& d : dirs) { fs::create_directories(d); log_info("สร้าง: " + d); }

    std::string profiledef =
        "#!/usr/bin/env bash\n"
        "iso_name=\"secarch\"\n"
        "iso_label=\"SECARCH\"\n"
        "iso_publisher=\"SecArch Project\"\n"
        "iso_application=\"SecArch Security Distribution\"\n"
        "iso_version=\"1.0\"\n"
        "install_dir=\"arch\"\n"
        "buildmodes=(iso)\n"
        "bootmodes=(bios.syslinux.mbr uefi-x64.systemd-boot.esp)\n"
        "arch=\"x86_64\"\n"
        "pacman_conf=\"pacman.conf\"\n"
        "airootfs_image_type=\"squashfs\"\n";

    std::string packages =
        "base\nbase-devel\nlinux\nlinux-firmware\n"
        "networkmanager\ngrub\nefibootmgr\n"
        "zsh\ntmux\nvim\ngit\ncurl\nwget\n"
        "nmap\nhashcat\njohn\nhydra\nsqlmap\n"
        "binwalk\nradare2\n";

    std::string pacman_conf =
        "[options]\n"
        "HoldPkg = pacman glibc\n"
        "Architecture = auto\n\n"
        "[core]\n"
        "Include = /etc/pacman.d/mirrorlist\n\n"
        "[extra]\n"
        "Include = /etc/pacman.d/mirrorlist\n\n"
        "[blackarch]\n"
        "Server = https://blackarch.org/blackarch/$repo/os/$arch\n";

    if (write_file("iso/profiledef.sh", profiledef)) {
        run_cmd("chmod +x iso/profiledef.sh");
        log_ok("profiledef.sh");
    }
    if (write_file("iso/packages.x86_64", packages))         log_ok("packages.x86_64");
    if (write_file("iso/airootfs/etc/pacman.conf", pacman_conf)) log_ok("pacman.conf");

    write_file("iso/airootfs/etc/hostname",    "secarch\n");
    write_file("iso/airootfs/etc/locale.conf", "LANG=en_US.UTF-8\n");
    write_file("iso/airootfs/root/.zshrc",
        "export PS1='[secarch] %~ $ '\n"
        "alias ll='ls -la'\n"
        "neofetch\n");
    write_file("iso/airootfs/root/README",
        "Welcome to SecArch Live!\n"
        "Install : bash install.sh\n");

    log_ok("airootfs files");
    log_info("Profile พร้อมแล้ว — รัน --build เพื่อสร้าง ISO");
}

void build_iso() {
    if (!is_root()) { log_err("ต้องรันด้วย root"); return; }
    log_section("Building SecArch ISO");
    if (!fs::exists("iso/profiledef.sh")) { log_warn("ไม่มี profile — prepare ก่อน"); prepare_profile(); }
    fs::create_directories("/tmp/secarch-out");
    fs::create_directories("/tmp/secarch-work");
    log_info("กำลัง build ISO...");
    if (run_cmd("mkarchiso -v -w /tmp/secarch-work -o /tmp/secarch-out iso/") == 0) {
        log_ok("Build สำเร็จ: " + find_iso());
    } else {
        log_err("Build ISO ล้มเหลว");
    }
}

void flash_usb(const std::string& device) {
    if (!is_root()) { log_err("ต้องรันด้วย root"); return; }
    std::string iso = find_iso();
    if (iso.empty()) { log_err("ไม่พบ ISO — รัน --build ก่อน"); return; }
    log_warn("จะลบข้อมูลทั้งหมดใน " + device);
    std::cout << "พิมพ์ 'yes' เพื่อยืนยัน: ";
    std::string c; std::cin >> c;
    if (c != "yes") { log_warn("ยกเลิก"); return; }
    if (run_cmd("dd if=" + iso + " of=" + device + " bs=4M status=progress oflag=sync") == 0)
        log_ok("เขียน ISO สำเร็จ!");
    else log_err("เขียน ISO ล้มเหลว");
}

void clean_build() {
    run_cmd("rm -rf /tmp/secarch-work /tmp/secarch-out");
    log_ok("Clean สำเร็จ!");
}

void show_info() {
    log_section("ISO Profile Info");
    std::cout << "  Profile : iso/\n  Work    : /tmp/secarch-work\n  Output  : /tmp/secarch-out\n\n";
    std::string iso = find_iso();
    if (!iso.empty()) log_ok("ISO: " + iso);
    else log_warn("ยังไม่มี ISO — รัน --build");
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }
    std::string arg = argv[1];
    if (arg == "--help"    || arg == "-h") { print_help(argv[0]); return 0; }
    if (arg == "--prepare")                { prepare_profile();   return 0; }
    if (arg == "--build")                  { build_iso();         return 0; }
    if (arg == "--clean")                  { clean_build();       return 0; }
    if (arg == "--info")                   { show_info();         return 0; }
    if (arg == "--flash") {
        if (argc < 3) { log_err("ระบุ device: --flash /dev/sdb"); return 1; }
        flash_usb(argv[2]); return 0;
    }
    log_err("ไม่รู้จัก option: " + arg);
    return 1;
}