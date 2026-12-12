#include "orca_mobile_slicing_sdk/source_execution_config.hpp"
#include "orca_mobile_slicing_sdk/typed_config_restore.hpp"
#include "libslic3r/HonorForgeToolRouting.hpp"
#include <iostream>
using namespace Slic3r;
using namespace orca::mobile::slicing::detail;
int main()
{
    int checks=0;auto check=[&](bool ok){if(!ok)throw std::runtime_error("execution config mismatch");++checks;};
    auto original=DynamicPrintConfig::full_print_config();
    std::vector<std::string> colors{"#282629","#FFFFFF","#EA9A92","#F3DCD8","#A28F94"};
    std::vector<unsigned char> mixed{0,0,0,1,1};
    std::vector<std::string> components{"","","","2,3","3,1,2"},ratios{"","","","0.75,0.25","0.3,0.35,0.35"};
    original.set_key_value("filament_colour",new ConfigOptionStrings(colors));
    original.set_key_value("filament_is_mixed",new ConfigOptionBools(mixed));
    original.set_key_value("filament_mixed_components",new ConfigOptionStrings(components));
    original.set_key_value("filament_mixed_sublayer_ratios",new ConfigOptionStrings(ratios));
    const auto logical=source_logical_materials(colors,mixed,components,ratios);
    SourcePlanJson bindings=SourcePlanJson::array();std::map<size_t,size_t> rows;
    for(size_t row=0;row<6;++row){const size_t id=row<3?row:row+2;rows[id]=row;
        bindings.push_back({{"materialId",id},{"slot",row},{"tool",row},{"purpose",row==5?"support":"model"},{"color","#FFFFFF"}});}
    const auto execution=source_execution_materials(logical,bindings,2);
    auto physical=DynamicPrintConfig::full_print_config();
    physical.set_key_value("nozzle_diameter",new ConfigOptionFloats(std::vector<double>(6,.4)));
    physical.set_key_value("filament_map",new ConfigOptionInts({1,2,3,4,5,6}));
    physical.set_key_value("filament_settings_id",new ConfigOptionStrings({"a","b","c","d","e","support"}));
    physical.set_key_value("filament_density",new ConfigOptionFloats({1.1,1.2,1.3,1.4,1.5,1.6}));
    physical.set_key_value("nozzle_temperature",new ConfigOptionInts({201,202,203,204,205,206}));
    physical.set_key_value("support_filament",new ConfigOptionInt(6));
    const std::vector<std::string> keys{"filament_density","nozzle_temperature"};
    const SourcePlanJson routes{{"bodyMaterialId",7},{"interfaceMaterialId",0}};
    auto output=source_execution_config(original,physical,logical,execution,rows,keys,routes,2,bindings);
    check(output.option<ConfigOptionFloats>("filament_density")->values==std::vector<double>({1.1,1.2,1.3,1.2,1.3,1.4,1.5,1.6}));
    check(output.option<ConfigOptionInts>("nozzle_temperature")->values==std::vector<int>({201,202,203,202,203,204,205,206}));
    check(output.option<ConfigOptionInts>("filament_map")->values==std::vector<int>({1,2,3,2,3,4,5,6}));
    check(output.option<ConfigOptionInt>("support_filament")->value==8);
    check(output.option<ConfigOptionInt>("support_interface_filament")->value==1);
    // The full six-physical/eight-execution assembly keeps each current choice,
    // even when support is disabled and an old global selector was six.
    for(bool enabled:{false,true}){
      physical.set_key_value("enable_support",new ConfigOptionBool(enabled));
      for(const auto& body:SourcePlanJson::array({nullptr,0}))
        for(const auto& interface:SourcePlanJson::array({nullptr,7})){
          const SourcePlanJson r{{"bodyMaterialId",body},{"interfaceMaterialId",interface}};
          auto configured=source_execution_config(original,physical,logical,execution,rows,keys,r,2,bindings);
          check(configured.option<ConfigOptionInt>("support_filament")->value==(body.is_null()?0:1));
          check(configured.option<ConfigOptionInt>("support_interface_filament")->value==(interface.is_null()?0:8));
          check(configured.option<ConfigOptionBool>("enable_support")->value==enabled);
        }
    }
    const auto routing=HonorForgeToolRouting::from_config(output);
    check(routing.physical(7)==5);check(routing.logical(5)==7);
    check(source_physical_closure(execution,{3,4,7})==std::set<unsigned int>({0,1,2,7}));
    check(output.option<ConfigOptionFloats>("flush_volumes_matrix")->size()==8*8*6);
    check(output.option<ConfigOptionFloats>("flush_volumes_vector")->size()==16);
    check(output.option<ConfigOptionFloats>("flush_multiplier")->size()==6);
    for(const auto& key:original.keys())if(source_recipe_key(key)){
        if(const auto* a=dynamic_cast<const ConfigOptionVectorBase*>(original.option(key))){
            const auto* b=dynamic_cast<const ConfigOptionVectorBase*>(output.option(key));check(b->size()==8);
            for(size_t id=0;id<a->size();++id){auto row=std::unique_ptr<ConfigOption>(a->clone());auto* one=dynamic_cast<ConfigOptionVectorBase*>(row.get());
                one->resize(1);one->set_at(b,0,id);auto expected=std::unique_ptr<ConfigOption>(a->clone());auto* e=dynamic_cast<ConfigOptionVectorBase*>(expected.get());e->resize(1);e->set_at(a,0,id);check(*one==*e);}
        }else check(*original.option(key)==*output.option(key));
    }
    check(!output.option<ConfigOptionBools>("filament_is_mixed")->values[7]);
    check(output.option<ConfigOptionStrings>("filament_mixed_components")->values[7].empty());
    auto restored=DynamicPrintConfig::full_print_config();
    for(const auto& key:output.keys()){restore_typed_option(*restored.option(key,true),output.option(key)->serialize());check(*restored.option(key)==*output.option(key));}
    for(int variant=0;variant<4;++variant){bool denied=false;try{
        auto r=routes;if(variant==0)r=nullptr;if(variant==1)r["bodyMaterialId"]=3;if(variant==2)r["bodyMaterialId"]=8;
        source_execution_config(original,physical,logical,execution,rows,keys,r,variant==3?1:2,bindings);
    }catch(const std::exception&){denied=true;}check(denied);}
    auto direct=SourcePlanJson(bindings.begin(),bindings.begin()+3);
    const auto plain=source_execution_materials(logical,direct,1);check(plain==logical);
    physical.set_key_value("filament_density",new ConfigOptionFloats({1.1,1.2,1.3}));
    physical.set_key_value("nozzle_temperature",new ConfigOptionInts({201,202,203}));
    physical.set_key_value("support_filament",new ConfigOptionInt(0));
    physical.set_key_value("support_interface_filament",new ConfigOptionInt(0));
    auto noSupport=source_execution_config(original,physical,logical,plain,{{0,0},{1,1},{2,2}},keys,nullptr,1,direct);
    check(noSupport.option<ConfigOptionFloats>("filament_density")->size()==5);
    check(noSupport.option<ConfigOptionInt>("support_filament")->value==0);
    direct[2]["purpose"]="support";
    const auto legacySupport=source_execution_materials(logical,direct,1);
    auto supportOutput=source_execution_config(original,physical,logical,legacySupport,{{0,0},{1,1},{2,2}},keys,nullptr,1,direct);
    check(supportOutput.option<ConfigOptionInt>("support_filament")->value==3);
    check(supportOutput.option<ConfigOptionInt>("support_interface_filament")->value==3);
    bool v1RoutesDenied=false;
    try{source_execution_config(original,physical,logical,plain,{{0,0},{1,1},{2,2}},keys,
        {{"bodyMaterialId",nullptr},{"interfaceMaterialId",nullptr}},1,direct);}
    catch(const std::runtime_error& e){v1RoutesDenied=std::string(e.what())=="SOURCE_PLAN_SUPPORT_VERSION_REQUIRED";}
    check(v1RoutesDenied);
    std::cout<<checks<<" actual Native option/recipe/flush/routing/typed replay checks passed; no slice executed\n";
}
