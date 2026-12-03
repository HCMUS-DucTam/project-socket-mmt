#pragma once
#include "common.h"
#include <string>

void send_file_start(const Peer& peer, const std::string& path);
bool receive_file(sock_t sock, const std::string& filename, long long size);