#include "libslic3r/HonorForgeToolRouting.hpp"
#include <functional>
#include <iostream>
#include <map>
#include <memory>

using namespace Slic3r;
using HonorForgeToolRouting::Routing;
static void require(bool ok){if(!ok)throw std::runtime_error("route regression assertion failed");}
static void rejects(const std::function<void()>& action,const char* code){
    try{action();}catch(const std::exception& e){require(std::string(e.what())==code);return;}
    throw std::runtime_error("route regression accepted forbidden input");
}
// Actual ConfigOption values and their production codecs, exposed through the
// ConfigBase interface. Does not replace routing or recipe parsing with mocks.
class RoutingConfig final : public ConfigBase {
public:
    std::map<std::string,std::unique_ptr<ConfigOption>> options;
    const ConfigDef* def() const override{return nullptr;}
    const ConfigOption* optptr(const std::string& key) const override {
        const auto found=options.find(key);return found==options.end()?nullptr:found->second.get();
    }
    ConfigOption* optptr(const std::string& key,bool=false) override {
        const auto found=options.find(key);return found==options.end()?nullptr:found->second.get();
    }
    t_config_option_keys keys() const override {
        t_config_option_keys result;for(const auto& row:options)result.push_back(row.first);return result;
    }
};
int main(){try{
    const std::vector<int> map{1,2,3,2,3};const std::vector<unsigned char> mixed{0,0,0,1,1};
    const std::vector<std::string> components{"","","","2,3","3,1,2"};
    const std::vector<std::string> ratios{"","","","0.750000,0.250000","0.300000,0.350000,0.350000"};
    rejects([&]{HonorForgeToolRouting::validate(map);},"HONOR_TOOL_MAPPING_AMBIGUOUS");
    const Routing route(map,mixed,components,ratios);
    for(unsigned i=0;i<3;++i){require(route.physical(i)==i);require(route.logical(i)==i);require(route.logical_active(i,{0,1,2})==i);}
    rejects([&]{route.physical(3);},"HONOR_VIRTUAL_MATERIAL_NOT_EXPANDED");
    rejects([&]{route.physical(4);},"HONOR_VIRTUAL_MATERIAL_NOT_EXPANDED");
    rejects([&]{route.logical(3);},"HONOR_PHYSICAL_TOOL_UNMAPPED");
    rejects([&]{route.logical_active(1,{0,2});},"HONOR_LOGICAL_MATERIAL_INACTIVE");
    rejects([]{Routing({1,1,3});},"HONOR_TOOL_MAPPING_AMBIGUOUS");
    rejects([&]{Routing({1,1,3,1,3},mixed,components,ratios);},"HONOR_TOOL_MAPPING_AMBIGUOUS");
    rejects([&]{Routing(map,{0,0,0,1},components,ratios);},"HONOR_MIXED_RECIPE_INVALID");
    for(const std::string bad:{"2,4","2,6","2,2","0,3","2.0,3","2,3,"}){
        auto changed=components;changed[3]=bad;
        rejects([&]{Routing(map,mixed,changed,ratios);},"HONOR_MIXED_RECIPE_INVALID");
    }
    for(const std::string bad:{"0,1","-1,2","0.5","nan,0.5","0.5,0.5,"}){
        auto changed=ratios;changed[3]=bad;
        rejects([&]{Routing(map,mixed,components,changed);},"HONOR_MIXED_RECIPE_INVALID");
    }
    rejects([&]{Routing({1,2,3,1,3},mixed,components,ratios);},"HONOR_MIXED_RECIPE_INVALID");
    const Routing virtual_first({1,1,2},{1,0,0},{"2,3","",""},{"0.5,0.5","",""});
    require(virtual_first.logical(0)==1);require(virtual_first.logical(1)==2);
    rejects([&]{virtual_first.physical(0);},"HONOR_VIRTUAL_MATERIAL_NOT_EXPANDED");
    const Routing sparse({6,3,1,3,1},mixed,components,ratios);
    require(sparse.physical(0)==5 && sparse.logical(5)==0 && sparse.logical(2)==1);
    RoutingConfig config;
    config.options["filament_map"]=std::make_unique<ConfigOptionInts>();
    config.options["filament_is_mixed"]=std::make_unique<ConfigOptionBools>();
    config.options["filament_mixed_components"]=std::make_unique<ConfigOptionStrings>();
    config.options["filament_mixed_sublayer_ratios"]=std::make_unique<ConfigOptionStrings>();
    require(config.options["filament_map"]->deserialize("1,2,3,2,3"));
    require(config.options["filament_is_mixed"]->deserialize("0,0,0,1,1"));
    require(config.options["filament_mixed_components"]->deserialize(";;;2,3;3,1,2"));
    require(config.options["filament_mixed_sublayer_ratios"]->deserialize(";;;0.750000,0.250000;0.300000,0.350000,0.350000"));
    const auto decoded=HonorForgeToolRouting::from_config(config);require(decoded.logical(1)==1 && decoded.physical(2)==2);
    rejects([&]{decoded.physical(3);},"HONOR_VIRTUAL_MATERIAL_NOT_EXPANDED");
    const Routing old_sparse({5,6});require(old_sparse.logical(4)==0 && old_sparse.physical(1)==5);
    std::cout<<"PASS actual production routing: five logical/three direct/two mixed, sparse inverse, virtual rejection, malformed recipes, real ConfigOption decode\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
