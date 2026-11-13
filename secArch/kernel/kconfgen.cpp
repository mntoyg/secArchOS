#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include <cstdlib>
#include <unistd.h>

namespace fs = std::filesystem;

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

void log_info(const std::string& m)    { std::cout << GREEN  << "[+] " << RESET << m << "\n"; }
void log_warn(const std::string& m)    { std::cout << YELLOW << "[!] " << RESET << m << "\n"; }
void log_err(const std::string& m)     { std::cerr << RED    << "[✗] " << RESET << m << "\n"; }
void log_ok(const std::string& m)      { std::cout << GREEN  << "[✓] " << RESET << BOLD << m << RESET << "\n"; }
void log_section(const std::string& m) { std::cout << "\n" << BOLD << CYAN << "══ " << m << " ══" << RESET << "\n\n"; }

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██╗  ██╗ ██████╗ ██████╗ ███╗   ██╗███████╗ ██████╗
  ██║ ██╔╝██╔════╝██╔═══██╗████╗  ██║██╔════╝██╔════╝
  █████╔╝ ██║     ██║   ██║██╔██╗ ██║█████╗  ██║  ███╗
  ██╔═██╗ ██║     ██║   ██║██║╚██╗██║██╔══╝  ██║   ██║
  ██║  ██╗╚██████╗╚██████╔╝██║ ╚████║██║     ╚██████╔╝
  ╚═╝  ╚═╝ ╚═════╝ ╚═════╝ ╚═╝  ╚═══╝╚═╝      ╚═════╝
        SecArch Kernel Config Generator v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --generate    สร้าง hardened kernel config ไปที่ kernel/config-secarch\n"
              << "  --apply       apply config ไปที่ /boot/config-$(uname -r) (ต้อง root)\n"
              << "  --show        แสดง config options ทั้งหมดที่จะใส่\n"
              << "  --diff        เปรียบเทียบ config ปัจจุบันกับ hardened config\n"
              << "  --help        แสดง help นี้\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./kconfgen --show\n"
              << "  ./kconfgen --generate\n"
              << "  sudo ./kconfgen --apply\n\n";
}

// ── Hardened kernel config options ───────────────────────────────────────────
const std::map<std::string, std::vector<std::pair<std::string,std::string>>> KERNEL_CONFIG = {
    {"Memory Protection", {
        {"CONFIG_RANDOMIZE_BASE",           "y"},   // KASLR
        {"CONFIG_RANDOMIZE_MEMORY",         "y"},   // kernel memory ASLR
        {"CONFIG_STACKPROTECTOR_STRONG",    "y"},   // stack canaries
        {"CONFIG_SLAB_FREELIST_RANDOM",     "y"},   // randomize slab freelist
        {"CONFIG_SLAB_FREELIST_HARDENED",   "y"},   // harden slab freelist
        {"CONFIG_SHUFFLE_PAGE_ALLOCATOR",   "y"},   // randomize page allocator
        {"CONFIG_PAGE_TABLE_ISOLATION",     "y"},   // KPTI (Meltdown mitigation)
        {"CONFIG_VMAP_STACK",               "y"},   // virtual mapped stacks
        {"CONFIG_INIT_ON_ALLOC_DEFAULT_ON", "y"},   // zero memory on alloc
        {"CONFIG_INIT_ON_FREE_DEFAULT_ON",  "y"},   // zero memory on free
    }},
    {"Access Control", {
        {"CONFIG_SECURITY",                 "y"},
        {"CONFIG_SECURITY_YAMA",            "y"},   // Yama LSM (ptrace scope)
        {"CONFIG_SECURITY_SELINUX",         "y"},   // SELinux
        {"CONFIG_SECURITY_APPARMOR",        "y"},   // AppArmor
        {"CONFIG_SECCOMP",                  "y"},   // seccomp filtering
        {"CONFIG_SECCOMP_FILTER",           "y"},
        {"CONFIG_STRICT_KERNEL_RWX",        "y"},   // kernel RO/NX
        {"CONFIG_STRICT_MODULE_RWX",        "y"},   // module RO/NX
    }},
    {"Network Hardening", {
        {"CONFIG_SYN_COOKIES",              "y"},   // SYN flood protection
        {"CONFIG_IP_ADVANCED_ROUTER",       "y"},
        {"CONFIG_INET_DIAG",                "n"},   // disable socket diag
        {"CONFIG_PACKET",                   "y"},
        {"CONFIG_TUN",                      "y"},   // TUN/TAP (VPN)
        {"CONFIG_NETFILTER",                "y"},   // iptables/nftables
        {"CONFIG_NF_TABLES",                "y"},
        {"CONFIG_IP_NF_IPTABLES",           "y"},
    }},
    {"Disable Dangerous Features", {
        {"CONFIG_KEXEC",                    "n"},   // ปิด kexec
        {"CONFIG_HIBERNATION",              "n"},   // ปิด hibernation
        {"CONFIG_BINFMT_MISC",              "n"},   // ปิด binfmt_misc
        {"CONFIG_LEGACY_VSYSCALL_NONE",     "y"},   // ปิด vsyscall
        {"CONFIG_ACPI_CUSTOM_METHOD",       "n"},   // ปิด ACPI custom method
        {"CONFIG_COMPAT_BRK",               "n"},   // ปิด compat brk
        {"CONFIG_DEVKMEM",                  "n"},   // ปิด /dev/kmem
        {"CONFIG_PROC_KCORE",               "n"},   // ปิด /proc/kcore
    }},
    {"Debug / Hardening Info", {
        {"CONFIG_MAGIC_SYSRQ",              "n"},   // ปิด SysRq
        {"CONFIG_KPROBES",                  "n"},   // ปิด kprobes
        {"CONFIG_FTRACE",                   "n"},   // ปิด ftrace
        {"CONFIG_BUG_ON_DATA_CORRUPTION",   "y"},   // panic on data corruption
        {"CONFIG_DEBUG_CREDENTIALS",        "y"},
        {"CONFIG_DEBUG_NOTIFIERS",          "y"},
        {"CONFIG_DEBUG_LIST",               "y"},
    }}
};

// ── แสดง config options ───────────────────────────────────────────────────────
void show_config() {
    log_section("Hardened Kernel Config Options");
    int total = 0;

    for (const auto& [section, opts] : KERNEL_CONFIG) {
        std::cout << BOLD << CYAN << "  [" << section << "]\n" << RESET;
        for (const auto& [key, val] : opts) {
            std::string color = (val == "y") ? GREEN : RED;
            std::cout << "    " << color
                      << std::left << std::setw(42) << key
                      << "= " << val << RESET << "\n";
            total++;
        }
        std::cout << "\n";
    }

    std::cout << "  รวม: " << BOLD << total << RESET << " config options\n\n";
}

// ── Generate config file ───────────────────────────────────────────────────────
void generate_config() {
    log_section("Generating Kernel Config");

    fs::path outfile = "kernel/config-secarch";
    std::ofstream file(outfile);

    if (!file.is_open()) {
        log_err("ไม่สามารถสร้างไฟล์ได้: " + outfile.string());
        return;
    }

    file << "# SecArch Hardened Kernel Configuration\n";
    file << "# Generated by kconfgen\n";
    file << "# Apply: sudo cp kernel/config-secarch /boot/config-$(uname -r)\n\n";

    for (const auto& [section, opts] : KERNEL_CONFIG) {
        file << "\n# ── " << section << " ──\n";
        for (const auto& [key, val] : opts) {
            if (val == "n") {
                file << "# " << key << " is not set\n";
            } else {
                file << key << "=" << val << "\n";
            }
        }
    }

    file.close();
    log_ok("สร้าง config สำเร็จ: " + outfile.string());
    log_info("ดู config ได้ด้วย: cat kernel/config-secarch");
}

// ── Apply config ──────────────────────────────────────────────────────────────
void apply_config() {
    if (geteuid() != 0) {
        log_err("ต้องรันด้วย root: sudo ./kconfgen --apply");
        return;
    }

    log_section("Applying Kernel Config");

    if (!fs::exists("kernel/config-secarch")) {
        log_warn("ยังไม่มี config file — กำลัง generate ก่อน...");
        generate_config();
    }

    // หา kernel version ปัจจุบัน
    FILE* fp = popen("uname -r", "r");
    char kver[64] = {};
    if (fp) { char* r = fgets(kver, sizeof(kver), fp); (void)r; pclose(fp); }
    std::string kernel_ver(kver);
    if (!kernel_ver.empty() && kernel_ver.back() == '\n')
        kernel_ver.pop_back();

    std::string dest = "/boot/config-" + kernel_ver;
    log_info("Copy config ไปที่: " + dest);

    std::string cmd = "cp kernel/config-secarch " + dest;
    int ret = std::system(cmd.c_str());

    if (ret == 0) {
        log_ok("Apply config สำเร็จ!");
        log_warn("ต้อง recompile kernel ด้วย: sudo ./build-kernel.sh");
    } else {
        log_err("Apply config ล้มเหลว");
    }
}

// ── Diff config ───────────────────────────────────────────────────────────────
void diff_config() {
    log_section("Diff: Current vs Hardened Config");

    FILE* fp = popen("uname -r", "r");
    char kver[64] = {};
    if (fp) { char* r = fgets(kver, sizeof(kver), fp); (void)r; pclose(fp); }
    std::string kernel_ver(kver);
    if (!kernel_ver.empty() && kernel_ver.back() == '\n')
        kernel_ver.pop_back();

    std::string current = "/boot/config-" + kernel_ver;
    if (!fs::exists(current)) {
        log_err("ไม่พบ current kernel config: " + current);
        return;
    }

    if (!fs::exists("kernel/config-secarch")) {
        log_warn("ยังไม่มี hardened config — generate ก่อน");
        generate_config();
    }

    log_info("เปรียบเทียบ " + current + " กับ kernel/config-secarch");
    std::string cmd = "diff " + current + " kernel/config-secarch | head -60";
    (void)std::system(cmd.c_str());
}

// ── Main ──────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    print_banner();

    if (argc < 2) { print_help(argv[0]); return 0; }

    std::string arg = argv[1];

    if (arg == "--help"     || arg == "-h") { print_help(argv[0]); return 0; }
    if (arg == "--show")                    { show_config();        return 0; }
    if (arg == "--generate")                { generate_config();    return 0; }
    if (arg == "--apply")                   { apply_config();       return 0; }
    if (arg == "--diff")                    { diff_config();        return 0; }

    log_err("ไม่รู้จัก option: " + arg);
    print_help(argv[0]);
    return 1;
}