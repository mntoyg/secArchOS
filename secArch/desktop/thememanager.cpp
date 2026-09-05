

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include <cstdlib>
#include <unistd.h>

namespace fs = std::filesystem;
const std::string RED    = "\033[0;31m";
const std::string GREEN  = "\033[0;32m";
const std::string YELLOW = "\033[1;33m";
const std::string CYAN   = "\033[0;36m";
const std::string BOLD   = "\033[1m";
const std::string RESET  = "\033[0m";

void log_info(const std::string& m)    { std::cout << GREEN  << "[+] " << RESET << m << "\n"; }
void log_warn(const std::string& m)    { std::cout << YELLOW << "[!] " << RESET << m << "\n"; }
void log_err(const std::string& m)     { std::cerr << RED    << "[✗] " << RESET << m << "\n"; }
void log_ok(const std::string& m)      { std::cout << GREEN  << "[✓] " << RESET << BOLD << m << RESET << "\n"; }
void log_section(const std::string& m) { std::cout << "\n" << BOLD << CYAN << "══ " << m << " ══" << RESET << "\n\n"; }

int run_cmd(const std::string& cmd) { return std::system(cmd.c_str()); }

void print_banner() {
    std::cout << CYAN << BOLD << R"(
  ████████╗██╗  ██╗███████╗███╗   ███╗███████╗
     ██╔══╝██║  ██║██╔════╝████╗ ████║██╔════╝
     ██║   ███████║█████╗  ██╔████╔██║█████╗
     ██║   ██╔══██║██╔══╝  ██║╚██╔╝██║██╔══╝
     ██║   ██║  ██║███████╗██║ ╚═╝ ██║███████╗
     ╚═╝   ╚═╝  ╚═╝╚══════╝╚═╝     ╚═╝╚══════╝
         SecArch Theme Manager v1.0
)" << RESET << "\n";
}

void print_help(const std::string& prog) {
    std::cout << BOLD << "Usage:\n" << RESET
              << "  " << prog << " [options]\n\n"
              << BOLD << "Options:\n" << RESET
              << "  --list           แสดง themes ที่มีอยู่\n"
              << "  --apply <theme>  apply theme ที่เลือก\n"
              << "  --apply-all      apply SecArch default theme ทั้งหมด\n"
              << "  --install        ติดตั้ง theme packages\n"
              << "  --dotfiles       copy dotfiles ไปที่ ~/\n"
              << "  --status         แสดง theme ที่ใช้อยู่ตอนนี้\n"
              << "  --help           แสดง help นี้\n\n"
              << BOLD << "Themes:\n" << RESET
              << "  secarch-dark     Dark theme หลักของ SecArch\n"
              << "  secarch-light    Light theme\n"
              << "  kali-dark        คล้าย Kali Linux\n\n"
              << BOLD << "Examples:\n" << RESET
              << "  ./thememanager --list\n"
              << "  ./thememanager --apply secarch-dark\n"
              << "  ./thememanager --apply-all\n"
              << "  ./thememanager --dotfiles\n\n";
}

struct Theme {
    std::string name;
    std::string gtk_theme;
    std::string icon_theme;
    std::string cursor_theme;
    std::string font;
    std::string terminal_bg;
    std::string terminal_fg;
    std::string description;
};

const std::vector<Theme> THEMES = {
    {
        "secarch-dark",
        "Adwaita-dark",
        "Papirus-Dark",
        "Breeze",
        "Hack 11",
        "#1a1a2e",
        "#00ff88",
        "Dark theme หลักของ SecArch — สีเขียว hacker"
    },
    {
        "secarch-light",
        "Adwaita",
        "Papirus",
        "Breeze",
        "Hack 11",
        "#f0f0f0",
        "#333333",
        "Light theme สำหรับใช้ในที่สว่าง"
    },
    {
        "kali-dark",
        "Kali-Dark",
        "Flat-Remix-Blue-Dark",
        "Breeze",
        "Noto Sans 10",
        "#1c1c1c",
        "#4eb2e8",
        "Theme สไตล์ Kali Linux"
    }
};

std::string get_home() {
    const char* home = getenv("HOME");
    if (home) return std::string(home);
    return "/root";
}

std::string get_user() {
    const char* user = getenv("USER");
    if (user) return std::string(user);
    return "root";
}

void list_themes() {
    log_section("Available Themes");

    for (const auto& t : THEMES) {
        std::cout << "  " << BOLD << CYAN << t.name << RESET << "\n"
                  << "    " << t.description << "\n"
                  << "    GTK    : " << t.gtk_theme << "\n"
                  << "    Icons  : " << t.icon_theme << "\n"
                  << "    Cursor : " << t.cursor_theme << "\n"
                  << "    Font   : " << t.font << "\n\n";
    }
}

void apply_gtk_theme(const Theme& theme) {
    std::string home = get_home();
    std::string config_dir = home + "/.config/gtk-3.0";
    fs::create_directories(config_dir);

    std::string settings_path = config_dir + "/settings.ini";
    std::ofstream file(settings_path);
    if (file.is_open()) {
        file << "[Settings]\n"
             << "gtk-theme-name=" << theme.gtk_theme << "\n"
             << "gtk-icon-theme-name=" << theme.icon_theme << "\n"
             << "gtk-cursor-theme-name=" << theme.cursor_theme << "\n"
             << "gtk-font-name=" << theme.font << "\n"
             << "gtk-application-prefer-dark-theme=";
        file << (theme.name.find("dark") != std::string::npos ? "1" : "0") << "\n";
        file.close();
        log_ok("GTK3 settings: " + settings_path);
    }

    std::string gtk2_dir = home + "/.config/gtk-2.0";
    fs::create_directories(gtk2_dir);
    std::ofstream gtk2(gtk2_dir + "/gtkrc");
    if (gtk2.is_open()) {
        gtk2 << "gtk-theme-name=\"" << theme.gtk_theme << "\"\n"
             << "gtk-icon-theme-name=\"" << theme.icon_theme << "\"\n"
             << "gtk-font-name=\"" << theme.font << "\"\n";
        gtk2.close();
        log_ok("GTK2 settings: " + gtk2_dir + "/gtkrc");
    }

    run_cmd("gsettings set org.gnome.desktop.interface gtk-theme '" + theme.gtk_theme + "' 2>/dev/null");
    run_cmd("gsettings set org.gnome.desktop.interface icon-theme '" + theme.icon_theme + "' 2>/dev/null");
    run_cmd("gsettings set org.gnome.desktop.interface font-name '" + theme.font + "' 2>/dev/null");
    run_cmd("gsettings set org.gnome.desktop.interface cursor-theme '" + theme.cursor_theme + "' 2>/dev/null");

    run_cmd("xfconf-query -c xsettings -p /Net/ThemeName -s '" + theme.gtk_theme + "' 2>/dev/null");
    run_cmd("xfconf-query -c xsettings -p /Net/IconThemeName -s '" + theme.icon_theme + "' 2>/dev/null");
}


void apply_terminal_theme(const Theme& theme) {
    std::string home = get_home();

    std::string xfce_term = home + "/.config/xfce4/terminal/terminalrc";
    if (fs::exists(home + "/.config/xfce4/terminal")) {
        std::ofstream file(xfce_term);
        if (file.is_open()) {
            file << "[Configuration]\n"
                 << "ColorBackground=" << theme.terminal_bg << "\n"
                 << "ColorForeground=" << theme.terminal_fg << "\n"
                 << "FontName=" << theme.font << "\n"
                 << "MiscDefaultGeometry=120x35\n"
                 << "ScrollingLines=10000\n";
            file.close();
            log_ok("XFCE Terminal: " + xfce_term);
        }
    }

    std::string alacritty_dir = home + "/.config/alacritty";
    fs::create_directories(alacritty_dir);
    std::ofstream alacritty(alacritty_dir + "/alacritty.toml");
    if (alacritty.is_open()) {
        alacritty << "[colors.primary]\n"
                  << "background = \"" << theme.terminal_bg << "\"\n"
                  << "foreground = \"" << theme.terminal_fg << "\"\n\n"
                  << "[font]\n"
                  << "size = 11.0\n\n"
                  << "[font.normal]\n"
                  << "family = \"Hack\"\n";
        alacritty.close();
        log_ok("Alacritty: " + alacritty_dir + "/alacritty.toml");
    }
}

void apply_theme(const std::string& theme_name) {
    const Theme* selected = nullptr;
    for (const auto& t : THEMES) {
        if (t.name == theme_name) {
            selected = &t;
            break;
        }
    }

    if (!selected) {
        log_err("ไม่พบ theme: " + theme_name);
        std::cout << "Themes ที่มี: ";
        for (const auto& t : THEMES) std::cout << t.name << " ";
        std::cout << "\n";
        return;
    }

    log_section("Applying Theme: " + theme_name);

    apply_gtk_theme(*selected);
    apply_terminal_theme(*selected);

    log_ok("Apply theme สำเร็จ: " + theme_name);
    log_warn("รีสตาร์ท DE เพื่อให้ theme มีผลเต็มรูปแบบครับ");
}

void apply_all() {
    log_section("Applying SecArch Default Theme");
    apply_theme("secarch-dark");
}

void install_themes() {
    log_section("Installing Theme Packages");

    std::vector<std::string> packages = {
        "papirus-icon-theme",
        "breeze",
        "breeze-icons",
        "ttf-hack",
        "noto-fonts",
        "adwaita-icon-theme"
    };

    std::string pkg_list;
    for (const auto& p : packages) pkg_list += p + " ";

    log_info("ติดตั้ง: " + pkg_list);
    int ret = run_cmd("pacman -S --noconfirm --needed " + pkg_list);

    if (ret == 0) {
        log_ok("ติดตั้ง theme packages สำเร็จ!");
    } else {
        log_warn("pacman failed — ลอง yay...");
        run_cmd("yay -S --noconfirm --needed " + pkg_list);
    }
}

void copy_dotfiles() {
    log_section("Installing Dotfiles");

    std::string home = get_home();
    std::string dotfiles_src = "desktop/dotfiles";

    if (!fs::exists(dotfiles_src)) {
        log_err("ไม่พบโฟลเดอร์ " + dotfiles_src);
        return;
    }

    std::vector<std::pair<std::string,std::string>> dotfiles = {
        {dotfiles_src + "/.zshrc",    home + "/.zshrc"},
        {dotfiles_src + "/.tmux.conf",home + "/.tmux.conf"},
        {dotfiles_src + "/.vimrc",    home + "/.vimrc"},
        {dotfiles_src + "/.bashrc",   home + "/.bashrc"},
    };

    for (const auto& [src, dst] : dotfiles) {
        if (fs::exists(src)) {
            // backup ไฟล์เดิม
            if (fs::exists(dst)) {
                fs::copy(dst, dst + ".bak", fs::copy_options::overwrite_existing);
                log_warn("backup: " + dst + " → " + dst + ".bak");
            }
            fs::copy(src, dst, fs::copy_options::overwrite_existing);
            log_ok("copy: " + src + " → " + dst);
        } else {
            log_warn("ไม่พบ: " + src + " (ข้ามไป)");
        }
    }

    log_ok("Copy dotfiles สำเร็จ!");
    log_info("รัน 'source ~/.zshrc' เพื่อโหลด config ใหม่ครับ");
}

void show_status() {
    log_section("Current Theme Status");

    std::string home = get_home();
    std::string settings_path = home + "/.config/gtk-3.0/settings.ini";

    if (fs::exists(settings_path)) {
        std::ifstream file(settings_path);
        std::string line;
        while (std::getline(file, line)) {
            if (line.find("gtk-theme-name") != std::string::npos ||
                line.find("gtk-icon-theme-name") != std::string::npos ||
                line.find("gtk-font-name") != std::string::npos) {
                std::cout << "  " << line << "\n";
            }
        }
    } else {
        log_warn("ยังไม่มี GTK settings — รัน --apply-all ก่อนครับ");
    }
}

int main(int argc, char* argv[]) {
    print_banner();

    if (argc < 2) { print_help(argv[0]); return 0; }

    std::string arg = argv[1];

    if (arg == "--help"    || arg == "-h")  { print_help(argv[0]);  return 0; }
    if (arg == "--list")                    { list_themes();        return 0; }
    if (arg == "--apply-all")               { apply_all();          return 0; }
    if (arg == "--install")                 { install_themes();     return 0; }
    if (arg == "--dotfiles")                { copy_dotfiles();      return 0; }
    if (arg == "--status")                  { show_status();        return 0; }

    if (arg == "--apply") {
        if (argc < 3) {
            log_err("ต้องระบุชื่อ theme เช่น: --apply secarch-dark");
            return 1;
        }
        apply_theme(argv[2]);
        return 0;
    }

    log_err("ไม่รู้จัก option: " + arg);
    print_help(argv[0]);
    return 1;
}