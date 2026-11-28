#include "common.h"
#include "network.h"
#include "protocol.h"
#include "discovery.h"
#include "file_transfer.h"
#include "ui_stub.h"
#include <iostream>
#include <thread>
#include <chrono>

// mini server nhận file (mô phỏng accept_thread của B)
static void mini_file_server(int port) {
    sock_t ls = tcp_listen(port);
    if (ls == SOCK_INVALID) { std::cerr << "listen failed\n"; return; }
    while (true) {
        sock_t c = tcp_accept(ls);
        if (c == SOCK_INVALID) break;
        std::thread([c]() {
            std::string field1, sender, field3, fname, size_str;
            if (!recv_until(c, '|', field1, 64)) { close_socket(c); return; }
            if (!recv_until(c, '|', sender, 64)) { close_socket(c); return; }
            if (!recv_until(c, '|', field3, 64)) { close_socket(c); return; }
            if (!recv_until(c, '|', fname, 256)) { close_socket(c); return; }
            if (!recv_until(c, '|', size_str, 64)) { close_socket(c); return; }
            
            long long size = std::atoll(size_str.c_str());
            receive_file(c, fname, size);
            close_socket(c);
        }).detach();
    }
}

int main(int argc, char** argv) {
    net_init();
    if (argc < 3) {
        std::cout << "Usage: " << argv[0] << " <name> <tcp_port> [peer_to_send file]\n";
        return 1;
    }
    std::string name = argv[1];
    int         port = std::stoi(argv[2]);

    std::thread(mini_file_server, port).detach();

    if (!start_discovery(name, port, "127.255.255.255")) {
        std::cerr << "Cannot start discovery\n";
        return 1;
    }
    std::cout << "Started as " << name << " port " << port << "\n";

    std::this_thread::sleep_for(std::chrono::seconds(4));
    auto peers = peers_get_all();
    std::cout << "Peers online: " << peers.size() << "\n";
    for (size_t i = 0; i < peers.size(); i++)
        std::cout << (i + 1) << ". " << peers[i].name
                  << " (" << peers[i].ip << ":" << peers[i].tcp_port << ") "
                  << peers[i].status << "\n";

    if (argc >= 5) {
        Peer target;
        if (peers_find(argv[3], target)) {
            std::cout << "Sending to " << target.name << " ...\n";
            send_file_start(target, argv[4]);
        } else std::cout << "Peer not found\n";
    }

    // Giữ chương trình chạy mãi mãi cho đến khi bạn bấm Ctrl+C
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    return 0;
}