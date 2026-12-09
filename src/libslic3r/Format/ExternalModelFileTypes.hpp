#pragma once

#include <algorithm>
#include <array>
#include <string_view>
#include <boost/algorithm/string/predicate.hpp>

namespace Slic3r {

inline constexpr std::array<std::string_view, 12> external_model_extensions{
    ".glb", ".gltf", ".obj", ".fbx", ".stl", ".oltp", ".step", ".stp", ".3mf", ".amf", ".svg", ".drc"
};

inline bool is_gcode_3mf(std::string_view path)
{
    return boost::iends_with(path, std::string_view(".gcode.3mf"));
}

inline bool is_external_model_file(std::string_view path)
{
    return !is_gcode_3mf(path) && std::any_of(external_model_extensions.begin(), external_model_extensions.end(),
        [path](std::string_view suffix) { return boost::iends_with(path, suffix); });
}

} // namespace Slic3r
