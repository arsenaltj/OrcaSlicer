#pragma once
#include "libslic3r/Config.hpp"
#include "libslic3r/TriangleSelector.hpp"
#include <array>
#include <string_view>

namespace orca::mobile::slicing::detail {
// Share the actual Core selector vocabulary between source admission and the
// ordinary execution guard. Growing a palette never changes the source domain.
inline constexpr std::array<const char*,9> material_selector_keys{{
    "extruder","support_filament","support_interface_filament",
    "sparse_infill_filament_id","internal_solid_filament_id",
    "top_surface_filament_id","bottom_surface_filament_id",
    "outer_wall_filament_id","inner_wall_filament_id"}};
inline bool support_selector(std::string_view key)
{
    return key=="support_filament" || key=="support_interface_filament";
}
inline void validate_source_material_selector(const Slic3r::ConfigOption* raw,
    std::string_view key,size_t sourceCount,std::string_view scope,bool explicitGlobalSupportReplacement=false)
{
    if(!raw)return;
    // Manufacturing may set this only for the dedicated v2 route contract.
    // Read-only descriptors may defer GLOBAL support confirmation; local and
    // ordinary process/model selectors always stay source IDs.
    if(explicitGlobalSupportReplacement && scope=="global" && support_selector(key))return;
    const auto* selector=dynamic_cast<const Slic3r::ConfigOptionInt*>(raw);
    if(!selector || selector->value<0 || size_t(selector->value)>sourceCount)
        throw std::runtime_error("SOURCE_PLAN_SOURCE_MATERIAL_REBUILD_REQUIRED:"+std::string(scope)+":"+std::string(key));
}
template<class States> inline void validate_source_paint_states(const States& states,size_t sourceCount)
{
    for(const auto state:states)
        if(int(state)<0 || size_t(state)>sourceCount)
            throw std::runtime_error("SOURCE_PLAN_SOURCE_PAINT_REBUILD_REQUIRED");
}
inline void validate_source_paint_data(const Slic3r::TriangleSelector::TriangleSplittingData& data,size_t sourceCount)
{
    // Native import/update_used_states populates the same used_states consumed
    // by TriangleSelector::extract_used_facet_states; inspect the actual storage.
    for(size_t state=0;state<data.used_states.size();++state)
        if(data.used_states[state])validate_source_paint_states(std::array<size_t,1>{{state}},sourceCount);
}
}
