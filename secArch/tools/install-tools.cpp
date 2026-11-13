// =============================================================================
//  SecArch — install-tools.cpp
//  C++ tool สำหรับติดตั้ง security tools ทั้งหมดในระบบ
//  Compile : g++ -std=c++17 -o bin/install-tools tools/install-tools.cpp
//  Usage   : sudo ./bin/install-tools [--category <name>] [--list] [--help]
// =============================================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

namespace fs = std::filesystem;

// ── ANSI Colors ───────────────────────────────────────────────────────────────
const std::string RED     = "\033[0;31m";
const std::string GREEN   = "\033[0;32m";
const std::string YELLOW  = "\033[1;33m";
const std::string CYAN    = "\033[0;36m";
const std::string BOLD    = "\033[1m";
const std::string RESET   = "\033[0m";

// ── Tool categories และ packages ─────────────────────────────────────────────
const std::map<std::string, std::vector<std::string>> TOOL_CATEGORIES = {
    {"recon", {
        "nmap", "masscan", "whois", "dnsutils", "theharvester",
        "netdiscover", "arp-scan", "fierce"
    }},
    {"web", {
        "burpsuite", "sqlmap", "nikto", "gobuster", "ffuf",
        "wfuzz", "dirb", "whatweb"
    }},
    {"exploitation", {
        "metasploit", "exploitdb", "searchsploit",
        "beef-xss", "msfpc"
    }},
    {"wireless", {
        "aircrack-ng", "kismet", "hostapd-wpe",
        "reaver", "bully", "wifite2"
    }},
    {"password", {
        "hashcat", "john", "hydra", "wordlists",
        "crunch", "medusa", "ncrack"
    }},
    {"forensics", {
        "autopsy", "volatility3", "binwalk", "foremost",
        "sleuthkit", "exiftool", "testdisk"
    }},
    {"reveng", {
        "ghidra", "radare2", "gdb", "pwndbg",
        "pwntools", "ltrace", "strace"
    }},
    {"network", {
        "wireshark", "tcpdump", "netcat", "openvpn",
        "ncat", "socat", "proxychains-ng"
    }},
    {"crypto", {
        "openssl", "gpg", "hashid", "fcrackzip",
        "steghide", "stegseek"
    }},
    {"utils", {
        "tmux", "fastfetch", "bat", "fd", "ripgrep",
        "htop", "curl", "wget", "git", "vim"
    }}
};

// ── Helper functions ──────────────────────────────────────────────────────────
void log_info(const std::string& msg) {
    std::cout << GREEN << "[+] " << RESET << msg << std::endl;
}

void log_warn(const std::string& msg) {
    std::cout << YELLOW << "[!] " << RESET << msg << std::endl;
}

void log_err(const std::string& msg) {
    std::cerr << RED << "[✗] " << RESET << msg << std::endl;
}

void log_section(const std::string& msg) {
    std::cout << "\n" << BOLD << CYAN << "══ " << msg << " ══" << RESET << "\n" << std::endl;
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██████╗ ███████╗ ██████╗ █████╗ ██████╗  ██████╗██╗  ██╗
  ██╔════╝██╔════╝██╔════╝██╔══██╗██╔══██╗██╔════╝██║  ██║
  ███████╗█████╗  ██║     ███████║██████╔╝██║     ███████║
  ╚════██║██╔══╝  ██║     ██╔══██║██╔══██╗██║     ██╔══██║
  ███████║███████╗╚██████╗██║  ██║██║  ██║╚██████╗██║  ██║
  ╚══════╝╚══════╝ ╚═════╝╚═╝  ╚═╝╚═╝  ╚═╝ ╚═════╝╚═╝  ╚═╝
           Security Tools Installer v1.0
)" << RESET << std::endl;
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:" << RESET << "\n"
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --list                  แสดง tool ทั้งหมดแยกตาม category\n"
              << "  --category <name>       ติดตั้งเฉพาะ category ที่ระบุ\n"
              << "  --install-all           ติดตั้งทุก tool ทั้งหมด\n"
              << "  --check                 เช็คว่า tool ไหนติดตั้งแล้วบ้าง\n"
              << "  --help                  แสดง help นี้\n\n"
              << BOLD << "Categories:\n" << RESET;
    for (const auto& [cat, _] : TOOL_CATEGORIES) {
        std::cout << "  " << CYAN << cat << RESET << "\n";
    }
    std::cout << "\n" << BOLD << "Examples:\n" << RESET
              << "  sudo ./install-tools --install-all\n"
              << "  sudo ./install-tools --category recon\n"
              << "  ./install-tools --list\n"
              << "  ./install-tools --check\n\n";
}

// ── เช็คว่า root หรือเปล่า ────────────────────────────────────────────────────
bool is_root() {
    return (geteuid() == 0);
}

// ── รัน shell command ─────────────────────────────────────────────────────────
int run_cmd(const std::string& cmd) {
    return std::system(cmd.c_str());
}

// ── เช็คว่า package ติดตั้งแล้วหรือยัง ──────────────────────────────────────
bool is_installed(const std::string& pkg) {
    std::string cmd = "pacman -Qi " + pkg + " > /dev/null 2>&1";
    return (run_cmd(cmd) == 0);
}

// ── ติดตั้ง packages ──────────────────────────────────────────────────────────
void install_packages(const std::vector<std::string>& packages) {
    std::vector<std::string> to_install;

    for (const auto& pkg : packages) {
        if (is_installed(pkg)) {
            log_warn(pkg + " ติดตั้งแล้ว — ข้ามไป");
        } else {
            to_install.push_back(pkg);
        }
    }

    if (to_install.empty()) {
        log_info("ทุก package ติดตั้งแล้วทั้งหมด!");
        return;
    }

    // สร้าง package list string
    std::string pkg_list;
    for (const auto& pkg : to_install) {
        pkg_list += pkg + " ";
    }

    log_info("กำลังติดตั้ง: " + pkg_list);
    std::string cmd = "pacman -S --noconfirm --needed " + pkg_list;
    int ret = run_cmd(cmd);

    if (ret != 0) {
        log_warn("pacman failed — ลอง yay (AUR)...");
        cmd = "yay -S --noconfirm --needed " + pkg_list;
        ret = run_cmd(cmd);
        if (ret != 0) {
            log_err("ติดตั้งล้มเหลว: " + pkg_list);
        }
    }
}

// ── ติดตั้งตาม category ───────────────────────────────────────────────────────
void install_category(const std::string& category) {
    auto it = TOOL_CATEGORIES.find(category);
    if (it == TOOL_CATEGORIES.end()) {
        log_err("ไม่พบ category: " + category);
        std::cout << "Categories ที่มี: ";
        for (const auto& [cat, _] : TOOL_CATEGORIES) {
            std::cout << cat << " ";
        }
        std::cout << std::endl;
        return;
    }

    log_section("Installing: " + category);
    install_packages(it->second);
    log_info("ติดตั้ง " + category + " เสร็จแล้ว ✓");
}

bool bootstrap_blackarch() {
    char tmpl[] = "/tmp/secarch-strap-XXXXXX";
    if (!mkdtemp(tmpl)) {
        log_err("สร้างโฟลเดอร์ชั่วคราวไม่สำเร็จ");
        return false;
    }
    const std::string dir = tmpl;
    const std::string script = dir + "/strap.sh";

    bool ok = false;
    if (run_cmd("curl -fsSL -o " + script + " https://blackarch.org/strap.sh") != 0) {
        log_err("ดาวน์โหลด strap.sh ไม่สำเร็จ");
    } else {
        run_cmd("sha1sum " + script);
        log_warn("เทียบ sha1 ด้านบนกับค่าที่ https://blackarch.org/downloads.html ก่อนรัน");
        std::cout << "พิมพ์ 'yes' เพื่อรัน strap.sh: ";
        std::string answer;
        std::getline(std::cin, answer);
        if (answer != "yes") {
            log_warn("ยกเลิก");
        } else if (run_cmd("bash " + script) != 0 || run_cmd("pacman -Syy --noconfirm") != 0) {
            log_err("เพิ่ม BlackArch repo ไม่สำเร็จ");
        } else {
            ok = true;
        }
    }
    run_cmd("rm -rf " + dir);
    return ok;
}

// ── ติดตั้งทุก tool ───────────────────────────────────────────────────────────
void install_all() {
    log_section("Installing ALL Security Tools");
    log_warn("จะติดตั้ง tools ทั้งหมด อาจใช้เวลานาน...");

    // ตรวจสอบ BlackArch repo ก่อน
    std::ifstream pacman_conf("/etc/pacman.conf");
    std::string content((std::istreambuf_iterator<char>(pacman_conf)),
                         std::istreambuf_iterator<char>());
    if (content.find("blackarch") == std::string::npos) {
        log_warn("ไม่พบ BlackArch repo — ต้องเพิ่มด้วย strap.sh");
        if (!bootstrap_blackarch()) {
            log_err("ข้ามการเพิ่ม BlackArch repo — ยกเลิกการติดตั้งทั้งหมด");
            return;
        }
    }

    int total = 0;
    for (const auto& [cat, tools] : TOOL_CATEGORIES) {
        log_section("Category: " + cat);
        install_packages(tools);
        total += tools.size();
    }

    std::cout << "\n" << GREEN << BOLD
              << "  ✓ ติดตั้ง tools ทั้งหมดเสร็จแล้ว! (" << total << " packages)"
              << RESET << "\n\n";
}

// ── แสดง tool list ────────────────────────────────────────────────────────────
void list_tools() {
    log_section("SecArch Security Tools");

    for (const auto& [cat, tools] : TOOL_CATEGORIES) {
        std::cout << BOLD << CYAN << "  [" << cat << "]" << RESET << "\n";
        for (const auto& tool : tools) {
            std::cout << "    • " << tool << "\n";
        }
        std::cout << "\n";
    }
}

// ── เช็ค installed tools ──────────────────────────────────────────────────────
void check_tools() {
    log_section("Checking Installed Tools");

    int installed = 0;
    int missing   = 0;

    for (const auto& [cat, tools] : TOOL_CATEGORIES) {
        std::cout << BOLD << CYAN << "\n  [" << cat << "]" << RESET << "\n";
        for (const auto& tool : tools) {
            if (is_installed(tool)) {
                std::cout << "    " << GREEN << "✓ " << RESET << tool << "\n";
                installed++;
            } else {
                std::cout << "    " << RED << "✗ " << RESET << tool << "\n";
                missing++;
            }
        }
    }

    std::cout << "\n" << BOLD
              << "  ติดตั้งแล้ว : " << GREEN << installed << RESET << "\n"
              << "  ยังไม่ได้ติดตั้ง : " << RED << missing << RESET << "\n\n";
}

// ── Main ──────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    print_banner();

    // ไม่มี argument — แสดง help
    if (argc < 2) {
        print_help(argv[0]);
        return 0;
    }

    std::string arg = argv[1];

    // --help
    if (arg == "--help" || arg == "-h") {
        print_help(argv[0]);
        return 0;
    }

    // --list ไม่ต้อง root
    if (arg == "--list") {
        list_tools();
        return 0;
    }

    // --check ไม่ต้อง root
    if (arg == "--check") {
        check_tools();
        return 0;
    }

    // คำสั่งที่เหลือต้อง root
    if (!is_root()) {
        log_err("ต้องรันด้วย root (sudo ./install-tools ...)");
        return 1;
    }

    // --install-all
    if (arg == "--install-all") {
        install_all();
        return 0;
    }

    // --category <name>
    if (arg == "--category") {
        if (argc < 3) {
            log_err("ต้องระบุชื่อ category เช่น: --category recon");
            return 1;
        }
        install_category(argv[2]);
        return 0;
    }

    log_err("ไม่รู้จัก option: " + arg);
    print_help(argv[0]);
    return 1;
}   