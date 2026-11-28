#pragma once
#include "common.h"
#include <string>

inline bool send_all(sock_t s, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = (int)send(s, data + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

inline bool recv_exact(sock_t s, char* buf, int len) {
    int got = 0;
    while (got < len) {
        int n = (int)recv(s, buf + got, len - got, 0);
        if (n <= 0) return false;
        got += n;
    }
    return true;
}

inline bool recv_until(sock_t s, char delim, std::string& out, int max_len) {
    out.clear();
    char c;
    for (int i = 0; i < max_len; i++) {
        if (!recv_exact(s, &c, 1)) return false;
        if (c == delim) return true;
        out += c;
    }
    return false;
}

inline bool send_hi(sock_t s, const std::string& name) {
    std::string m = "HI|" + name + "|";
    return send_all(s, m.data(), (int)m.size());
}

inline bool send_file_header(sock_t s, const std::string& filename, long long size) {
    std::string m = "FILE|" + filename + "|" + std::to_string(size) + "|";
    return send_all(s, m.data(), (int)m.size());
}