#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <array>
#include <memory>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

void log_info(const std::string& m) { std::cout << GREEN  << "[+] " << RESET << m << "\n"; }
void log_warn(const std::string& m) { std::cout << YELLOW << "[!] " << RESET << m << "\n"; }

std::string exec(const std::string& cmd) {
    std::array<char, 1024> buf;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "";
    while (fgets(buf.data(), buf.size(), pipe.get()) != nullptr) result += buf.data();
    return result;
}

struct TimelineEvent {
    std::string date;
    std::string source;
    std::string type;
    std::string description;
    std::string raw;
};

void print_banner() {
    std::cout << CYAN << BOLD << R"(
   ██████╗ ███████╗██╗███╗   ██╗████████╗
  ██╔═══██╗██╔════╝██║████╗  ██║╚══██╔══╝
  ██║   ██║███████╗██║██╔██╗ ██║   ██║
  ██║   ██║╚════██║██║██║╚██╗██║   ██║
  ╚██████╔╝███████║██║██║ ╚████║   ██║
   ╚═════╝ ╚══════╝╚═╝╚═╝  ╚═══╝   ╚═╝
      SecArch OSINT Timeline Builder v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options] <target>\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --domain <d>    build timeline สำหรับ domain\n"
              << "  --ip <ip>       build timeline สำหรับ IP address\n"
              << "  --person <n>    build timeline สำหรับชื่อบุคคล\n"
              << "  --email <e>     build timeline สำหรับ email\n"
              << "  --full          รวบรวมทุก sources\n"
              << "  --export <f>    export timeline ไปยังไฟล์\n"
              << "  --help          แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./osinttimeline --domain example.com\n"
              << "  ./osinttimeline --ip 1.2.3.4 --full\n"
              << "  ./osinttimeline --domain example.com --export timeline.txt\n\n";
}

void print_separator() { std::cout << CYAN << std::string(70, '-') << RESET << "\n"; }

void print_event(const TimelineEvent& e, bool color = true) {
    std::string type_color = CYAN;
    if (e.type == "DNS")     type_color = GREEN;
    if (e.type == "WHOIS")   type_color = YELLOW;
    if (e.type == "SSL")     type_color = CYAN;
    if (e.type == "HTTP")    type_color = GREEN;
    if (e.type == "BREACH")  type_color = RED;
    if (e.type == "SHODAN")  type_color = YELLOW;

    std::cout << "  " << BOLD << std::left << std::setw(12) << e.date << RESET
              << type_color << std::setw(10) << "[" + e.type + "]" << RESET
              << std::setw(12) << e.source << " "
              << e.description << "\n";
}

std::vector<TimelineEvent> gather_whois(const std::string& target) {
    std::vector<TimelineEvent> events;
    log_info("Gathering WHOIS data...");

    std::string out = exec("whois " + target + " 2>/dev/null");
    std::istringstream ss(out);
    std::string line;

    auto extract_date = [](const std::string& l) {
        size_t p = l.find(':');
        if (p == std::string::npos) return std::string("");
        std::string val = l.substr(p + 1);
        val.erase(0, val.find_first_not_of(" \t"));
        if (!val.empty() && val.back() == '\n') val.pop_back();
        return val.substr(0, 10);
    };

    while (std::getline(ss, line)) {
        std::string lower = line;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

        if (lower.find("creation date") != std::string::npos || lower.find("created:") != std::string::npos) {
            TimelineEvent e;
            e.date = extract_date(line);
            e.source = "WHOIS";
            e.type = "WHOIS";
            e.description = "Domain registered";
            if (!e.date.empty()) events.push_back(e);
        }
        if (lower.find("updated date") != std::string::npos || lower.find("last-modified:") != std::string::npos) {
            TimelineEvent e;
            e.date = extract_date(line);
            e.source = "WHOIS";
            e.type = "WHOIS";
            e.description = "Last updated";
            if (!e.date.empty()) events.push_back(e);
        }
        if (lower.find("expiry date") != std::string::npos || lower.find("expir") != std::string::npos) {
            TimelineEvent e;
            e.date = extract_date(line);
            e.source = "WHOIS";
            e.type = "WHOIS";
            e.description = "Expires";
            if (!e.date.empty()) events.push_back(e);
        }
        if (lower.find("registrar:") != std::string::npos) {
            TimelineEvent e;
            e.date = "----";
            e.source = "WHOIS";
            e.type = "WHOIS";
            e.description = line.substr(line.find(':') + 1);
            e.description.erase(0, e.description.find_first_not_of(" \t"));
            if (!e.description.empty()) events.push_back(e);
        }
    }
    return events;
}

std::vector<TimelineEvent> gather_dns(const std::string& target) {
    std::vector<TimelineEvent> events;
    log_info("Gathering DNS records...");

    auto now = std::time(nullptr);
    char buf[12];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", std::localtime(&now));
    std::string today(buf);

    std::vector<std::string> record_types = {"A", "AAAA", "MX", "NS", "TXT", "CNAME", "SOA"};
    for (const auto& rt : record_types) {
        std::string out = exec("dig +short " + target + " " + rt + " 2>/dev/null");
        if (!out.empty() && out.find(";;") == std::string::npos) {
            std::istringstream ss(out);
            std::string line;
            while (std::getline(ss, line)) {
                if (line.empty()) continue;
                TimelineEvent e;
                e.date = today;
                e.source = "DNS";
                e.type = "DNS";
                e.description = rt + " record: " + line;
                events.push_back(e);
            }
        }
    }
    return events;
}

std::vector<TimelineEvent> gather_ssl(const std::string& target) {
    std::vector<TimelineEvent> events;
    log_info("Gathering SSL certificate data...");

    std::string out = exec("echo | openssl s_client -connect " + target + ":443 -servername " +
                           target + " 2>/dev/null | openssl x509 -noout -dates 2>/dev/null");
    if (out.empty()) return events;

    std::istringstream ss(out);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.find("notBefore=") != std::string::npos || line.find("notAfter=") != std::string::npos) {
            TimelineEvent e;
            e.source = "SSL";
            e.type   = "SSL";
            bool is_before = line.find("notBefore") != std::string::npos;
            e.description = is_before ? "SSL cert issued" : "SSL cert expires";
            std::string date_str = line.substr(line.find('=') + 1);

            struct tm tm = {};
            char* p = strptime(date_str.c_str(), "%b %d %H:%M:%S %Y", &tm);
            if (p) {
                char buf[12];
                strftime(buf, sizeof(buf), "%Y-%m-%d", &tm);
                e.date = std::string(buf);
            } else {
                e.date = date_str.substr(0, 10);
            }
            events.push_back(e);
        }
    }

    std::string ct_logs = exec("curl -s 'https://crt.sh/?q=" + target + "&output=json' 2>/dev/null | python3 -c \"import json,sys; data=json.load(sys.stdin); [print(d.get('entry_timestamp','')[:10],'|',d.get('name_value','')) for d in data[:10]]\" 2>/dev/null");
    if (!ct_logs.empty()) {
        std::istringstream css(ct_logs);
        std::string line2;
        while (std::getline(css, line2)) {
            if (line2.empty()) continue;
            size_t sep = line2.find('|');
            TimelineEvent e;
            e.date = (sep != std::string::npos) ? line2.substr(0, sep - 1) : "----";
            e.source = "crt.sh";
            e.type = "SSL";
            e.description = "CT log: " + (sep != std::string::npos ? line2.substr(sep + 2) : line2);
            events.push_back(e);
        }
    }
    return events;
}

std::vector<TimelineEvent> gather_http(const std::string& target) {
    std::vector<TimelineEvent> events;
    log_info("Gathering HTTP headers...");

    auto now = std::time(nullptr);
    char buf[12];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", std::localtime(&now));
    std::string today(buf);

    std::string headers = exec("curl -sI --max-time 10 https://" + target + " 2>/dev/null");

    auto add_header = [&](const std::string& h, const std::string& desc) {
        size_t pos = headers.find(h);
        if (pos != std::string::npos) {
            size_t end = headers.find('\n', pos);
            TimelineEvent e;
            e.date = today;
            e.source = "HTTP";
            e.type = "HTTP";
            e.description = desc + ": " + headers.substr(pos + h.size(), end - pos - h.size());
            events.push_back(e);
        }
    };

    add_header("Server: ",    "Server");
    add_header("X-Powered-By: ", "Framework");
    add_header("Last-Modified: ", "Last modified");

    return events;
}

void build_timeline(const std::string& target, const std::string& type, const std::string& export_file) {
    std::cout << "\n" << BOLD << CYAN << "  OSINT Timeline: " << target << RESET << "\n";
    print_separator();

    std::vector<TimelineEvent> all_events;

    if (type == "domain" || type == "full") {
        auto whois = gather_whois(target);
        auto dns   = gather_dns(target);
        auto ssl   = gather_ssl(target);
        auto http  = gather_http(target);
        all_events.insert(all_events.end(), whois.begin(), whois.end());
        all_events.insert(all_events.end(), dns.begin(),   dns.end());
        all_events.insert(all_events.end(), ssl.begin(),   ssl.end());
        all_events.insert(all_events.end(), http.begin(),  http.end());
    } else if (type == "ip") {
        auto dns = gather_dns(target);
        all_events.insert(all_events.end(), dns.begin(), dns.end());
        log_info("IP lookup: " + exec("curl -s ipinfo.io/" + target + " 2>/dev/null | python3 -m json.tool 2>/dev/null | head -20"));
    }

    std::sort(all_events.begin(), all_events.end(), [](const TimelineEvent& a, const TimelineEvent& b) {
        return a.date < b.date;
    });

    std::cout << "\n  " << BOLD << std::left
              << std::setw(12) << "Date"
              << std::setw(10) << "Type"
              << std::setw(12) << "Source"
              << "Description" << RESET << "\n";
    print_separator();

    for (const auto& e : all_events) print_event(e);

    std::cout << "\n  " << BOLD << "Total events: " << all_events.size() << RESET << "\n\n";

    if (!export_file.empty()) {
        std::ofstream f(export_file);
        f << "OSINT Timeline: " << target << "\n";
        f << std::string(70, '=') << "\n\n";
        for (const auto& e : all_events) {
            f << std::left << std::setw(12) << e.date
              << std::setw(10) << "[" + e.type + "]"
              << std::setw(12) << e.source
              << e.description << "\n";
        }
        log_info("Exported to: " + export_file);
    }
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }

    std::string type        = "domain";
    std::string target      = "";
    std::string export_file = "";

    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if ((a == "--domain" || a == "--ip" || a == "--person" || a == "--email") && i + 1 < argc) {
            type = a.substr(2);
            target = argv[++i];
        }
        if (a == "--export" && i + 1 < argc) export_file = argv[++i];
        if (a == "--full") type = "full";
        if (a == "--help" || a == "-h") { print_help(argv[0]); return 0; }
    }

    if (target.empty()) { log_warn("ระบุ target: --domain example.com"); return 1; }
    build_timeline(target, type, export_file);
    return 0;
}