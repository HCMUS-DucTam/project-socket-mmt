#pragma once
#include "network.h"

bool start_chat_server(const std::string& my_name, int port);
bool open_chat(const Peer& peer, std::string& error);
bool send_current(const std::string& text, std::string& error);
bool leave_chat();
std::vector<std::string> get_unread(const std::string& name);
bool get_current_peer(Peer& out);
void close_all_chats();