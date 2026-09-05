#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include <cstdlib>
#include <array>
#include <memory>
#include <chrono>
#include <iomanip>
#include <ctime>

namespace fs = std::filesystem;

// ── ANSI Colors ───────────────────────────────────────────────────────────────
const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

// ── Tool categories ───────────────────────────────────────────────────────────
const std::map<std::string, std::vector<std::string>> TOOLS = {
    {"recon",       {"nmap","masscan","whois","theharvester","netdiscover","arp-scan"}},
    {"web",         {"sqlmap","nikto","gobuster","ffuf","wfuzz","whatweb","burpsuite"}},
    {"exploitation",{"metasploit","searchsploit","beef-xss"}},
    {"wireless",    {"aircrack-ng","kismet","reaver","wifite2","bully"}},
    {"password",    {"hashcat","john","hydra","crunch","medusa"}},
    {"forensics",   {"binwalk","foremost","volatility3","exiftool","testdisk"}},
    {"reveng",      {"ghidra","radare2","gdb","ltrace","strace"}},
    {"network",     {"wireshark","tcpdump","ncat","socat","proxychains-ng"}},
    {"crypto",      {"openssl","gpg","hashid","steghide","fcrackzip"}},
    {"utils",       {"tmux","git","curl","wget","vim","htop","bat"}}
};

// ── Struct เก็บผลสแกน ─────────────────────────────────────────────────────────
struct ToolStatus {
    std::string name;
    std::string category;
    bool        installed;
    std::string version;
    std::string path;
};

// ── Helper functions ──────────────────────────────────────────────────────────
void log_info(const std::string& msg) {
    std::cout << GREEN << "[+] " << RESET << msg << "\n";
}

void log_warn(const std::string& msg) {
    std::cout << YELLOW << "[!] " << RESET << msg << "\n";
}

void log_err(const std::string& msg) {
    std::cerr << RED << "[✗] " << RESET << msg << "\n";
}

void log_section(const std::string& msg) {
    std::cout << "\n" << BOLD << CYAN << "══ " << msg << " ══" << RESET << "\n\n";
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ████████╗ ██████╗  ██████╗ ██╗     ███████╗
     ██╔══╝██╔═══██╗██╔═══██╗██║     ██╔════╝
     ██║   ██║   ██║██║   ██║██║     ███████╗
     ██║   ██║   ██║██║   ██║██║     ╚════██║
     ██║   ╚██████╔╝╚██████╔╝███████╗███████║
     ╚═╝    ╚═════╝  ╚═════╝ ╚══════╝╚══════╝
        SecArch Tool Scanner v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --scan         สแกน tools ทั้งหมดในระบบ\n"
              << "  --missing      แสดงเฉพาะ tools ที่ยังไม่ได้ติดตั้ง\n"
              << "  --report       สร้าง report ไฟล์ (scan-report.txt)\n"
              << "  --category <n> สแกนเฉพาะ category\n"
              << "  --help         แสดง help นี้\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./toolscanner --scan\n"
              << "  ./toolscanner --missing\n"
              << "  ./toolscanner --category recon\n"
              << "  ./toolscanner --report\n\n";
}

// ── รัน command แล้วรับ output กลับมา ─────────────────────────────────────────
std::string exec(const std::string& cmd) {
    std::array<char, 256> buffer;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(
        popen((cmd + " 2>/dev/null").c_str(), "r"), pclose
    );
    if (!pipe) return "";
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    // ตัด newline ท้าย
    if (!result.empty() && result.back() == '\n')
        result.pop_back();
    return result;
}

// ── หา path ของ tool ──────────────────────────────────────────────────────────
std::string find_path(const std::string& tool) {
    return exec("which " + tool);
}

// ── ดึง version ของ tool ──────────────────────────────────────────────────────
std::string get_version(const std::string& tool) {
    // ลอง --version ก่อน
    std::string ver = exec(tool + " --version 2>&1 | head -1");
    if (!ver.empty()) return ver.substr(0, 40);

    // ลอง -V
    ver = exec(tool + " -V 2>&1 | head -1");
    if (!ver.empty()) return ver.substr(0, 40);

    // ลอง pacman
    ver = exec("pacman -Qi " + tool + " 2>/dev/null | grep Version | awk '{print $3}'");
    if (!ver.empty()) return ver;

    return "unknown";
}

// ── เช็คว่า tool ติดตั้งแล้วไหม ──────────────────────────────────────────────
bool check_installed(const std::string& tool) {
    // เช็คจาก which ก่อน
    std::string path = exec("which " + tool);
    if (!path.empty()) return true;

    // เช็คจาก pacman
    int ret = std::system(("pacman -Qi " + tool + " > /dev/null 2>&1").c_str());
    return (ret == 0);
}

// ── สแกน tools ทั้งหมด ────────────────────────────────────────────────────────
std::vector<ToolStatus> scan_all() {
    std::vector<ToolStatus> results;

    for (const auto& [cat, tools] : TOOLS) {
        for (const auto& tool : tools) {
            ToolStatus ts;
            ts.name      = tool;
            ts.category  = cat;
            ts.installed = check_installed(tool);
            if (ts.installed) {
                ts.path    = find_path(tool);
                ts.version = get_version(tool);
            } else {
                ts.path    = "-";
                ts.version = "-";
            }
            results.push_back(ts);
        }
    }

    return results;
}

// ── สแกนเฉพาะ category ───────────────────────────────────────────────────────
std::vector<ToolStatus> scan_category(const std::string& category) {
    std::vector<ToolStatus> results;

    auto it = TOOLS.find(category);
    if (it == TOOLS.end()) {
        log_err("ไม่พบ category: " + category);
        return results;
    }

    for (const auto& tool : it->second) {
        ToolStatus ts;
        ts.name      = tool;
        ts.category  = category;
        ts.installed = check_installed(tool);
        if (ts.installed) {
            ts.path    = find_path(tool);
            ts.version = get_version(tool);
        } else {
            ts.path    = "-";
            ts.version = "-";
        }
        results.push_back(ts);
    }

    return results;
}

// ── แสดงผลสแกน ────────────────────────────────────────────────────────────────
void print_results(const std::vector<ToolStatus>& results, bool missing_only = false) {
    std::string current_cat;
    int installed = 0, total = 0;

    for (const auto& ts : results) {
        if (missing_only && ts.installed) continue;

        // แสดง category header
        if (ts.category != current_cat) {
            current_cat = ts.category;
            std::cout << "\n" << BOLD << CYAN
                      << "  [" << current_cat << "]"
                      << RESET << "\n";
        }

        // แสดงสถานะ tool
        if (ts.installed) {
            std::cout << "    " << GREEN << "✓ " << RESET
                      << std::left << std::setw(20) << ts.name
                      << YELLOW << ts.path << RESET << "\n";
            installed++;
        } else {
            std::cout << "    " << RED << "✗ " << RESET
                      << ts.name << "\n";
        }
        total++;
    }

    // สรุป
    std::cout << "\n" << BOLD
              << "  ════════════════════════════════\n"
              << "  ติดตั้งแล้ว  : " << GREEN << installed << RESET << " / " << total << "\n"
              << "  ขาด         : " << RED << (total - installed) << RESET << " tools\n"
              << "  ════════════════════════════════\n\n" << RESET;
}

// ── สร้าง report ไฟล์ ─────────────────────────────────────────────────────────
void save_report(const std::vector<ToolStatus>& results) {
    // ชื่อไฟล์พร้อม timestamp
    auto now     = std::chrono::system_clock::now();
    auto t       = std::chrono::system_clock::to_time_t(now);
    std::ostringstream filename;
    filename << "scan-report-" << std::put_time(std::localtime(&t), "%Y%m%d-%H%M%S") << ".txt";

    std::ofstream file(filename.str());
    if (!file.is_open()) {
        log_err("ไม่สามารถสร้างไฟล์ report ได้");
        return;
    }

    int installed = 0, total = 0;
    file << "SecArch Tool Scanner Report\n";
    file << "Generated: " << std::put_time(std::localtime(&t), "%Y-%m-%d %H:%M:%S") << "\n";
    file << std::string(50, '=') << "\n\n";

    std::string current_cat;
    for (const auto& ts : results) {
        if (ts.category != current_cat) {
            current_cat = ts.category;
            file << "\n[" << current_cat << "]\n";
        }
        file << (ts.installed ? "  [✓] " : "  [✗] ")
             << std::left << std::setw(20) << ts.name;
        if (ts.installed) {
            file << "  " << ts.path;
        }
        file << "\n";

        if (ts.installed) installed++;
        total++;
    }

    file << "\n" << std::string(50, '=') << "\n";
    file << "Installed : " << installed << " / " << total << "\n";
    file << "Missing   : " << (total - installed) << " tools\n";
    file.close();

    log_info("บันทึก report ไปที่: " + filename.str());
}

// ── Main ──────────────────────────────────────────────────────────────────────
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

    if (arg == "--scan") {
        log_section("Scanning All Tools");
        log_info("กำลังสแกน... อาจใช้เวลาสักครู่");
        auto results = scan_all();
        print_results(results);
        return 0;
    }

    if (arg == "--missing") {
        log_section("Missing Tools");
        auto results = scan_all();
        print_results(results, true);
        return 0;
    }

    if (arg == "--report") {
        log_section("Generating Report");
        log_info("กำลังสแกนและสร้าง report...");
        auto results = scan_all();
        print_results(results);
        save_report(results);
        return 0;
    }

    if (arg == "--category") {
        if (argc < 3) {
            log_err("ต้องระบุชื่อ category เช่น: --category recon");
            return 1;
        }
        log_section("Scanning Category: " + std::string(argv[2]));
        auto results = scan_category(argv[2]);
        print_results(results);
        return 0;
    }

    log_err("ไม่รู้จัก option: " + arg);
    print_help(argv[0]);
    return 1;
}