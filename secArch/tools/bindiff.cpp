#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <iomanip>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <cmath>

const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

struct DiffBlock {
    size_t               offset;
    std::vector<uint8_t> orig;
    std::vector<uint8_t> patched;
};

void print_banner() { 
    std::cout << CYAN << BOLD << R"(
  ██████╗ ██╗███╗   ██╗██████╗ ██╗███████╗███████╗
  ██╔══██╗██║████╗  ██║██╔══██╗██║██╔════╝██╔════╝
  ██████╔╝██║██╔██╗ ██║██║  ██║██║█████╗  █████╗
  ██╔══██╗██║██║╚██╗██║██║  ██║██║██╔══╝  ██╔══╝
  ██████╔╝██║██║ ╚████║██████╔╝██║██║     ██║
  ╚═════╝ ╚═╝╚═╝  ╚═══╝╚═════╝ ╚═╝╚═╝     ╚═╝
       SecArch Binary Diff Analyzer v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) { 
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " <mode> <file1> <file2>\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --diff             แสดง byte difference ทั้งหมด\n"
              << "  --summary          แสดงแค่ summary\n"
              << "  --strings          หา strings ที่เพิ่ม/ลบ\n"
              << "  --entropy          คำณวณ entropy ทั้ง 2 ไฟล์\n"
              << "  --help             แสดง help\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./bindiff --diff original.bin patched.bin\n"
              << "  ./bindiff --summary firmware_v1.bin firmware_v2.bin\n"
              << "  ./bindiff --strings lib_old.so lib_new.so\n\n";
}

std::vector<uint8_t> read_file(const std::string& path) { 
    std::ifstream f(path, std::ios::binary);
    if (!f.is_open()) return {};
    return std::vector<uint8_t>(
        (std::istreambuf_iterator<char>(f)),
        std::istreambuf_iterator<char>()
    );
}

double calc_entropy(const std::vector<uint8_t>& data) {
    if (data.empty()) return 0.0;
    std::map<uint8_t, int> freq;
    for (auto b : data) freq[b]++;
    double entropy = 0.0;
    for (auto& [b, cnt] : freq) {
        double p = static_cast<double>(cnt) / data.size();
        entropy -= p * std::log2(p);
    }
    return entropy;
}

std::vector<DiffBlock> find_diffs(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
    std::vector<DiffBlock> diffs;
    size_t min_size = std::min(a.size(), b.size());
    size_t i = 0;

    while (i < min_size) { 
        if (a[i] != b[i]) {
            DiffBlock blk;
            blk.offset = i;
            while (i < min_size && a[i] != b[i]) {
                blk.orig.push_back(a[i]);
                blk.patched.push_back(b[i]);
                i++;
            }
            diffs.push_back(blk);
        } else {
            i++;
        }
    }

    if (b.size() > a.size()) { 
        DiffBlock blk;
        blk.offset = a.size();
        for (size_t j = a.size(); j < b.size(); j++) 
            blk.patched.push_back(b[j]);
        diffs.push_back(blk);
    }
    return diffs;
}

void print_hex(const std::vector<uint8_t>& data, size_t max = 16) {
    for (size_t i = 0; i < std::min(data.size(), max); i++) 
        std::cout << std::hex << std::setw(2) << std::setfill('0')
                  << static_cast<int>(data[i]) << " ";
    if (data.size() > max) std::cout << "...";
    std::cout << std::dec;
}

void print_ascii(const std::vector<uint8_t>& data, size_t max = 16) {
    std::cout << "|";
    for (size_t i = 0; i < std::min(data.size(), max); i++) 
        std::cout << (isprint(data[i]) ? static_cast<char>(data[i]) : '.');
    std::cout << "|";
}

void show_diff(const std::string& f1, const std::string& f2) {
    auto a = read_file(f1);
    auto b = read_file(f2);
    if (a.empty()) { std::cerr << RED << "[x] ไม่สามารถอ่าน: " << f1 << RESET << "\n"; return; }
    if (b.empty()) { std::cerr << RED << "[x] ไม่สามารถอ่าน: " << f2 << RESET << "\n"; return; }

    auto diffs = find_diffs(a, b);

    std::cout << "\n" << BOLD << CYAN << "  Binary Diff Analysis" << RESET << "\n";
    std::cout << CYAN << std::string(70, '-') << RESET << "\n";
    std::cout << "  File A : " << f1 << " (" << a.size() << " bytes)\n";
    std::cout << "  File B : " << f2 << " (" << b.size() << " bytes)\n";
    std::cout << "  Diffs  : " << RED << BOLD << diffs.size() << RESET << " blocks\n\n";

    if (diffs.empty()) {
        std::cout << GREEN << "  Files identical!\n" << RESET;
        return;
    }

    std::cout << "  " << BOLD << std::left
              << std::setw(12) << "Offset"
              << std::setw(8) << "Size"
              << std::setw(30) << "Original"
              << "Patched" << RESET << "\n";
    std::cout << CYAN << std::string(70, '-') << RESET << "\n";

    int shown = 0;
    for (const auto& d : diffs) {
        if (shown++ > 100) { 
            std::cout << YELLOW << "  ... (แสดงแค่ 100 blocks แรก)\n" << RESET;
            break;
        }
        std::cout << "  0x" << std::hex << std::setw(10) << std::setfill('0')
                  << d.offset << std::dec << " ";
        std::cout << std::setw(6) << std::setfill(' ') << d.orig.size() << "  ";

        std::cout << RED;
        print_hex(d.orig);
        std::cout << RESET << "  " << GREEN;
        print_hex(d.patched);
        std::cout << RESET << "\n";

        bool orig_printable = std::all_of(d.orig.begin(), d.orig.end(),
            [](uint8_t bv) { return isprint(bv) || bv == 0; });
        if (orig_printable && d.orig.size() > 2) {
            std::cout << "             "  << RED;
            print_ascii(d.orig);
            std::cout << RESET << "  " << GREEN;
            print_ascii(d.patched);
            std::cout << RESET << "\n";
        }
    }
    std::cout << "\n";
}

void show_summary(const std::string& f1, const std::string& f2) { 
    auto a = read_file(f1);
    auto b = read_file(f2);
    if (a.empty() || b.empty()) {
        std::cerr << RED << "[x] ไม่สามารถอ่านไฟล์ได้\n" << RESET;
        return;
    }

    auto diffs = find_diffs(a, b);
    size_t changed_bytes = 0;
    for (const auto& d : diffs) changed_bytes = d.orig.size();

    std::cout << "\n" << BOLD << CYAN << "  Binary Diff Summanry" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    std::cout << "  File A size   : " << a.size() << " bytes\n";
    std::cout << "  File B size   : " << b.size() << " bytes\n";
    std::cout << "  Size diff     : " << static_cast<long long>(b.size()) - static_cast<long long>(a.size()) << " bytes\n";
    std::cout << "  Diff blocks   : " << BOLD << diffs.size() << RESET << "\n";
    std::cout << "  Change bytes  : " << RED << changed_bytes << RESET << "\n";
    std::cout << "  Change rate   : " << std::fixed << std::setprecision(2)
              << (100.0 * changed_bytes / a.size()) << "%\n\n";

    if (diffs.empty())         std::cout << GREEN  << "  Files are identical\n"               << RESET;
    else if (diffs.size() < 5) std::cout << YELLOW << "  Minimal patch — likely hotfix\n"     << RESET;
    else if (diffs.size() > 100) std::cout << RED  << "  Major changes — full rewrite?\n"     << RESET;
    else                       std::cout << CYAN   << "  Moderate changes\n"                   << RESET;
    std::cout << "\n";
}
 
void show_entropy(const std::string& f1, const std::string& f2) { 
    auto a = read_file(f1);
    auto b = read_file(f2);
    double ea = calc_entropy(a);
    double eb = calc_entropy(b);
    
    std::cout << "\n" << BOLD << CYAN << "  Entropy Analysis" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n";

    auto print_ent = [](const std::string& name, double e) { 
        std::string color = (e > 7.5) ? "\033[0;31m" : (e > 6.0) ? "\033[1;33m" : "\033[0;32m";
        int filled = static_cast<int>(e * 5);
        std::string bar = color;
        for (int i = 0; i < 40; i++) bar += (i < filled) ? "█" : "░";
        bar += "\033[0m";
        std::cout << "  " << std::left << std::setw(30) << name
                  << "[" << bar << "] "
                  << std::fixed << std::setprecision(3) << e << " bits/byte/n";
        if (e > 7.5)
            std::cout << "    \033[0;31High entropy - possibly encrypted/compressed/packed\n\033[0m";
    };

    print_ent(f1, ea);
    print_ent(f2, eb);
    std::cout << "\n  Entropy delta: " << std::fixed << std::setprecision(3)
              << (eb - ea) << " bits/byte\n\n";
}

void show_strings(const std::string& f1, const std::string& f2) {
    std::cout << "\n" << BOLD << CYAN << "  Strings Diff Analysis" << RESET << "\n";
    std::cout << CYAN << std::string(50, '-') << RESET << "\n\n";
    std::cout << RED << "  Remove strings (in A not in B):\n" << RESET;
    std::system(("diff <(strings " + f1 + " 2>/dev/null) <(strings " + f2 + " 2>/dev/null) | grep '^<' | head -30").c_str());
    std::cout << "\n" << GREEN << "  Added strings (in B not in A):\n" << RESET;
    std::system(("diff <(strings " + f1 + " 2>/dev/null) <(strings " + f2 + " 2>/dev/null) | grep '^>' | head -30").c_str());
    std::cout << "\n";
}

int main(int argc, char* argv[]) { 
    print_banner();
    if (argc < 4) { print_help(argv[0]); return 0; }

    std::string mode = argv[1];
    std::string f1 = argv[argc - 2];
    std::string f2 = argv[argc - 1];

    if (mode == "help"   || mode == "-h") { print_help(argv[0]); return 0; }
    if (mode == "--diff")                 { show_diff(f1, f2);    return 0; }
    if (mode == "--summary")              { show_summary(f1, f2); return 0; }
    if (mode == "--entropy")              { show_entropy(f1, f2); return 0; }
    if (mode == "--strings")              { show_strings(f1, f2); return 0; }

    std::cerr << RED << "[x] ไม่รู้จัก option: " << mode << RESET << "\n";
    return 1;
}