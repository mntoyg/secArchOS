#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <array>
#include <memory>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <algorithm>

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

void log_ok(const std::string& m)   { std::cout << GREEN  << "  [v] " << RESET << m << "\n"; }
void log_warn(const std::string& m) { std::cout << YELLOW << "  [!] " << RESET << m << "\n"; }
void log_fail(const std::string& m) { std::cout << RED    << "  [x] " << RESET << m << "\n"; }

std::string exec(const std::string& cmd) {
    std::array<char, 1024> buf;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "";
    while (fgets(buf.data(), buf.size(), pipe.get()) != nullptr) result += buf.data();
    return result;
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ███████╗███████╗██╗         ████████╗██╗     ███████╗
  ██╔════╝██╔════╝██║         ╚══██╔══╝██║     ██╔════╝
  ███████╗███████╗██║            ██║   ██║     ███████╗
  ╚════██║╚════██║██║            ██║   ██║     ╚════██║
  ███████║███████║███████╗       ██║   ███████╗███████║
  ╚══════╝╚══════╝╚══════╝       ╚═╝   ╚══════╝╚══════╝
           SecArch SSL/TLS Auditor v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " <host> [port] [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --full         ตรวจสอบทุกอย่าง\n"
              << "  --cert         ตรวจสอบ certificate\n"
              << "  --ciphers      ตรวจสอบ cipher suites\n"
              << "  --protocols    ตรวจสอบ protocol versions\n"
              << "  --hsts         ตรวจสอบ HSTS header\n"
              << "  --vulns        ตรวจสอบ known vulnerabilities\n"
              << "  --grade        แสดง security grade\n"
              << "  --help         แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./ssltls example.com --full\n"
              << "  ./ssltls example.com 443 --cert\n"
              << "  ./ssltls example.com --grade\n\n";
}

void check_cert(const std::string& host, const std::string& port) {
    std::cout << "\n" << BOLD << CYAN << "  Certificate Analysis" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::string cmd = "echo | openssl s_client -connect " + host + ":" + port +
                      " -servername " + host + " 2>/dev/null | openssl x509 -noout -text 2>/dev/null";
    std::string out = exec(cmd);

    auto extract = [&](const std::string& key) {
        size_t pos = out.find(key);
        if (pos == std::string::npos) return std::string("");
        size_t end = out.find('\n', pos);
        return out.substr(pos + key.size(), end - pos - key.size());
    };

    std::string subject  = extract("Subject: ");
    std::string issuer   = extract("Issuer: ");
    std::string not_before = extract("Not Before: ");
    std::string not_after  = extract("Not After : ");

    std::cout << "  Subject  : " << BOLD << subject  << RESET << "\n";
    std::cout << "  Issuer   : " << issuer   << "\n";
    std::cout << "  Valid From: " << not_before << "\n";
    std::cout << "  Valid To  : " << not_after  << "\n";

    if (out.find("DNS:") != std::string::npos) {
        size_t pos = out.find("DNS:");
        size_t end = out.find('\n', pos);
        std::cout << "  SANs     : " << out.substr(pos, end - pos) << "\n";
    }

    std::string verify = exec("echo | openssl s_client -connect " + host + ":" + port +
                               " -servername " + host + " 2>&1 | grep 'Verify return code'");
    if (verify.find("ok") != std::string::npos) log_ok("Certificate valid and trusted");
    else log_fail("Certificate validation failed: " + verify);

    if (out.find("sha256") != std::string::npos) log_ok("Signature: SHA-256");
    else if (out.find("sha1") != std::string::npos) log_fail("Signature: SHA-1 (WEAK!)");

    std::string bits = exec("echo | openssl s_client -connect " + host + ":" + port +
                             " 2>/dev/null | openssl x509 -noout -text 2>/dev/null | grep 'Public-Key'");
    if (bits.find("4096") != std::string::npos || bits.find("2048") != std::string::npos) log_ok("Key size: " + bits);
    else log_warn("Key size: " + bits);

    std::cout << "\n";
}

void check_protocols(const std::string& host, const std::string& port) {
    std::cout << "\n" << BOLD << CYAN << "  Protocol Versions" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::vector<std::pair<std::string,std::string>> protos = {
        {"SSLv2",   "-ssl2"},
        {"SSLv3",   "-ssl3"},
        {"TLSv1.0", "-tls1"},
        {"TLSv1.1", "-tls1_1"},
        {"TLSv1.2", "-tls1_2"},
        {"TLSv1.3", "-tls1_3"},
    };

    for (const auto& [name, flag] : protos) {
        std::string cmd = "echo | openssl s_client -connect " + host + ":" + port +
                          " " + flag + " 2>&1 | grep -E 'CONNECTED|handshake failure|no protocols'";
        std::string result = exec(cmd);

        if (result.find("CONNECTED") != std::string::npos) {
            bool weak = (name == "SSLv2" || name == "SSLv3" || name == "TLSv1.0" || name == "TLSv1.1");
            if (weak) log_fail(name + ": ENABLED (INSECURE!)");
            else      log_ok(name + ": enabled");
        } else {
            bool weak = (name == "SSLv2" || name == "SSLv3" || name == "TLSv1.0" || name == "TLSv1.1");
            if (weak) log_ok(name + ": disabled (good)");
            else      log_warn(name + ": not supported");
        }
    }
    std::cout << "\n";
}

void check_ciphers(const std::string& host, const std::string& port) {
    std::cout << "\n" << BOLD << CYAN << "  Cipher Suites" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::string current = exec("echo | openssl s_client -connect " + host + ":" + port +
                                " 2>/dev/null | grep 'Cipher is'");
    std::cout << "  Current: " << BOLD << current << RESET;

    std::vector<std::string> weak_ciphers = {"RC4","DES","3DES","NULL","EXPORT","aNULL","eNULL","MD5"};
    std::vector<std::string> found_weak;

    for (const auto& cipher : weak_ciphers) {
        std::string cmd = "openssl s_client -connect " + host + ":" + port +
                          " -cipher " + cipher + " 2>&1 | grep CONNECTED";
        if (!exec(cmd).empty()) found_weak.push_back(cipher);
    }

    if (found_weak.empty()) log_ok("No weak ciphers found");
    else {
        for (const auto& c : found_weak) log_fail("Weak cipher enabled: " + c);
    }

    if (current.find("AES-256") != std::string::npos || current.find("CHACHA20") != std::string::npos)
        log_ok("Strong cipher in use");
    if (current.find("FORWARD") != std::string::npos || current.find("ECDHE") != std::string::npos)
        log_ok("Forward secrecy: enabled");
    else log_warn("Forward secrecy: not detected");

    std::cout << "\n";
}

void check_hsts(const std::string& host) {
    std::cout << "\n" << BOLD << CYAN << "  Security Headers" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    std::string headers = exec("curl -sI --max-time 10 https://" + host + " 2>/dev/null");

    auto check_header = [&](const std::string& h, bool required) {
        if (headers.find(h) != std::string::npos) log_ok(h + ": present");
        else if (required) log_fail(h + ": MISSING");
        else log_warn(h + ": missing");
    };

    check_header("Strict-Transport-Security", true);
    check_header("X-Content-Type-Options", false);
    check_header("X-Frame-Options", false);
    check_header("Content-Security-Policy", false);
    check_header("X-XSS-Protection", false);
    check_header("Referrer-Policy", false);

    if (headers.find("max-age=") != std::string::npos) {
        size_t pos = headers.find("max-age=") + 8;
        size_t end = headers.find_first_of(";\r\n", pos);
        long age = std::stol(headers.substr(pos, end - pos));
        if (age >= 31536000) log_ok("HSTS max-age >= 1 year");
        else log_warn("HSTS max-age < 1 year: " + std::to_string(age));
        if (headers.find("includeSubDomains") != std::string::npos) log_ok("HSTS includeSubDomains: yes");
        if (headers.find("preload") != std::string::npos) log_ok("HSTS preload: yes");
    }
    std::cout << "\n";
}

void check_vulns(const std::string& host, const std::string& port) {
    std::cout << "\n" << BOLD << CYAN << "  Known Vulnerabilities" << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    auto test_vuln = [&](const std::string& name, const std::string& cmd, bool bad_if_connected) {
        std::string result = exec(cmd);
        bool connected = result.find("CONNECTED") != std::string::npos;
        if (connected == bad_if_connected) log_fail(name + ": VULNERABLE");
        else log_ok(name + ": not vulnerable");
    };

    test_vuln("POODLE (SSLv3)",
        "echo | openssl s_client -connect " + host + ":" + port + " -ssl3 2>&1 | grep CONNECTED", true);

    test_vuln("DROWN (SSLv2)",
        "echo | openssl s_client -connect " + host + ":" + port + " -ssl2 2>&1 | grep CONNECTED", true);

    std::string heartbleed = exec("echo | openssl s_client -connect " + host + ":" + port +
                                   " -tlsextdebug 2>&1 | grep 'TLS server extension'");
    if (!heartbleed.empty()) log_ok("Heartbeat extension: detected (test manually)");
    else log_ok("Heartbleed: likely not vulnerable");

    std::string rc4 = exec("echo | openssl s_client -connect " + host + ":" + port +
                            " -cipher RC4 2>&1 | grep CONNECTED");
    if (!rc4.empty()) log_fail("RC4: ENABLED (VULNERABLE)");
    else log_ok("RC4: disabled");

    std::cout << "\n";
}

void show_grade(const std::string& host, const std::string& port) {
    std::cout << "\n" << BOLD << CYAN << "  Security Grade: " << host << RESET << "\n";
    std::cout << CYAN << std::string(60, '-') << RESET << "\n\n";

    int score = 100;
    std::vector<std::string> issues;

    auto proto_check = [&](const std::string& flag, const std::string& name, int penalty) {
        std::string r = exec("echo | openssl s_client -connect " + host + ":" + port + " " + flag + " 2>&1 | grep CONNECTED");
        if (!r.empty()) { score -= penalty; issues.push_back(name + " enabled"); }
    };

    proto_check("-ssl2",   "SSLv2",   30);
    proto_check("-ssl3",   "SSLv3",   25);
    proto_check("-tls1",   "TLSv1.0", 15);
    proto_check("-tls1_1", "TLSv1.1", 10);

    std::string headers = exec("curl -sI --max-time 5 https://" + host + " 2>/dev/null");
    if (headers.find("Strict-Transport-Security") == std::string::npos) { score -= 10; issues.push_back("No HSTS"); }

    std::string cert = exec("echo | openssl s_client -connect " + host + ":" + port + " 2>&1 | grep 'Verify return code'");
    if (cert.find("ok") == std::string::npos) { score -= 20; issues.push_back("Certificate invalid"); }

    score = std::max(0, score);
    std::string grade, color;
    if      (score >= 90) { grade = "A+"; color = GREEN; }
    else if (score >= 80) { grade = "A";  color = GREEN; }
    else if (score >= 70) { grade = "B";  color = CYAN;  }
    else if (score >= 60) { grade = "C";  color = YELLOW;}
    else if (score >= 50) { grade = "D";  color = YELLOW;}
    else                  { grade = "F";  color = RED;   }

    std::cout << "  Grade : " << color << BOLD << grade << RESET << "\n";
    std::cout << "  Score : " << color << BOLD << score << "/100" << RESET << "\n\n";

    if (!issues.empty()) {
        std::cout << BOLD << "  Issues found:\n" << RESET;
        for (const auto& i : issues) log_fail(i);
    } else {
        log_ok("No major issues found");
    }
    std::cout << "\n";
}

int main(int argc, char* argv[]) {
    print_banner();
    if (argc < 2) { print_help(argv[0]); return 0; }

    std::string host = argv[1];
    std::string port = "443";
    std::string mode = "--full";

    if (argc >= 3) {
        std::string a2 = argv[2];
        if (a2[0] != '-') { port = a2; if (argc >= 4) mode = argv[3]; }
        else mode = a2;
    }

    if (host == "--help" || host == "-h") { print_help(argv[0]); return 0; }

    std::cout << "\n" << BOLD << "  Target: " << CYAN << host << ":" << port << RESET << "\n";

    if (mode == "--full" || mode == "--cert")      check_cert(host, port);
    if (mode == "--full" || mode == "--protocols") check_protocols(host, port);
    if (mode == "--full" || mode == "--ciphers")   check_ciphers(host, port);
    if (mode == "--full" || mode == "--hsts")      check_hsts(host);
    if (mode == "--full" || mode == "--vulns")     check_vulns(host, port);
    if (mode == "--full" || mode == "--grade")     show_grade(host, port);

    return 0;
}