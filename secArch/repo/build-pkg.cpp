#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <system_error>
#include <cstdlib>
#include <cctype>
#include <unistd.h>

namespace fs = std::filesystem;

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

fs::path REPO_DIR = "repo";

void log_info(const std::string& msg) { std::cout << CYAN   << "[*] " << RESET << msg << "\n"; }
void log_warn(const std::string& msg) { std::cout << YELLOW << "[!] " << RESET << msg << "\n"; }
void log_err(const std::string& msg)  { std::cerr << RED    << "[x] " << RESET << msg << "\n"; }
void log_ok(const std::string& msg)   { std::cout << GREEN  << "[+] " << RESET << BOLD << msg << RESET << "\n"; }
void log_section(const std::string& msg) {
    std::cout << "\n" << BOLD << CYAN << "== " << msg << " ==" << RESET << "\n\n";
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██████╗ ██╗   ██╗██╗██╗     ██████╗ ██████╗ ██╗  ██╗ ██████╗
  ██╔══██╗██║   ██║██║██║     ██╔══██╗██╔══██╗██║ ██╔╝██╔════╝
  ██████╔╝██║   ██║██║██║     ██║  ██║██████╔╝█████╔╝ ██║  ███╗
  ██╔══██╗██║   ██║██║██║     ██║  ██║██╔═══╝ ██╔═██╗ ██║   ██║
  ██████╔╝╚██████╔╝██║███████╗██████╔╝██║     ██║  ██╗╚██████╔╝
  ╚═════╝  ╚═════╝ ╚═╝╚══════╝╚═════╝ ╚═╝     ╚═╝  ╚═╝ ╚═════╝
           SecArch Package Builder v1.1
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --build <pkg>    build package จาก PKGBUILD ใน repo/PKGBUILDs/<pkg>/ (รันเป็น user ปกติ ไม่ใช่ root)\n"
              << "  --build-all      build ทุก package ใน repo/PKGBUILDs/\n"
              << "  --list           แสดง package ทั้งหมดที่ build ได้\n"
              << "  --sign <pkg>     sign package ด้วย GPG\n"
              << "  --add-repo <pkg> เพิ่ม package เข้า repo database (repo/secarch.db.tar.gz)\n"
              << "  --help           แสดง help นี้\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./build-pkg --list\n"
              << "  ./build-pkg --build secarch-tools\n"
              << "  ./build-pkg --add-repo secarch-tools\n\n";
}

int run_cmd(const std::string& cmd) {
    return std::system(cmd.c_str());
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

bool valid_pkgname(const std::string& name) {
    if (name.empty() || name[0] == '-' || name[0] == '.') return false;
    return std::all_of(name.begin(), name.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '+' || c == '@';
    });
}

fs::path find_repo_dir() {
    std::error_code ec;
    if (fs::exists(fs::path("repo") / "PKGBUILDs", ec)) return "repo";
    fs::path exe = fs::read_symlink("/proc/self/exe", ec);
    if (!ec) {
        fs::path cand = exe.parent_path().parent_path() / "repo";
        if (fs::exists(cand / "PKGBUILDs", ec)) return cand;
    }
    return "repo";
}

fs::path pkgbuilds_dir() { return REPO_DIR / "PKGBUILDs"; }

std::string find_pkg_file(const fs::path& dir) {
    std::vector<std::string> found;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        std::string fname = entry.path().filename().string();
        if (fname.find(".pkg.tar") != std::string::npos && fname.size() > 4 &&
            fname.compare(fname.size() - 4, 4, ".sig") != 0) {
            found.push_back(entry.path().string());
        }
    }
    if (found.empty()) return "";
    std::sort(found.begin(), found.end());
    return found.back();
}

void list_packages() {
    fs::path dir = pkgbuilds_dir();

    if (!fs::exists(dir)) {
        log_err("ไม่พบโฟลเดอร์ " + dir.string());
        return;
    }

    log_section("Available Packages");
    std::vector<std::string> names;

    for (const auto& entry : fs::directory_iterator(dir)) {
        if (entry.is_directory() && fs::exists(entry.path() / "PKGBUILD"))
            names.push_back(entry.path().filename().string());
    }
    std::sort(names.begin(), names.end());

    if (names.empty()) {
        log_warn("ยังไม่มี PKGBUILD ใน " + dir.string());
        return;
    }
    for (const auto& n : names)
        std::cout << "  " << GREEN << "- " << RESET << n << "\n";
    std::cout << "\n  รวม: " << BOLD << names.size() << RESET << " packages\n\n";
}

bool build_package(const std::string& pkgname) {
    if (!valid_pkgname(pkgname)) {
        log_err("ชื่อ package ไม่ถูกต้อง: " + pkgname);
        return false;
    }

    fs::path pkg_dir = pkgbuilds_dir() / pkgname;

    if (!fs::exists(pkg_dir / "PKGBUILD")) {
        log_err("ไม่พบ PKGBUILD ใน: " + pkg_dir.string());
        return false;
    }

    if (geteuid() == 0) {
        log_err("makepkg ไม่อนุญาตให้รันด้วย root — รันเป็น user ปกติที่ใช้ sudo ได้");
        return false;
    }

    if (run_cmd("command -v makepkg >/dev/null 2>&1") != 0) {
        log_err("ไม่พบ makepkg (pacman -S base-devel)");
        return false;
    }

    log_section("Building: " + pkgname);
    log_info("กำลัง build " + pkgname + "...");

    int ret = run_cmd("cd " + shell_quote(pkg_dir.string()) + " && makepkg -sf --noconfirm --clean");

    if (ret != 0) {
        log_err("Build ล้มเหลว: " + pkgname);
        return false;
    }

    log_ok("Build สำเร็จ: " + pkgname);
    return true;
}

bool build_all() {
    fs::path dir = pkgbuilds_dir();

    if (!fs::exists(dir)) {
        log_err("ไม่พบโฟลเดอร์ " + dir.string());
        return false;
    }

    log_section("Building All Packages");

    int success = 0;
    std::vector<std::string> failed_pkgs;
    std::vector<std::string> names;

    for (const auto& entry : fs::directory_iterator(dir)) {
        if (entry.is_directory() && fs::exists(entry.path() / "PKGBUILD"))
            names.push_back(entry.path().filename().string());
    }
    std::sort(names.begin(), names.end());

    for (const auto& pkgname : names) {
        if (build_package(pkgname)) success++;
        else failed_pkgs.push_back(pkgname);
    }

    std::cout << "\n" << BOLD
              << "  สำเร็จ  : " << GREEN << success << RESET << "\n"
              << "  ล้มเหลว : " << RED << failed_pkgs.size() << RESET << "\n";

    if (!failed_pkgs.empty()) {
        std::cout << "\n  Packages ที่ล้มเหลว:\n";
        for (const auto& p : failed_pkgs)
            std::cout << "    " << RED << "x " << RESET << p << "\n";
    }
    std::cout << "\n";
    return failed_pkgs.empty();
}

bool sign_package(const std::string& pkgname) {
    if (!valid_pkgname(pkgname)) {
        log_err("ชื่อ package ไม่ถูกต้อง: " + pkgname);
        return false;
    }

    log_section("Signing: " + pkgname);

    std::string pkg_file = find_pkg_file(pkgbuilds_dir() / pkgname);
    if (pkg_file.empty()) {
        log_err("ไม่พบ .pkg.tar.zst — build ก่อน");
        return false;
    }

    log_info("Signing: " + pkg_file);
    if (run_cmd("gpg --detach-sign --yes " + shell_quote(pkg_file)) != 0) {
        log_err("Sign ล้มเหลว — ตรวจสอบ GPG key");
        return false;
    }

    log_ok("Sign สำเร็จ: " + pkg_file + ".sig");
    return true;
}

bool add_to_repo(const std::string& pkgname) {
    if (!valid_pkgname(pkgname)) {
        log_err("ชื่อ package ไม่ถูกต้อง: " + pkgname);
        return false;
    }

    log_section("Adding to Repo: " + pkgname);

    std::string pkg_file = find_pkg_file(pkgbuilds_dir() / pkgname);
    if (pkg_file.empty()) {
        log_err("ไม่พบ package file — build ก่อน");
        return false;
    }

    if (run_cmd("command -v repo-add >/dev/null 2>&1") != 0) {
        log_err("ไม่พบ repo-add (pacman -S pacman)");
        return false;
    }

    std::error_code ec;
    fs::path src = pkg_file;
    fs::path dest = REPO_DIR / src.filename();
    fs::copy_file(src, dest, fs::copy_options::overwrite_existing, ec);
    if (ec) {
        log_err("คัดลอกไป " + REPO_DIR.string() + " ไม่สำเร็จ: " + ec.message());
        return false;
    }
    fs::path sig = src;
    sig += ".sig";
    if (fs::exists(sig)) {
        fs::path sig_dest = REPO_DIR / sig.filename();
        fs::copy_file(sig, sig_dest, fs::copy_options::overwrite_existing, ec);
    }

    fs::path db = REPO_DIR / "secarch.db.tar.gz";
    int ret = run_cmd("repo-add " + shell_quote(db.string()) + " " + shell_quote(dest.string()));

    if (ret != 0) {
        log_err("เพิ่มเข้า repo ล้มเหลว");
        return false;
    }

    log_ok("เพิ่ม " + pkgname + " เข้า repo database สำเร็จ");
    return true;
}

int main(int argc, char* argv[]) {
    print_banner();
    REPO_DIR = find_repo_dir();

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
            log_err("ต้องระบุชื่อ package เช่น: --build secarch-tools");
            return 1;
        }
        return build_package(argv[2]) ? 0 : 1;
    }

    if (arg == "--build-all") {
        return build_all() ? 0 : 1;
    }

    if (arg == "--sign") {
        if (argc < 3) {
            log_err("ต้องระบุชื่อ package เช่น: --sign secarch-tools");
            return 1;
        }
        return sign_package(argv[2]) ? 0 : 1;
    }

    if (arg == "--add-repo") {
        if (argc < 3) {
            log_err("ต้องระบุชื่อ package เช่น: --add-repo secarch-tools");
            return 1;
        }
        return add_to_repo(argv[2]) ? 0 : 1;
    }

    log_err("ไม่รู้จัก option: " + arg);
    print_help(argv[0]);
    return 1;
}
