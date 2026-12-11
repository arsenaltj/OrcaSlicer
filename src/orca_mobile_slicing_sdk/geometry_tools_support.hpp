#pragma once
#include "project_support.hpp"
#include <functional>
namespace orca::mobile::slicing {
void require_geometry_topology_permission(const Slic3r::ModelVolume&, const Json&,
    const char* annotationError="TOPOLOGY_ANNOTATION_REMAP_REQUIRED");
void invalidate_geometry_topology_data(LoadedProject&, Slic3r::ModelVolume&);
void apply_geometry_tool(LoadedProject&, const Json&, const std::function<void()>&);
Json geometry_candidate(LoadedProject&, const Json&, const std::string&, const std::function<void()>&);
Json geometry_tools_capabilities();
}
