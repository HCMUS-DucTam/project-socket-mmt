#include "discovery.h"
#include "network.h"
#include "ui_stub.h"
#include <thread>
#include <mutex>
#include <chrono>
#include <ctime>
#include <cstdlib>

static std::vector<Peer> g_peers;
static std::mutex        g_peers_lock;
static std::string       g_my_status = "online";
static std::string       g_my_name;
static int               g_my_tcp_port = 0;
static std::string       g_bcast_ip;
static sock_t            g_udp_sock = SOCK_INVALID;
static std::atomic<bool> g_running{true};

static long long now_sec() { return (long long)std::time(nullptr); }

// -------- broadcaster --------
static void broadcaster_thread() {
    int tick = 0;
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        auto removed = peers_remove_old(10);
        for (auto& n : removed) ui_notify(n + " went offline");

        tick++;
        if (tick % 3 == 0) {
            std::string status;
            { std::lock_guard<std::mutex> lk(g_peers_lock); status = g_my_status; }
            std::string hello = "HELLO|" + g_my_name + "|" +
                                std::to_string(g_my_tcp_port) + "|" + status;
            udp_send(g_udp_sock, hello, g_bcast_ip, 9999);
        }
    }
}

// -------- listener --------
static void listener_thread() {
    char buf[1024];
    while (g_running) {
        std::string from_ip;
        int n = udp_recv(g_udp_sock, buf, sizeof(buf) - 1, from_ip);
        if (n < 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }
        if (n == 0) continue;
        buf[n] = '\0';

        Peer p;
        if (!parse_hello(std::string(buf), from_ip, p)) continue;
        if (p.name == g_my_name) continue;          // bỏ HELLO của chính mình

        bool is_new = peers_update(p);
        if (is_new) ui_notify(p.name + " is online (" + p.ip + ")");
    }
}

bool start_discovery(const std::string& name, int tcp_port,
                     const std::string& bcast_ip) {
    g_my_name     = name;
    g_my_tcp_port = tcp_port;
    g_bcast_ip    = bcast_ip;
    g_udp_sock    = udp_open(9999);
    if (g_udp_sock == SOCK_INVALID) return false;
    g_running = true;
    std::thread(broadcaster_thread).detach();
    std::thread(listener_thread).detach();
    return true;
}

bool parse_hello(const std::string& text, const std::string& ip, Peer& out) {
    auto parts = split_string(text, '|');
    if (parts.size() != 4)       return false;
    if (parts[0] != "HELLO")     return false;
    if (parts[1].empty() || parts[1].size() > 32) return false;
    if (parts[1].find(' ') != std::string::npos)  return false;

    // kiểm tra toàn chữ số trước khi gọi stoi
    for (char c : parts[2]) if (!isdigit((unsigned char)c)) return false;
    int port = 0;
    try { port = std::stoi(parts[2]); } catch (...) { return false; }
    if (port <= 0 || port > 65535) return false;

    if (parts[3] != "online" && parts[3] != "away") return false;

    out.name      = parts[1];
    out.ip        = ip;
    out.tcp_port  = port;
    out.status    = parts[3];
    out.last_seen = now_sec();
    return true;
}

bool peers_update(const Peer& p) {
    std::lock_guard<std::mutex> lk(g_peers_lock);
    for (auto& e : g_peers) {
        if (e.name == p.name) {
            e.ip        = p.ip;
            e.tcp_port  = p.tcp_port;
            e.status    = p.status;
            e.last_seen = p.last_seen;
            return false;
        }
    }
    g_peers.push_back(p);
    return true;
}

std::vector<std::string> peers_remove_old(int sec) {
    std::vector<std::string> removed;
    long long cutoff = now_sec() - sec;
    std::lock_guard<std::mutex> lk(g_peers_lock);
    std::vector<Peer> keep;
    for (auto& e : g_peers) {
        if (e.last_seen < cutoff) removed.push_back(e.name);
        else                      keep.push_back(e);
    }
    g_peers.swap(keep);
    return removed;
}

std::vector<Peer> peers_get_all() {
    std::lock_guard<std::mutex> lk(g_peers_lock);
    return g_peers;
}

bool peers_find(const std::string& key, Peer& out) {
    std::lock_guard<std::mutex> lk(g_peers_lock);
    for (auto& e : g_peers) if (e.name == key) { out = e; return true; }
    // theo số thứ tự (1-based)
    bool all_digits = !key.empty();
    for (char c : key) if (!isdigit((unsigned char)c)) { all_digits = false; break; }
    if (all_digits) {
        try {
            size_t idx = std::stoul(key);
            if (idx >= 1 && idx <= g_peers.size()) {
                out = g_peers[idx - 1];
                return true;
            }
        } catch (...) {}
    }
    return false;
}

void set_my_status(const std::string& s) {
    std::lock_guard<std::mutex> lk(g_peers_lock);
    g_my_status = s;
}

std::string get_my_status() {
    std::lock_guard<std::mutex> lk(g_peers_lock);
    return g_my_status;
}