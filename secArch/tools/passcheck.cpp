#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>
#include <cstdint>

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

struct PasswordResult {
    std::string password;
    int         score;
    std::string strength;
    std::string color;
    double      entropy;
    std::vector<std::string> passed;
    std::vector<std::string> failed;
    std::vector<std::string> suggestions;
};

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██████╗  █████╗ ███████╗███████╗ ██████╗██╗  ██╗███████╗ ██████╗██╗  ██╗
  ██╔══██╗██╔══██╗██╔════╝██╔════╝██╔════╝██║  ██║██╔════╝██╔════╝██║ ██╔╝
  ██████╔╝███████║███████╗███████╗██║     ███████║█████╗  ██║     █████╔╝
  ██╔═══╝ ██╔══██║╚════██║╚════██║██║     ██╔══██║██╔══╝  ██║     ██╔═██╗
  ██║     ██║  ██║███████║███████║╚██████╗██║  ██║███████╗╚██████╗██║  ██╗
  ╚═╝     ╚═╝  ╚═╝╚══════╝╚══════╝ ╚═════╝╚═╝  ╚═╝╚══════╝ ╚═════╝╚═╝  ╚═╝
           SecArch Password Strength Checker v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --check <password>     เช็ค password เดียว\n"
              << "  --interactive          โหมด interactive ใส่ได้หลาย password\n"
              << "  --file <file>          เช็ค passwords จากไฟล์ (ทีละบรรทัด)\n"
              << "  --generate             generate strong password\n"
              << "  --generate <len>       generate password ยาวตามที่กำหนด\n"
              << "  --help                 แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./passcheck --check MyPassword123\n"
              << "  ./passcheck --interactive\n"
              << "  ./passcheck --file passwords.txt\n"
              << "  ./passcheck --generate 24\n\n";
}

bool has_lower(const std::string& p)   { return std::any_of(p.begin(), p.end(), ::islower); }
bool has_upper(const std::string& p)   { return std::any_of(p.begin(), p.end(), ::isupper); }
bool has_digit(const std::string& p)   { return std::any_of(p.begin(), p.end(), ::isdigit); }
bool has_symbol(const std::string& p)  {
    return std::any_of(p.begin(), p.end(), [](char c) {
        return !::isalnum(c) && ::isprint(c);
    });
}

bool is_common(const std::string& p) {
    std::vector<std::string> common = {
        "password","123456","password123","admin","letmein",
        "qwerty","abc123","monkey","master","dragon",
        "111111","baseball","iloveyou","trustno1","sunshine",
        "princess","welcome","shadow","superman","michael",
        "football","batman","pass","root","toor","test"
    };
    std::string lower = p;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    for (const auto& c : common)
        if (lower == c) return true;
    return false;
}

bool has_repeat(const std::string& p) {
    for (size_t i = 0; i + 2 < p.size(); i++)
        if (p[i] == p[i+1] && p[i+1] == p[i+2]) return true;
    return false;
}

bool has_sequence(const std::string& p) {
    std::vector<std::string> seqs = {
        "abcdefghijklmnopqrstuvwxyz",
        "qwertyuiopasdfghjklzxcvbnm",
        "0123456789"
    };
    std::string lower = p;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    for (const auto& seq : seqs)
        for (size_t i = 0; i + 2 < seq.size(); i++)
            if (lower.find(seq.substr(i, 3)) != std::string::npos) return true;
    return false;
}

double calc_entropy(const std::string& p) {
    int pool = 0;
    if (has_lower(p))  pool += 26;
    if (has_upper(p))  pool += 26;
    if (has_digit(p))  pool += 10;
    if (has_symbol(p)) pool += 32;
    if (pool == 0) return 0;
    return p.size() * std::log2(pool);
}

PasswordResult analyze(const std::string& password) {
    PasswordResult r;
    r.password = password;
    r.score    = 0;
    r.entropy  = calc_entropy(password);

    if (is_common(password)) {
        r.failed.push_back("อยู่ใน common password list");
        r.suggestions.push_back("อย่าใช้ password ที่พบบ่อย");
    }

    if (password.size() >= 8)  { r.score += 1; r.passed.push_back("ความยาว >= 8 ตัว"); }
    else                       { r.failed.push_back("ความยาวน้อยกว่า 8 ตัว"); r.suggestions.push_back("เพิ่มความยาวเป็นอย่างน้อย 12 ตัว"); }

    if (password.size() >= 12) { r.score += 1; r.passed.push_back("ความยาว >= 12 ตัว"); }
    else                       { r.suggestions.push_back("ความยาว 16+ ตัวจะปลอดภัยมากขึ้น"); }

    if (password.size() >= 16) { r.score += 1; r.passed.push_back("ความยาว >= 16 ตัว"); }

    if (has_lower(password))   { r.score += 1; r.passed.push_back("มีตัวพิมพ์เล็ก (a-z)"); }
    else                       { r.failed.push_back("ไม่มีตัวพิมพ์เล็ก"); r.suggestions.push_back("เพิ่มตัวพิมพ์เล็ก a-z"); }

    if (has_upper(password))   { r.score += 1; r.passed.push_back("มีตัวพิมพ์ใหญ่ (A-Z)"); }
    else                       { r.failed.push_back("ไม่มีตัวพิมพ์ใหญ่"); r.suggestions.push_back("เพิ่มตัวพิมพ์ใหญ่ A-Z"); }

    if (has_digit(password))   { r.score += 1; r.passed.push_back("มีตัวเลข (0-9)"); }
    else                       { r.failed.push_back("ไม่มีตัวเลข"); r.suggestions.push_back("เพิ่มตัวเลข 0-9"); }

    if (has_symbol(password))  { r.score += 2; r.passed.push_back("มี special characters (!@#$...)"); }
    else                       { r.failed.push_back("ไม่มี special characters"); r.suggestions.push_back("เพิ่ม !@#$%^&*() เพื่อความแข็งแกร่ง"); }

    if (!has_repeat(password)) { r.score += 1; r.passed.push_back("ไม่มีตัวอักษรซ้ำติดกัน 3 ตัว"); }
    else                       { r.failed.push_back("มีตัวอักษรซ้ำติดกัน (aaa, 111)"); r.suggestions.push_back("หลีกเลี่ยงตัวอักษรซ้ำติดกัน"); }

    if (!has_sequence(password)) { r.score += 1; r.passed.push_back("ไม่มี keyboard sequence"); }
    else                         { r.failed.push_back("มี keyboard sequence (abc, qwerty)"); r.suggestions.push_back("หลีกเลี่ยง sequence เช่น abc, 123, qwerty"); }

    if (r.entropy >= 60)  { r.score += 1; r.passed.push_back("Entropy >= 60 bits"); }
    if (r.entropy >= 80)  { r.score += 1; r.passed.push_back("Entropy >= 80 bits"); }

    if (is_common(password)) r.score = std::min(r.score, 1);

    if      (r.score <= 2)  { r.strength = "VERY WEAK";  r.color = RED; }
    else if (r.score <= 4)  { r.strength = "WEAK";       r.color = RED; }
    else if (r.score <= 6)  { r.strength = "FAIR";       r.color = YELLOW; }
    else if (r.score <= 8)  { r.strength = "STRONG";     r.color = GREEN; }
    else                    { r.strength = "VERY STRONG"; r.color = GREEN; }

    return r;
}

void print_result(const PasswordResult& r, bool hide_pass = false) {
    std::cout << "\n" << BOLD << CYAN << "  ══ Password Analysis ══" << RESET << "\n\n";

    if (hide_pass)
        std::cout << "  Password  : " << std::string(r.password.size(), '*') << "\n";
    else
        std::cout << "  Password  : " << BOLD << r.password << RESET << "\n";

    std::cout << "  Strength  : " << r.color << BOLD << r.strength << RESET << "\n";
    std::cout << "  Score     : " << r.color << BOLD << r.score << "/12" << RESET << "\n";
    std::cout << "  Entropy   : " << std::fixed << std::setprecision(1) << r.entropy << " bits\n";

    std::string bar = "";
    int filled = (r.score * 20) / 12;
    bar += r.color;
    for (int i = 0; i < 20; i++) bar += (i < filled) ? "█" : "░";
    bar += RESET;
    std::cout << "  Strength  : [" << bar << "]\n\n";

    if (!r.passed.empty()) {
        std::cout << BOLD << "  Checks passed:\n" << RESET;
        for (const auto& p : r.passed)
            std::cout << "    " << GREEN << "v " << RESET << p << "\n";
        std::cout << "\n";
    }

    if (!r.failed.empty()) {
        std::cout << BOLD << "  Checks failed:\n" << RESET;
        for (const auto& f : r.failed)
            std::cout << "    " << RED << "x " << RESET << f << "\n";
        std::cout << "\n";
    }

    if (!r.suggestions.empty()) {
        std::cout << BOLD << "  Suggestions:\n" << RESET;
        for (const auto& s : r.suggestions)
            std::cout << "    " << YELLOW << "! " << RESET << s << "\n";
        std::cout << "\n";
    }

    int crack_time_score = r.score;
    std::string crack_time;
    if      (crack_time_score <= 2) crack_time = "น้อยกว่า 1 วินาที";
    else if (crack_time_score <= 4) crack_time = "ไม่กี่นาที — ไม่กี่ชั่วโมง";
    else if (crack_time_score <= 6) crack_time = "ไม่กี่วัน — ไม่กี่สัปดาห์";
    else if (crack_time_score <= 8) crack_time = "หลายปี";
    else                            crack_time = "หลายศตวรรษขึ้นไป";

    std::cout << "  Crack time (estimate) : " << BOLD << crack_time << RESET << "\n\n";
}

void check_single(const std::string& password) {
    auto r = analyze(password);
    print_result(r);
}

void interactive_mode() {
    std::cout << BOLD << "  Interactive Mode — พิมพ์ 'quit' เพื่อออก\n\n" << RESET;
    while (true) {
        std::cout << CYAN << "  Enter password: " << RESET;
        std::string password;
        std::getline(std::cin, password);
        if (password == "quit" || password == "exit" || password == "q") break;
        if (password.empty()) continue;
        auto r = analyze(password);
        print_result(r, true);
    }
}

void check_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << RED << "[x] " << RESET << "ไม่พบไฟล์: " << filename << "\n";
        return;
    }

    std::cout << BOLD << "\n  Checking passwords from: " << filename << "\n\n" << RESET;

    std::string line;
    int total = 0, weak = 0, fair = 0, strong = 0;

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        auto r = analyze(line);
        total++;

        std::string masked = std::string(std::min((int)line.size(), 3), '*') +
                             line.substr(std::min((int)line.size(), 3));

        std::cout << "  " << std::left << std::setw(25) << masked
                  << r.color << BOLD << std::setw(12) << r.strength << RESET
                  << "  Score: " << r.score << "/12"
                  << "  Entropy: " << std::fixed << std::setprecision(0) << r.entropy << " bits\n";

        if      (r.score <= 4) weak++;
        else if (r.score <= 6) fair++;
        else                   strong++;
    }

    std::cout << "\n" << BOLD
              << "  Total   : " << total  << "\n"
              << "  " << RED    << "Weak    : " << weak   << RESET << "\n"
              << "  " << YELLOW << "Fair    : " << fair   << RESET << "\n"
              << "  " << GREEN  << "Strong  : " << strong << RESET << "\n\n";
}

std::string generate_password(int length = 20) {
    const std::string lower   = "abcdefghijklmnopqrstuvwxyz";
    const std::string upper   = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    const std::string digits  = "0123456789";
    const std::string symbols = "!@#$%^&*()_+-=[]{}|;:,.<>?";
    const std::string all     = lower + upper + digits + symbols;

    std::string pass = "";
    srand(static_cast<unsigned>(time(nullptr)));

    pass += lower[rand() % lower.size()];
    pass += upper[rand() % upper.size()];
    pass += digits[rand() % digits.size()];
    pass += symbols[rand() % symbols.size()];

    for (int i = 4; i < length; i++)
        pass += all[rand() % all.size()];

    std::shuffle(pass.begin(), pass.end(), std::mt19937(std::random_device{}()));
    return pass;
}

int main(int argc, char* argv[]) {
    print_banner();

    if (argc < 2) { print_help(argv[0]); return 0; }

    std::string arg = argv[1];

    if (arg == "--help" || arg == "-h") { print_help(argv[0]); return 0; }

    if (arg == "--check") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุ password: --check MyPassword\n"; return 1; }
        check_single(argv[2]);
        return 0;
    }

    if (arg == "--interactive" || arg == "-i") {
        interactive_mode();
        return 0;
    }

    if (arg == "--file") {
        if (argc < 3) { std::cerr << RED << "[x] " << RESET << "ระบุไฟล์: --file passwords.txt\n"; return 1; }
        check_file(argv[2]);
        return 0;
    }

    if (arg == "--generate") {
        int len = 20;
        if (argc >= 3) {
            try { len = std::stoi(argv[2]); }
            catch (...) { len = 20; }
        }
        if (len < 8) { std::cerr << YELLOW << "[!] " << RESET << "ความยาวน้อยเกินไป — ใช้ 8 แทน\n"; len = 8; }

        std::cout << "\n" << BOLD << CYAN << "  ══ Password Generator ══" << RESET << "\n\n";
        std::cout << "  Generating " << len << " passwords:\n\n";
        for (int i = 0; i < 5; i++) {
            std::string pass = generate_password(len);
            auto r = analyze(pass);
            std::cout << "  " << GREEN << BOLD << pass << RESET
                      << "  [" << r.strength << " — " << (int)r.entropy << " bits]\n";
        }
        std::cout << "\n";
        return 0;
    }

    std::cerr << RED << "[x] " << RESET << "ไม่รู้จัก option: " << arg << "\n";
    print_help(argv[0]);
    return 1;
}