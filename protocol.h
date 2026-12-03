#pragma once
#include "network.h"
#include <cstdlib>

struct Packet{
    std::string name;
    std::string type;
    std::string text;
    std::string filename;
    long long size = 0;
};

inline bool send_all(sock_t s, const char* data, size_t len){
    size_t sent = 0;
    while(sent < len){
        int n = (int)send(s, data + sent, (int)(len - sent), 0);
        if(n <= 0){
            return false;
        }
        sent += n;
    }
    return true;
} 

inline bool recv_exact(sock_t s, char* buf, size_t len){
    size_t got = 0;
    while(got < len){
        int n = (int)recv(s, buf + got, (int)(len - got), 0);
        if(n <= 0){
            return false;
        }
        got += n;   
    }
    return true;
}

inline bool recv_until(sock_t s, char delim, std::string& out, size_t max_len){
    out.clear();
    char c = 0;
    while(out.size() < max_len){
        if(!recv_exact(s, &c, 1)){
            return false;
        }
        if(c == delim){
            return true;
        }
        out += c;
    }
    return false;
}

inline bool send_text(sock_t s, const std::string& t){
    return send_all(s, t.c_str(), t.size());
}

inline bool send_hi(sock_t s, const std::string& name){
    return send_text(s, "HI|" + name + "|");
}

inline bool send_msg(sock_t s, const std::string& text){
    return send_text(s, "MSG|" + std::to_string(text.size()) + "|" + text);
}

inline bool send_bye(sock_t s){
    return send_text(s, "BYE|");
}

inline bool send_file_header(sock_t s, const std::string& filename, long long size){
    return send_text(s, "FILE|" + filename + "|" + std::to_string(size) + "|");
}

inline bool recv_packet(sock_t s, Packet& p){
    std::string t = "";
    std::string num = "";
    if(!recv_until(s, '|', t, 8)){
        return false;
    }
    p.type = t;
    if(t == "HI"){
        return recv_until(s, '|', p.name, 64);
    }
    if(t == "BYE"){
        return true;
    }
    if(t == "MSG"){
        if(!recv_until(s, '|', num, 12)){
            return false;
        }
        long n = std::atol(num.c_str());
        if(n < 0 || n > 1000000){
            return false;
        }
        p.text.assign(n, '\0');
        return n == 0 || recv_exact(s, &p.text[0], n);
    }
    if(t == "FILE"){
        if(!recv_until(s, '|', p.filename, 255)){
            return false;
        }
        if(!recv_until(s, '|', num, 20)){
            return false;
        }
        p.size = std::atoll(num.c_str());
        return p.size >= 0;
    }
    return false;
}