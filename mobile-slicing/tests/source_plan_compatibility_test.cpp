#include "orca_mobile_slicing_sdk/source_execution_config.hpp"
#include "libslic3r/HonorForgeToolRouting.hpp"
#include <iostream>
using namespace orca::mobile::slicing::detail;
int main()
{
    int checks=0;const auto check=[&](bool ok){if(!ok)throw std::runtime_error("v1 compatibility mismatch");++checks;};
    const auto logical=source_logical_materials({"#282629","#FFFFFF","#EA9A92","#F3DCD8","#A28F94"},
        {0,0,0,1,1},{"","","","2,3","3,1,2"},{"","","","0.75,0.25","0.30,0.35,0.35"});
    SourcePlanJson bindings=SourcePlanJson::array();
    for(int id:{2,0,1})bindings.push_back({{"materialId",id},{"slot",id},{"tool",id==2?5:1-id},
        {"purpose",id==2?"support":"model"},{"color",logical[id]["sourceColor"]}});
    check(source_execution_materials(logical,bindings,1)==logical);
    Slic3r::ConfigOptionInt body(1),interface(1);
    source_legacy_support_selectors(body,interface,bindings,1);
    check(body.value==3);check(interface.value==3); // source ID2, not row0 or T5
    auto reverse=bindings;std::reverse(reverse.begin(),reverse.end());
    body.value=interface.value=0;source_legacy_support_selectors(body,interface,reverse,1);
    check(body.value==3);check(interface.value==3);
    auto allModel=bindings;allModel[0]["purpose"]="model";
    source_legacy_support_selectors(body,interface,allModel,1);check(body.value==3 && interface.value==3);
    body.value=0;interface.value=1;source_legacy_support_selectors(body,interface,allModel,1);
    check(body.value==0 && interface.value==1); // no support purpose preserves originals
    source_legacy_support_selectors(body,interface,bindings,2);check(body.value==0 && interface.value==1);
    // The historical last explicit support row selects both selectors.
    auto two=bindings;two[2]["purpose"]="support";source_legacy_support_selectors(body,interface,two,1);
    check(body.value==2 && interface.value==2);
    const Slic3r::HonorForgeToolRouting::Routing routing({2,1,6,1,6},{0,0,0,1,1},
        {"","","","2,3","3,1,2"},{"","","","0.75,0.25","0.30,0.35,0.35"});
    check(routing.physical(2)==5);check(routing.logical(5)==2);
    for(int version:{1,2}){
        bool denied=false;auto invalid=bindings;invalid[0]["materialId"]=3;
        try{source_execution_materials(logical,invalid,version);}catch(const std::runtime_error&){denied=true;}check(denied);
    }
    bool denied=false;try{source_execution_materials(logical,bindings,2);}catch(const std::runtime_error&){denied=true;}check(denied);
    std::cout<<checks<<" production legacy selector/real Native ConfigOption/Core routing checks passed; no model import or slice\n";
}
