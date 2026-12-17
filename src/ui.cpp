#include "ui.h"
#include <iostream>
#include <mutex>

#ifdef _WIN32
  #include <conio.h>
  #include <windows.h>
#else
  #include <cstdio>
  #include <termios.h>
  #include <unistd.h>
#endif

#ifndef _WIN32
static termios g_old_settings;
#endif

static const std::string PROMPT     = "> ";
static const std::string CLEAR_LINE = "\r\033[K";

static std::string g_input;
static std::mutex  g_screen_lock;


void ui_init() {
  #ifdef _WIN32
      HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
      DWORD mode = 0;
      GetConsoleMode(out, &mode);
      SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
  #else
      tcgetattr(STDIN_FILENO, &g_old_settings);
      termios raw = g_old_settings;
      raw.c_lflag &= ~ICANON;
      raw.c_lflag &= ~ECHO;
      raw.c_lflag &= ~ISIG;
      raw.c_cc[VMIN] = 1;
      raw.c_cc[VTIME] = 0;
      tcsetattr(STDIN_FILENO, TCSANOW, &raw);
  #endif
  std::cout << "> " << std::flush;
}

void ui_shutdown() {
#ifndef _WIN32
    tcsetattr(STDIN_FILENO, TCSANOW, &g_old_settings);
#endif
}

static int get_key() {
#ifdef _WIN32
    int ch = _getch();

    if (ch == 0 || ch == 224) {
        _getch();
        return -1;
    }

    return ch;
#else
    int ch = getchar();

    if (ch == EOF) {
        return 3;
    }

    if (ch == 27) {
        getchar();
        getchar();
        return -1;  
    }

    return ch;
#endif
}

bool ui_read_line(std::string& line) {
    while (true) {
        int ch = get_key();
        if (ch == -1) continue;

        std::lock_guard<std::mutex> lock(g_screen_lock);

        if (ch == '\r' || ch == '\n') {
            line = g_input;
            g_input.clear();
            std::cout << CLEAR_LINE << PROMPT << std::flush;
            return true;
        } else if (ch == 8 || ch == 127) {
            if (!g_input.empty()) {
                g_input.pop_back();
                std::cout << "\b \b";
            }
        } else if (ch == 3) {
            std::cout << "\n" << std::flush;
            return false;
        } else if (ch >= 32 && ch < 127) {
            g_input += static_cast<char>(ch);
            std::cout << static_cast<char>(ch);
        }
        std::cout << std::flush;
    }
}

void ui_print(const std::string& text) {
    std::lock_guard<std::mutex> lock(g_screen_lock);
    std::cout << CLEAR_LINE << text << "\n" << PROMPT << g_input << std::flush;
}

void ui_notify(const std::string& text) {
    ui_print("[*] " + text);
}
