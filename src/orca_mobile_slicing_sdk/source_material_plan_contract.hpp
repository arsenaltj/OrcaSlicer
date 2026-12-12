#pragma once
#include <nlohmann/json.hpp>
#include <cmath>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace orca::mobile::slicing::detail {
using SourcePlanJson = nlohmann::json;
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
}
