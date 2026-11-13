#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <algorithm>
 
const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BLUE   = "\033[0;34m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";
 
struct Module {
    std::string name;
    std::string category;
    std::string description;
    std::string how_it_works;
    std::string defense;
    std::string example_cmd;
};
 
const std::vector<Module> MODULES = {
    {
        "recon/port_scanner",
        "Recon",
        "สแกนหา open ports บน target",
        "ส่ง TCP/UDP packets ไปยัง ports ต่างๆ แล้วดู response\n"
        "    - SYN scan: ส่ง SYN รอ SYN-ACK = open, RST = closed\n"
        "    - Connect scan: ทำ full TCP handshake\n"
        "    - UDP scan: ส่ง UDP packet รอ ICMP unreachable = closed",
        "ปิด firewall, ใช้ IDS/IPS, ปิด ports ที่ไม่ใช้, ซ่อน banner",
        "nmap -sS -sV -O target.com"
    },
    {
        "recon/service_enum",
        "Recon",
        "ระบุ services และ versions ที่รันอยู่",
        "อ่าน banner ที่ service ส่งมา หรือส่ง probe packets\n"
        "    - Banner grabbing: nc target 22 แล้วอ่าน SSH version\n"
        "    - Version detection: nmap -sV ใช้ probe database\n"
        "    - OS fingerprinting: วิเคราะห์ TCP/IP stack behavior",
        "ซ่อน version info, เปลี่ยน banner, ใช้ WAF",
        "nmap -sV --version-intensity 5 target.com"
    },
    {
        "exploit/weak_password",
        "Exploitation",
        "ทดสอบ default/weak passwords บน services",
        "ลอง password list กับ authentication service\n"
        "    - Dictionary attack: ลองจาก wordlist\n"
        "    - Credential stuffing: ใช้ leaked passwords\n"
        "    - Default creds: admin/admin, root/root\n"
        "    - ใช้ tools: hydra, medusa, ncrack",
        "ใช้ strong password, MFA, account lockout, fail2ban",
        "hydra -l admin -P wordlist.txt ssh://target"
    },
    {
        "exploit/sql_injection",
        "Exploitation",
        "ทดสอบ SQL Injection vulnerabilities",
        "ใส่ SQL code ลงใน input fields เพื่อ manipulate database\n"
        "    - Error-based: ดู SQL errors เพื่อหา structure\n"
        "    - Union-based: ดึงข้อมูลจาก tables อื่น\n"
        "    - Blind SQLi: ไม่เห็น error แต่ดู behavior\n"
        "    - Time-based: ใช้ SLEEP() เพื่อ confirm",
        "ใช้ prepared statements, parameterized queries, WAF, input validation",
        "sqlmap -u 'http://target/page?id=1' --dbs"
    },
    {
        "exploit/xss",
        "Exploitation",
        "ทดสอบ Cross-Site Scripting vulnerabilities",
        "ใส่ JavaScript code ลงใน web page ที่ไม่ sanitize input\n"
        "    - Reflected XSS: code อยู่ใน URL parameter\n"
        "    - Stored XSS: code ถูกเก็บใน database\n"
        "    - DOM XSS: code execute ใน browser โดยตรง\n"
        "    - ใช้ขโมย cookies, redirect, keylog",
        "Sanitize input/output, CSP headers, HttpOnly cookies",
        "burpsuite หรือ <script>alert(1)</script>"
    },
    {
        "post/privilege_escalation",
        "Post-Exploitation",
        "เรียนรู้วิธี escalate privileges บน Linux",
        "หาช่องทางยกระดับสิทธิ์จาก user → root\n"
        "    - SUID binaries: find / -perm -4000\n"
        "    - Sudo misconfig: sudo -l แล้วหา GTFOBins\n"
        "    - Cron jobs: ดู /etc/crontab หา writable scripts\n"
        "    - Kernel exploits: uname -a แล้วหา CVE\n"
        "    - PATH hijacking: writable directory ใน PATH",
        "Principle of least privilege, patch kernel, audit sudo rules",
        "sudo -l && find / -perm -4000 2>/dev/null"
    },
    {
        "post/persistence",
        "Post-Exploitation",
        "เรียนรู้วิธีที่ attacker ทำ persistence",
        "วิธีที่ attacker ใช้เพื่อ maintain access\n"
        "    - SSH keys: เพิ่ม public key ใน ~/.ssh/authorized_keys\n"
        "    - Cron jobs: เพิ่ม reverse shell ใน crontab\n"
        "    - Systemd service: สร้าง service ที่ auto-start\n"
        "    - Backdoor user: useradd -o -u 0 hidden\n"
        "    - Web shell: upload PHP shell",
        "Monitor authorized_keys, audit cron, check services, SIEM",
        "cat ~/.ssh/authorized_keys && crontab -l"
    },
    {
        "defense/hardening",
        "Defense",
        "เรียนรู้วิธี harden ระบบ Linux",
        "ขั้นตอน hardening ที่สำคัญ\n"
        "    - Update: apt update && apt upgrade\n"
        "    - Firewall: ufw enable, ปิด ports ที่ไม่ใช้\n"
        "    - SSH: ปิด root login, ใช้ key auth\n"
        "    - Fail2ban: ป้องกัน brute force\n"
        "    - AppArmor/SELinux: mandatory access control\n"
        "    - Audit logs: auditd, syslog",
        "ทำ hardening เป็น first priority ก่อน deploy",
        "ufw enable && apt install fail2ban -y"
    },
};
 
void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ███████╗███████╗ ██████╗██╗     ███████╗ █████╗ ██████╗ ███╗   ██╗
  ██╔════╝██╔════╝██╔════╝██║     ██╔════╝██╔══██╗██╔══██╗████╗  ██║
  ███████╗█████╗  ██║     ██║     █████╗  ███████║██████╔╝██╔██╗ ██║
  ╚════██║██╔══╝  ██║     ██║     ██╔══╝  ██╔══██║██╔══██╗██║╚██╗██║
  ███████║███████╗╚██████╗███████╗███████╗██║  ██║██║  ██║██║ ╚████║
  ╚══════╝╚══════╝ ╚═════╝╚══════╝╚══════╝╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═══╝
         SecArch Learning Framework v1.0 — Educational Only
)" << RESET;
    std::cout << YELLOW << "  [!] สำหรับการเรียนรู้เท่านั้น ใช้กับระบบที่ได้รับอนุญาตเท่านั้น!\n" << RESET << "\n";
}
 
void print_prompt() {
    std::cout << GREEN << "seclearn" << RESET << " > ";
}
 
void print_help() {
    std::cout << "\n" << BOLD << "Commands:\n" << RESET
              << "  help                    แสดง help\n"
              << "  show modules            แสดง modules ทั้งหมด\n"
              << "  show modules <category> แสดง modules ตาม category\n"
              << "  use <module>            เลือก module\n"
              << "  info <module>           ดูข้อมูล module\n"
              << "  search <keyword>        ค้นหา module\n"
              << "  show categories         แสดง categories ทั้งหมด\n"
              << "  quiz                    ทดสอบความรู้\n"
              << "  exit / quit             ออกจากโปรแกรม\n\n";
}
 
void show_categories() {
    std::cout << "\n" << BOLD << CYAN << "  Categories:\n" << RESET;
    std::vector<std::string> cats = {"Recon", "Exploitation", "Post-Exploitation", "Defense"};
    for (const auto& c : cats) {
        int count = 0;
        for (const auto& m : MODULES) if (m.category == c) count++;
        std::cout << "  " << std::left << std::setw(20) << c << count << " modules\n";
    }
    std::cout << "\n";
}
 
void show_modules(const std::string& filter = "") {
    std::cout << "\n" << BOLD << std::left
              << std::setw(40) << "Module"
              << std::setw(20) << "Category"
              << "Description" << RESET << "\n";
    std::cout << CYAN << std::string(80, '-') << RESET << "\n";
 
    for (const auto& m : MODULES) {
        if (!filter.empty() && m.category != filter) continue;
        std::string cat_color = (m.category == "Defense") ? GREEN :
                                (m.category == "Recon")   ? CYAN  :
                                (m.category == "Post-Exploitation") ? YELLOW : RED;
        std::cout << "  " << std::setw(40) << m.name
                  << cat_color << std::setw(20) << m.category << RESET
                  << m.description << "\n";
    }
    std::cout << "\n";
}
 
void show_info(const std::string& name) {
    for (const auto& m : MODULES) {
        if (m.name != name) continue;
 
        std::cout << "\n" << BOLD << CYAN << "  Module: " << m.name << RESET << "\n";
        std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";
        std::cout << "  " << BOLD << "Category    : " << RESET << m.category    << "\n";
        std::cout << "  " << BOLD << "Description : " << RESET << m.description << "\n\n";
 
        std::cout << "  " << BOLD << CYAN << "How it works:\n" << RESET;
        std::istringstream ss(m.how_it_works);
        std::string line;
        while (std::getline(ss, line))
            std::cout << "  " << line << "\n";
 
        std::cout << "\n  " << BOLD << GREEN << "Defense / Prevention:\n" << RESET;
        std::cout << "  " << m.defense << "\n";
 
        std::cout << "\n  " << BOLD << "Example command:\n" << RESET;
        std::cout << "  " << YELLOW << m.example_cmd << RESET << "\n\n";
        return;
    }
    std::cout << RED << "  ไม่พบ module: " << name << RESET << "\n\n";
}
 
void use_module(const std::string& name) {
    for (const auto& m : MODULES) {
        if (m.name != name) continue;
 
        std::cout << "\n" << GREEN << "  [*] Using module: " << BOLD << m.name << RESET << "\n";
        std::cout << CYAN << std::string(60, '-') << RESET << "\n";
        std::cout << "  " << m.description << "\n\n";
 
        std::cout << BOLD << "  Options:\n" << RESET;
        if (m.category == "Recon" || m.category == "Exploitation") {
            std::cout << "  RHOSTS    =>  (ระบุ target IP/hostname)\n";
            std::cout << "  RPORT     =>  (ระบุ port)\n";
        }
        if (m.category == "Post-Exploitation") {
            std::cout << "  SESSION   =>  (ระบุ session ID)\n";
        }
 
        std::cout << "\n" << BOLD << "  Commands:\n" << RESET
                  << "  set RHOSTS <ip>   กำหนด target\n"
                  << "  run               รัน (simulation)\n"
                  << "  info              ดูข้อมูลเพิ่มเติม\n"
                  << "  back              กลับ\n\n";
 
        std::string sub_cmd;
        std::string rhosts = "";
        while (true) {
            std::cout << GREEN << "seclearn" << RESET
                      << "(" << RED << m.name << RESET << ")" << " > ";
            std::getline(std::cin, sub_cmd);
            if (sub_cmd.empty()) continue;
 
            if (sub_cmd == "back" || sub_cmd == "exit") break;
 
            if (sub_cmd == "info") { show_info(name); continue; }
 
            if (sub_cmd.substr(0, 10) == "set RHOSTS") {
                rhosts = sub_cmd.size() > 11 ? sub_cmd.substr(11) : "";
                std::cout << "  RHOSTS => " << GREEN << rhosts << RESET << "\n\n";
                continue;
            }
 
            if (sub_cmd == "run" || sub_cmd == "exploit") {
                if (rhosts.empty()) {
                    std::cout << RED << "  [x] กำหนด RHOSTS ก่อน: set RHOSTS <ip>\n" << RESET;
                    continue;
                }
                std::cout << "\n" << YELLOW << "  [*] Starting " << m.name << " against " << rhosts << "...\n" << RESET;
                std::cout << GREEN  << "  [*] How it works: " << RESET << m.how_it_works.substr(0, m.how_it_works.find('\n')) << "\n";
                std::cout << CYAN   << "  [*] Real command: " << RESET << m.example_cmd << "\n";
                std::cout << GREEN  << "  [+] Defense tip : " << RESET << m.defense << "\n\n";
                std::cout << YELLOW << "  [!] นี่คือ simulation เท่านั้น ไม่มีการรัน command จริงครับ\n\n" << RESET;
                continue;
            }
 
            std::cout << RED << "  ไม่รู้จัก command: " << sub_cmd << RESET << "\n\n";
        }
        return;
    }
    std::cout << RED << "  ไม่พบ module: " << name << RESET << "\n\n";
}

void search_modules(const std::string& keyword) {
    std::cout << "\n" << BOLD << "  Search results for: " << keyword << RESET << "\n";
    std::cout << CYAN << std::string(80, '-') << RESET << "\n\n";
    bool found = false;
    std::string kw = keyword;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    for (const auto& m : MODULES) { 
        std::string name = m.name, desc = m.description;
        std::transform(name.begin(), name.end(), name.begin(), ::tolower);
        std::transform(desc.begin(), desc.end(), desc.begin(), ::tolower);
        if (name.find(kw) != std::string::npos || desc.find(kw) != std::string::npos) { 
            std::cout << "  " << GREEN << m.name << RESET << " — " << m.description << "\n";
            found = true;
        }
    }
    if (!found) std::cout << "  ไม่พบ module ที่เกี่ยวกับ: " << keyword << "\n";
    std::cout << "\n";
}

void run_quiz() { 
    struct Question { 
        std::string question; 
        std::vector<std::string> options;
        int answer; 
        std::string explanation;
    };

    std::vector<Question> questions = {
        {
            "SYN scan ทำงานยังไง?",
            {"ส่ง ping แล้วรอ response", "ส่ง SYN แล้วรอ SYN-ACK หรือ RST", "ทำ full TCP handshake", "ส่ง UDP packet"},
            1,
            "SYN scan ส่ง SYN packet รอ SYN-ACK = open, RST = closed ไม่ทำ full handshake เลย stealthy กว่า"
        },
        {
            "SQL Injection ป้องกันได้ดีที่สุดด้วยวิธีไหน?",
            {"ใช้ firewall", "ใช้ prepared statements / parameterized queries", "เข้ารหัส password", "ปิด port 80"},
            1,
            "Prepared statements แยก code กับ data ออกจากกัน ทำให้ inject SQL code ไม่ได้"
        },
        {
            "SUID binary คืออะไร?",
            {"ไฟล์ที่เข้ารหัส", "ไฟล์ที่รันด้วย permission ของ owner (มักเป็น root)", "ไฟล์ที่ลบไม่ได้", "ไฟล์ที่ซ่อนอยู่"},
            1,
            "SUID (Set User ID) ทำให้ program รันด้วย permission ของ owner แทน user ที่รัน มักใช้ privilege escalation"
        },
        {
            "Stored XSS ต่างจาก Reflected XSS ยังไง?",
            {"Stored XSS อันตรายน้อยกว่า", "Stored XSS ถูกเก็บใน database กระทบทุกคนที่เปิดหน้านั้น", "Reflected XSS ถูกเก็บใน database", "ไม่มีความต่าง"},
            1,
            "Stored XSS ถูกบันทึกลง database ทำให้กระทบทุก user ที่เปิดหน้านั้น อันตรายกว่า Reflected XSS มาก"
        },
        {
            "วิธีไหนทื่ attacker ใช้ maintain persistence บนระบบ?",
            {"้เปลี่ยน password", "เพิ่ม SSH Key, สร้าง cron job, ติดตั้ง backdoor service", "ติดตั้ง antivirus", "ปิด firewall"},
            1,
            "Attacker ใช้หลายวิธีเพื่อ maintain access เช่น SSH keys, cron jobs, systemd services, web shells"
        },
    };

    std::cout << "\n" << BOLD << CYAN << "  Security Knowledge Quiz" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";

    int score = 0;
    for (size_t i = 0; i < questions.size(); i++) { 
        const auto& q = questions[i];
        std::cout << BOLD << "  Q" << (i+1) << ": " << q.question << RESET << "\n\n";
        for (size_t j = 0; j < q.options.size(); j++) 
            std::cout << "  " << (j+1) << ". " << q.options[j] << "\n";
        
        std::cout << "\n  คำตอบ (1-" << q.options.size() << "): ";
        std::string ans_str;
        std::getline(std::cin, ans_str);
        int ans = ans_str.empty() ? 0 : std::stoi(ans_str) - 1;

        if (ans == q.answer) { 
            std::cout << GREEN << "\n  ถูกต้อง! " << RESET << q.explanation << "\n\n";
            score++;
        } else {
            std::cout << RED << "\n  ผิด!" << RESET << "คำตอบที่ถูกคือ: "
                      << YELLOW << q.options[q.answer] << RESET << "\n"
                      << "  " << q.explanation << "\n\n";
        }
    }

    std::cout << BOLD << "  ═══════════════════════════\n";
    std::cout << "  คะแนน: " << GREEN << score << "/" << questions.size() << RESET << BOLD << "\n";
    if (score == (int)questions.size())       std::cout << "  " << GREEN << "Perfect! เก่งมากครับ!\n" << RESET;
    else if (score >= (int)questions.size() / 2) std::cout << "  " << YELLOW << "ดีครับ! ลองอ่าน modules เพิ่มเติมได้ครับ\n" << RESET;
    else                                       std::cout << "  " << RED << "ลองศึกษา modules ก่อนนะครับ\n" << RESET;
    std::cout << "  ═══════════════════════════\n\n";
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        std::string a = argv[1];
        if (a == "--help" || a == "-h") {
            print_banner(); print_help(); return 0;
        }
    }
    print_banner();
    print_help();

    std::string cmd;
    while (true) { 
        print_prompt();
        if (!std::getline(std::cin, cmd)) break;
        if (cmd.empty()) continue;

        if (cmd == "exit" || cmd == "quit" || cmd == "q") {
            std::cout << "\n" << CYAN << "  ขอบคุณที่ใช้ SecArch Learning Framework!\n" << RESET << "\n";
            break;
        }

        if (cmd == "help")                          { print_help();         continue; }
        if (cmd == "show categories")               { show_categories();    continue; }
        if (cmd == "show modules")                  { show_modules();       continue; }
        if (cmd == "quiz")                          { run_quiz();           continue; }

        if (cmd.substr(0, 11) == "show modules" && cmd.size() > 12) {
            show_modules(cmd.substr(13)); continue;
        }
        
        if (cmd.substr(0, 4) == "use " && cmd.size() > 4) { 
            use_module(cmd.substr(4)); continue;
        }

        if (cmd.substr(0, 5) == "info" && cmd.size() > 5) {
            show_info(cmd.substr(5)); continue;
        }

        if (cmd.substr(0, 7) == "search" && cmd.size() > 7) {
            search_modules(cmd.substr(7)); continue;
        }
        std::cout << RED << "  ไม่รู้จัก command: " << cmd << RESET << " (พิมพ์ help ดูคำสั่ง)\n\n";
    }
    return 0;
}