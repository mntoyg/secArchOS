#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <fstream>
#include <cstdlib>
#include <thread>
#include <chrono>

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
  ██████╗ ███████╗██╗     ███████╗ █████╗ ██████╗ ███╗   ██╗
  ██╔══██╗██╔════╝██║     ██╔════╝██╔══██╗██╔══██╗████╗  ██║
  ██████╔╝█████╗  ██║     █████╗  ███████║██████╔╝██╔██╗ ██║
  ██╔══██╗██╔══╝  ██║     ██╔══╝  ██╔══██║██╔══██╗██║╚██╗██║
  ██║  ██║███████╗███████╗███████╗██║  ██║██║  ██║██║ ╚████║
  ╚═╝  ╚═╝╚══════╝╚══════╝╚══════╝╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═══╝
       SecArch Reverse Engineering Trainer v1.0
)" << RESET;
    std::cout << YELLOW << "  [!] Educational use only!\n\n" << RESET;
}

void print_help() {
    std::cout << "\n" << BOLD << "Commands:\n" << RESET
              << "  learn basics       เรียนรู้ RE fundamentals\n"
              << "  learn assembly     เรียนรู้ x86 assembly\n"
              << "  learn tools        เรียนรู้ RE tools\n"
              << "  learn elf          เรียนรู้ ELF binary format\n"
              << "  learn anti-re      เรียนรู้ anti-reverse engineering\n"
              << "  demo disasm        ดู disassembly ตัวอย่าง\n"
              << "  demo strings       ดูการ extract strings\n"
              << "  demo sections      ดู binary sections\n"
              << "  challenge 1-5      ทำ RE challenges\n"
              << "  quiz               ทดสอบความรู้\n"
              << "  exit               ออก\n\n";
}

void learn_basics() {
    std::cout << "\n" << BOLD << CYAN << "  Reverse Engineering Fundamentals\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  RE คืออะไร?\n" << RESET
              << "  การวิเคราะห์ software/binary โดยไม่มี source code\n"
              << "  เพื่อเข้าใจว่ามันทำงานยังไง หา bugs หรือ vulnerabilities\n\n";

    std::cout << BOLD << "  ประเภทของ RE:\n" << RESET
              << "  " << GREEN  << "Static Analysis  " << RESET << "วิเคราะห์โดยไม่รัน binary\n"
              << "  " << YELLOW << "Dynamic Analysis " << RESET << "วิเคราะห์ขณะรัน binary\n"
              << "  " << CYAN   << "Hybrid Analysis  " << RESET << "ใช้ทั้งสองแบบ\n\n";

    std::cout << BOLD << "  Static Analysis Tools:\n" << RESET
              << "  " << YELLOW << "strings  " << RESET << "ดู printable strings ใน binary\n"
              << "  " << YELLOW << "file     " << RESET << "ระบุประเภทไฟล์\n"
              << "  " << YELLOW << "objdump  " << RESET << "disassemble binary\n"
              << "  " << YELLOW << "readelf  " << RESET << "วิเคราะห์ ELF format\n"
              << "  " << YELLOW << "ghidra   " << RESET << "GUI disassembler/decompiler (NSA)\n"
              << "  " << YELLOW << "radare2  " << RESET << "CLI RE framework\n\n";

    std::cout << BOLD << "  Dynamic Analysis Tools:\n" << RESET
              << "  " << YELLOW << "gdb      " << RESET << "GNU debugger\n"
              << "  " << YELLOW << "strace   " << RESET << "trace system calls\n"
              << "  " << YELLOW << "ltrace   " << RESET << "trace library calls\n"
              << "  " << YELLOW << "pwndbg   " << RESET << "gdb plugin สำหรับ exploit dev\n\n";

    std::cout << BOLD << "  RE Workflow:\n" << RESET
              << "  1. file binary           -> ระบุประเภท\n"
              << "  2. strings binary        -> หา interesting strings\n"
              << "  3. readelf -h binary     -> ดู headers\n"
              << "  4. objdump -d binary     -> disassemble\n"
              << "  5. ghidra / r2           -> deep analysis\n"
              << "  6. gdb binary            -> dynamic debugging\n\n";
}

void learn_assembly() {
    std::cout << "\n" << BOLD << CYAN << "  x86-64 Assembly Basics\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  Registers:\n" << RESET;
    struct Reg { std::string name, purpose; };
    std::vector<Reg> regs = {
        {"rax", "return value, accumulator"},
        {"rbx", "base register (callee-saved)"},
        {"rcx", "counter, 4th argument"},
        {"rdx", "data, 3rd argument"},
        {"rsi", "source index, 2nd argument"},
        {"rdi", "dest index, 1st argument"},
        {"rsp", "stack pointer"},
        {"rbp", "base pointer (frame)"},
        {"rip", "instruction pointer (PC)"},
    };
    for (const auto& r : regs)
        std::cout << "  " << YELLOW << std::left << std::setw(8) << r.name
                  << RESET << r.purpose << "\n";

    std::cout << "\n" << BOLD << "  Common Instructions:\n" << RESET;
    std::vector<std::pair<std::string,std::string>> insts = {
        {"mov rax, rbx",     "copy rbx ไป rax"},
        {"push rax",         "เก็บ rax ลง stack"},
        {"pop rax",          "เอาค่าจาก stack ไป rax"},
        {"add rax, 1",       "rax = rax + 1"},
        {"sub rax, rbx",     "rax = rax - rbx"},
        {"cmp rax, 0",       "เปรียบเทียบ rax กับ 0"},
        {"je  label",        "jump ถ้า equal (ZF=1)"},
        {"jne label",        "jump ถ้า not equal"},
        {"jmp label",        "jump เสมอ"},
        {"call func",        "เรียก function"},
        {"ret",              "return จาก function"},
        {"xor rax, rax",     "clear rax (= 0)"},
        {"test rax, rax",    "check ถ้า rax == 0"},
        {"lea rax, [rbp-8]", "load address ไป rax"},
    };
    for (const auto& i : insts)
        std::cout << "  " << GREEN << std::left << std::setw(25) << i.first
                  << RESET << i.second << "\n";

    std::cout << "\n" << BOLD << "  ตัวอย่าง C -> Assembly:\n" << RESET;
    std::cout << CYAN << "  C code:\n" << RESET
              << "    int add(int a, int b) {\n"
              << "        return a + b;\n"
              << "    }\n\n"
              << YELLOW << "  Assembly:\n" << RESET
              << "    add:\n"
              << "        push rbp\n"
              << "        mov  rbp, rsp\n"
              << "        mov  eax, edi    ; eax = a (1st arg)\n"
              << "        add  eax, esi    ; eax += b (2nd arg)\n"
              << "        pop  rbp\n"
              << "        ret              ; return eax\n\n";
}

void learn_tools() {
    std::cout << "\n" << BOLD << CYAN << "  RE Tools Guide\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << GREEN << "  Ghidra (แนะนำสำหรับผู้เริ่มต้น):\n" << RESET
              << "  - GUI decompiler ฟรีจาก NSA\n"
              << "  - แปลง assembly กลับเป็น C-like code\n"
              << "  - รองรับ x86, ARM, MIPS และอื่นๆ\n"
              << "  - install: sudo pacman -S ghidra\n"
              << "  - run: ghidra\n\n";

    std::cout << BOLD << YELLOW << "  Radare2 (CLI):\n" << RESET
              << "  - Framework RE ที่ทรงพลัง\n"
              << "  - r2 ./binary          เปิดไฟล์\n"
              << "  - aaa                  analyze all\n"
              << "  - afl                  list functions\n"
              << "  - pdf @ main           disassemble main\n"
              << "  - VV                   visual mode\n"
              << "  - q                    quit\n\n";

    std::cout << BOLD << CYAN << "  GDB + pwndbg:\n" << RESET
              << "  - gdb ./binary         เปิด debugger\n"
              << "  - break main           set breakpoint\n"
              << "  - run                  รัน program\n"
              << "  - next / step          step through code\n"
              << "  - info registers       ดู registers\n"
              << "  - x/20wx $rsp          ดู stack memory\n"
              << "  - disassemble main     disassemble function\n\n";

    std::cout << BOLD << "  Quick Commands:\n" << RESET
              << "  file binary            ระบุประเภทไฟล์\n"
              << "  strings binary         extract strings\n"
              << "  strings -n 8 binary    strings ยาว >= 8\n"
              << "  objdump -d binary      disassemble\n"
              << "  readelf -h binary      ELF headers\n"
              << "  readelf -S binary      ELF sections\n"
              << "  nm binary              list symbols\n"
              << "  ldd binary             shared libraries\n"
              << "  strace ./binary        trace syscalls\n"
              << "  ltrace ./binary        trace lib calls\n\n";
}

void learn_elf() {
    std::cout << "\n" << BOLD << CYAN << "  ELF Binary Format\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  ELF (Executable and Linkable Format):\n" << RESET
              << "  รูปแบบ binary สำหรับ Linux/Unix\n\n";

    std::cout << BOLD << "  ELF Structure:\n" << RESET
              << "  " << GREEN  << "ELF Header    " << RESET << "magic bytes, architecture, entry point\n"
              << "  " << YELLOW << "Program Header" << RESET << "segments สำหรับ runtime\n"
              << "  " << CYAN   << "Section Header" << RESET << "sections สำหรับ linking\n\n";

    std::cout << BOLD << "  Important Sections:\n" << RESET;
    std::vector<std::pair<std::string,std::string>> sections = {
        {".text",    "executable code"},
        {".data",    "initialized global variables"},
        {".bss",     "uninitialized global variables"},
        {".rodata",  "read-only data (strings, constants)"},
        {".plt",     "Procedure Linkage Table"},
        {".got",     "Global Offset Table"},
        {".dynamic", "dynamic linking info"},
        {".symtab",  "symbol table"},
        {".strtab",  "string table"},
    };
    for (const auto& s : sections)
        std::cout << "  " << YELLOW << std::left << std::setw(12) << s.first
                  << RESET << s.second << "\n";

    std::cout << "\n" << BOLD << "  Magic Bytes:\n" << RESET
              << "  7f 45 4c 46 = .ELF\n"
              << "  readelf -h binary | grep Magic\n\n";

    std::cout << BOLD << "  ELF Analysis:\n" << RESET
              << "  readelf -h binary    ELF header\n"
              << "  readelf -S binary    sections\n"
              << "  readelf -l binary    segments\n"
              << "  readelf -d binary    dynamic section\n"
              << "  objdump -d binary    disassemble .text\n\n";
}

void learn_anti_re() {
    std::cout << "\n" << BOLD << CYAN << "  Anti-Reverse Engineering Techniques\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  ทำไม Malware ใช้ Anti-RE?\n" << RESET
              << "  เพื่อซ่อนพฤติกรรมและยากต่อการวิเคราะห์\n\n";

    std::cout << BOLD << RED << "  1. Obfuscation:\n" << RESET
              << "  - เปลี่ยนชื่อ functions/variables\n"
              << "  - ใช้ junk code ไม่มีประโยชน์\n"
              << "  - Encode strings (XOR, base64)\n"
              << "  Detection: ดู entropy สูง, strings แปลกๆ\n\n";

    std::cout << BOLD << RED << "  2. Packing:\n" << RESET
              << "  - บีบอัดหรือ encrypt binary\n"
              << "  - Unpack เมื่อรัน\n"
              << "  - UPX เป็น packer ที่พบบ่อย\n"
              << "  Detection: file binary, detect-it-easy\n"
              << "  Unpack: upx -d packed_binary\n\n";

    std::cout << BOLD << YELLOW << "  3. Anti-Debugging:\n" << RESET
              << "  - ptrace check (Linux)\n"
              << "  - IsDebuggerPresent (Windows)\n"
              << "  - Timing checks\n"
              << "  - แก้: patch binary หรือใช้ debugger plugin\n\n";

    std::cout << BOLD << YELLOW << "  4. VM Detection:\n" << RESET
              << "  - เช็ค CPUID\n"
              << "  - เช็ค MAC address\n"
              << "  - เช็ค process names\n"
              << "  - ไม่รันใน VM\n\n";

    std::cout << BOLD << "  วิธีรับมือ:\n" << RESET
              << "  " << GREEN << "v " << RESET << "ใช้ debugger แบบ hardware breakpoints\n"
              << "  " << GREEN << "v " << RESET << "Patch anti-debug checks ออก\n"
              << "  " << GREEN << "v " << RESET << "ใช้ custom kernel สำหรับ analysis\n"
              << "  " << GREEN << "v " << RESET << "Dynamic analysis ใน sandbox\n\n";
}

void demo_disasm() {
    std::cout << "\n" << BOLD << CYAN << "  Disassembly Demo\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  ตัวอย่าง simple program:\n" << RESET
              << CYAN << "  C source:\n" << RESET
              << "    #include <stdio.h>\n"
              << "    int main() {\n"
              << "        int x = 10;\n"
              << "        int y = 20;\n"
              << "        printf(\"%d\\n\", x + y);\n"
              << "        return 0;\n"
              << "    }\n\n";

    std::cout << YELLOW << "  Disassembly (x86-64):\n" << RESET
              << "  0000000000001149 <main>:\n"
              << "      1149:  55              push   rbp\n"
              << "      114a:  48 89 e5        mov    rbp,rsp\n"
              << "      114d:  48 83 ec 10     sub    rsp,0x10       ; allocate stack\n"
              << "      1151:  c7 45 f8 0a 00  mov    DWORD PTR [rbp-0x8],0xa  ; x=10\n"
              << "      1158:  c7 45 fc 14 00  mov    DWORD PTR [rbp-0x4],0x14 ; y=20\n"
              << "      115f:  8b 55 fc        mov    edx,[rbp-0x4]  ; edx = y\n"
              << "      1162:  8b 45 f8        mov    eax,[rbp-0x8]  ; eax = x\n"
              << "      1165:  01 d0           add    eax,edx        ; eax = x+y\n"
              << "      1167:  89 c6           mov    esi,eax        ; arg2 = result\n"
              << "      1169:  48 8d 05 XX XX  lea    rax,[rip+...]  ; \"%d\\n\"\n"
              << "      1170:  48 89 c7        mov    rdi,rax        ; arg1 = format\n"
              << "      1173:  e8 XX XX XX XX  call   printf\n"
              << "      1178:  b8 00 00 00 00  mov    eax,0x0        ; return 0\n"
              << "      117d:  c9              leave\n"
              << "      117e:  c3              ret\n\n";

    std::cout << BOLD << "  วิธีอ่าน:\n" << RESET
              << "  Address  Hex bytes  Instruction  ; Comment\n"
              << "  [rbp-8] = local variable x\n"
              << "  [rbp-4] = local variable y\n"
              << "  edi/rdi = 1st argument\n"
              << "  esi/rsi = 2nd argument\n"
              << "  eax/rax = return value\n\n";
}

void demo_strings() {
    std::cout << "\n" << BOLD << CYAN << "  String Analysis Demo\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  strings command ทำอะไร?\n" << RESET
              << "  ค้นหา printable ASCII strings ใน binary\n"
              << "  มักพบ: URLs, passwords, error messages, keys\n\n";

    std::cout << BOLD << "  ตัวอย่าง output จาก malware:\n" << RESET
              << RED << "  http://malicious-c2.evil/beacon\n" << RESET
              << RED << "  cmd.exe /c whoami\n" << RESET
              << RED << "  HKEY_CURRENT_USER\\Software\\Microsoft\n" << RESET
              << YELLOW << "  Mozilla/5.0 (Windows NT 10.0)\n" << RESET
              << YELLOW << "  %APPDATA%\\Microsoft\\Windows\n" << RESET
              << GREEN << "  This program cannot be run in DOS mode\n" << RESET
              << "\n";

    std::cout << BOLD << "  Commands:\n" << RESET
              << "  strings binary              default (>= 4 chars)\n"
              << "  strings -n 8 binary         >= 8 chars\n"
              << "  strings -a binary           scan entire file\n"
              << "  strings binary | grep http  หา URLs\n"
              << "  strings binary | grep pass  หา passwords\n"
              << "  strings binary | grep key   หา keys\n\n";

    std::cout << BOLD << "  Interesting strings to look for:\n" << RESET
              << "  " << RED << "URLs/IPs      " << RESET << "C2 server addresses\n"
              << "  " << RED << "Registry keys " << RESET << "persistence locations\n"
              << "  " << RED << "cmd commands  " << RESET << "shell execution\n"
              << "  " << YELLOW << "File paths    " << RESET << "files ที่ malware ใช้\n"
              << "  " << YELLOW << "Error msgs    " << RESET << "บอก logic ของ program\n"
              << "  " << GREEN  << "Encoded data  " << RESET << "Base64, XOR encoded strings\n\n";
}

void demo_sections() {
    std::cout << "\n" << BOLD << CYAN << "  Binary Sections Demo\n" << RESET;
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";

    std::cout << BOLD << "  ตัวอย่าง readelf -S output:\n" << RESET
              << YELLOW << "  Section Headers:\n" << RESET
              << "  [Nr] Name      Type     Addr     Size     ES Flg\n"
              << "  [ 0]           NULL     00000000 00000000\n"
              << "  [13] .text     PROGBITS 00001060 000001a5 00 AX   <- code\n"
              << "  [14] .rodata   PROGBITS 00002000 00000015 00  A   <- strings\n"
              << "  [17] .data     PROGBITS 00004000 00000010 00 WA   <- variables\n"
              << "  [18] .bss      NOBITS   00004010 00000008 00 WA   <- uninit vars\n\n";

    std::cout << BOLD << "  Flags:\n" << RESET
              << "  A = alloc (loaded in memory)\n"
              << "  X = execute (contains code)\n"
              << "  W = write (writable)\n\n";

    std::cout << BOLD << "  Suspicious indicators:\n" << RESET
              << "  " << RED << "High entropy .text  " << RESET << "packed/encrypted code\n"
              << "  " << RED << "W+X sections        " << RESET << "เขียนได้และรันได้ = shellcode\n"
              << "  " << RED << "Unknown sections    " << RESET << "hidden data\n"
              << "  " << RED << "No .symtab          " << RESET << "stripped binary\n\n";

    std::cout << BOLD << "  Entropy Analysis:\n" << RESET
              << "  0.0-1.0  : very low (empty/repeated)\n"
              << "  4.0-5.0  : normal code\n"
              << "  7.5-8.0  : " << RED << "encrypted/compressed (suspicious!)\n" << RESET
              << "  command  : binwalk -E binary\n\n";
}

void run_challenge(int num) {
    struct Challenge {
        std::string title;
        std::string description;
        std::string hint;
        std::string answer;
        std::string explanation;
    };

    std::vector<Challenge> challenges = {
        {
            "Find the Secret",
            "Binary มี string ที่บอกว่า FLAG{...}\n"
            "  ใน RE จริงๆ จะใช้: strings binary | grep FLAG\n"
            "  แต่ในนี้ตอบจาก hint ได้เลยครับ\n"
            "  Hint: FLAG อยู่ใน .rodata section",
            "ใช้ strings binary แล้วกรอง FLAG",
            "strings",
            "strings command ใช้ extract printable strings จาก binary\n"
            "  มักพบ flags, passwords, URLs ใน .rodata section"
        },
        {
            "Identify the Packer",
            "binary ขึ้นต้นด้วย UPX! header\n"
            "  file binary บอกว่า: ELF, UPX compressed\n"
            "  จะ unpack ยังไง?",
            "คำสั่ง unpack UPX",
            "upx -d",
            "upx -d binary จะ decompress binary ที่ pack ด้วย UPX\n"
            "  หลัง unpack สามารถ analyze ได้ปกติ"
        },
        {
            "What does this do?",
            "Assembly code:\n"
            "    xor eax, eax\n"
            "    mov eax, edi\n"
            "    add eax, esi\n"
            "    ret\n"
            "  function นี้ทำอะไร?",
            "ดู arguments และ return value",
            "add",
            "xor eax,eax clear eax\n"
            "  mov eax,edi = รับ argument แรก (a)\n"
            "  add eax,esi = บวก argument สอง (b)\n"
            "  ret = return eax (a+b)\n"
            "  นี่คือ function add(a, b)"
        },
        {
            "Spot the Anti-Debug",
            "Code ใช้ system call ที่ใช้ตรวจ debugger:\n"
            "    call ptrace(PTRACE_TRACEME, 0, 0, 0)\n"
            "    cmp eax, -1\n"
            "    je  exit\n"
            "  ทำไม? และแก้ยังไง?",
            "ptrace คืออะไร และทำไม return -1",
            "ptrace",
            "ptrace(PTRACE_TRACEME) ถ้ากำลัง debug อยู่จะ return -1\n"
            "  เพราะ debugger ใช้ ptrace แล้ว ทำให้ program exit\n"
            "  แก้: patch je เป็น jmp หรือ nop ออก"
        },
        {
            "Decode the String",
            "พบ XOR encoded string ใน binary:\n"
            "  key = 0x42\n"
            "  encoded = [0x2A, 0x27, 0x2D, 0x2D, 0x2F]\n"
            "  decoded = XOR แต่ละ byte กับ key\n"
            "  0x2A ^ 0x42 = ? (hint: 0x68 = 'h')",
            "XOR 0x2A กับ 0x42",
            "hello",
            "XOR decode:\n"
            "  0x2A ^ 0x42 = 0x68 = 'h'\n"
            "  0x27 ^ 0x42 = 0x65 = 'e'\n"
            "  0x2D ^ 0x42 = 0x6F = 'o' (ที่จริงคือ 'l')\n"
            "  String = 'hello'\n"
            "  XOR encryption พบบ่อยมากใน malware!"
        },
    };

    if (num < 1 || num > (int)challenges.size()) {
        std::cout << RED << "  Challenge 1-" << challenges.size() << " เท่านั้นครับ\n\n" << RESET;
        return;
    }

    const auto& ch = challenges[num - 1];
    std::cout << "\n" << BOLD << CYAN << "  Challenge " << num << ": " << ch.title << RESET << "\n";
    std::cout << CYAN << std::string(55, '-') << RESET << "\n\n";
    std::cout << "  " << ch.description << "\n\n";
    std::cout << YELLOW << "  Hint: " << ch.hint << RESET << "\n\n";
    std::cout << "  คำตอบ: ";

    std::string ans;
    std::getline(std::cin, ans);
    ans = trim(ans);
    std::transform(ans.begin(), ans.end(), ans.begin(), ::tolower);

    if (ans.find(ch.answer) != std::string::npos) {
        std::cout << GREEN << "\n  ถูกต้อง!\n" << RESET;
        std::cout << "  " << ch.explanation << "\n\n";
    } else {
        std::cout << RED << "\n  ไม่ถูกครับ คำตอบคือ: " << YELLOW << ch.answer << RESET << "\n";
        std::cout << "  " << ch.explanation << "\n\n";
    }
}

void run_quiz() {
    struct Q { std::string q; std::vector<std::string> opts; int ans; std::string exp; };
    std::vector<Q> qs = {
        {"Static analysis คืออะไร?",
         {"วิเคราะห์ขณะรัน", "วิเคราะห์โดยไม่รัน", "วิเคราะห์ network", "วิเคราะห์ hardware"},
         1, "Static analysis ดู binary โดยไม่รัน ปลอดภัยกว่า dynamic"},
        {"ELF section ไหนมี executable code?",
         {".data", ".bss", ".text", ".rodata"},
         2, ".text section มี machine code ที่ CPU รัน"},
        {"entropy สูง (>7.5) ใน binary แสดงว่าอะไร?",
         {"code ดี", "encrypted/packed", "ไฟล์ใหญ่", "debug build"},
         1, "High entropy = data สุ่มสูง มักเป็น encrypted หรือ compressed code"},
        {"ptrace ใช้ทำอะไรใน anti-debugging?",
         {"เข้ารหัส code", "ตรวจว่ากำลัง debug อยู่ไหม", "ซ่อน strings", "pack binary"},
         1, "ptrace(PTRACE_TRACEME) ถ้า debugger attach อยู่จะ fail"},
        {"XOR กับ key เดิม 2 ครั้งได้อะไร?",
         {"ค่าที่ encrypt", "ค่า random", "ค่าเดิม", "ค่า 0"},
         2, "A XOR key XOR key = A เสมอ XOR encryption ใช้ key decode ได้"},
    };

    std::cout << "\n" << BOLD << CYAN << "  Reverse Engineering Quiz\n" << RESET;
    std::cout << CYAN << std::string(45, '-') << RESET << "\n\n";

    int score = 0;
    for (size_t i = 0; i < qs.size(); i++) {
        std::cout << BOLD << "  Q" << (i+1) << ": " << qs[i].q << RESET << "\n\n";
        for (size_t j = 0; j < qs[i].opts.size(); j++)
            std::cout << "  " << (j+1) << ". " << qs[i].opts[j] << "\n";
        std::cout << "\n  คำตอบ: ";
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

    std::string sc = (score==(int)qs.size()) ? GREEN : (score>=(int)qs.size()/2) ? YELLOW : RED;
    std::cout << BOLD << "  คะแนน: " << sc << score << "/" << qs.size() << RESET << "\n\n";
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
        std::cout << GREEN << "relearn" << RESET << " > " << std::flush;
        if (!std::getline(std::cin, cmd)) break;
        cmd = trim(cmd);
        if (cmd.empty()) continue;

        if (cmd == "exit" || cmd == "quit" || cmd == "q") {
            std::cout << "\n" << CYAN << "  ขอบคุณครับ!\n\n" << RESET;
            break;
        }
        if (cmd == "help")            { print_help();      continue; }
        if (cmd == "learn basics")    { learn_basics();    continue; }
        if (cmd == "learn assembly")  { learn_assembly();  continue; }
        if (cmd == "learn tools")     { learn_tools();     continue; }
        if (cmd == "learn elf")       { learn_elf();       continue; }
        if (cmd == "learn anti-re")   { learn_anti_re();   continue; }
        if (cmd == "demo disasm")     { demo_disasm();     continue; }
        if (cmd == "demo strings")    { demo_strings();    continue; }
        if (cmd == "demo sections")   { demo_sections();   continue; }
        if (cmd == "quiz")            { run_quiz();        continue; }

        if (cmd.size() > 10 && cmd.substr(0, 10) == "challenge ") {
            try { run_challenge(std::stoi(trim(cmd.substr(10)))); }
            catch (...) { std::cout << RED << "  ระบุหมายเลข 1-5\n\n" << RESET; }
            continue;
        }

        std::cout << RED << "  ไม่รู้จัก: " << cmd << RESET << " (พิมพ์ help)\n\n";
    }
    return 0;
}