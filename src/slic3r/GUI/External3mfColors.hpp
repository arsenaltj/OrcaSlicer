#pragma once

#include "libslic3r/Model.hpp"

#include <boost/algorithm/string/predicate.hpp>
#include <algorithm>
#include <cctype>
#include <functional>
#include <set>
#include <string_view>

namespace Slic3r::GUI {

inline bool valid_3mf_palette_color(std::string_view color)
{
    return color.size() == 7 && color.front() == '#' &&
        std::all_of(color.begin() + 1, color.end(), [](unsigned char c) { return std::isxdigit(c) != 0; });
}

inline std::set<int> external_3mf_color_slots(const ModelObject& object)
{
    std::set<int> slots;
    for (const ModelVolume* volume : object.volumes)
        if (volume->is_model_part()) {
            const auto used = volume->get_extruders();
            slots.insert(used.begin(), used.end());
        }
    return slots;
}

inline void prepare_external_3mf_colors(Model& model, const DynamicPrintConfig& palette_data,
    const std::vector<std::string>& local_palette, const std::function<bool()>& canceled,
    const std::set<const ModelObject*>& project_objects = {})
{
    const auto* source_palette = palette_data.option<ConfigOptionStrings>("filament_colour");
    for (ModelObject* object : model.objects) {
        if (canceled()) return;
        if (project_objects.count(object)) continue;
        const auto slots = external_3mf_color_slots(*object);
        std::map<int, int> matches;
        bool pending = false;
        for (const int slot : slots) {
            if (slot <= 0 || !source_palette || size_t(slot) > source_palette->size() ||
                !valid_3mf_palette_color(source_palette->values[slot - 1]))
                continue;
            const auto& color = source_palette->values[slot - 1];
            int match = -1;
            for (size_t i = 0; i < local_palette.size(); ++i) {
                if (boost::iequals(local_palette[i], color)) {
                    if (match != -1 || i >= size_t(EnforcerBlockerType::ExtruderMax)) {
                        match = -1;
                        break;
                    }
                    match = int(i);
                }
            }
            pending = pending || match < 0;
            if (match >= 0) matches.emplace(slot - 1, match);
        }
        if (pending) {
            object->external_3mf_palette = source_palette->values;
        } else {
            for (int slot : slots)
                if (slot > 0 && slot <= int(EnforcerBlockerType::ExtruderMax)) matches.try_emplace(slot - 1, 0);
            remap_object_filament_slots(*object, matches);
        }
    }
}

inline bool bind_external_3mf_colors(Model& model, const std::map<int, int>& bindings,
    const std::function<bool()>& canceled, const std::set<const ModelObject*>& project_objects = {})
{
    for (const ModelObject* object : model.objects) {
        if (canceled()) return false;
        if (project_objects.count(object)) continue;
        for (const int slot : external_3mf_color_slots(*object))
            if (slot > 0 && !bindings.count(slot - 1)) return false;
    }
    for (ModelObject* object : model.objects) {
        if (canceled()) return false;
        if (!project_objects.count(object)) remap_object_filament_slots(*object, bindings);
    }
    return true;
}

} // namespace Slic3r::GUI
