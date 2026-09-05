#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include <cstdlib>
#include <ctime>
#include <array>
#include <memory>
#include <iomanip>
#include <algorithm>

namespace fs = std::filesystem;

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

void log_ok(const std::string& m)    { std::cout << GREEN  << "  [v] " << RESET << m << "\n"; }
void log_warn(const std::string& m)  { std::cout << YELLOW << "  [!] " << RESET << m << "\n"; }
void log_alert(const std::string& m) { std::cout << RED << BOLD << "  [ALERT] " << RESET << RED << m << RESET << "\n"; }

std::string exec(const std::string& cmd) {
    std::array<char, 512> buf;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "";
    while (fgets(buf.data(), buf.size(), pipe.get()) != nullptr) result += buf.data();
    return result;
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  █████╗ ███╗   ██╗████████╗██╗    ███████╗ ██████╗ ██████╗
  ██╔══██╗████╗  ██║╚══██╔══╝██║    ██╔════╝██╔═══██╗██╔══██╗
  ███████║██╔██╗ ██║   ██║   ██║    █████╗  ██║   ██║██████╔╝
  ██╔══██║██║╚██╗██║   ██║   ██║    ██╔══╝  ██║   ██║██╔══██╗
  ██║  ██║██║ ╚████║   ██║   ██║    ██║     ╚██████╔╝██║  ██║
  ╚═╝  ╚═╝╚═╝  ╚═══╝   ╚═╝   ╚═╝    ╚═╝      ╚═════╝ ╚═╝  ╚═╝
          SecArch Anti-Forensics Detector v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --all             ตรวจสอบทุกอย่าง\n"
              << "  --logs            ตรวจสอบ log tampering\n"
              << "  --timestamps      ตรวจสอบ timestamp manipulation\n"
              << "  --history         ตรวจสอบ shell history tampering\n"
              << "  --deleted         หา deleted files ที่ยังอยู่ใน memory\n"
              << "  --rootkit         ตรวจจับ rootkit indicators\n"
              << "  --steganography   ตรวจจับ hidden data ใน files\n"
              << "  --report          สร้าง full forensic report\n"
              << "  --help            แสดง help\n\n";
}

void check_log_tampering() {
    std::cout << "\n" << BOLD << CYAN << "  Log Tampering Detection" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::vector<std::string> log_files = {
        "/var/log/auth.log", "/var/log/syslog", "/var/log/kern.log",
        "/var/log/messages", "/var/log/secure", "/var/log/lastlog",
        "/var/log/wtmp", "/var/log/btmp", "/var/log/utmp"
    };

    for (const auto& lf : log_files) {
        if (!fs::exists(lf)) continue;
        auto size = fs::file_size(lf);
        auto ftime = fs::last_write_time(lf);

        std::cout << "  " << std::left << std::setw(30) << lf
                  << std::setw(12) << size << " bytes";

        if (size == 0)
            log_alert("EMPTY LOG FILE — possible wipe: " + lf);

        std::string inode_check = exec("stat " + lf + " 2>/dev/null | grep 'Change:'");
        if (!inode_check.empty()) std::cout << "  " << inode_check.substr(0, 40);
        std::cout << "\n";
    }

    std::string journal = exec("journalctl --list-boots 2>/dev/null | wc -l");
    std::cout << "\n  systemd journal boots: " << journal;

    std::string gaps = exec("journalctl --since='7 days ago' 2>/dev/null | grep 'Journal file' | head -5");
    if (!gaps.empty()) log_warn("Journal gaps detected:\n" + gaps);
    else log_ok("No journal gaps detected");

    std::cout << "\n";
}

void check_timestamps() {
    std::cout << "\n" << BOLD << CYAN << "  Timestamp Manipulation Detection" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::string future = exec("find /var /etc /tmp /home -newer /proc/1 -maxdepth 3 2>/dev/null | head -20");
    if (!future.empty()) {
        log_alert("Files newer than PID 1 (suspicious timestamps):");
        std::cout << future << "\n";
    } else {
        log_ok("No suspiciously new files found");
    }

    std::string zero_time = exec("find /var/log /etc -size +0c 2>/dev/null -exec stat --format='%Y %n' {} \\; 2>/dev/null | awk '$1==0' | head -10");
    if (!zero_time.empty()) {
        log_alert("Files with epoch timestamp (0):");
        std::cout << zero_time << "\n";
    }

    std::string mtime_ctime = exec("find /usr/bin /usr/sbin -maxdepth 1 2>/dev/null -exec stat --format='%Y %Z %n' {} \\; 2>/dev/null | awk 'int($2)-int($1) > 3600 {print \"MTIME/CTIME mismatch: \" $3}' | head -10");
    if (!mtime_ctime.empty()) {
        log_warn("MTIME/CTIME mismatches (possible timestomping):");
        std::cout << mtime_ctime << "\n";
    } else {
        log_ok("No timestamp mismatches in system binaries");
    }

    std::cout << "\n";
}

void check_history() {
    std::cout << "\n" << BOLD << CYAN << "  Shell History Tampering" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::vector<std::string> hist_files = {
        "/root/.bash_history", "/root/.zsh_history",
        "/home/*/.bash_history", "/home/*/.zsh_history"
    };

    for (const auto& hf : {std::string("/root/.bash_history"), std::string("/root/.zsh_history")}) {
        if (!fs::exists(hf)) continue;
        auto size = fs::file_size(hf);
        std::cout << "  " << hf << " : " << size << " bytes\n";
        if (size == 0) log_alert("Empty history file: " + hf);
    }

    std::string histsize = exec("echo $HISTSIZE 2>/dev/null");
    if (!histsize.empty() && std::stoi(histsize) == 0)
        log_alert("HISTSIZE=0 — history disabled!");

    std::string histfile = exec("echo $HISTFILE 2>/dev/null");
    if (histfile.find("/dev/null") != std::string::npos)
        log_alert("HISTFILE=/dev/null — history redirected to null!");

    std::string history_content = exec("cat /root/.bash_history 2>/dev/null | grep -E '(history -c|unset HIST|HISTFILE=/dev/null|shred.*history)' | head -5");
    if (!history_content.empty()) {
        log_alert("History clearing commands found:");
        std::cout << history_content << "\n";
    } else {
        log_ok("No history clearing commands detected");
    }

    std::cout << "\n";
}

void check_rootkit() {
    std::cout << "\n" << BOLD << CYAN << "  Rootkit Indicators" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::string ps_count = exec("ps aux 2>/dev/null | wc -l");
    std::string proc_count = exec("ls /proc 2>/dev/null | grep '^[0-9]' | wc -l");

    int ps_n = ps_count.empty() ? 0 : std::stoi(ps_count);
    int proc_n = proc_count.empty() ? 0 : std::stoi(proc_count);

    std::cout << "  ps count   : " << ps_n << "\n";
    std::cout << "  /proc count: " << proc_n << "\n";

    if (std::abs(ps_n - proc_n) > 10)
        log_alert("Process count mismatch between ps and /proc — possible hidden processes!");
    else
        log_ok("Process count consistent");

    if (std::system("which chkrootkit > /dev/null 2>&1") == 0) {
        log_ok("Running chkrootkit...");
        std::string chk = exec("sudo chkrootkit 2>/dev/null | grep INFECTED | head -10");
        if (!chk.empty()) log_alert("chkrootkit found:\n" + chk);
        else log_ok("chkrootkit: clean");
    } else {
        log_warn("chkrootkit not installed — sudo pacman -S chkrootkit");
    }

    if (std::system("which rkhunter > /dev/null 2>&1") == 0) {
        log_ok("Running rkhunter...");
        std::string rkh = exec("sudo rkhunter --check --skip-keypress 2>/dev/null | grep -E 'Warning|Found' | head -10");
        if (!rkh.empty()) log_warn("rkhunter warnings:\n" + rkh);
        else log_ok("rkhunter: clean");
    }

    std::string hidden_ports = exec("ss -tulnp 2>/dev/null | awk 'NR>1{print $5}' | sort -u");
    std::string netstat_ports = exec("netstat -tulnp 2>/dev/null | awk 'NR>2{print $4}' | sort -u");
    if (!hidden_ports.empty() && !netstat_ports.empty()) {
        if (hidden_ports.size() != netstat_ports.size())
            log_warn("Port count mismatch between ss and netstat");
    }

    std::cout << "\n";
}

void check_steganography() {
    std::cout << "\n" << BOLD << CYAN << "  Steganography Detection" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::vector<std::string> image_dirs = {"/tmp", "/var/www", "/home"};
    for (const auto& dir : image_dirs) {
        if (!fs::exists(dir)) continue;
        std::string images = exec("find " + dir + " -maxdepth 3 -name '*.jpg' -o -name '*.png' -o -name '*.bmp' 2>/dev/null | head -20");
        if (images.empty()) continue;

        std::istringstream ss(images);
        std::string img;
        while (std::getline(ss, img)) {
            if (img.empty()) continue;
            std::string size = exec("wc -c < '" + img + "' 2>/dev/null");
            std::string strings_out = exec("strings '" + img + "' 2>/dev/null | wc -l");
            int str_count = strings_out.empty() ? 0 : std::stoi(strings_out);
            long file_size = size.empty() ? 0 : std::stol(size);

            if (str_count > 50 && file_size > 10000)
                log_warn("High string count in image (possible stego): " + img + " (" + std::to_string(str_count) + " strings)");
        }
    }

    if (std::system("which steghide > /dev/null 2>&1") == 0)
        log_ok("steghide available for deeper analysis");
    else
        log_warn("steghide not installed — sudo pacman -S steghide");

    log_ok("Basic steganography scan complete");
    std::cout << "\n";
}

void check_deleted() {
    std::cout << "\n" << BOLD << CYAN << "  Deleted Files in Memory" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::string deleted = exec("ls -la /proc/*/fd 2>/dev/null | grep deleted | head -20");
    if (!deleted.empty()) {
        log_alert("Deleted files still open by processes:");
        std::cout << deleted << "\n";
        log_warn("ดึงข้อมูลได้ด้วย: cp /proc/<pid>/fd/<fd> /tmp/recovered_file");
    } else {
        log_ok("No deleted files found in process memory");
    }

    std::string lsof_del = exec("lsof 2>/dev/null | grep deleted | head -10");
    if (!lsof_del.empty()) {
        log_alert("lsof deleted files:");
        std::cout << lsof_del << "\n";
    }
    std::cout << "\n";
}

void generate_report() {
    std::string fname = "/tmp/antiforensics_report_" + std::to_string(time(nullptr)) + ".txt";
    std::cout << "\n" << BOLD << CYAN << "  Generating Full Forensic Report" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    FILE* f = freopen(fname.c_str(), "w", stdout);
    if (!f) { std::cerr << RED << "  [x] ไม่สามารถสร้างไฟล์ report\n" << RESET; return; }

    check_log_tampering();
    check_timestamps();
    check_history();
    check_rootkit();
    check_deleted();

    fclose(f);
    freopen("/dev/tty", "w", stdout);
    std::cout << GREEN << "  [v] " << RESET << "Report saved: " << fname << "\n\n";
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }
    std::string arg = argv[1];
    if (arg == "--help"         || arg == "-h")  { print_help(argv[0]);    return 0; }
    if (arg == "--all")                          { check_log_tampering(); check_timestamps();
                                                   check_history(); check_rootkit();
                                                   check_deleted(); check_steganography(); return 0; }
    if (arg == "--logs")                         { check_log_tampering();  return 0; }
    if (arg == "--timestamps")                   { check_timestamps();     return 0; }
    if (arg == "--history")                      { check_history();        return 0; }
    if (arg == "--rootkit")                      { check_rootkit();        return 0; }
    if (arg == "--deleted")                      { check_deleted();        return 0; }
    if (arg == "--steganography")                { check_steganography();  return 0; }
    if (arg == "--report")                       { generate_report();      return 0; }
    std::cerr << RED << "  [x] ไม่รู้จัก option: " << arg << RESET << "\n";
    return 1;
}