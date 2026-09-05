#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <array>
#include <memory>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <iomanip>

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

struct Host {
    std::string ip;
    std::string hostname;
    std::string mac;
    std::string vendor;
    bool        alive;
};

struct PortResult {
    int         port;
    std::string state;
    std::string service;
    std::string version;
};

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ███╗   ██╗███████╗████████╗███████╗ ██████╗ █████╗ ███╗   ██╗
  ████╗  ██║██╔════╝╚══██╔══╝██╔════╝██╔════╝██╔══██╗████╗  ██║
  ██╔██╗ ██║█████╗     ██║   ███████╗██║     ███████║██╔██╗ ██║
  ██║╚██╗██║██╔══╝     ██║   ╚════██║██║     ██╔══██║██║╚██╗██║
  ██║ ╚████║███████╗   ██║   ███████║╚██████╗██║  ██║██║ ╚████║
  ╚═╝  ╚═══╝╚══════╝   ╚═╝   ╚══════╝ ╚═════╝╚═╝  ╚═╝╚═╝  ╚═══╝
           SecArch Network Scanner v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --discover <range>    ค้นหา hosts ใน network (เช่น 192.168.1.0/24)\n"
              << "  --portscan <ip>       สแกน ports ของ host\n"
              << "  --fullscan <ip>       สแกน ports + service + version\n"
              << "  --quick <ip>          quick scan top 100 ports\n"
              << "  --vuln <ip>           สแกนหา vulnerabilities\n"
              << "  --os <ip>             ตรวจจับ OS\n"
              << "  --help                แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  sudo ./netscanner --discover 192.168.1.0/24\n"
              << "  sudo ./netscanner --portscan 192.168.1.1\n"
              << "  sudo ./netscanner --fullscan 192.168.1.1\n"
              << "  sudo ./netscanner --vuln 192.168.1.1\n\n";
}

std::string exec(const std::string& cmd) {
    std::array<char, 512> buf;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "";
    while (fgets(buf.data(), buf.size(), pipe.get()) != nullptr)
        result += buf.data();
    return result;
}

void print_separator(char c = '-', int len = 60) {
    std::cout << CYAN << std::string(len, c) << RESET << "\n";
}

void discover_hosts(const std::string& range) {
    std::cout << "\n" << BOLD << CYAN << "  Network Discovery: " << range << RESET << "\n";
    print_separator();
    std::cout << YELLOW << "  [*] Scanning..." << RESET << "\n\n";

    std::string cmd = "sudo nmap -sn --open " + range + " 2>/dev/null";
    std::string output = exec(cmd);

    std::vector<Host> hosts;
    std::istringstream ss(output);
    std::string line;
    Host current;

    while (std::getline(ss, line)) {
        if (line.find("Nmap scan report for") != std::string::npos) {
            if (!current.ip.empty()) hosts.push_back(current);
            current = Host();
            current.alive = true;
            size_t paren = line.find('(');
            if (paren != std::string::npos) {
                current.hostname = line.substr(21, paren - 22);
                current.ip = line.substr(paren + 1, line.size() - paren - 2);
            } else {
                current.ip = line.substr(21);
                if (!current.ip.empty() && current.ip.back() == '\n')
                    current.ip.pop_back();
            }
        }
        if (line.find("MAC Address:") != std::string::npos) {
            size_t mac_start = line.find("MAC Address: ") + 13;
            size_t paren = line.find('(', mac_start);
            if (paren != std::string::npos) {
                current.mac    = line.substr(mac_start, paren - mac_start - 1);
                current.vendor = line.substr(paren + 1, line.find(')') - paren - 1);
            }
        }
    }
    if (!current.ip.empty()) hosts.push_back(current);

    std::cout << "  " << BOLD << std::left
              << std::setw(18) << "IP"
              << std::setw(25) << "Hostname"
              << std::setw(20) << "MAC"
              << "Vendor" << RESET << "\n";
    print_separator();

    for (const auto& h : hosts) {
        std::cout << "  " << GREEN << std::setw(18) << h.ip << RESET
                  << std::setw(25) << (h.hostname.empty() ? "-" : h.hostname)
                  << std::setw(20) << (h.mac.empty() ? "-" : h.mac)
                  << h.vendor << "\n";
    }

    print_separator();
    std::cout << "\n  " << BOLD << "พบ " << GREEN << hosts.size() << RESET << BOLD << " hosts\n\n" << RESET;
}

void port_scan(const std::string& ip, bool full = false) {
    std::cout << "\n" << BOLD << CYAN << "  Port Scan: " << ip << RESET << "\n";
    print_separator();
    std::cout << YELLOW << "  [*] Scanning ports..." << RESET << "\n\n";

    std::string flags = full ? "-sV -sC -O --open" : "-sV --open --top-ports 1000";
    std::string cmd = "sudo nmap " + flags + " " + ip + " 2>/dev/null";
    std::string output = exec(cmd);

    std::istringstream ss(output);
    std::string line;
    bool in_ports = false;

    std::cout << "  " << BOLD << std::left
              << std::setw(10) << "Port"
              << std::setw(10) << "State"
              << std::setw(15) << "Service"
              << "Version" << RESET << "\n";
    print_separator();

    while (std::getline(ss, line)) {
        if (line.find("PORT") != std::string::npos && line.find("STATE") != std::string::npos) {
            in_ports = true; continue;
        }
        if (in_ports && line.empty()) { in_ports = false; continue; }
        if (in_ports && !line.empty()) {
            std::istringstream ls(line);
            std::string port, state, service, version;
            ls >> port >> state >> service;
            std::getline(ls, version);
            if (!version.empty() && version[0] == ' ') version = version.substr(1);

            std::string color = (state == "open") ? GREEN : YELLOW;
            std::cout << "  " << color << std::setw(10) << port << RESET
                      << std::setw(10) << state
                      << std::setw(15) << service
                      << version << "\n";
        }
        if (line.find("OS details:") != std::string::npos || line.find("Running:") != std::string::npos)
            std::cout << "\n  " << BOLD << CYAN << line << RESET << "\n";
    }
    print_separator();
    std::cout << "\n";
}

void quick_scan(const std::string& ip) {
    std::cout << "\n" << BOLD << CYAN << "  Quick Scan: " << ip << RESET << "\n";
    print_separator();
    std::string cmd = "nmap --top-ports 100 --open " + ip + " 2>/dev/null";
    std::string output = exec(cmd);
    std::istringstream ss(output);
    std::string line;
    bool in_ports = false;
    while (std::getline(ss, line)) {
        if (line.find("PORT") != std::string::npos && line.find("STATE") != std::string::npos) { in_ports = true; continue; }
        if (in_ports && line.empty()) break;
        if (in_ports) std::cout << "  " << GREEN << line << RESET << "\n";
    }
    print_separator();
    std::cout << "\n";
}

void vuln_scan(const std::string& ip) {
    std::cout << "\n" << BOLD << CYAN << "  Vulnerability Scan: " << ip << RESET << "\n";
    print_separator();
    std::cout << YELLOW << "  [*] Running vuln scripts... (อาจใช้เวลา)" << RESET << "\n\n";
    std::string cmd = "sudo nmap --script vuln --open " + ip + " 2>/dev/null";
    std::string output = exec(cmd);
    std::istringstream ss(output);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.find("VULNERABLE") != std::string::npos)
            std::cout << "  " << RED << BOLD << line << RESET << "\n";
        else if (line.find("|") != std::string::npos)
            std::cout << "  " << YELLOW << line << RESET << "\n";
        else if (!line.empty())
            std::cout << "  " << line << "\n";
    }
    print_separator();
    std::cout << "\n";
}

void os_detect(const std::string& ip) {
    std::cout << "\n" << BOLD << CYAN << "  OS Detection: " << ip << RESET << "\n";
    print_separator();
    std::string cmd = "sudo nmap -O " + ip + " 2>/dev/null";
    std::string output = exec(cmd);
    std::istringstream ss(output);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.find("OS details") != std::string::npos ||
            line.find("Running:") != std::string::npos ||
            line.find("OS CPE:") != std::string::npos)
            std::cout << "  " << GREEN << BOLD << line << RESET << "\n";
    }
    print_separator();
    std::cout << "\n";
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }
    std::string arg = argv[1];
    if (arg == "--help" || arg == "-h") { print_help(argv[0]); return 0; }
    if (arg == "--discover") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุ range: --discover 192.168.1.0/24\n"; return 1; }
        discover_hosts(argv[2]); return 0;
    }
    if (arg == "--portscan") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุ IP: --portscan 192.168.1.1\n"; return 1; }
        port_scan(argv[2]); return 0;
    }
    if (arg == "--fullscan") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุ IP: --fullscan 192.168.1.1\n"; return 1; }
        port_scan(argv[2], true); return 0;
    }
    if (arg == "--quick") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุ IP: --quick 192.168.1.1\n"; return 1; }
        quick_scan(argv[2]); return 0;
    }
    if (arg == "--vuln") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุ IP: --vuln 192.168.1.1\n"; return 1; }
        vuln_scan(argv[2]); return 0;
    }
    if (arg == "--os") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุ IP: --os 192.168.1.1\n"; return 1; }
        os_detect(argv[2]); return 0;
    }
    std::cerr << RED << "[x] " << RESET << "ไม่รู้จัก option: " << arg << "\n";
    return 1;
}