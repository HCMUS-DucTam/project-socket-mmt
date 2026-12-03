#include "file_transfer.h"
#include "network.h"
#include "protocol.h"
#include "ui.h"
#include <fstream>
#include <thread>
#include <filesystem>
#include <cstdio>
#include <algorithm>

static std::string sanitize_filename(const std::string& path) {
    size_t pos = path.find_last_of("/\\");
    std::string name = (pos == std::string::npos) ? path : path.substr(pos + 1);
    for (auto& c : name) if (c == '|') c = '_';
    if (name.empty() || name == "." || name == "..") return "file.bin";
    return name;
}

static void send_file_thread(std::string my_name, Peer peer, std::string path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        ui_notify("Cannot open file: " + path);
        return;
    }
    f.seekg(0, std::ios::end);
    long long size = (long long)f.tellg();
    f.seekg(0, std::ios::beg);

    sock_t s = tcp_connect(peer.ip, peer.tcp_port);
    if (s == SOCK_INVALID) {
        ui_notify("Cannot connect to " + peer.name);
        return;
    }

    std::string fname = sanitize_filename(path);
    if (!send_hi(s, my_name) || !send_file_header(s, fname, size)) {
        ui_notify("Failed to send header");
        close_socket(s);
        return;
    }

    std::vector<char> buf(4096);
    long long sent = 0;
    int last_pct = 0;
    while (sent < size) {
        int chunk = (int)std::min<long long>(4096, size - sent);
        f.read(buf.data(), chunk);
        int got = (int)f.gcount();
        if (got <= 0) break;
        if (!send_all(s, buf.data(), got)) {
            ui_notify("Connection lost while sending");
            close_socket(s);
            return;
        }
        sent += got;
        int pct = (int)(sent * 100 / (size ? size : 1));
        if (pct >= last_pct + 10 || pct == 100) {
            ui_notify("Sending " + fname + " ... " + std::to_string(pct) + "%");
            last_pct = pct;
        }
    }
    close_socket(s);
    ui_notify("Done sending " + fname);
}

void send_file_start(const std::string& my_name, const Peer& peer, const std::string& path) {
    std::thread(send_file_thread, my_name, peer, path).detach();
}

bool receive_file(sock_t sock, const std::string& filename, long long size) {
    std::error_code ec;
    std::filesystem::create_directory("downloads", ec);

    std::string clean   = sanitize_filename(filename);
    std::string outpath = "downloads/" + clean;

    std::ofstream out(outpath, std::ios::binary);
    if (!out) {
        ui_notify("Cannot create " + outpath);
        return false;
    }

    std::vector<char> buf(4096);
    long long got = 0;
    while (got < size) {
        int chunk = (int)std::min<long long>(4096, size - got);
        if (!recv_exact(sock, buf.data(), chunk)) {
            out.close();
            std::remove(outpath.c_str());
            ui_notify("Receive failed, removed " + clean);
            return false;
        }
        out.write(buf.data(), chunk);
        got += chunk;
    }
    out.close();
    ui_notify("Received " + clean);
    return true;
}