#pragma once
#include <iostream>
#include <string>
inline void ui_print(const std::string& t)  { std::cout << t << std::endl; }
inline void ui_notify(const std::string& t) { std::cout << "[*] " << t << std::endl; }