#pragma once
#include <string>
#include <vector>
#include <atomic>
#include <cctype>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sock_t;
#define SOCK_INVALID INVALID_SOCKET
#else
typedef int sock_t;
#define SOCK_INVALID (-1)
#endif

const int UDP_PORT = 9999;

struct Peer {
    std::string name;
    std::string ip;
    int         tcp_port = 0;
    std::string status = "online"; 
    long long   last_seen = 0;      
};

inline std::vector<std::string> split_string(const std::string& s, char delim) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == delim) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

inline bool is_valid_name(const std::string& name){
    int len = name.length();
    if(len == 0 || len > 32){
        return false;
    }
    for(int i = 0; i < len; ++i){
        if(name[i] == '|' || std::isspace(name[i])){
            return false;
        }
    }
    return true;
}

inline bool is_number(const std::string& s){
    if(s.empty()){
        return false;
    }
    for(size_t i = 0; i < s.size(); ++i){
        if(!std::isdigit(s[i])){
            return false;
        }
    }
    return true;
}