// commands.cpp - đọc lệnh /list, /chat, ... và gọi đúng hàm của A và B
#include "commands.h"
#include <sstream>
#include "ui.h"
#include "common.h"
#include "discovery.h"       // của A
#include "file_transfer.h"   // của A
#include "chat.h"            // của B

bool handle_line(const std::string& line, const std::string& my_name) {
    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;                          // lấy từ đầu tiên của dòng
    if (cmd.empty()) return true;        // dòng trống: không làm gì

    // Không bắt đầu bằng "/": đây là tin nhắn, gửi cho partner hiện tại
    if (cmd[0] != '/') {
        std::string err;
        if (send_current(line, err)) ui_print("[" + my_name + "] " + line);
        else ui_print(err.empty() ? "No chat open. Use /chat <name>" : err);
        return true;
    }

    if (cmd == "/list") {
        std::vector<Peer> peers = peers_get_all();
        if (peers.empty()) {
            ui_print("No users online");
        } else {
            for (size_t i = 0; i < peers.size(); i++) {
                ui_print(std::to_string(i + 1) + ". " + peers[i].name +
                         " (" + peers[i].ip + ") " + peers[i].status);
            }
        }
    }
    else if (cmd == "/chat") {
        std::string key;
        iss >> key;                                  // từ thứ hai: tên hoặc số
        Peer peer;
        std::string err;
        if (key.empty()) {
            ui_print("Usage: /chat <name|number>");
        } else if (!peers_find(key, peer)) {
            ui_print("User not found");
        } else if (!open_chat(peer, err)) {
            ui_print(err);
        } else {
            ui_notify("Connected to " + peer.name + " (" + peer.ip + ":" +
                      std::to_string(peer.tcp_port) + ")");
            std::vector<std::string> unread = get_unread(peer.name);
            if (!unread.empty()) {
                ui_notify("Switched to " + peer.name + " - " +
                          std::to_string(unread.size()) + " unread:");
                for (size_t i = 0; i < unread.size(); i++) ui_print(unread[i]);
            }
        }
    }
    else if (cmd == "/send") {
        Peer peer;
        if (!get_current_peer(peer)) {
            ui_print("No chat open");
        } else {
            std::string path;
            std::getline(iss >> std::ws, path);      // phần CÒN LẠI của dòng (có thể có dấu cách)
            while (!path.empty() && path.back() == ' ') path.pop_back();
            if (path.empty()) ui_print("Usage: /send <file>");
            else send_file_start(my_name, peer, path);
        }
    }
    else if (cmd == "/leave") {
        Peer peer;
        if (!get_current_peer(peer)) {
            ui_print("No chat open");
        } else {
            leave_chat();
            ui_notify("Left the chat");
        }
    }
    else if (cmd == "/status") {
        std::string st;
        iss >> st;
        if (st == "online" || st == "away") {
            set_my_status(st);
            ui_print("Status: " + st);
        } else {
            ui_print("Usage: /status online|away");
        }
    }
    else if (cmd == "/help") {
        ui_print("/list                 show online users");
        ui_print("/chat <name|number>   open a chat");
        ui_print("<any text>            send a message to the current partner");
        ui_print("/send <file>          send a file to the current partner");
        ui_print("/leave                leave the current chat");
        ui_print("/status online|away   change your status");
        ui_print("/help                 show this help");
        ui_print("/quit                 exit");
    }
    else if (cmd == "/quit") {
        return false;                    // báo cho main thoát vòng lặp
    }
    else {
        ui_print("Unknown command. Type /help");
    }
    return true;
}