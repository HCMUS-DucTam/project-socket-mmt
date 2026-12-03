#include <iostream>
#include <string>
#include "network.h"
#include "common.h"
#include "ui.h"
#include "commands.h"
#include "discovery.h"
#include "chat.h"

static void print_usage() {
    std::cout << "Usage: lanchat --name <name> [--port <1-65535>] [--local]\n";
}

int main(int argc, char** argv) {
    std::string name;
    int port = 5000;
    std::string bcast = "255.255.255.255";

    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--name" && i + 1 < argc) {
            name = argv[++i];
        } else if (a == "--port" && i + 1 < argc) {
            std::string p = argv[++i];
            if (!is_number(p) || p.size() > 5 || std::stoi(p) < 1 || std::stoi(p) > 65535) {
                std::cout << "Port must be a number from 1 to 65535\n";
                return 1;
            }
            port = std::stoi(p);
        } else if (a == "--local") {
            bcast = "127.255.255.255";
        } else {
            print_usage();
            return 1;
        }
    }
    if (!is_valid_name(name)) {
        print_usage();
        return 1;
    }

    if (!net_init()) { std::cout << "Cannot start network\n"; return 1; }
    if (!start_chat_server(name, port)) {
        std::cout << "Cannot open TCP port " << port << " (is it in use?)\n";
        return 1;
    }
    if (!start_discovery(name, port, bcast)) {
        std::cout << "Cannot open UDP port " << UDP_PORT << "\n";
        return 1;
    }

    ui_init();
    ui_notify("Listening on TCP port " + std::to_string(port));
    ui_notify("Broadcasting presence on UDP port " + std::to_string(UDP_PORT));
    ui_notify("Welcome " + name + ". Type /help");
    std::string line;
    while (ui_read_line(line)) {
        if (!handle_line(line, name)) break;
    }

    close_all_chats();
    ui_shutdown();
    net_cleanup();
    return 0;
}