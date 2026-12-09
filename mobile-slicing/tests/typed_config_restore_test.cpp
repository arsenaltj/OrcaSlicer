#include "orca_mobile_slicing_sdk/typed_config_restore.hpp"
#include <iostream>
#include <memory>
#include <map>
using namespace Slic3r;
using orca::mobile::slicing::detail::restore_typed_option;
int main()
{
    try {
        t_config_enum_values volume{{"Standard",0},{"High Flow",1}};
        std::map<std::string,std::unique_ptr<ConfigOption>> options;
        options["bbl_use_printhost"]=std::make_unique<ConfigOptionBool>(false);
        auto enums=std::make_unique<ConfigOptionEnumsGeneric>();enums->keys_map=&volume;
        options["default_nozzle_volume_type"]=std::move(enums);
        options["deretract_speed_extruder_change"]=std::make_unique<ConfigOptionFloatsNullable>();
        options["enable_filament_dynamic_map"]=std::make_unique<ConfigOptionBool>(false);
        options["extruder_variant_list"]=std::make_unique<ConfigOptionStrings>();
        options["filament_colour_type"]=std::make_unique<ConfigOptionStrings>();
        options["filament_deretraction_speed"]=std::make_unique<ConfigOptionFloatsNullable>();
        options["filament_long_retractions_when_cut"]=std::make_unique<ConfigOptionBoolsNullable>();
        const std::map<std::string,std::string> serialized{{"bbl_use_printhost","0"},
            {"default_nozzle_volume_type","Standard,Standard,Standard,Standard"},{"deretract_speed_extruder_change","0"},
            {"enable_filament_dynamic_map","0"},{"extruder_variant_list","\"Direct Drive Standard\";\"Normal cartridge\""},
            {"filament_colour_type","1;1;1;1;1"},{"filament_deretraction_speed","nil,nil,nil,nil,nil"},{"filament_long_retractions_when_cut","nil,nil,nil,nil,nil"}};
        for(const auto& row:serialized)restore_typed_option(*options.at(row.first),row.second);
        for(const auto& row:serialized)if(options.at(row.first)->serialize()!=row.second)throw std::runtime_error("source-only typed row mismatch");
        int rejected=0;
        for(auto invalid:{std::string("invalid"),std::string("false")})try{restore_typed_option(*options.at("bbl_use_printhost"),invalid);}catch(const std::exception&){++rejected;}
        try{restore_typed_option(*options.at("default_nozzle_volume_type"),"Unsupported volume");}catch(const std::exception&){++rejected;}
        // Equal numeric value with a noncanonical spelling is not signed bytes.
        try{restore_typed_option(*options.at("deretract_speed_extruder_change"),"0.000");}catch(const std::exception&){++rejected;}
        if(rejected!=4)throw std::runtime_error("typed invalid data admitted");
        std::cout<<"actual-core-option-rows="<<serialized.size()<<" rejected="<<rejected<<"\n";return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}
}
