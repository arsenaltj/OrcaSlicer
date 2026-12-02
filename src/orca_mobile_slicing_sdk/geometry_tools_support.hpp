#pragma once
#include "project_support.hpp"
#include <functional>
namespace orca::mobile::slicing {
void apply_geometry_tool(LoadedProject&, const Json&, const std::function<void()>&);
Json geometry_candidate(LoadedProject&, const Json&, const std::string&, const std::function<void()>&);
Json geometry_tools_capabilities();
}
