#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <chrono>
#include <iomanip>
#include <ctime>
 
namespace fs = std::filesystem;

const std::string RED = "\033[0;31m";
const std::string GREEN = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN = "\033[0;36";
const std::string BOLD = "\033[1m";
const std::string RESET = "\033[om";

void log_info(const std::string& msg)    { std::cout << GREEN  << "[+] " << RESET << msg << "\n"; }
void log_warn(const std::string& msg)    { std::cout << YELLOW << "[!] " << RESET << msg << "\n"; }
void log_err(const std::string& msg)     { std::cerr << RED    << "[✗] " << RESET << msg << "\n"; }
void log_ok(const std::string& msg)      { std::cout << GREEN  << "[✓] " << RESET << BOLD << msg << RESET << "\n"; }
void log_section(const std::string& msg) {
    std::cout << "\n" << BOLD << CYAN << "══ " << msg << " ══" << RESET << "\n\n";
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██████╗ ██╗   ██╗██╗██╗     ██████╗ ██████╗ ██╗  ██╗ ██████╗
  ██╔══██╗██║   ██║██║██║     ██╔══██╗██╔══██╗██║ ██╔╝██╔════╝
  ██████╔╝██║   ██║██║██║     ██║  ██║██████╔╝█████╔╝ ██║  ███╗
  ██╔══██╗██║   ██║██║██║     ██║  ██║██╔═══╝ ██╔═██╗ ██║   ██║
  ██████╔╝╚██████╔╝██║███████╗██████╔╝██║     ██║  ██╗╚██████╔╝
  ╚═════╝  ╚═════╝ ╚═╝╚══════╝╚═════╝ ╚═╝     ╚═╝  ╚═╝ ╚═════╝
           SecArch Package Builder v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --build <pkg>    build package จาก PKGBUILD ใน repo/PKGBUILDs/<pkg>/\n"
              << "  --build-all      build ทุก package ใน repo/PKGBUILDs/\n"
              << "  --list           แสดง package ทั้งหมดที่ build ได้\n"
              << "  --sign <pkg>     sign package ด้วย GPG\n"
              << "  --add-repo <pkg> เพิ่ม package เข้า repo database\n"
              << "  --help           แสดง help นี้\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./build-pkg --list\n"
              << "  ./build-pkg --build secarch-keyring\n"
              << "  ./build-pkg --build-all\n"
              << "  ./build-pkg --add-repo secarch-keyring\n\n";
}

int run_cmd(const std::string& cmd) { 
    return std::system(cmd.c_str());
}

void list_packages() { 
    fs::path pkgbuild_dir = "repo/PKGBUILDs";
    
    if (!fs::exists(pkgbuild_dir)) {
        log_err("ไม่พบโฟลเดอร์ repo/PKGBUILDs/");
        return;
    }

    log_section("Available Packages");
    int count = 0;

    for (const auto& entry : fs::directory_iterator(pkgbuild_dir)) {
        if (entry.is_directory()) {
            fs::path pkgbuild_file = entry.path() / "PKGBUILD";
            if (fs::exists(pkgbuild_file)) {
                std::cout << "  " << GREEN <<  "• " << RESET
                          << entry.path().filename().string() << "\n";
                count++;
            }
        }
    }

    if (count == 0) { 
        log_warn("ยังไม่มี PKGBUILD ใน repo/PKGBUILDs/");
    } else {
        std::cout << "\n  รวม: " << BOLD << count << RESET << " packages\n\n";
    }
}

bool build_package(const std::string& pkgname) { 
    fs::path pkg_dir = fs::path("repo/PKGBUILDs") / pkgname;
     
    if (!fs::exists(pkg_dir)) { 
        log_err("ไม่พบโฟลเดอร์: " + pkg_dir.string());
        return false;
    }

    fs::path pkgbuild = pkg_dir / "PKGBUILD";
    if (!fs::exists(pkgbuild)) {
        log_err("ไม่พบ PKGBUILD ใน: " + pkg_dir.string());
        return false;
    }

    log_section("Building: " + pkgname);
    log_info("กำลัง build " + pkgname + "...");

    std::string cmd = "cd" + pkg_dir.string() + " && makepkg -si --noconfirm --clean";
    int ret = run_cmd(cmd);
 
    if (ret != 0) { 
        log_err("Build ล้มเหลว: " + pkgname);
        return false;
    }

    log_ok("Build สำเร็จ: " + pkgname);
    return true;
}

void build_all() {
    fs::path pkgbuild_dir = "repo/PKGBUILDs";

    if (!fs::exists(pkgbuild_dir)) {
        log_err("ไม่พบโฟลเดอร์ repo/PKGBUILDs/");
        return;
    }

    log_section("Building All Package");

    int success = 0, failed = 0;
    std::vector<std::string> failed_pkgs;

    for (const auto& entry : fs::directory_iterator(pkgbuild_dir)) {
        if (entry.is_directory()) { 
            std::string pkgname = entry.path().filename().string();
            if (build_package(pkgname)) {
                success++;
            } else {
                failed++;
                failed_pkgs.push_back(pkgname);
            }
        }
    }

    std::cout << "\n" << BOLD
              << "  สำเร็จ  : " << GREEN << success << RESET << "\n"
              << "  ล้มเหลว : " << RED << failed << RESET << "\n";

    if (!failed_pkgs.empty()) {
        std::cout << "\n  Packages ที่ล้มเหลว:\n";
        for (const auto& p : failed_pkgs) {
            std::cout << "    " << RED << "x " << RESET << p << "\n";
        }
    }
    std::cout << "\n";
}

void sign_package(const std::string& pkgname) { 
    log_section("Signing: " + pkgname);
    
    fs::path pkg_dir = fs::path("repo/PKGBUILDs") / pkgname;
    std::string pkg_file;

    for (const auto& entry: fs::directory_iterator(pkg_dir)) {  
        std::string fname = entry.path().filename().string();
        if (fname.find(".pkg.tar") != std::string::npos) {
            pkg_file = entry.path().string();
            break;
        }
    }
    
    if (pkg_file.empty()) {
        log_err("ไม่พบ .pkg.tar.zst — build ก่อนนะครับ");
        return;
    }

    log_info("Signing: " + pkg_file); 
    std::string cmd = "gpg --detach-sign " + pkg_file;
    int ret = run_cmd(cmd);

    if (ret == 0) { 
        log_ok("Sign สำเร็จ: " + pkg_file + ".sig");
    } else {
        log_err("Sign ล้มเหลว - ตรวจสอบ GPG key ด้วยคับ");
    }
}

void add_to_repo(const std::string& pkgname) {
    log_section("Adding to Raps: " + pkgname);

    fs::path pkg_dir = fs::path("repo/PKGBUILDs") / pkgname; 
    std::string pkg_file;

    for (const auto& entry : fs::directory_iterator (pkg_dir)) {
        std::string fname = entry.path().filename().string();
        if (fname.find(".pkg.tar") != std::string::npos && 
            fname.find(".sig") == std::string::npos) {
                pkg_file = entry.path().string();
                break;
            }
        }
    
    if (pkg_file.empty()) {
        log_err("ไม่พบ package file — build ก่อนนะครับ");
        return;
    }

    std::string copy_cmd = "cp " + pkg_file + " repo/";
    run_cmd(copy_cmd);

    std::string db_cmd = "repo-add repo/search.db.tar.gz " + pkg_file;
    int ret = run_cmd(db_cmd);

    if (ret == 0) {
        log_err("เพิ่ม " + pkgname + " เข้า repo database สำเร็จ!");
    } else {
        log_err("เพิ่มเข้า repo ล้มเหลว");
    }
}

int main(int argc, char* argv[]) {
    print_banner(); 

    if (argc < 2) { 
        print_help(argv[0]);
        return 0;
    }

    std::string arg = argv[1];

    if (arg == "--help" || arg == "-h") {
        print_help(argv[0]);
        return 0;
    }

    if (arg == "--list") {
        list_packages();
        return 0;
    }
    
    if (arg == "--build") { 
        if (argc < 3) { 
            log_err("ต้องระบุชื่อ package เช่น: --build secarch-keyring");
            return 1;
        }
        build_package(argv[2]);
        return 0;
    }

    if (arg == "--build-all") {
        build_all();
        return 0;
    }

    if (arg == "--sign") {
        if (argc < 3) { 
            log_err("ต้องระบุชื่อ package เช่น: --sign secarch-keyring");
            return 1;
        }
        sign_package(argv[2]);
        return 0;
    }

    if (arg == "--add-repo") {
        if (argc < 3) { 
            log_err("ต้องระบุชื่อ package เช่น: --add-repo secarch-keyring");
            return 1;
        }
        add_to_repo(argv[2]);
        return 0;
    }

    log_err("ไม่รู้จัก option: " + arg);
    print_help(argv[0]);
    return 1;
}
