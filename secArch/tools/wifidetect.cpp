#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <array>
#include <memory>
#include <cstdlib>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <thread>
#include <chrono>


const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

void log_info(const std::string& m)  { std::cout << GREEN  << "[+] " << RESET << m << "\n"; }
void log_warn(const std::string& m)  { std::cout << YELLOW << "[!] " << RESET << m << "\n"; }
void log_err(const std::string& m)   { std::cerr << RED    << "[x] " << RESET << m << "\n"; }
void log_alert(const std::string& m) { std::cout << RED << BOLD << "[ALERT] " << RESET << RED << m << RESET << "\n"; }

int run_cmd(const std::string& cmd) { return std::system(cmd.c_str()); }

std::string exec_cmd(const std::string& cmd) {
    std::array<char, 512> buf;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "";
    while (fgets(buf.data(), buf.size(), pipe.get()) != nullptr)
        result += buf.data();
    return result;
}

bool is_root() {
    std::string uid = exec_cmd("id -u 2>/dev/null");
    if (!uid.empty() && uid[0] == '0') return true;
    return false;
}

std::string get_timestamp() {
    time_t now = time(nullptr);
    char buf[20];
    strftime(buf, sizeof(buf), "%H:%M:%S", localtime(&now));
    return std::string(buf);
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██╗    ██╗██╗███████╗██╗    ██████╗ ███████╗████████╗███████╗ ██████╗████████╗
  ██║    ██║██║██╔════╝██║    ██╔══██╗██╔════╝╚══██╔══╝██╔════╝██╔════╝╚══██╔══╝
  ██║ █╗ ██║██║█████╗  ██║    ██║  ██║█████╗     ██║   █████╗  ██║        ██║
  ██║███╗██║██║██╔══╝  ██║    ██║  ██║██╔══╝     ██║   ██╔══╝  ██║        ██║
  ╚███╔███╔╝██║██║     ██║    ██████╔╝███████╗   ██║   ███████╗╚██████╗   ██║
   ╚══╝╚══╝ ╚═╝╚═╝     ╚═╝    ╚═════╝ ╚══════╝   ╚═╝   ╚══════╝ ╚═════╝   ╚═╝
            SecArch WiFi Deauth Detector v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --iface <wlan>    เลือก wireless interface\n"
              << "  --monitor         เริ่ม detect deauth attacks\n"
              << "  --channel <n>     lock ที่ channel ที่กำหนด\n"
              << "  --alert <n>       จำนวน deauth frames ที่ trigger alert (default: 5)\n"
              << "  --log <file>      บันทึก alerts ไปยังไฟล์\n"
              << "  --list-iface      แสดง wireless interfaces ทั้งหมด\n"
              << "  --help            แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  sudo ./wifidetect --list-iface\n"
              << "  sudo ./wifidetect --iface wlan0 --monitor\n"
              << "  sudo ./wifidetect --iface wlan0 --monitor --channel 6 --alert 3\n\n";
}

void list_interfaces() {
    std::cout << "\n" << BOLD << CYAN << "  Wireless Interfaces" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";

    std::string out = exec_cmd("iw dev 2>/dev/null");
    if (out.empty()) {
        log_err("ไม่พบ wireless interfaces หรือต้องการ root");
        return;
    }

    std::istringstream ss(out);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.find("Interface") != std::string::npos)
            std::cout << "  " << GREEN << "- " << RESET << line << "\n";
        if (line.find("type") != std::string::npos ||
            line.find("channel") != std::string::npos)
            std::cout << "    " << line << "\n";
    }
    std::cout << "\n";
}

bool enable_monitor_mode(const std::string& iface) {
    log_info("เปิด monitor mode บน " + iface);
    run_cmd("sudo airmon-ng check kill > /dev/null 2>&1");
    int ret = run_cmd("sudo airmon-ng start " + iface + " > /dev/null 2>&1");
    if (ret != 0) {
        log_err("ไม่สามารถเปิด monitor mode — ต้องการ aircrack-ng");
        return false;
    }
    log_info("Monitor mode เปิดแล้ว: " + iface + "mon");
    return true;
}

void disable_monitor_mode(const std::string& iface) {
    log_info("ปิด monitor mode...");
    run_cmd("sudo airmon-ng stop " + iface + "mon > /dev/null 2>&1");
    run_cmd("sudo systemctl restart NetworkManager > /dev/null 2>&1");
    log_info("กู้คืน interface สำเร็จ");
}

void set_channel(const std::string& iface, int channel) {
    log_info("Set channel " + std::to_string(channel));
    run_cmd("sudo iwconfig " + iface + "mon channel " +
            std::to_string(channel) + " 2>/dev/null");
}

void start_monitor(const std::string& iface, int channel,
                   int alert_threshold, const std::string& logfile) {
    if (!is_root()) {
        log_err("ต้องรันด้วย root: sudo ./wifidetect --iface wlan0 --monitor");
        return;
    }

    std::cout << "\n" << BOLD << CYAN << "  WiFi Deauth Detector — Monitoring" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n";
    log_info("Interface : " + iface);
    log_info("Alert at  : " + std::to_string(alert_threshold) + " deauths");
    if (channel > 0) log_info("Channel   : " + std::to_string(channel));
    log_warn("กด Ctrl+C เพื่อหยุด\n");

    if (!enable_monitor_mode(iface)) return;
    if (channel > 0) set_channel(iface, channel);

    std::string mon_iface = iface + "mon";

    std::map<std::string, int>  deauth_count;
    std::map<std::string, bool> alerted;
    int scan_count = 0;

    std::cout << "\n  " << BOLD << std::left
              << std::setw(10) << "Time"
              << std::setw(20) << "BSSID"
              << std::setw(20) << "Client"
              << "Count" << RESET << "\n";
    std::cout << CYAN << std::string(65, '-') << RESET << "\n";

    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        scan_count++;

        std::string tshark_out = exec_cmd(
            "sudo tshark -i " + mon_iface +
            " -Y 'wlan.fc.type_subtype == 0x0c || wlan.fc.type_subtype == 0x0a'"
            " -T fields -e wlan.bssid -e wlan.da"
            " -a duration:2 2>/dev/null"
        );

        if (tshark_out.empty()) {
            if (scan_count % 5 == 0)
                log_info("Scanning... (" + get_timestamp() + ")");
            continue;
        }

        std::istringstream ss(tshark_out);
        std::string line;
        while (std::getline(ss, line)) {
            if (line.empty()) continue;
            std::istringstream ls(line);
            std::string bssid, client;
            ls >> bssid >> client;
            if (bssid.empty()) continue;

            std::string key = bssid + "|" + client;
            deauth_count[key]++;
            int cnt = deauth_count[key];

            std::cout << "  " << std::setw(10) << get_timestamp()
                      << std::setw(20) << bssid
                      << std::setw(20) << (client.empty() ? "broadcast" : client)
                      << cnt << "\n";

            if (cnt >= alert_threshold && !alerted[key]) {
                alerted[key] = true;
                std::cout << "\n";
                log_alert("DEAUTH ATTACK DETECTED!");
                log_alert("BSSID  : " + bssid);
                log_alert("Client : " + (client.empty() ? "broadcast (all)" : client));
                log_alert("Count  : " + std::to_string(cnt) + " frames");
                log_alert("Time   : " + get_timestamp());
                std::cout << "\n";

                if (!logfile.empty()) {
                    std::string entry =
                        get_timestamp() + " ALERT BSSID=" + bssid +
                        " CLIENT=" + client +
                        " COUNT=" + std::to_string(cnt) + "\n";
                    FILE* f = fopen(logfile.c_str(), "a");
                    if (f) { fputs(entry.c_str(), f); fclose(f); }
                }

                run_cmd("echo 'SecArch: Deauth attack from " + bssid +
                        "' | wall 2>/dev/null");
            }
        }
    }

    disable_monitor_mode(iface);
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }

    std::string arg    = argv[1];
    std::string iface  = "wlan0";
    int         channel = -1;
    int         alert   = 5;
    std::string logf    = "";
    bool        do_mon  = false;

    if (arg == "--help"       || arg == "-h") { print_help(argv[0]); return 0; }
    if (arg == "--list-iface")                { list_interfaces();   return 0; }

    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--iface"   && i + 1 < argc) iface   = argv[++i];
        if (a == "--channel" && i + 1 < argc) channel = std::stoi(argv[++i]);
        if (a == "--alert"   && i + 1 < argc) alert   = std::stoi(argv[++i]);
        if (a == "--log"     && i + 1 < argc) logf    = argv[++i];
        if (a == "--monitor")                 do_mon  = true;
    }

    if (do_mon) {
        start_monitor(iface, channel, alert, logf);
    } else {
        log_err("ไม่รู้จัก option: " + arg);
        print_help(argv[0]);
    }

    return 0;
}