#include "orca_mobile_slicing_sdk/material_selector_domain.hpp"
#include "libslic3r/TriangleSelector.hpp"
#include <iostream>
#include <vector>
using namespace orca::mobile::slicing::detail;
int main()
{
    int checks=0;auto check=[&](bool ok){if(!ok)throw std::runtime_error("source material domain mismatch");++checks;};
    const auto rejects=[&](const Slic3r::ConfigOption* option,const char* key,const char* scope,bool replacement){
        try{validate_source_material_selector(option,key,5,scope,replacement);return false;}
        catch(const std::runtime_error&){return true;}
    };
    const Slic3r::ConfigOptionInt invalid(6),negative(-1),zero(0),sourceMixed(5);
    const Slic3r::ConfigOptionBool wrongType(true);
    for(const auto* scope:{"global","object","part","height-range"})
        for(const auto* key:material_selector_keys){
            check(rejects(&invalid,key,scope,false));
            check(rejects(&negative,key,scope,false));
            check(rejects(&wrongType,key,scope,false));
            validate_source_material_selector(&zero,key,5,scope);check(true);
            validate_source_material_selector(&sourceMixed,key,5,scope);check(true);
            validate_source_material_selector(nullptr,key,5,scope);check(true);
            // Explicit routes may only replace GLOBAL support selectors. All
            // model and local references remain in the original five slots.
            check(rejects(&invalid,key,scope,true)!=
                (std::string_view(scope)=="global" && support_selector(key)));
        }
    validate_source_paint_states(std::vector<int>{0,1,3,4,5},5);check(true);
    for(const auto states:{std::vector<int>{6},std::vector<int>{0,1,6},std::vector<int>{-1}}){
        bool denied=false;try{validate_source_paint_states(states,5);}catch(const std::runtime_error&){denied=true;}check(denied);
    }
    for(const int state:{0,1,5,6}){
        Slic3r::TriangleSelector::TriangleSplittingData paint;
        paint.used_states[state]=true;
        bool denied=false;try{validate_source_paint_data(paint,5);}catch(const std::runtime_error&){denied=true;}
        check(denied==(state==6));
    }
#ifdef ORCA_SOURCE_DOMAIN_NATIVE_PAINT
    // Requires full Core linkage. Actual Native leaf decoding: "3C" denotes material 6,
    // whereas "2C" denotes material 5 (a valid mixed source material here).
    for(const int state:{5,6}){
        Slic3r::TriangleSelector::TriangleSplittingData paint;
        paint.bitstream={false,false,true,true,bool((state-3)&1),bool((state-3)&2),false,false};
        check(paint.update_used_states(0));
        const auto states=Slic3r::TriangleSelector::extract_used_facet_states(paint);
        check(states.size()==1 && int(states.front())==state);
        bool denied=false;try{validate_source_paint_states(states,5);}catch(const std::runtime_error&){denied=true;}
        check(denied==(state==6));
        denied=false;try{validate_source_paint_data(paint,5);}catch(const std::runtime_error&){denied=true;}
        check(denied==(state==6));
    }
#endif
    std::cout<<checks<<" real ConfigOption source domain checks passed; no model import/slice executed\n";
}
