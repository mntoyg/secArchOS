#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <random>
#include <chrono>
#include <thread>

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

std::string trim(std::string s) {
    s.erase(0, s.find_first_not_of(" \t\r\n"));
    if (!s.empty()) s.erase(s.find_last_not_of(" \t\r\n") + 1);
    return s;
}

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ██████╗  █████╗ ███████╗███████╗ ██████╗██████╗  █████╗  ██████╗██╗  ██╗
  ██╔══██╗██╔══██╗██╔════╝██╔════╝██╔════╝██╔══██╗██╔══██╗██╔════╝██║ ██╔╝
  ██████╔╝███████║███████╗███████╗██║     ██████╔╝███████║██║     █████╔╝
  ██╔═══╝ ██╔══██║╚════██║╚════██║██║     ██╔══██╗██╔══██║██║     ██╔═██╗
  ██║     ██║  ██║███████║███████║╚██████╗██║  ██║██║  ██║╚██████╗██║  ██╗
  ╚═╝     ╚═╝  ╚═╝╚══════╝╚══════╝ ╚═════╝╚═╝  ╚═╝╚═╝  ╚═╝ ╚═════╝╚═╝  ╚═╝
          SecArch Password Cracker Trainer v1.0 — Educational Only
)" << RESET;
    std::cout << YELLOW << "  [!] สำหรับการเรียนรู้เท่านั้น!\n\n" << RESET;
}

void print_help() {
    std::cout << "\n" << BOLD << "Commands:\n" << RESET
              << "  learn hash         เรียนรู้เรื่อง hashing\n"
              << "  learn attack       เรียนรู้ประเภทของ attacks\n"
              << "  learn defense      เรียนรู้วิธีป้องกัน\n"
              << "  learn rainbow      เรียนรู้ rainbow tables\n"
              << "  learn salting      เรียนรู้ password salting\n"
              << "  simulate dict      จำลอง dictionary attack\n"
              << "  simulate brute     จำลอง brute force attack\n"
              << "  simulate rainbow   จำลอง rainbow table attack\n"
              << "  analyze <password> วิเคราะห์ความแข็งแกร่งของ password\n"
              << "  quiz               ทดสอบความรู้\n"
              << "  exit               ออก\n\n";
}

void learn_hashing() {
    std::cout << "\n" << BOLD << CYAN << "  Password Hashing\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  Hash คืออะไร?\n" << RESET
              << "  Hash คือ function ที่แปลง password เป็น string ที่ไม่สามารถ\n"
              << "  ย้อนกลับได้ ใช้เก็บใน database แทน plaintext\n\n";

    std::cout << BOLD << "  Hash Types ที่พบบ่อย:\n" << RESET;

    struct HashInfo { std::string name, length, speed, safe; };
    std::vector<HashInfo> hashes = {
        {"MD5",       "32 chars", "เร็วมาก",   RED    + "ไม่ปลอดภัย" + RESET},
        {"SHA1",      "40 chars", "เร็ว",       RED    + "ไม่ปลอดภัย" + RESET},
        {"SHA256",    "64 chars", "เร็วปานกลาง",YELLOW + "พอได้"      + RESET},
        {"SHA512",    "128 chars","ปานกลาง",    YELLOW + "พอได้"      + RESET},
        {"bcrypt",    "60 chars", "ช้า (ตั้งใจ)",GREEN  + "ปลอดภัย"   + RESET},
        {"Argon2",    "varies",   "ช้า (ตั้งใจ)",GREEN  + "ปลอดภัยสุด"+ RESET},
        {"PBKDF2",    "varies",   "ช้า (ตั้งใจ)",GREEN  + "ปลอดภัย"   + RESET},
    };

    std::cout << "  " << BOLD << std::left
              << std::setw(12) << "Algorithm"
              << std::setw(14) << "Length"
              << std::setw(18) << "Speed"
              << "Safety" << RESET << "\n";
    std::cout << CYAN << std::string(65, '-') << RESET << "\n";
    for (const auto& h : hashes)
        std::cout << "  " << std::setw(12) << h.name << std::setw(14) << h.length
                  << std::setw(18) << h.speed << h.safe << "\n";

    std::cout << "\n" << BOLD << "  ตัวอย่าง MD5 hash:\n" << RESET
              << "  password  ->  5f4dcc3b5aa765d61d8327deb882cf99\n"
              << "  password1 ->  7c6a180b36896a0a8c02787eeafb0e4c\n"
              << "  Password  ->  dc647eb65e6711e155375218212b3964\n\n"
              << "  สังเกตว่าเปลี่ยนแค่ 1 ตัวอักษร hash เปลี่ยนทั้งหมดเลย!\n\n";
}

void learn_attacks() {
    std::cout << "\n" << BOLD << CYAN << "  Password Attack Methods\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << GREEN << "  1. Dictionary Attack\n" << RESET
              << "  ลอง passwords จาก wordlist เช่น rockyou.txt\n"
              << "  เหมาะกับ: weak/common passwords\n"
              << "  Tool: hashcat -a 0, john --wordlist\n"
              << "  ความเร็ว: เร็วมาก (ล้าน passwords/วินาที)\n\n";

    std::cout << BOLD << YELLOW << "  2. Brute Force Attack\n" << RESET
              << "  ลองทุก combination ของ characters\n"
              << "  เหมาะกับ: short passwords (<= 8 chars)\n"
              << "  Tool: hashcat -a 3, john --incremental\n"
              << "  ความเร็ว: ขึ้นอยู่กับความยาวและ charset\n\n";

    std::cout << BOLD << RED << "  3. Rainbow Table Attack\n" << RESET
              << "  ใช้ precomputed hash table เพื่อ reverse hash\n"
              << "  เหมาะกับ: unsalted hashes เช่น MD5, SHA1\n"
              << "  Tool: ophcrack, rainbowcrack\n"
              << "  ป้องกัน: ใช้ salt!\n\n";

    std::cout << BOLD << CYAN << "  4. Rule-based Attack\n" << RESET
              << "  ดัดแปลง wordlist ด้วย rules เช่น\n"
              << "  password -> Password, p@ssword, password123\n"
              << "  Tool: hashcat -a 0 -r rules/best64.rule\n\n";

    std::cout << BOLD << "  5. Credential Stuffing\n" << RESET
              << "  ใช้ leaked username/password จาก data breaches\n"
              << "  ลองกับ services อื่นๆ\n"
              << "  ป้องกัน: ไม่ใช้ password ซ้ำ!\n\n";
}

void learn_defense() {
    std::cout << "\n" << BOLD << CYAN << "  Password Defense Strategies\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << GREEN << BOLD << "  สำหรับ Users:\n" << RESET
              << "  " << GREEN << "v " << RESET << "ใช้ password ยาว >= 16 ตัวอักษร\n"
              << "  " << GREEN << "v " << RESET << "ผสม uppercase, lowercase, numbers, symbols\n"
              << "  " << GREEN << "v " << RESET << "ไม่ใช้ password ซ้ำกันในหลาย sites\n"
              << "  " << GREEN << "v " << RESET << "ใช้ password manager (Bitwarden, KeePass)\n"
              << "  " << GREEN << "v " << RESET << "เปิด 2FA/MFA ทุกครั้ง\n"
              << "  " << RED   << "x " << RESET << "ไม่ใช้ ชื่อ, วันเกิด, ข้อมูลส่วนตัว\n"
              << "  " << RED   << "x " << RESET << "ไม่ใช้ common passwords เช่น password123\n\n";

    std::cout << CYAN << BOLD << "  สำหรับ Developers:\n" << RESET
              << "  " << GREEN << "v " << RESET << "ใช้ bcrypt, Argon2, หรือ PBKDF2\n"
              << "  " << GREEN << "v " << RESET << "ใส่ salt ก่อน hash เสมอ\n"
              << "  " << GREEN << "v " << RESET << "ตั้ง work factor ให้สูงพอ\n"
              << "  " << GREEN << "v " << RESET << "ใช้ rate limiting + account lockout\n"
              << "  " << GREEN << "v " << RESET << "บังคับ password complexity\n"
              << "  " << RED   << "x " << RESET << "ไม่เก็บ plaintext passwords!\n"
              << "  " << RED   << "x " << RESET << "ไม่ใช้ MD5 หรือ SHA1 เพียวๆ\n\n";

    std::cout << BOLD << "  Password Strength Examples:\n" << RESET;
    struct Ex { std::string pass, strength, why; };
    std::vector<Ex> examples = {
        {"password",       RED    + "VERY WEAK" + RESET,   "common password"},
        {"P@ssw0rd",       YELLOW + "WEAK"      + RESET,   "predictable substitution"},
        {"MyDog2019!",     YELLOW + "FAIR"      + RESET,   "personal info + simple"},
        {"correct-horse",  GREEN  + "GOOD"      + RESET,   "passphrase ยาวพอ"},
        {"Kx9#mP2@nL5$qR", GREEN  + "STRONG"   + RESET,   "random + complex"},
    };
    for (const auto& e : examples)
        std::cout << "  " << std::left << std::setw(20) << e.pass
                  << std::setw(30) << e.strength << e.why << "\n";
    std::cout << "\n";
}

void learn_rainbow() {
    std::cout << "\n" << BOLD << CYAN << "  Rainbow Table Attack\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  Rainbow Table คืออะไร?\n" << RESET
              << "  ตาราง precomputed ที่เก็บ hash -> password\n"
              << "  ทำให้ reverse hash ได้โดยไม่ต้อง compute ใหม่\n\n";

    std::cout << BOLD << "  ตัวอย่าง Rainbow Table:\n" << RESET;
    std::cout << CYAN << "  " << std::left << std::setw(35) << "Hash (MD5)"
              << "Password" << RESET << "\n";
    std::cout << std::string(55, '-') << "\n";
    std::cout << "  5f4dcc3b5aa765d61d8327deb882cf99  ->  password\n"
              << "  e10adc3949ba59abbe56e057f20f883e  ->  123456\n"
              << "  25f9e794323b453885f5181f1b624d0b  ->  123456789\n"
              << "  d8578edf8458ce06fbc5bb76a58c5ca4  ->  qwerty\n\n";

    std::cout << BOLD << "  ทำไม Salt ถึงป้องกัน Rainbow Table ได้?\n" << RESET
              << "  Salt = random string ที่เพิ่มก่อน hash\n\n"
              << "  ไม่มี salt: hash(password) = 5f4dcc3b...\n"
              << "  มี salt:    hash(salt + password)\n"
              << "              hash(aB3x + password) = d9f3a1...\n"
              << "              hash(zK7m + password) = 8e2b4c...\n\n"
              << "  Salt ทำให้ต้อง compute rainbow table ใหม่ทุก salt!\n"
              << "  bcrypt, Argon2 จัดการ salt อัตโนมัติครับ\n\n";
}

void learn_salting() {
    std::cout << "\n" << BOLD << CYAN << "  Password Salting\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  Salt คืออะไร?\n" << RESET
              << "  Random data ที่เพิ่มเข้าไปก่อน hash password\n"
              << "  ทำให้ passwords เดียวกันมี hash ต่างกัน\n\n";

    std::cout << BOLD << "  ตัวอย่าง:\n" << RESET
              << "  User A: salt=xK9m  hash(xK9m + mypass) = a1b2c3...\n"
              << "  User B: salt=pQ4n  hash(pQ4n + mypass) = d4e5f6...\n"
              << "  ทั้งคู่ใช้ password เดียวกัน แต่ hash ต่างกัน!\n\n";

    std::cout << BOLD << "  bcrypt format:\n" << RESET
              << "  $2b$12$saltsaltSALTsaltSALThashhashhash\n"
              << "  $2b = algorithm\n"
              << "  $12 = work factor (2^12 = 4096 iterations)\n"
              << "  salt = 22 chars\n"
              << "  hash = 31 chars\n\n";

    std::cout << BOLD << "  Work Factor:\n" << RESET
              << "  สูงขึ้น = ช้าลง = ยากต่อการ crack\n";
    for (int wf : {10, 12, 14, 16}) {
        double ms = std::pow(2, wf) / 1000.0;
        std::string safe = wf >= 12 ? GREEN + "แนะนำ" + RESET : YELLOW + "เร็วเกินไป" + RESET;
        std::cout << "  work=" << wf << "  ~" << std::fixed << std::setprecision(0) << ms << "ms/hash  " << safe << "\n";
    }
    std::cout << "\n";
}

void simulate_dict() {
    std::cout << "\n" << BOLD << CYAN << "  Dictionary Attack Simulation\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n";
    std::cout << YELLOW << "  [!] Simulation เท่านั้น ไม่มีการ crack จริง\n\n" << RESET;

    std::vector<std::pair<std::string,std::string>> targets = {
        {"5f4dcc3b5aa765d61d8327deb882cf99", "password"},
        {"e10adc3949ba59abbe56e057f20f883e", "123456"},
        {"25f9e794323b453885f5181f1b624d0b", "123456789"},
        {"d8578edf8458ce06fbc5bb76a58c5ca4", "qwerty"},
        {"abc123def456abc123def456abc12345", nullptr},
    };

    std::vector<std::string> wordlist = {
        "password","123456","123456789","qwerty","abc123",
        "password1","admin","letmein","welcome","monkey"
    };

    std::cout << "  Target hash: 5f4dcc3b5aa765d61d8327deb882cf99\n";
    std::cout << "  Wordlist: rockyou.txt (simulation)\n\n";
    std::cout << BOLD << "  Trying passwords...\n" << RESET;

    int tried = 0;
    for (const auto& word : wordlist) {
        tried++;
        std::cout << "  [" << std::setw(3) << tried << "] Trying: " << std::left << std::setw(15) << word;
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        if (word == "password") {
            std::cout << GREEN << BOLD << "MATCH!\n" << RESET;
            std::cout << "\n" << GREEN << "  CRACKED: password\n" << RESET;
            std::cout << "  Tried " << tried << " passwords\n\n";
            std::cout << BOLD << "  Lesson:\n" << RESET
                      << "  'password' อยู่ใน top 10 common passwords\n"
                      << "  ถูก crack ใน " << tried << " attempts เท่านั้น!\n"
                      << "  ใช้ unique, complex password เสมอครับ\n\n";
            return;
        }
        std::cout << "no match\n";
    }
    std::cout << "\n  ไม่พบใน wordlist ขนาดเล็กนี้\n\n";
}

void simulate_brute() {
    std::cout << "\n" << BOLD << CYAN << "  Brute Force Attack Simulation\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n";
    std::cout << YELLOW << "  [!] Simulation เท่านั้น\n\n" << RESET;

    std::cout << BOLD << "  ตารางเวลา Brute Force (MD5, GPU modern):\n\n" << RESET;
    struct BruteInfo { int len; std::string charset; std::string combinations; std::string time; std::string color; };
    std::vector<BruteInfo> table = {
        {4,  "digits",      "10,000",             "< 1 วินาที",   RED},
        {6,  "digits",      "1,000,000",           "< 1 วินาที",   RED},
        {4,  "lowercase",   "456,976",             "< 1 วินาที",   RED},
        {6,  "lowercase",   "308,915,776",         "< 1 วินาที",   RED},
        {8,  "lowercase",   "208 billion",         "< 1 วินาที",   RED},
        {8,  "mixed",       "218 trillion",        "22 นาที",       YELLOW},
        {10, "mixed",       "3.7 quadrillion",     "1 ปี",          YELLOW},
        {12, "mixed",       "475 quintillion",     "34,000 ปี",    GREEN},
        {16, "all chars",   "9.5e30",              "นานมากๆ",       GREEN},
    };

    std::cout << "  " << BOLD << std::left
              << std::setw(6) << "Len"
              << std::setw(12) << "Charset"
              << std::setw(22) << "Combinations"
              << "Time to crack" << RESET << "\n";
    std::cout << std::string(60, '-') << "\n";
    for (const auto& b : table)
        std::cout << "  " << b.color
                  << std::setw(6) << b.len
                  << std::setw(12) << b.charset
                  << std::setw(22) << b.combinations
                  << b.time << RESET << "\n";

    std::cout << "\n" << BOLD << "  Lesson:\n" << RESET
              << "  Password >= 12 chars + mixed = ยากต่อการ brute force มาก\n"
              << "  ยิ่งยาวยิ่งดี! ทุก char ที่เพิ่มทำให้ยากขึ้น exponentially\n\n";
}

void simulate_rainbow() {
    std::cout << "\n" << BOLD << CYAN << "  Rainbow Table Attack Simulation\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n";
    std::cout << YELLOW << "  [!] Simulation เท่านั้น\n\n" << RESET;

    std::cout << "  Target hash (MD5, no salt):\n";
    std::cout << "  " << BOLD << "5f4dcc3b5aa765d61d8327deb882cf99\n\n" << RESET;

    std::cout << "  Searching rainbow table...\n\n";

    std::vector<std::pair<std::string,std::string>> table = {
        {"d8578edf8458ce06fbc5bb76a58c5ca4", "qwerty"},
        {"e10adc3949ba59abbe56e057f20f883e", "123456"},
        {"5f4dcc3b5aa765d61d8327deb882cf99", "password"},
    };

    for (const auto& entry : table) {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        std::cout << "  Checking: " << entry.first << " -> " << entry.second;
        if (entry.first == "5f4dcc3b5aa765d61d8327deb882cf99") {
            std::cout << GREEN << BOLD << "  MATCH!\n" << RESET;
            std::cout << "\n" << GREEN << "  FOUND: password\n" << RESET;
            std::cout << "  Time: instant (precomputed!)\n\n";
            break;
        }
        std::cout << "\n";
    }

    std::cout << BOLD << "  Lesson:\n" << RESET
              << "  Rainbow table crack MD5 ได้ทันที!\n"
              << "  แต่ถ้าใช้ salt: hash(salt+password)\n"
              << "  ต้อง compute ใหม่ทุก salt = ไม่คุ้ม\n"
              << "  bcrypt/Argon2 ใส่ salt อัตโนมัติ ใช้เลยครับ!\n\n";
}

void analyze_password(const std::string& pass) {
    std::cout << "\n" << BOLD << CYAN << "  Password Analysis: " << pass << RESET << "\n";
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    bool has_lower  = std::any_of(pass.begin(), pass.end(), ::islower);
    bool has_upper  = std::any_of(pass.begin(), pass.end(), ::isupper);
    bool has_digit  = std::any_of(pass.begin(), pass.end(), ::isdigit);
    bool has_symbol = std::any_of(pass.begin(), pass.end(), [](char c){ return !isalnum(c) && isprint(c); });

    int pool = 0;
    if (has_lower)  pool += 26;
    if (has_upper)  pool += 26;
    if (has_digit)  pool += 10;
    if (has_symbol) pool += 32;

    double entropy = pool > 0 ? pass.size() * std::log2(pool) : 0;

    auto check = [](bool ok, const std::string& msg) {
        std::cout << "  " << (ok ? GREEN + "[+] " : RED + "[x] ") << RESET << msg << "\n";
    };

    check(pass.size() >= 8,  "ความยาว >= 8 (" + std::to_string(pass.size()) + " chars)");
    check(pass.size() >= 12, "ความยาว >= 12");
    check(pass.size() >= 16, "ความยาว >= 16 (แนะนำ)");
    check(has_lower,  "มีตัวพิมพ์เล็ก (a-z)");
    check(has_upper,  "มีตัวพิมพ์ใหญ่ (A-Z)");
    check(has_digit,  "มีตัวเลข (0-9)");
    check(has_symbol, "มี symbols (!@#$...)");

    std::cout << "\n  Entropy : " << BOLD << std::fixed << std::setprecision(1) << entropy << " bits\n" << RESET;
    std::cout << "  Charset : " << pool << " characters\n\n";

    int score = (has_lower ? 1:0) + (has_upper ? 1:0) + (has_digit ? 1:0) + (has_symbol ? 2:0)
              + (pass.size() >= 8 ? 1:0) + (pass.size() >= 12 ? 1:0) + (pass.size() >= 16 ? 1:0);

    std::string strength, color;
    if      (score <= 2) { strength = "VERY WEAK";  color = RED;    }
    else if (score <= 4) { strength = "WEAK";        color = RED;    }
    else if (score <= 5) { strength = "FAIR";        color = YELLOW; }
    else if (score <= 6) { strength = "STRONG";      color = GREEN;  }
    else                 { strength = "VERY STRONG"; color = GREEN;  }

    std::cout << "  Strength: " << color << BOLD << strength << RESET << "\n\n";

    std::string crack_time;
    if      (entropy < 30)  crack_time = RED    + "< 1 วินาที" + RESET;
    else if (entropy < 50)  crack_time = RED    + "ไม่กี่นาที" + RESET;
    else if (entropy < 70)  crack_time = YELLOW + "หลายปี"     + RESET;
    else                    crack_time = GREEN  + "นานมากๆ"    + RESET;

    std::cout << "  Estimated crack time: " << crack_time << "\n\n";
}

void run_quiz() {
    struct Q { std::string q; std::vector<std::string> opts; int ans; std::string exp; };
    std::vector<Q> qs = {
        {"Hash function ทำอะไร?",
         {"เข้ารหัส password", "แปลง password เป็น string ที่ย้อนกลับไม่ได้", "บีบอัด password", "เก็บ password ปลอดภัย"},
         1, "Hash เป็น one-way function ไม่สามารถ reverse ได้"},
        {"Salt ช่วยป้องกันอะไร?",
         {"Brute force attack", "Phishing", "Rainbow table attack", "Keylogger"},
         2, "Salt ทำให้ rainbow table ใช้ไม่ได้เพราะต้อง compute ใหม่ทุก salt"},
        {"Algorithm ไหนปลอดภัยที่สุดสำหรับ password hashing?",
         {"MD5", "SHA256", "bcrypt / Argon2", "SHA1"},
         2, "bcrypt และ Argon2 ออกแบบมาให้ช้า ทำให้ crack ยาก"},
        {"Dictionary attack คืออะไร?",
         {"ลองทุก combinations", "ลอง passwords จาก wordlist", "ใช้ rainbow table", "Phishing"},
         1, "Dictionary attack ลอง passwords ที่รู้จักจาก wordlist เช่น rockyou.txt"},
        {"Password ไหนแข็งแกร่งที่สุด?",
         {"P@ssw0rd", "MyName1990", "correct-horse-battery", "Admin123!"},
         2, "Passphrase ยาวๆ แข็งแกร่งกว่า complex password สั้นๆ"},
    };

    std::cout << "\n" << BOLD << CYAN << "  Password Security Quiz\n" << RESET;
    std::cout << CYAN << std::string(45, '-') << RESET << "\n\n";

    int score = 0;
    for (size_t i = 0; i < qs.size(); i++) {
        std::cout << BOLD << "  Q" << (i+1) << ": " << qs[i].q << RESET << "\n\n";
        for (size_t j = 0; j < qs[i].opts.size(); j++)
            std::cout << "  " << (j+1) << ". " << qs[i].opts[j] << "\n";
        std::cout << "\n  คำตอบ (1-" << qs[i].opts.size() << "): ";
        std::string a; std::getline(std::cin, a);
        a = trim(a);
        int ans = a.empty() ? -1 : std::stoi(a) - 1;
        if (ans == qs[i].ans) {
            std::cout << GREEN << "\n  ถูก! " << RESET << qs[i].exp << "\n\n";
            score++;
        } else {
            std::cout << RED << "\n  ผิด! " << RESET
                      << "คำตอบ: " << YELLOW << qs[i].opts[qs[i].ans] << RESET
                      << "\n  " << qs[i].exp << "\n\n";
        }
    }

    std::string sc = (score == (int)qs.size()) ? GREEN : (score >= (int)qs.size()/2) ? YELLOW : RED;
    std::cout << BOLD << "  คะแนน: " << sc << score << "/" << qs.size() << RESET << "\n";
    if (score == (int)qs.size()) std::cout << GREEN << "  Perfect!\n" << RESET;
    else if (score >= (int)qs.size()/2) std::cout << YELLOW << "  ดีครับ ลองอ่าน learn commands เพิ่มเติม\n" << RESET;
    else std::cout << RED << "  ลองพิมพ์ learn hash, learn attack, learn defense ก่อนนะครับ\n" << RESET;
    std::cout << "\n";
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
        std::cout << GREEN << "passcrack-trainer" << RESET << " > " << std::flush;
        if (!std::getline(std::cin, cmd)) break;
        cmd = trim(cmd);
        if (cmd.empty()) continue;

        if (cmd == "exit" || cmd == "quit" || cmd == "q") {
            std::cout << "\n" << CYAN << "  ขอบคุณที่เรียนรู้กับ SecArch!\n\n" << RESET;
            break;
        }
        if (cmd == "help")             { print_help();        continue; }
        if (cmd == "learn hash")       { learn_hashing();     continue; }
        if (cmd == "learn attack")     { learn_attacks();     continue; }
        if (cmd == "learn defense")    { learn_defense();     continue; }
        if (cmd == "learn rainbow")    { learn_rainbow();     continue; }
        if (cmd == "learn salting")    { learn_salting();     continue; }
        if (cmd == "simulate dict")    { simulate_dict();     continue; }
        if (cmd == "simulate brute")   { simulate_brute();    continue; }
        if (cmd == "simulate rainbow") { simulate_rainbow();  continue; }
        if (cmd == "quiz")             { run_quiz();          continue; }

        if (cmd.size() > 8 && cmd.substr(0, 8) == "analyze ") {
            analyze_password(trim(cmd.substr(8))); continue;
        }

        std::cout << RED << "  ไม่รู้จัก: " << cmd << RESET << " (พิมพ์ help)\n\n";
    }
    return 0;
}