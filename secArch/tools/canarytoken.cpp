#include <iostream> 
#include <fstream>
#include <string> 
#include <vector>
#include <map>
#include <cstdlib>
#include <ctime>
#include <iomanip> 
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <random> 

namespace fs = std::filesystem;

const std::string RED = "\033[0;31m";
const std::string GREEN = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN = "\033[0;36m";
const std::string BOLD = "\033[1m";
const std::string RESET = "\033[0m";

void log_info(const std::string& m) { std::cout << CYAN << "[*] " << RESET << m << "\n"; } 
void log_warn(const std::string& m) { std::cout << YELLOW << "[!] " << RESET << m << "\n"; }
void log_ok(const std::string& m) { std::cout << GREEN << "[+] " << RESET << BOLD << m << RESET << "\n"; }

void print_banner() { 
    std::cout << CYAN << BOLD << R"(
   ██████╗ █████╗ ███╗   ██╗ █████╗ ██████╗ ██╗   ██╗
  ██╔════╝██╔══██╗████╗  ██║██╔══██╗██╔══██╗╚██╗ ██╔╝
  ██║     ███████║██╔██╗ ██║███████║██████╔╝ ╚████╔╝
  ██║     ██╔══██║██║╚██╗██║██╔══██║██╔══██╗  ╚██╔╝
  ╚██████╗██║  ██║██║ ╚████║██║  ██║██║  ██║   ██║
   ╚═════╝╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝
        SecArch Canary Token Generator v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) { 
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Token Types:\n" << RESET
              << "  --file <name>      สร้าง trap file ที่ alert เมื่อเปิด\n"
              << "  --url              สร้าง canary URL\n"
              << "  --pdf <name>       สร้าง PDF ที่ track เมื่อเปิด\n"
              << "  --word <name>      สร้าง Word document canary\n"
              << "  --ssh              สร้าง fake SSH key ที่ alert เมื่อใช้\n"
              << "  --env              สร้าง .env file ที่ track\n"
              << "  --list             แสดง tokens ที่สร้างไว้\n"
              << "  --monitor          monitor การ trigger ของ tokens\n"
              << "  --help             แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./canarytoken --file secret.txt\n"
              << "  ./canarytoken --pdf  contract.pdf\n"
              << "  ./canarytoken --ssh\n"
              << "  ./canarytoken --monitor\n\n";
}

std::string gen_token(int len = 32) { 
    static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<> dist(0, sizeof(chars) - 2);
    std::string token; 
    for (int i = 0; i < len; i++) token += chars[dist(rng)];
    return token;
}

std::string get_token_dir()  { 
    std::string dir = std::string(getenv("HOME") ? getenv("HOME") : "/root") + "/.secacrh/canary";
    fs::create_directories(dir);
    return dir;
}

void save_token(const std::string& token, const std::string& type, const std::string& name) { 
    std::string db = get_token_dir() + "/tokens.db";
    std::ofstream f(db, std::ios::app);
    time_t now = time(nullptr);
    char buf[30];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    f << token << "|" << type << "|" << name << "|" << buf << "|0\n";
}

std::string make_alert_script(const std::string& token, const std::string& type) {
   return "#!/bin/bash\n"
           "echo \"$(date) CANARY_TRIGGERED token=" + token + " type=" + type + " user=$(whoami) host=$(hostname) ip=$(hostname -I | awk '{print $1}')\" >> " +
           get_token_dir() + "/alerts.log\n"
           "wall \"[SECARCH ALERT] Canary token triggered: " + type + " token=" + token + " by $(whoami)@$(hostname)\" 2>/dev/null\n";
}

void create_file_token(const std::string& name) {
    std::string token = gen_token();
    std::string fname = name.empty() ? "secret_" + token.substr(0, 8) + ".txt" : name;

    std::string alert_script = get_token_dir() + "/alert_" + token + ".sh";
    std::ofstream sa(alert_script);
    sa << make_alert_script(token, "file;" + fname); 
    sa.close();
    std::system(("chmod+x " + alert_script).c_str());

    std::ofstream f(fname);
    f << "SECRET_KEY=" << gen_token() << "\n";
    f << "API_TOKEN=" << gen_token() << "\n";
    f << "DB_PASSWORD=" << gen_token(16) << "\n";
    f << "ADMIN_HASH=" << gen_token(64) << "\n";
    f.close();

    std::string wrapper = fname + ".monitor";
    std::ofstream w(wrapper);
    w << "#!/bin/bash\n"
      << "bash " << alert_script << "\n"
      << "cat " << fname << "\n";
    w.close();

    save_token(token, "file", fname);

    std::cout << "\n" << BOLD << CYAN << "  File Canary Token Created" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    log_ok("Token   : " + token);
    log_ok("File    : " + fname);
    log_info("Alert log: " + get_token_dir() + "/alerts.log");
    log_warn("วางไฟล์ไว้ที่ต้องการ trap แล้วรัน: inotifywait -m -e open " + fname + " | bash " + alert_script);
    std::cout << "\n";
}

void create_url_token() { 
    std::string token = gen_token(20);
    save_token(token, "url", "canary-url");

    std::string url = "http://canarytokens.org/generate?token=" + token;
    std::cout << "\n" << BOLD << CYAN << "  URL Canary Token" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    log_ok("Token   : " + token);
    std::cout << "  URL (canarytokens.org): " << GREEN << url << RESET << "\n\n";

    std::cout << "  Local tracking URL (ต้องมี web server):\n";
    std::cout << "  " << CYAN << "http://YOUR_IP:8080/track/" + token + RESET << "\n\n";

    std::cout << BOLD << "  เพิ่มใน documents:\n" << RESET;
    std::cout << "  HTML : <img src='http://YOUR_IP:8080/track/" + token + "'>\n";
    std::cout << "  MD   : ![](http://YOUR_IP:8080/track/" + token + ")\n\n";
}

void create_pdf_token(const std::string& name) { 
    std::string token = gen_token();
    std::string fname = name.empty() ? "document_" + token.substr(0, 6) + ".pdf" : name;

    if (std::system("which python3 > /dev/null 2>&1") != 0) { 
        log_warn("ต้องการ python3 สำหรับสร้าง PDF");
        return;
    }

    std::string py = "python3 -c \"\n"
        "try:\n"
        "    from reportlab.pdfgen import canvas\n"
        "    c = canvas.Canvas('" + fname + "')\n"
        "    c.drawString(100, 750, ''CONFIDENTIAL DOCUMENT')\n"
        "    c.drawString(100, 720,  'Internal Use Only')\n"
        "    c.save()\n"
        "    print('ok')\n"
        "except: print('no_reportlab')\n"
        "\"";

    std::string result = "";
    FILE* pipe = popen(py.c_str(), "r");
    char buf[64];
    if (pipe) { while (fgets(buf, sizeof(buf), pipe)) result += buf; pclose(pipe); }

    if (result.find("no_reportlab") != std::string::npos) {
        std::ofstream f(name + ".html");
        f << "<html><body><img src='http://YOUR_IP:8080/track/" + token + "' width=1 height=1>";
        f << "<h1>CONFIDENTIAL</h1><p>Internal Document</p></body></html>\n";
        f.close();
        fname += ".html";
        log_warn("ไม่พบ reportlab - สร้าง HTML canary แทน");
    }

    save_token(token, "pdf", fname);

    std::cout << "\n" << BOLD << CYAN << "  PDF Canary Token" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    log_ok("Token   : " + token);
    log_ok("File    : " + fname);
    log_info("เพิ่ม tracking pixel ใน PDF ด้วย URL: http://YOUR_IP:8080/track/" + token);
    std::cout << "\n";
} 

void create_ssh_token() {
    std::string token = gen_token(24);
    std::string key_comment = "user@server-" + token.substr(0, 8);

    std::cout << "\n" << BOLD << CYAN << "  SSH Key Canary Token" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    log_ok("Token: " + token);

    std::string fake_key = "-----BEGIN OPENSSH PRIVATE KEY-----\n";
    for (int i = 0; i < 8; i++) fake_key += gen_token(64) + "\n";
    fake_key += "-----END OPENSSH PRIVATE KEY-----\n";

    std::string fname = "id_rsa_" + token.substr(0, 8);
    std::ofstream f(fname);
    f << fake_key;
    f.close();
    std::system(("chmod 600 " + fname).c_str());

    std::string alert_script = get_token_dir() + "/ssh_alert_" + token + ".sh";
    std::ofstream sa(alert_script);
    sa << make_alert_script(token, "ssh-key");
    sa.close();

    save_token(token, "ssh", fname);

    log_ok("Fake key: " + fname);
    log_info("วางใว้ใน ~/.ssh/ ของ honeypot");
    log_info("Monitor: inotifywait -m -e access " + fname + " | bash " + alert_script);
    std::cout << "\n";
}

void create_env_token() { 
    std::string token = gen_token();
    std::string fname = ".env";
 
    std::ofstream f(fname);
    f << "# Application Configuration\n";
    f << "DB_HOST=localhost\n";
    f << "DB_PORT=5432\n";
    f << "DB_NAME=production\n";
    f << "DB_USER=admin\n";
    f << "DB_PASSWORD=" << gen_token(24) << "\n\n";
    f << "SECRET_KEY=" << gen_token(48) << "\n";
    f << "API_KEY=" << gen_token(32) << "\n";
    f << "JWT_SECRET=" << gen_token(64) << "\n\n";
    f << "AWS_ACCESS_KEY_ID=AKIA" << gen_token(16) << "\n";
    f << "AWS_SECRET_ACCESS_KEY=" << gen_token(40) << "\n";
    f.close();
 
    std::string alert_script = get_token_dir() + "/env_alert_" + token + ".sh";
    std::ofstream sa(alert_script);
    sa << make_alert_script(token, "env-file");
    sa.close();
 
    save_token(token, "env", fname);
 
    std::cout << "\n" << BOLD << CYAN << "  .env Canary Token" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    log_ok("Token: " + token);
    log_ok("File : " + fname);
    log_info("Monitor: inotifywait -m -e open .env | bash " + alert_script);
    std::cout << "\n";
}
void list_tokens() { 
    std::string db = get_token_dir() + "/tokens.db";
    std::cout << "\n" << BOLD << CYAN << "  Canary Tokens" << RESET << "\n";
    std::cout << CYAN << std::string(70, '-') << RESET << "\n";

    std::ifstream f(db);
    if (!f.is_open()) { log_warn("ยังไม่มี tokens"); return; }

    std::cout << "  " << BOLD << std::left
              << std::setw(36) << "Token"
              << std::setw(12) << "Type"
              << std::setw(20) << "Name"
              << "Created" << RESET << "\n";
    std::cout << CYAN << std::string(70, '-') << RESET << "\n";

    std::string line;
    while (std::getline(f, line)) { 
        std::istringstream ss(line);
        std::string token, type, name, created, triggered;
        std::getline(ss, token, '|'); 
        std::getline(ss, type, '|');
        std::getline(ss, name, '|');
        std::getline(ss, created, '|');
        std::getline(ss, triggered, '|');
        std::cout << "  " << std::setw(36) << token.substr(0, 32)
                  << std::setw(12) << type
                  << std::setw(20) << name
                  << created << "\n";
    }
    std::cout << "\n";
}

void monitor_tokens() { 
    std::string alert_log = get_token_dir() + "/alerts.log";
    std::cout << "\n" << BOLD << CYAN << "  Monitoring Canary Tokens" << RESET << "\n";
    std::cout << YELLOW << "  กด Ctrl+C เพื่อหยุด\n" << RESET;
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";

    if (!fs::exists(alert_log)) {
        std::ofstream f(alert_log);
        log_info("สร้าง alert log: " + alert_log);
    }

    log_info("Watching: " + alert_log);
    std::system(("tall -f " + alert_log + " | while read line; do echo \"\\033[0;31m[TRIGGERED]\\033[0m $line\"; done").c_str());
}

int main(int argc, char* argv[]) { 
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }
    std::string arg = argv[1];
    if (arg == "--help"    || arg == "-h")  { print_help(argv[0]);       return 0; }
    if (arg == "--url")                     { create_url_token();         return 0; }
    if (arg == "--ssh")                     { create_ssh_token();         return 0; }
    if (arg == "--env")                     { create_env_token();         return 0; }
    if (arg == "--list")                    { list_tokens();              return 0; }
    if (arg == "--monitor")                 { monitor_tokens();           return 0; }
    if (arg == "--file") { 
        std::string name = (argc > 2) ? argv[2] : "";
        create_file_token(name); return 0;
    }

    if (arg == "--pdf") { 
        std::string name = (argc > 2) ? argv[2] : "",
        create_pdf_token(name); return 0;
    }

    if (arg == "--word") { 
        log_warn("Word canary: ฝัง tracking URL ใน docx โดยใช้ python-docx");
        log_info("pip install python-docx --break-system-packages"); 
        return 0;
    }
    std::cerr << RED << "[x] " << RESET << "ไม่รู้จัก option: " << arg << "\n";
    return 1;
}