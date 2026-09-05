#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <array>
#include <memory>
#include <windows.h>
#include <unistd.h>
#include <thread>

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

int run_cmd(const std::string& cmd)    { return std::system(cmd.c_str()); }

std::string exec(const std::string& cmd) {
    std::array<char, 256> buf;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "";
    while (fgets(buf.data(), buf.size(), pipe.get()) != nullptr) result += buf.data();
    if (!result.empty() && result.back() == '\n') result.pop_back();
    return result;
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██╗   ██╗██████╗ ███╗   ██╗
  ██║   ██║██╔══██╗████╗  ██║
  ██║   ██║██████╔╝██╔██╗ ██║
  ╚██╗ ██╔╝██╔═══╝ ██║╚██╗██║
   ╚████╔╝ ██║     ██║ ╚████║
    ╚═══╝  ╚═╝     ╚═╝  ╚═══╝
     SecArch VPN Manager v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --list              แสดง VPN configs ทั้งหมด\n"
              << "  --connect <config>  เชื่อมต่อ VPN จากไฟล์ .ovpn\n"
              << "  --disconnect        ตัดการเชื่อมต่อ VPN\n"
              << "  --status            แสดงสถานะ VPN\n"
              << "  --ip                แสดง IP ปัจจุบัน (public + local)\n"
              << "  --add <file>        เพิ่ม .ovpn config เข้า ~/vpn/\n"
              << "  --help              แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  sudo ./vpnmanager --connect ~/vpn/htb.ovpn\n"
              << "  sudo ./vpnmanager --disconnect\n"
              << "  ./vpnmanager --status\n"
              << "  ./vpnmanager --ip\n\n";
}

std::string get_home() { const char* h = getenv("HOME"); return h ? h : "/root"; }

void list_configs() {
    std::string vpn_dir = get_home() + "/vpn";
    std::cout << "\n" << BOLD << CYAN << "  VPN Configs" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n";

    if (!fs::exists(vpn_dir)) {
        log_warn("ไม่พบโฟลเดอร์ ~/vpn/ — สร้างด้วย: mkdir ~/vpn");
        return;
    }

    int count = 0;
    for (const auto& e : fs::directory_iterator(vpn_dir)) {
        if (e.path().extension() == ".ovpn") {
            auto size = fs::file_size(e.path()) / 1024;
            std::cout << "  " << GREEN << "- " << RESET
                      << e.path().filename().string()
                      << "  (" << size << " KB)\n";
            count++;
        }
    }
    if (count == 0) log_warn("ไม่พบ .ovpn files ใน ~/vpn/");
    else std::cout << "\n  รวม: " << BOLD << count << RESET << " configs\n";
    std::cout << "\n";
}

void connect_vpn(const std::string& config) {
    if (geteuid() != 0) { log_err("ต้องรันด้วย root: sudo ./vpnmanager --connect"); return; }

    if (!fs::exists(config)) {
        log_err("ไม่พบไฟล์: " + config);
        return;
    }

    std::cout << "\n" << BOLD << CYAN << "  Connecting VPN: " << config << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n";
    log_info("Starting OpenVPN...");
    log_warn("กด Ctrl+C เพื่อตัดการเชื่อมต่อ");
    std::cout << "\n";

    run_cmd("sudo openvpn --config " + config + " --daemon --log /tmp/secarch-vpn.log");
    std::this_thread::sleep_for(std::chrono::seconds(3));

    std::string status = exec("pgrep openvpn");
    if (!status.empty()) {
        log_ok("VPN connected! PID: " + status);
        log_info("Log: /tmp/secarch-vpn.log");
        std::string tun_ip = exec("ip addr show tun0 2>/dev/null | grep 'inet ' | awk '{print $2}'");
        if (!tun_ip.empty()) log_info("VPN IP (tun0): " + tun_ip);
    } else {
        log_err("Connection failed — ดู log: cat /tmp/secarch-vpn.log");
    }
    std::cout << "\n";
}

void disconnect_vpn() {
    if (geteuid() != 0) { log_err("ต้องรันด้วย root"); return; }
    std::cout << "\n" << BOLD << CYAN << "  Disconnecting VPN" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n";
    std::string pid = exec("pgrep openvpn");
    if (pid.empty()) { log_warn("ไม่มี VPN ที่กำลังทำงาน"); return; }
    run_cmd("sudo pkill openvpn");
    log_ok("VPN disconnected!");
    std::cout << "\n";
}

void show_status() {
    std::cout << "\n" << BOLD << CYAN << "  VPN Status" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";

    std::string pid = exec("pgrep openvpn");
    if (!pid.empty()) {
        std::cout << "  Status  : " << GREEN << BOLD << "CONNECTED" << RESET << " (PID: " << pid << ")\n";
        std::string tun_ip = exec("ip addr show tun0 2>/dev/null | grep 'inet ' | awk '{print $2}'");
        if (!tun_ip.empty()) std::cout << "  VPN IP  : " << GREEN << tun_ip << RESET << "\n";
        std::string config = exec("cat /proc/" + pid + "/cmdline 2>/dev/null | tr '\\0' ' ' | grep -o '[^ ]*\\.ovpn' | head -1");
        if (!config.empty()) std::cout << "  Config  : " << config << "\n";
    } else {
        std::cout << "  Status  : " << RED << BOLD << "DISCONNECTED" << RESET << "\n";
    }
    std::cout << "\n";
}

void show_ip() {
    std::cout << "\n" << BOLD << CYAN << "  IP Information" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";

    std::string pub_ip  = exec("curl -s --max-time 5 ifconfig.me 2>/dev/null");
    std::string loc_ip  = exec("ip route get 1 2>/dev/null | awk '{print $NF;exit}'");
    std::string tun_ip  = exec("ip addr show tun0 2>/dev/null | grep 'inet ' | awk '{print $2}'");
    std::string country = exec("curl -s --max-time 5 ifconfig.co/country 2>/dev/null");

    std::cout << "  Public IP  : " << BOLD << (pub_ip.empty() ? "ไม่มีอินเทอร์เน็ต" : pub_ip) << RESET << "\n";
    std::cout << "  Local IP   : " << loc_ip << "\n";
    if (!tun_ip.empty()) std::cout << "  VPN IP     : " << GREEN << tun_ip << RESET << "\n";
    if (!country.empty()) std::cout << "  Country    : " << country << "\n";
    std::cout << "\n";
}

void add_config(const std::string& file) {
    std::string vpn_dir = get_home() + "/vpn";
    fs::create_directories(vpn_dir);

    if (!fs::exists(file)) { log_err("ไม่พบไฟล์: " + file); return; }

    std::string dest = vpn_dir + "/" + fs::path(file).filename().string();
    fs::copy(file, dest, fs::copy_options::overwrite_existing);
    log_ok("เพิ่ม config: " + dest);
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }
    std::string arg = argv[1];
    if (arg == "--help"       || arg == "-h") { print_help(argv[0]); return 0; }
    if (arg == "--list")                      { list_configs();      return 0; }
    if (arg == "--disconnect")                { disconnect_vpn();    return 0; }
    if (arg == "--status")                    { show_status();       return 0; }
    if (arg == "--ip")                        { show_ip();           return 0; }
    if (arg == "--connect") {
        if (argc < 3) { log_err("ระบุ config: --connect htb.ovpn"); return 1; }
        connect_vpn(argv[2]); return 0;
    }
    if (arg == "--add") {
        if (argc < 3) { log_err("ระบุไฟล์: --add htb.ovpn"); return 1; }
        add_config(argv[2]); return 0;
    }
    log_err("ไม่รู้จัก option: " + arg);
    return 1;
}