#pragma once
#include "source_material_plan_contract.hpp"
#include "libslic3r/PrintConfig.hpp"
#include "libslic3r/FilamentFlushLayout.hpp"

namespace orca::mobile::slicing::detail {
inline void source_legacy_support_selectors(Slic3r::ConfigOptionInt& body,Slic3r::ConfigOptionInt& interface,
    const SourcePlanJson& bindings,int version)
{
    if(version!=1)return;
    for(const auto& binding:bindings)if(binding.at("purpose")=="support"){
        const int selector=int(source_plan_index(binding.at("materialId"),"SOURCE_PLAN_PHYSICAL_BINDING_INVALID"))+1;
        body.value=interface.value=selector;
    }
}
// Shared producer implementation; testable against actual Native option types
// without constructing a model or substituting a slicing engine.
inline Slic3r::DynamicPrintConfig source_execution_config(
    const Slic3r::DynamicPrintConfig& original,const Slic3r::DynamicPrintConfig& physicalConfig,
    const SourcePlanJson& logical,const SourcePlanJson& execution,
    const std::map<size_t,size_t>& physicalRows,const std::vector<std::string>& filamentKeys,
    const SourcePlanJson& supportRoutes,int version,const SourcePlanJson& bindings)
{
    using namespace Slic3r;
    const size_t count=logical.size(),executionCount=execution.size();
    const auto* colors=original.option<ConfigOptionStrings>("filament_colour");
    DynamicPrintConfig output=physicalConfig;
    std::vector<int> maps(executionCount);std::vector<std::string> presets(executionCount);
    const auto* physicalMap=physicalConfig.option<ConfigOptionInts>("filament_map");
    const auto* physicalPresets=physicalConfig.option<ConfigOptionStrings>("filament_settings_id");
    for(const auto& key:filamentKeys){
        if(detail::source_recipe_key(key))continue;
        const auto* option=physicalConfig.option(key);const auto* vector=dynamic_cast<const ConfigOptionVectorBase*>(option);
        if(!vector || vector->empty())continue;
        if(vector->size()!=1 && vector->size()!=physicalRows.size())throw std::runtime_error("SOURCE_PLAN_PHYSICAL_LAYOUT_INVALID:"+key);
        auto* target=dynamic_cast<ConfigOptionVectorBase*>(output.option(key));target->resize(executionCount,option);
        for(size_t logicalId=0;logicalId<executionCount;++logicalId){
            const size_t physicalId=execution.at(logicalId).at("isMixed").get<bool>()?logical.at(logicalId).at("components").at(0).get<size_t>():logicalId;
            target->set_at(option,logicalId,vector->size()==1?0:physicalRows.at(physicalId));
        }
    }
    for(size_t id=0;id<executionCount;++id){
        const size_t physicalId=execution.at(id).at("isMixed").get<bool>()?logical.at(id).at("components").at(0).get<size_t>():id;
        const size_t row=physicalRows.at(physicalId);maps[id]=physicalMap->values.at(row);presets[id]=physicalPresets->values.at(row);
    }
    // Restore original logical paint identities and every native recipe string.
    auto executionColors=colors->values;
    for(size_t id=count;id<executionCount;++id)executionColors.push_back(execution.at(id).at("sourceColor").get<std::string>());
    output.set_key_value("filament_colour",new ConfigOptionStrings(executionColors));
    output.set_key_value("filament_map",new ConfigOptionInts(maps));
    output.set_key_value("filament_volume_map",new ConfigOptionInts(std::vector<int>(executionCount,0)));
    output.set_key_value("filament_settings_id",new ConfigOptionStrings(presets));
    std::vector<int> ids(executionCount);for(size_t i=0;i<executionCount;++i)ids[i]=int(i+1);
    output.set_key_value("filament_self_index",new ConfigOptionInts(ids));
    const auto defaults=DynamicPrintConfig::full_print_config();
    for(const auto& key:original.keys())if(detail::source_recipe_key(key)){
        output.set_key_value(key,original.option(key)->clone());
        if(executionCount>count)if(auto* target=dynamic_cast<ConfigOptionVectorBase*>(output.option(key))){
            // Preserve every source row, using native defaults solely for the
            // appended direct support row (never repeat the last mixed recipe).
            target->resize(executionCount,defaults.option(key));
            for(size_t id=count;id<executionCount;++id)target->set_at(defaults.option(key),id,0);
        }
    }
    normalize_filament_flush_layout(output.option<ConfigOptionFloats>("flush_volumes_matrix")->values,
        output.option<ConfigOptionFloats>("flush_multiplier")->values,output.option<ConfigOptionFloats>("flush_volumes_vector")->values,
        executionCount,output.option<ConfigOptionFloats>("nozzle_diameter")->size(),executionCount);
    // prepare_color_config addresses its dense physical rows. Legacy v1
    // support purpose instead selects the original source logical ID, even
    // when binding order, slots or tools differ. Preserve the old last-row
    // behavior for multiple explicitly selected support rows.
    source_legacy_support_selectors(*output.option<ConfigOptionInt>("support_filament"),
        *output.option<ConfigOptionInt>("support_interface_filament"),bindings,version);
    if(!supportRoutes.is_null()){
        if(version!=2)throw std::runtime_error("SOURCE_PLAN_SUPPORT_VERSION_REQUIRED");
        detail::validate_source_support_routes(supportRoutes,execution);
        output.set_key_value("support_filament",new ConfigOptionInt(detail::source_support_native_selector(supportRoutes.at("bodyMaterialId"))));
        output.set_key_value("support_interface_filament",new ConfigOptionInt(detail::source_support_native_selector(supportRoutes.at("interfaceMaterialId"))));
    }else if(executionCount>count){
        throw std::runtime_error("SOURCE_PLAN_SUPPORT_ROUTES_REQUIRED");
    }
    // Desktop support selectors select physical materials, never mixed recipes.
    for(const auto* key:{"support_filament","support_interface_filament"}){
        const int selector=output.option<ConfigOptionInt>(key)->value;
        if(selector<0 || size_t(selector)>executionCount || (selector>0 && execution.at(size_t(selector)-1).at("isMixed").get<bool>()))
            throw std::runtime_error("SOURCE_PLAN_SUPPORT_ROUTES_INVALID");
    }
    output.handle_legacy_composite();
    return output;
}
}
