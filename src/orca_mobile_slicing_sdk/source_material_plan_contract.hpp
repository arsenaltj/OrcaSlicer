#pragma once
#include <nlohmann/json.hpp>
#include <cmath>
#include <set>
#include <map>
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace orca::mobile::slicing::detail {
using SourcePlanJson = nlohmann::json;
// Zero means the ordinary, non-source-plan path. A present version must be
// an actual JSON integer, never a lossy conversion from float/bool/text.
inline int source_plan_version(const SourcePlanJson& request)
{
    if(!request.contains("sourceMaterialPlanVersion"))return 0;
    const auto& version=request.at("sourceMaterialPlanVersion");
    if(!version.is_number_integer() || (!version.is_number_unsigned() && version.get<int64_t>()<0))
        throw std::runtime_error("SOURCE_MATERIAL_PLAN_VERSION_REQUIRED");
    const auto value=version.get<uint64_t>();
    if(value!=1 && value!=2)throw std::runtime_error("SOURCE_MATERIAL_PLAN_VERSION_REQUIRED");
    return int(value);
}
inline bool source_plan_execution(const SourcePlanJson& request){return source_plan_version(request)!=0;}
inline size_t source_plan_index(const SourcePlanJson& value,const char* error)
{
    if(!value.is_number_integer() || (value.is_number_integer() && !value.is_number_unsigned() && value.get<int64_t>()<0))
        throw std::runtime_error(error);
    const auto result=value.get<uint64_t>();
    if(result>32)throw std::runtime_error(error);
    return size_t(result);
}
inline void validate_source_plan_overrides(const SourcePlanJson& request,const SourcePlanJson& capabilities)
{
    for(const auto& domain:std::vector<std::pair<std::string,std::string>>{{"processOverrides","processOverrideKeys"},{"machineOverrides","machineOverrideKeys"}}){
        const auto patch=request.value(domain.first,SourcePlanJson::object());
        if(!patch.is_object())throw std::runtime_error("SOURCE_PLAN_OVERRIDE_MUST_BE_OBJECT:"+domain.first);
        const auto& allowed=capabilities.at(domain.second);
        for(auto it=patch.begin();it!=patch.end();++it)
            if(std::find(allowed.begin(),allowed.end(),SourcePlanJson(it.key()))==allowed.end())
                throw std::runtime_error("SOURCE_PLAN_OVERRIDE_FORBIDDEN:"+it.key());
    }
}
inline bool source_recipe_key(const std::string& key)
{
    return key=="filament_is_mixed" || key.rfind("filament_mixed_",0)==0 || key=="enable_mixed_color_sublayer";
}
inline SourcePlanJson source_logical_materials(const std::vector<std::string>& colors,
    const std::vector<unsigned char>& mixed,const std::vector<std::string>& components,
    const std::vector<std::string>& ratios)
{
    const size_t count=colors.size();
    if(!count || count>32 || mixed.size()!=count || components.size()!=count || ratios.size()!=count)
        throw std::runtime_error("SOURCE_MATERIAL_LAYOUT_INVALID");
    SourcePlanJson out=SourcePlanJson::array();
    for(size_t i=0;i<count;++i){
        const auto& color=colors[i];
        if(color.size()!=7 || color[0]!='#' || color.find_first_not_of("0123456789abcdefABCDEF",1)!=std::string::npos)
            throw std::runtime_error("SOURCE_MATERIAL_COLOR_INVALID");
        SourcePlanJson ids=SourcePlanJson::array(),weights=SourcePlanJson::array();
        if(mixed[i]){
            if(components[i].empty() || components[i].back()==',' || ratios[i].empty() || ratios[i].back()==',')
                throw std::runtime_error("SOURCE_RECIPE_LAYOUT_INVALID");
            std::istringstream source(components[i]),ratio(ratios[i]);std::string token;std::set<size_t> unique;
            while(std::getline(source,token,',')){
                size_t consumed=0;unsigned long id=0;
                try{id=std::stoul(token,&consumed);}catch(...){throw std::runtime_error("SOURCE_RECIPE_COMPONENT_INVALID");}
                if(consumed!=token.size() || !id || id>count || mixed[id-1] || !unique.insert(id-1).second)
                    throw std::runtime_error("SOURCE_RECIPE_COMPONENT_INVALID");
                ids.push_back(id-1);
            }
            double total=0;
            while(std::getline(ratio,token,',')){
                size_t consumed=0;double value=0;
                try{value=std::stod(token,&consumed);}catch(...){throw std::runtime_error("SOURCE_RECIPE_RATIO_INVALID");}
                if(consumed!=token.size() || !std::isfinite(value) || value<=0 || value>1)
                    throw std::runtime_error("SOURCE_RECIPE_RATIO_INVALID");
                weights.push_back(value);total+=value;
            }
            if(ids.size()<2 || ids.size()!=weights.size() || std::abs(total-1.)>1e-5)
                throw std::runtime_error("SOURCE_RECIPE_RATIO_INVALID");
        }
        out.push_back(SourcePlanJson{{"logicalId",i},{"sourceColor",color},{"isMixed",mixed[i]!=0},
            {"components",ids},{"ratios",weights},{"sourceComponentsText",components[i]},{"sourceRatioText",ratios[i]}});
    }
    return out;
}
inline std::set<unsigned int> source_physical_closure(const SourcePlanJson& logical,const std::vector<unsigned int>& ids)
{
    std::set<unsigned int> result;
    for(auto id:ids){
        if(id>=logical.size())throw std::runtime_error("SOURCE_PLAN_LOGICAL_ID_INVALID");
        const auto& row=logical.at(id);
        if(row.at("isMixed").get<bool>())for(const auto& component:row.at("components"))result.insert(component.get<unsigned int>());
        else result.insert(id);
    }
    return result;
}
// Preserve source paint/recipe IDs while adding every confirmed physical spool.
// Logical positions need not equal nozzle numbers; mixed slots are virtual.
inline SourcePlanJson source_execution_materials(const SourcePlanJson& logical,const SourcePlanJson& bindings,int version)
{
    if(!bindings.is_array() || bindings.empty())throw std::runtime_error("SOURCE_PLAN_PHYSICAL_BINDINGS_REQUIRED");
    auto execution=logical;std::set<size_t> ids,slots,tools;std::map<size_t,SourcePlanJson> extras;
    for(const auto& binding:bindings){
        const auto id=source_plan_index(binding.at("materialId"),"SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        const auto slot=source_plan_index(binding.at("slot"),"SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        const auto tool=source_plan_index(binding.at("tool"),"SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        if(slot>=32 || tool>=6 || !ids.insert(id).second || !slots.insert(slot).second || !tools.insert(tool).second)
            throw std::runtime_error("SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        const auto purpose=binding.at("purpose");
        if(purpose!="model" && purpose!="support")throw std::runtime_error("SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        if(id<logical.size()){
            if(logical.at(id).at("isMixed").get<bool>() || (version==2 && purpose!="model"))throw std::runtime_error("SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        }else{
            if(version!=2)throw std::runtime_error("SOURCE_PLAN_SUPPORT_VERSION_REQUIRED");
            if(id>=32)throw std::runtime_error("SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
            extras.emplace(id,binding);
        }
    }
    for(const auto& row:logical)if(!row.at("isMixed").get<bool>() && !ids.count(row.at("logicalId").get<size_t>()))
        throw std::runtime_error("SOURCE_PLAN_PHYSICAL_BINDING_MISSING");
    for(const auto& item:extras){
        if(item.first!=execution.size())throw std::runtime_error("SOURCE_PLAN_EXECUTION_LAYOUT_INVALID");
        execution.push_back(SourcePlanJson{{"logicalId",item.first},{"sourceColor",item.second.at("color")},{"isMixed",false},
            {"components",SourcePlanJson::array()},{"ratios",SourcePlanJson::array()},
            {"sourceComponentsText",""},{"sourceRatioText",""},{"purpose",item.second.at("purpose")}});
    }
    return execution;
}
inline void validate_source_support_routes(const SourcePlanJson& routes,const SourcePlanJson& execution)
{
    if(!routes.is_object() || routes.size()!=2 || !routes.contains("bodyMaterialId") || !routes.contains("interfaceMaterialId"))
        throw std::runtime_error("SOURCE_PLAN_SUPPORT_ROUTES_INVALID");
    for(const auto& item:routes.items()){
        // Explicit current-material inheritance is distinct from direct ID0.
        if(item.value().is_null())continue;
        const auto id=source_plan_index(item.value(),"SOURCE_PLAN_SUPPORT_ROUTES_INVALID");
        if(id>=execution.size() || execution.at(id).at("isMixed").get<bool>())
            throw std::runtime_error("SOURCE_PLAN_SUPPORT_ROUTES_INVALID");
    }
}
inline int source_support_native_selector(const SourcePlanJson& route)
{
    return route.is_null()?0:int(source_plan_index(route,"SOURCE_PLAN_SUPPORT_ROUTES_INVALID"))+1;
}
}
