#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <array>
#include <memory>
#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <numeric>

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

struct DnsQuery {
    std::string domain;
    std::string subdomain;
    std::string type;
    std::string src_ip;
    int         count = 1;
};

void print_banner() { 
    std::cout << CYAN << BOLD << R"(
  ██████╗ ███╗   ██╗███████╗    ██████╗ ███████╗████████╗███████╗ ██████╗████████╗
  ██╔══██╗████╗  ██║██╔════╝    ██╔══██╗██╔════╝╚══██╔══╝██╔════╝██╔════╝╚══██╔══╝
  ██║  ██║██╔██╗ ██║███████╗    ██║  ██║█████╗     ██║   █████╗  ██║        ██║
  ██║  ██║██║╚██╗██║╚════██║    ██║  ██║██╔══╝     ██║   ██╔══╝  ██║        ██║
  ██████╔╝██║ ╚████║███████║    ██████╔╝███████╗   ██║   ███████╗╚██████╗   ██║
  ╚═════╝ ╚═╝  ╚═══╝╚══════╝    ╚═════╝ ╚══════╝   ╚═╝   ╚══════╝ ╚═════╝   ╚═╝
              SecArch DNS Exfiltration Detector v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) { 
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --live <iface>    monitor DNS queries แบบ realtime\n"
              << "  --pcap <file>     วิเคราะห์ pcap ไฟล์\n"
              << "  --log <file>      วิเคราะห์ DNS log ไฟล์\n"
              << "  --domain <n>   วิเคราะห์ domain เฉพาะ\n"
              << "  --threshold <n>   จำนวน queries ต่อนาทีที่ trigger alert (default: 50)\n"
              << "  --entropy         ตรวจจับ high-entropy subdomains (data encoding)\n"
              << "  --help            แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  sudo ./dnsexfil --live eth0\n"
              << "  ./dnsexfil --pcap capture.pcap\n"
              << "  ./dnsexfil --log /var/log/named.log --entropy\n\n";
}

double calc_entropy(const std::string& s) { 
    if (s.empty()) return 0.0;
    std::map<char, int> freq;
    for (char c : s) freq[c]++;
    double ent = 0.0;
    for (auto& [c, n] : freq) { 
        double p = (double)n / s.size();
        ent -= p * std::log2(p);
    }
    return ent; 
}

bool looks_like_encoded(const std::string& subdomain) {
    if (subdomain.size() < 20) return false;
    double ent = calc_entropy(subdomain);
    if (ent > 40) return true;
    int hex_chars = std::count_if(subdomain.begin(), subdomain.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
    if ((double)hex_chars / subdomain.size() > 0.8) return true; 
    return false;
}

std::string extract_subdomain(const std::string& domain) { 
    size_t last = domain.rfind('.');
    if (last == std::string::npos) return domain;
    size_t second = domain.rfind('.', last - 1);
    if (second == std::string::npos) return "";
    return domain.substr(0, second);
}

std::string extract_base_domain(const std::string& domain) { 
    size_t last = domain.rfind('.');
    if (last == std::string::npos) return domain;
    size_t second = domain.rfind('.', last - 1);
    if (second == std::string::npos) return domain;
    return domain.substr(second + 1);
}

void analyze_queries(const std::vector<std::string>& queries, int threshold) {
    std::map<std::string, int>         domain_count;
    std::map<std::string, int>         subdomain_len;
    std::map<std::string, std::vector<std::string>> suspicious;
    int high_entropy_count = 0;

    for (const auto& q : queries) { 
        std::string base = extract_base_domain(q);
        std::string sub = extract_subdomain(q);
        domain_count[base]++;

        if (!sub.empty()) { 
            subdomain_len[base] += sub.size();
            if (looks_like_encoded(sub)) { 
                high_entropy_count++;
                suspicious[base].push_back(sub);
            }
        }
    }

    std::cout << "\n" << BOLD << CYAN << "  DNS Analysis Results" << RESET << "\n";
    std::cout << CYAN << std::string(70, '-') << RESET << "\n\n";
    std::cout << "  Total queries : " << BOLD << queries.size() << RESET << "\n";
    std::cout << "  Unique domains: " << domain_count.size() << "\n";
    std::cout << "  High entropy  : " << (high_entropy_count > 0 ? RED : GREEN)
              << BOLD << high_entropy_count << RESET << "\n\n";

    std::vector<std::pair<std::string, int>> sorted(domain_count.begin(), domain_count.end());
    std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b){ return a.second > b.second; });

    std::cout << BOLD << "  Top queried domains:\n" << RESET;
    std::cout << "  " << std::left << std::setw(35) << "Domain" << std::setw(10) << "Queries" << "Status\n";
    std::cout << CYAN << std::string(70, '-') << RESET << "\n";

    int shown = 0;
    for (const auto& [dom, cnt]: sorted) { 
        if (++shown > 20) break;
        std::string status = "";
        std::string color = RESET;

        if (cnt > threshold) { status = "[HIGH VOLUME]"; color = RED; } 
        if (suspicious.count(dom)) { status += "[ENCODING SUBDOMAIN]"; color = RED; }
        if (subdomain_len.count(dom) && subdomain_len[dom] / std::max(cnt, 1) > 30)
            { status += "[LONG SUBDOMAIN]"; color = YELLOW; }

        std::cout << "  " << std::setw(35) << dom
                  << std::setw(10) << cnt
                  << color << status << RESET << "\n";
    }

    if (!suspicious.empty()) { 
        std::cout << "\n" << RED << BOLD << "  SUSPECTED DNS EXFILTRATION:\n" << RESET;
        for (const auto& [dom, subs]: suspicious) { 
            log_alert("Domain: " + dom);
            for (size_t i = 0; i < std::min(subs.size(), (size_t)3); i++) {
                double ent = calc_entropy(subs[i]);
                std::cout << "    subdomain: " << YELLOW << subs[i].substr(0 , 40)
                          << "..." << RESET
                          << "  entropy=" << std::fixed << std::setprecision(2) << ent << "\n";
            }
        }
    }
    std::cout << "\n";
}

void monitor_live(const std::string& iface, int threshold) { 
    std::cout << "\n" << BOLD << CYAN << "  Live DNS Monitoring: " << iface << RESET << "\n";
    std::cout << YELLOW << "  กด Ctrl+C เพื่อหยุด\n\n" << RESET;
    std::cout << CYAN << std::string(70, '-') << RESET << "\n";

    if (std::system("which tshark > /dev/null 2>&1") != 0) { 
        std::cerr << RED << "  [x] ต้องการ tshark: sudo pacman -S wireshark-cli\n" << RESET;
        return;
    }

    std::string cmd = "sudo tshark -i " + iface + " -Y 'dns.qry.name' "
                      "-T fields -e ip.src -e dns.qry.name -e dns.qry.type 2>/dev/null";

    std::map<std::string, int> domain_hits;
    std::vector<std::string> all_queries;

    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) { std::cerr << RED << "  [x] ไม่สามารถ capture ได้\n" << RESET; return; }

    char buf[512];
    while (fgets(buf, sizeof(buf), pipe)) { 
        std::string line(buf);
        std::istringstream ss(line);
        std::string src, domain, type;
        ss >> src >> domain >> type; 
        if (domain.empty()) continue;

        all_queries.push_back(domain);
        std::string base = extract_base_domain(domain);
        domain_hits[base]++;

        std::string sub = extract_subdomain(domain);
        std::string alert_color = RESET;
        std::string flags = "";

        if (domain_hits[base] > threshold) { flags += "[HIGH_VOL]"; alert_color = RED; }
        if (looks_like_encoded(sub))       { flags += "[ENCODED]";  alert_color = RED; }
        if (sub.size() > 40)               { flags += "[LONG_SUB]"; alert_color = YELLOW; }

        std::cout << "  " << std::left << std::setw(18) << src
                  << std::setw(45) << domain.substr(0, 44)
                  << alert_color << flags << RESET << "\n";

        if (!flags.empty() && flags.find("ENCODED") != std::string::npos)
            log_alert("Possible DNS exfiltration: " + base + " (" + src + ")");
    }
    pclose(pipe);
}

void analyze_pcap(const std::string& pcap, int threshold) { 
    std::cout << "\n" << BOLD << CYAN << "  PCAP Analysis: " << pcap << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::string out = exec("tshark -r " + pcap + " -Y 'dns.qry.name' "
                           "-T fields -e dns.rqy.name 2>/dev/null");
    std::vector<std::string> queries;
    std::istringstream ss(out);
    std::string line;
    while (std::getline(ss , line)) if (!line.empty()) queries.push_back(line);
    analyze_queries(queries, threshold);
}

void analyze_log(const std::string& logfile, int threshold) { 
    std::cout << "\n" << BOLD << CYAN << "  Log Analysis: " << logfile << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::ifstream f(logfile);
    if (!f.is_open()) { std::cerr << RED << "  [x] ไม่พบไฟล์: " << logfile << RESET << "\n"; return; }

    std::vector<std::string> queries;
    std::string line;
    while (std::getline(f, line)) { 
        size_t pos = line.find("query:");
        if (pos != std::string::npos) { 
            std::istringstream ls(line.substr(pos + 6));
            std::string domain;
            ls >> domain;
            if (!domain.empty()) queries.push_back(domain);
        }
    }
    analyze_queries(queries, threshold);
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }
    
    std::string arg = argv[1];
    int threshold   = 50;

    for (int i = 1; i < argc; i++) { 
        if (std::string(argv[i]) == "--threshold" && i + 1 < argc)
            threshold = std::stoi(argv[++i]);
    }

    if (arg == "--help"   || arg == "--h")   { print_help(argv[0]); return 0; }
    if (arg == "--live") { 
        if (argc < 3) { std::cerr << RED << "  [x] ระบุ interface\n" << RESET; return 1; }
        monitor_live(argv[2], threshold); return 0;
    }
    if (arg == "--pcap") { 
        if (argc < 3) { std::cerr << RED << "  [x] ระบุ pcap file\n" << RESET; return 1; }
        analyze_pcap(argv[2], threshold); return 0;
    }
    if (arg == "--log") { 
        if (argc < 3) { std::cerr << RED << "  [x] ระบุ log file\n" << RESET; return 1; }
        analyze_log(argv[2], threshold); return 0;
    }
    std::cerr << RED << "  [x] ไม่รู้จัก option: " << arg << RESET << "\n";
    return 1;
}
