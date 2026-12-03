#pragma once
#include "common.h"
#include <string>
#include <vector>

bool start_discovery(const std::string& name, int tcp_port,
                     const std::string& bcast_ip);
bool parse_hello(const std::string& text, const std::string& ip, Peer& out);
bool peers_update(const Peer& p);
std::vector<std::string> peers_remove_old(int sec);
std::vector<Peer>        peers_get_all();
bool                     peers_find(const std::string& key, Peer& out);
void                     set_my_status(const std::string& s);
std::string              get_my_status();