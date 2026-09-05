#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <array>
#include <memory>

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

void log_info(const std::string& m) { std::cout << GREEN  << "[+] " << RESET << m << "\n"; }
void log_warn(const std::string& m) { std::cout << YELLOW << "[!] " << RESET << m << "\n"; }
void log_ok(const std::string& m)   { std::cout << GREEN  << "[v] " << RESET << BOLD << m << RESET << "\n"; }

std::string exec_out(const std::string& cmd) {
    std::array<char, 256> buf;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "";
    while (fgets(buf.data(), buf.size(), pipe.get()) != nullptr) result += buf.data();
    if (!result.empty() && result.back() == '\n') result.pop_back();
    return result;
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " --identify <hash>\n"
              << "  " << prog << " --crack <hash>\n"
              << "  " << prog << " --generate <md5|sha1|sha256|sha512> <string>\n"
              << "  " << prog << " --online <hash>\n\n";
}

std::string identify_hash(const std::string& hash) {
    size_t len = hash.size();
    if (hash.substr(0,3) == "$1$") return "MD5crypt (hashcat -m 500)";
    if (hash.substr(0,3) == "$6$") return "SHA512crypt (hashcat -m 1800)";
    if (hash.substr(0,4) == "$2a$" || hash.substr(0,4) == "$2b$") return "bcrypt (hashcat -m 3200)";
    if (len == 32)  return "MD5 (hashcat -m 0)";
    if (len == 40)  return "SHA1 (hashcat -m 100)";
    if (len == 64)  return "SHA256 (hashcat -m 1400)";
    if (len == 128) return "SHA512 (hashcat -m 1700)";
    return "Unknown";
}

void show_identify(const std::string& hash) {
    std::cout << "\n" << BOLD << CYAN << "  Hash Identification" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    std::cout << "  Hash   : " << BOLD << hash   << RESET << "\n";
    std::cout << "  Length : " << hash.size()    << " chars\n";
    std::cout << "  Type   : " << GREEN << BOLD << identify_hash(hash) << RESET << "\n\n";
    std::string hashid = exec_out("hashid '" + hash + "' 2>/dev/null | head -3");
    if (!hashid.empty()) std::cout << "  hashid : " << hashid << "\n\n";
}

void crack_hash(const std::string& hash) {
    std::cout << "\n" << BOLD << CYAN << "  Cracking: " << hash << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n";
    std::string type = identify_hash(hash);
    log_info("Type: " + type);

    int mode = 0;
    size_t len = hash.size();
    if (len == 40)  mode = 100;
    if (len == 64)  mode = 1400;
    if (len == 128) mode = 1700;
    if (hash.substr(0,3) == "$1$") mode = 500;
    if (hash.substr(0,3) == "$6$") mode = 1800;

    std::string wl = "/usr/share/wordlists/rockyou.txt";
    if (!std::ifstream(wl).good()) {
        log_warn("ไม่พบ rockyou.txt — ลอง john แทน");
        std::ofstream f("/tmp/hash.txt"); f << hash << "\n"; f.close();
        std::system("john --wordlist=/usr/share/wordlists/rockyou.txt /tmp/hash.txt 2>/dev/null");
        std::system("john --show /tmp/hash.txt");
        return;
    }

    std::ofstream f("/tmp/hash.txt"); f << hash << "\n"; f.close();
    std::string cmd = "hashcat -a 0 -m " + std::to_string(mode) + " /tmp/hash.txt " + wl + " --potfile-disable 2>/dev/null";
    std::system(cmd.c_str());
    std::string result = exec_out("hashcat -m " + std::to_string(mode) + " /tmp/hash.txt --show 2>/dev/null");
    if (!result.empty()) std::cout << GREEN << BOLD << "\n  CRACKED: " << result << RESET << "\n\n";
    else log_warn("ไม่พบรหัสผ่าน");
}

void generate_hash(const std::string& type, const std::string& input) {
    std::cout << "\n" << BOLD << CYAN << "  Generate Hash" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    std::string cmd;
    if      (type == "md5")    cmd = "echo -n '" + input + "' | md5sum | cut -d' ' -f1";
    else if (type == "sha1")   cmd = "echo -n '" + input + "' | sha1sum | cut -d' ' -f1";
    else if (type == "sha256") cmd = "echo -n '" + input + "' | sha256sum | cut -d' ' -f1";
    else if (type == "sha512") cmd = "echo -n '" + input + "' | sha512sum | cut -d' ' -f1";
    else { std::cerr << RED << "[x] รองรับ: md5/sha1/sha256/sha512\n" << RESET; return; }
    std::string result = exec_out(cmd);
    std::cout << "  Input : " << BOLD << input  << RESET << "\n";
    std::cout << "  Type  : " << BOLD << type   << RESET << "\n";
    std::cout << "  Hash  : " << GREEN << BOLD << result << RESET << "\n\n";
}

void lookup_online(const std::string& hash) {
    std::cout << "\n" << BOLD << CYAN << "  Online Lookup" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    std::cout << "  Hash: " << BOLD << hash << RESET << "\n\n";
    std::cout << "  ลองค้นหาที่:\n";
    std::cout << "  " << GREEN << "https://crackstation.net\n" << RESET;
    std::cout << "  " << GREEN << "https://hashes.com/en/decrypt/hash\n" << RESET;
    std::cout << "  " << GREEN << "https://md5decrypt.net\n\n" << RESET;
}

int main(int argc, char* argv[]) {
    std::cout << CYAN << BOLD << "  SecArch Hash Cracker v1.0\n" << RESET << "\n";
    if (argc < 2) { print_help(argv[0]); return 0; }
    std::string arg = argv[1];
    if (arg == "--help" || arg == "-h") { print_help(argv[0]); return 0; }
    if (arg == "--identify") {
        if (argc < 3) { std::cerr << RED << "[x] ระบุ hash\n" << RESET; return 1; }
        show_identify(argv[2]); return 0;
    }
    if (arg == "--crack") {
        if (argc < 3) { std::cerr << RED << "[x] ระบุ hash\n" << RESET; return 1; }
        crack_hash(argv[2]); return 0;
    }
    if (arg == "--generate") {
        if (argc < 4) { std::cerr << RED << "[x] ระบุ: --generate md5 password\n" << RESET; return 1; }
        generate_hash(argv[2], argv[3]); return 0;
    }
    if (arg == "--online") {
        if (argc < 3) { std::cerr << RED << "[x] ระบุ hash\n" << RESET; return 1; }
        lookup_online(argv[2]); return 0;
    }
    std::cerr << RED << "[x] ไม่รู้จัก: " << arg << RESET << "\n";
    return 1;
}