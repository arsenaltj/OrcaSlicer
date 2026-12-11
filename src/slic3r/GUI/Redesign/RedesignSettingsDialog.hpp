#pragma once

#include <functional>
#include <string>

namespace Slic3r::GUI {
void open_redesign_settings();
bool open_redesign_printer_settings(const std::string& preset, std::function<bool()> project_current);
}
