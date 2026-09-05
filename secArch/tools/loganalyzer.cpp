#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <iomanip>
#include <cstdlib>
#include <filesystem>
#include <regex>

namespace fs = std::filesystem;

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

struct LogEntry {
    std::string timestamp;
    std::string level;
    std::string source;
    std::string message;
};

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██╗      ██████╗  ██████╗
  ██║     ██╔═══██╗██╔════╝
  ██║     ██║   ██║██║  ███╗
  ██║     ██║   ██║██║   ██║
  ███████╗╚██████╔╝╚██████╔╝
  ╚══════╝ ╚═════╝  ╚═════╝
    SecArch Log Analyzer v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --file <log>       วิเคราะห์ไฟล์ log ที่กำหนด\n"
              << "  --auth             วิเคราะห์ /var/log/auth.log\n"
              << "  --syslog           วิเคราะห์ /var/log/syslog\n"
              << "  --ssh              แสดง SSH login attempts\n"
              << "  --bruteforce       ตรวจจับ brute force attempts\n"
              << "  --top-ips          แสดง top IPs ที่เชื่อมต่อมา\n"
              << "  --errors           แสดงเฉพาะ errors และ warnings\n"
              << "  --watch <log>      monitor log แบบ realtime\n"
              << "  --help             แสดง help\n\n";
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

void analyze_file(const std::string& path) {
    std::cout << "\n" << BOLD << CYAN << "  Log Analysis: " << path << RESET << "\n";
    print_separator();

    auto lines = read_lines(path);
    if (lines.empty()) { std::cerr << RED << "[x] " << RESET << "ไม่สามารถอ่านไฟล์: " << path << "\n"; return; }

    int errors = 0, warnings = 0, total = lines.size();
    std::map<std::string, int> ip_count;
    std::map<std::string, int> error_types;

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

void detect_ssh(const std::string& path) {
    std::cout << "\n" << BOLD << CYAN << "  SSH Login Analysis" << RESET << "\n";
    print_separator();

    auto lines = read_lines(path);
    int failed = 0, success = 0;
    std::map<std::string, int> fail_ips;
    std::vector<std::string> recent_success;

    std::regex ip_regex(R"(\b(\d{1,3}\.){3}\d{1,3}\b)");

    for (const auto& line : lines) {
        if (line.find("sshd") == std::string::npos) continue;

        if (line.find("Failed password") != std::string::npos || line.find("Invalid user") != std::string::npos) {
            failed++;
            std::sregex_iterator it(line.begin(), line.end(), ip_regex), end;
            while (it != end) { fail_ips[it->str()]++; ++it; }
        }
        if (line.find("Accepted password") != std::string::npos || line.find("Accepted publickey") != std::string::npos) {
            success++;
            if (recent_success.size() < 5) recent_success.push_back(line);
        }
    }

    std::cout << "  Failed logins  : " << RED    << failed  << RESET << "\n";
    std::cout << "  Success logins : " << GREEN  << success << RESET << "\n\n";

    if (!fail_ips.empty()) {
        std::cout << BOLD << "  Top attacker IPs:\n" << RESET;
        std::vector<std::pair<std::string,int>> sorted(fail_ips.begin(), fail_ips.end());
        std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        int shown = 0;
        for (const auto& [ip, cnt] : sorted) {
            if (++shown > 10) break;
            std::string color = (cnt > 100) ? RED : (cnt > 20) ? YELLOW : RESET;
            std::cout << "  " << color << std::left << std::setw(20) << ip << cnt << " attempts" << RESET << "\n";
        }
    }

    if (!recent_success.empty()) {
        std::cout << "\n" << BOLD << "  Recent successful logins:\n" << RESET;
        for (const auto& l : recent_success)
            std::cout << "  " << GREEN << l << RESET << "\n";
    }
    std::cout << "\n";
}

void detect_bruteforce(const std::string& path) {
    std::cout << "\n" << BOLD << CYAN << "  Brute Force Detection" << RESET << "\n";
    print_separator();

    auto lines = read_lines(path);
    std::map<std::string, int> fail_count;
    std::regex ip_regex(R"(\b(\d{1,3}\.){3}\d{1,3}\b)");

    for (const auto& line : lines) {
        std::string lower = line;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        if (lower.find("failed") == std::string::npos && lower.find("invalid") == std::string::npos) continue;
        std::sregex_iterator it(line.begin(), line.end(), ip_regex), end;
        while (it != end) { fail_count[it->str()]++; ++it; }
    }

    bool found = false;
    for (const auto& [ip, cnt] : fail_count) {
        if (cnt >= 10) {
            if (!found) { std::cout << BOLD << "  Suspected brute force IPs (>= 10 failures):\n" << RESET; found = true; }
            std::string color = (cnt > 100) ? RED : (cnt > 50) ? YELLOW : CYAN;
            std::cout << "  " << color << BOLD << std::left << std::setw(20) << ip
                      << cnt << " attempts" << RESET;
            if (cnt > 100) std::cout << RED << "  [HIGH RISK]" << RESET;
            std::cout << "\n";
        }
    }
    if (!found) std::cout << GREEN << "  ไม่พบ brute force attempts\n" << RESET;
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
    std::cout << "\n" << BOLD << CYAN << "  Watching: " << path << RESET << "\n";
    std::cout << YELLOW << "  กด Ctrl+C เพื่อหยุด\n" << RESET;
    print_separator();
    std::system(("tail -f " + path).c_str());
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }
    std::string arg = argv[1];
    if (arg == "--help"  || arg == "-h")  { print_help(argv[0]);                    return 0; }
    if (arg == "--auth")                  { detect_ssh("/var/log/auth.log");
                                            detect_bruteforce("/var/log/auth.log");  return 0; }
    if (arg == "--syslog")                { analyze_file("/var/log/syslog");         return 0; }
    if (arg == "--ssh")                   { detect_ssh("/var/log/auth.log");         return 0; }
    if (arg == "--bruteforce")            { detect_bruteforce("/var/log/auth.log");  return 0; }
    if (arg == "--errors")                { show_errors("/var/log/syslog");          return 0; }
    if (arg == "--file") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุไฟล์: --file /path/to/log\n"; return 1; }
        analyze_file(argv[2]); return 0;
    }
    if (arg == "--watch") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุไฟล์: --watch /var/log/auth.log\n"; return 1; }
        watch_log(argv[2]); return 0;
    }
    if (arg == "--top-ips") {
        std::string path = (argc >= 3) ? argv[2] : "/var/log/auth.log";
        analyze_file(path); return 0;
    }
    std::cerr << RED << "[x] " << RESET << "ไม่รู้จัก option: " << arg << "\n";
    return 1;
}