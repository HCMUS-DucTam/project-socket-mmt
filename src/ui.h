#pragma once
#include <string>

void ui_init();
void ui_shutdown();
bool ui_read_line(std::string& line);
void ui_print(const std::string& text);
void ui_notify(const std::string& text);
