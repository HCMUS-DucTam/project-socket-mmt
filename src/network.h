#pragma once
#include "common.h"
#include <cstring>

#ifdef _WIN32
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <signal.h>
#endif

inline bool net_init() {
#ifdef _WIN32
    WSADATA wsa;
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
#else
    signal(SIGPIPE, SIG_IGN);
    return true;
#endif
}

inline void net_cleanup() {
#ifdef _WIN32
    WSACleanup();
#endif
}

inline void close_socket(sock_t s) {
    if (s == SOCK_INVALID) return;
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

inline sock_t udp_open(int port) {
    sock_t s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == SOCK_INVALID) return s;
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char*)&yes, sizeof(yes));
#ifdef SO_REUSEPORT
    setsockopt(s, SOL_SOCKET, SO_REUSEPORT, &yes, sizeof(yes));
#endif
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    if (bind(s, (sockaddr*)&addr, sizeof(addr)) < 0) {
        close_socket(s);
        return SOCK_INVALID;
    }
    return s;
}

inline bool udp_send(sock_t s, const std::string& text,
                     const std::string& bcast_ip, int port) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, bcast_ip.c_str(), &addr.sin_addr) != 1) return false;
    int n = (int)sendto(s, text.data(), (int)text.size(), 0,
                        (sockaddr*)&addr, sizeof(addr));
    return n == (int)text.size();
}

inline int udp_recv(sock_t s, char* buf, int buflen, std::string& from_ip) {
    sockaddr_in from{};
    socklen_t flen = sizeof(from);
    int n = (int)recvfrom(s, buf, buflen, 0, (sockaddr*)&from, &flen);
    if (n <= 0) return n;
    char ip[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &from.sin_addr, ip, sizeof(ip));
    from_ip = ip;
    return n;
}

inline sock_t tcp_connect(const std::string& ip, int port) {
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == SOCK_INVALID) return s;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {
        close_socket(s); return SOCK_INVALID;
    }
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) < 0) {
        close_socket(s); return SOCK_INVALID;
    }
    return s;
}

inline sock_t tcp_listen(int port) {
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == SOCK_INVALID) return s;
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    if (bind(s, (sockaddr*)&addr, sizeof(addr)) < 0) {
        close_socket(s); return SOCK_INVALID;
    }
    if (listen(s, 8) < 0) {
        close_socket(s); return SOCK_INVALID;
    }
    return s;
}

inline sock_t tcp_accept(sock_t listen_sock) {
    sockaddr_in from{};
    socklen_t flen = sizeof(from);
    return accept(listen_sock, (sockaddr*)&from, &flen);
}