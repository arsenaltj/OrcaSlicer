#pragma once
#include "source_material_plan_contract.hpp"
#include "libslic3r/HonorForgeToolRouting.hpp"

namespace orca::mobile::slicing::detail {

// GCodeProcessor has already decoded Honor physical Tn commands. Both its
// total_volumes_per_extruder keys and MoveVertex::extruder_id contain logical
// filament IDs (get_filament_id), despite their historical field names.
// Validate that domain once for both SDK consumers; never invert those IDs again.
class SourceReadbackDomain {
    bool m_source;
    std::set<unsigned int> m_planned;
    std::map<size_t,size_t> m_direct_tools;
public:
    SourceReadbackDomain(bool source,const SourcePlanJson& materials,const SourcePlanJson& bindings,
                         const std::vector<unsigned int>& used_logical,
                         const Slic3r::HonorForgeToolRouting::Routing* routing=nullptr) : m_source(source)
    {
        if(!source)return; // Ordinary Native/non-source results retain their domain.
        if(!materials.is_array() || materials.empty() || materials.size()>32 || !bindings.is_array())
            throw std::runtime_error("SOURCE_PLAN_READBACK_DOMAIN_INVALID");
        for(size_t i=0;i<materials.size();++i)
            if(source_plan_index(materials.at(i).at("logicalId"),"SOURCE_PLAN_READBACK_DOMAIN_INVALID")!=i)
                throw std::runtime_error("SOURCE_PLAN_READBACK_DOMAIN_INVALID");
        std::set<size_t> tools,slots;
        for(const auto& binding:bindings){
            const auto id=source_plan_index(binding.at("materialId"),"SOURCE_PLAN_READBACK_BINDING_INVALID");
            const auto tool=source_plan_index(binding.at("tool"),"SOURCE_PLAN_READBACK_BINDING_INVALID");
            const auto slot=source_plan_index(binding.at("slot"),"SOURCE_PLAN_READBACK_BINDING_INVALID");
            if(id>=materials.size() || materials.at(id).at("isMixed").get<bool>() || tool>=6 || slot>=32 ||
               !m_direct_tools.emplace(id,tool).second || !tools.insert(tool).second || !slots.insert(slot).second)
                throw std::runtime_error("SOURCE_PLAN_READBACK_BINDING_INVALID");
            if(routing && (routing->physical(unsigned(id))!=tool || routing->logical(unsigned(tool))!=id))
                throw std::runtime_error("SOURCE_PLAN_READBACK_ROUTING_CHANGED");
        }
        for(size_t i=0;i<materials.size();++i)
            if(!materials.at(i).at("isMixed").get<bool>() && !m_direct_tools.count(i))
                throw std::runtime_error("SOURCE_PLAN_READBACK_BINDING_MISSING");
        m_planned=source_physical_closure(materials,used_logical);
        for(const auto id:m_planned)
            if(!m_direct_tools.count(id))throw std::runtime_error("SOURCE_PLAN_READBACK_CLOSURE_INVALID");
    }

    size_t material_id(size_t processor_logical_id) const
    {
        if(!m_source)return processor_logical_id;
        if(!m_direct_tools.count(processor_logical_id))
            throw std::runtime_error("SOURCE_PLAN_ACTUAL_DIRECT_MATERIAL_UNBOUND");
        if(!m_planned.count(unsigned(processor_logical_id)))
            throw std::runtime_error("SOURCE_PLAN_ACTUAL_MATERIAL_UNPLANNED");
        return processor_logical_id;
    }

    size_t usage_id(size_t processor_logical_id,double volume) const
    {
        if(m_source && (!std::isfinite(volume) || volume<0))
            throw std::runtime_error("SOURCE_PLAN_ACTUAL_USAGE_INVALID");
        return material_id(processor_logical_id);
    }
};
}
