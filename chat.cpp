#include "chat.h"
#include "protocol.h"
#include "file_transfer.h"
#include "ui.h"
#include <mutex>
#include <thread>

struct Connect{
    std::string name;
    sock_t sock;
    std::vector<std::string> unread;
};

static std::vector<Connect> g_conns;
static std::string g_current;
static Peer g_current_peer;
static std::mutex g_chat_lock;
static std::string g_my_name;
static sock_t g_listen_sock;

static int find_connect(const std::string& name){
    for(size_t i = 0; i < g_conns.size(); ++i){
        if(g_conns[i].name == name){
            return (int)i;
        }
    }
    return -1;
}

static void receiver_thread(sock_t sock, std::string peer_name){
    if(peer_name.empty()){
        Packet first;
        if(!recv_packet(sock, first) || first.type != "HI"){
            close_socket(sock);
            return;
        }
        if(!is_valid_name(first.name)){
            close_socket(sock);
            return;
        }
        peer_name = first.name;
    }
    while(true){
        Packet packet;
        if(!recv_packet(sock, packet)){
            break;
        }
        if(packet.type == "MSG"){
            bool is_current = false;
            int unread_count = 0;
            {
                std::lock_guard<std::mutex> lock(g_chat_lock);
                int idx = find_connect(peer_name);
                if(idx == -1){
                    g_conns.push_back({peer_name, sock, {}});
                    idx = (int)g_conns.size()-1;
                }
                is_current = (peer_name == g_current);
                if(!is_current){
                    g_conns[idx].unread.push_back("[" + peer_name + "] " +packet.text);
                    unread_count = g_conns[idx].unread.size();
                }
            }
            if(is_current){
                ui_print("[" + peer_name + "] " + packet.text);
            }
            else{
                ui_notify("New message from " + peer_name + " (" + std::to_string(unread_count) + " unread)");
            }
        }
        else if(packet.type == "FILE"){
            receive_file(sock, packet.filename, packet.size);
            close_socket(sock);
            return;
        }
        else if(packet.type == "BYE"){
            break;
        }
    }
    bool was_open = false;
    {
        std::lock_guard<std::mutex> lock(g_chat_lock);
        int idx = find_connect(peer_name);
        if(idx != -1 && g_conns[idx].sock == sock){
            was_open = true;
            g_conns.erase(g_conns.begin() + idx);
            if(g_current == peer_name){
                g_current.clear();
            }
        }
    }
    if(was_open){
        ui_notify(peer_name + " disconnected");
    }
    close_socket(sock);
}

static void accept_thread(){
    while(true){
        sock_t connect = tcp_accept(g_listen_sock);
        if(connect == SOCK_INVALID){
            continue;
        }
        std::thread(receiver_thread, connect, std::string("")).detach();
    }
}

bool start_chat_server(const std::string& my_name, int port){
    g_my_name = my_name;
    g_listen_sock = tcp_listen(port);
    if(g_listen_sock == SOCK_INVALID){
        return false;
    }
    std::thread(accept_thread).detach();
    return true;
}

bool open_chat(const Peer& peer, std::string& error){
    bool exist = false;
    {
        std::lock_guard<std::mutex> lock(g_chat_lock);
        exist = (find_connect(peer.name) != -1);
    }
    if(!exist){
        sock_t sock = tcp_connect(peer.ip, peer.tcp_port);
        if(sock == SOCK_INVALID){
            error = "Cannot connect to " + peer.name;
            return false;
        }
        if(!send_hi(sock, g_my_name)){
            close_socket(sock);
            error = "Cannot connect to " + peer.name;
            return false;
        }
        {
            std::lock_guard<std::mutex> lock(g_chat_lock);
            g_conns.push_back({peer.name, sock, {}});
        }
        std::thread(receiver_thread, sock, peer.name).detach();
    }
    {
        std::lock_guard<std::mutex> lock(g_chat_lock);
        g_current = peer.name;
        g_current_peer = peer;
    }
    return true;
}

bool send_current(const std::string& text, std::string& error){
    sock_t sock = SOCK_INVALID;
    {
        std::lock_guard<std::mutex> lock(g_chat_lock);
        if(!g_current.empty()){
            int idx = find_connect(g_current);
            if(idx != -1){
                sock = g_conns[idx].sock;
            }
        }
    }
    if(sock == SOCK_INVALID){
        error = "No chat open";
        return false;
    }
    if(!send_msg(sock, text)){
        error = "Send failed";
        return false;
    }
    return true;
}

bool leave_chat(){
    sock_t sock = SOCK_INVALID;
    {
        std::lock_guard<std::mutex> lock(g_chat_lock);
        if(g_current.empty()){
            return false;
        }
        int idx = find_connect(g_current);
        if(idx != -1){
            sock = g_conns[idx].sock;
            g_conns.erase(g_conns.begin() + idx);
        }
        g_current.clear();
    }
    if(sock != SOCK_INVALID){
        send_bye(sock);
    }
    return true;
}
std::vector<std::string> get_unread(const std::string& name){
    std::vector<std::string> unread_message;
    std::lock_guard<std::mutex> lock(g_chat_lock);
    int idx = find_connect(name);
    if(idx != -1){
        unread_message = std::move(g_conns[idx].unread);
        g_conns[idx].unread.clear();
    }
    return unread_message;
}

bool get_current_peer(Peer& out){
    std::lock_guard<std::mutex> lock(g_chat_lock);
    if(g_current.empty()){
        return false;
    }
    out = g_current_peer;
    return true;
}  

void close_all_chats(){
    std::vector<sock_t> socks;
    {
        std::lock_guard<std::mutex> lock(g_chat_lock);
        for(const Connect& conn : g_conns){
            socks.push_back(conn.sock);
        }
    }
    for(sock_t sock : socks){
        send_bye(sock);
    }
}