#pragma once

#include "PrintConfig.hpp"
#include <algorithm>
#include <set>
#include <stdexcept>
#include <sstream>
#include <locale>
#include <cmath>

namespace Slic3r::HonorForgeToolRouting {

// Exact resolved repository template. A different vendor template requires a
// reviewed adapter, rather than a broad replacement of arbitrary custom G-code.
inline const std::string& source_start_template()
{
    static const std::string value = "START_PRINT EXTRUDER=[nozzle_temperature_initial_layer] BED=[bed_temperature_initial_layer_single] CHAMBER=[chamber_temperature] INITIAL_TOOL=[initial_tool]  MESH_MIN_X={adaptive_bed_mesh_min[0]}  MESH_MIN_Y={adaptive_bed_mesh_min[1]} MESH_MAX_X={adaptive_bed_mesh_max[0]} MESH_MAX_Y={adaptive_bed_mesh_max[1]} PROBE_COUNT_X={bed_mesh_probe_count[0]} PROBE_COUNT_Y={bed_mesh_probe_count[1]}\n";
    return value;
}

inline const std::string& mapped_start_template()
{
    static const std::string value = [] {
        auto text = source_start_template();
        const std::string token = "INITIAL_TOOL=[initial_tool]";
        text.replace(text.find(token), token.size(), "INITIAL_TOOL={filament_map[initial_tool]-1}");
        return text;
    }();
    return value;
}

inline bool enabled(const ConfigBase& config)
{
    const auto* model=config.option<ConfigOptionString>("printer_model");
    const auto* start=config.option<ConfigOptionString>("machine_start_gcode");
    const auto* flavor=config.option<ConfigOptionEnum<GCodeFlavor>>("gcode_flavor");
    const auto* semm=config.option<ConfigOptionBool>("single_extruder_multi_material");
    return model && model->value=="Honor Forge" && start && start->value==mapped_start_template() &&
           flavor && flavor->value==gcfKlipper && semm && !semm->value;
}

inline void validate(const std::vector<int>& map)
{
    std::set<int> seen;
    if(map.empty())throw std::runtime_error("HONOR_TOOL_MAPPING_REQUIRED");
    for(const auto tool:map)
        if(tool<1 || tool>32 || !seen.insert(tool).second)
            throw std::runtime_error("HONOR_TOOL_MAPPING_AMBIGUOUS");
}

inline unsigned physical(const std::vector<int>& map,unsigned logical)
{
    validate(map);
    if(logical>=map.size())throw std::runtime_error("HONOR_LOGICAL_MATERIAL_UNMAPPED");
    return unsigned(map[logical]-1);
}

inline unsigned logical(const std::vector<int>& map,unsigned physical)
{
    validate(map);
    if(physical>=32)throw std::runtime_error("HONOR_PHYSICAL_TOOL_UNMAPPED");
    const auto found=std::find(map.begin(),map.end(),int(physical)+1);
    if(found==map.end())throw std::runtime_error("HONOR_PHYSICAL_TOOL_UNMAPPED");
    return unsigned(std::distance(map.begin(),found));
}

// G-code contains physical tools; filters/configuration retain logical material
// IDs. A mapped but inactive material must never fall through to bucket zero.
inline unsigned logical_active(const std::vector<int>& map,unsigned physical,const std::vector<unsigned>& active)
{
    const auto id=logical(map,physical);
    if(std::find(active.begin(),active.end(),id)==active.end())
        throw std::runtime_error("HONOR_LOGICAL_MATERIAL_INACTIVE");
    return id;
}

inline unsigned logical_from_zero_based(const std::vector<int>& map,unsigned physical)
{
    auto oneBased=map;
    for(auto& tool:oneBased)++tool;
    return logical(oneBased,physical);
}

inline unsigned physical_from_zero_based(const std::vector<int>& map,unsigned logical)
{
    auto oneBased=map;
    for(auto& tool:oneBased)++tool;
    return physical(oneBased,logical);
}

// Mixed slots are virtual recipes, never additional physical extruders. Keep
// their identity through writer/filter/readback rather than weakening the
// map-only API's injectivity requirement for ordinary materials.
class Routing {
    std::vector<int> m_map;
    std::vector<unsigned char> m_mixed;
public:
    Routing() = default;
    Routing(const std::vector<int>& map,const std::vector<unsigned char>& mixed={},
            const std::vector<std::string>& components={},const std::vector<std::string>& ratios={}) : m_map(map)
    {
        if(map.empty())throw std::runtime_error("HONOR_TOOL_MAPPING_REQUIRED");
        const bool has_mixed=std::any_of(mixed.begin(),mixed.end(),[](unsigned char v){return v!=0;});
        if(std::any_of(mixed.begin(),mixed.end(),[](unsigned char v){return v>1;}))
            throw std::runtime_error("HONOR_MIXED_RECIPE_INVALID");
        if(has_mixed && (mixed.size()!=map.size() || components.size()!=map.size() || ratios.size()!=map.size()))
            throw std::runtime_error("HONOR_MIXED_RECIPE_INVALID");
        m_mixed=has_mixed?mixed:std::vector<unsigned char>(map.size(),0);
        std::set<int> direct;
        for(size_t i=0;i<map.size();++i){
            if(map[i]<1 || map[i]>32 || (!m_mixed[i] && !direct.insert(map[i]).second))
                throw std::runtime_error("HONOR_TOOL_MAPPING_AMBIGUOUS");
        }
        for(size_t i=0;i<map.size();++i)if(m_mixed[i]){
            std::vector<int> ids;std::vector<double> weights;
            std::istringstream parts(components[i]), proportions(ratios[i]);std::string token;
            while(std::getline(parts,token,',')){
                std::istringstream value(token);value.imbue(std::locale::classic());int id=0;
                if(!(value>>id) || !(value>>std::ws).eof() || id<1 || size_t(id)>map.size() || m_mixed[size_t(id)-1] ||
                   std::find(ids.begin(),ids.end(),id)!=ids.end())throw std::runtime_error("HONOR_MIXED_RECIPE_INVALID");
                ids.push_back(id);
            }
            while(std::getline(proportions,token,',')){
                std::istringstream value(token);value.imbue(std::locale::classic());double weight=0;
                if(!(value>>weight) || !(value>>std::ws).eof() || !std::isfinite(weight) || weight<=0)
                    throw std::runtime_error("HONOR_MIXED_RECIPE_INVALID");
                weights.push_back(weight);
            }
            if(ids.size()<2 || weights.size()!=ids.size() || components[i].back()==',' || ratios[i].back()==',' || map[i]!=map[size_t(ids.front())-1])
                throw std::runtime_error("HONOR_MIXED_RECIPE_INVALID");
        }
    }
    unsigned physical(unsigned logical) const {
        if(logical>=m_map.size())throw std::runtime_error("HONOR_LOGICAL_MATERIAL_UNMAPPED");
        if(m_mixed[logical])throw std::runtime_error("HONOR_VIRTUAL_MATERIAL_NOT_EXPANDED");
        return unsigned(m_map[logical]-1);
    }
    unsigned logical(unsigned physical) const {
        if(physical>=32)throw std::runtime_error("HONOR_PHYSICAL_TOOL_UNMAPPED");
        for(size_t i=0;i<m_map.size();++i)if(!m_mixed[i] && m_map[i]==int(physical)+1)return unsigned(i);
        throw std::runtime_error("HONOR_PHYSICAL_TOOL_UNMAPPED");
    }
    unsigned logical_active(unsigned physical,const std::vector<unsigned>& active) const {
        const auto id=logical(physical);
        if(std::find(active.begin(),active.end(),id)==active.end())throw std::runtime_error("HONOR_LOGICAL_MATERIAL_INACTIVE");
        return id;
    }
};

inline Routing from_config(const ConfigBase& config)
{
    const auto* map=config.option<ConfigOptionInts>("filament_map");
    if(!map)throw std::runtime_error("HONOR_TOOL_MAPPING_REQUIRED");
    const auto* mixed=config.option<ConfigOptionBools>("filament_is_mixed");
    const auto* components=config.option<ConfigOptionStrings>("filament_mixed_components");
    const auto* ratios=config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios");
    return Routing(map->values,mixed?mixed->values:std::vector<unsigned char>{},
        components?components->values:std::vector<std::string>{},ratios?ratios->values:std::vector<std::string>{});
}

} // namespace Slic3r::HonorForgeToolRouting
