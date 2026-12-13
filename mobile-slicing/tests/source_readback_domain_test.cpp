#include "orca_mobile_slicing_sdk/source_readback_domain.hpp"
#include <functional>
#include <iostream>
#include <limits>

using namespace orca::mobile::slicing::detail;
using Slic3r::HonorForgeToolRouting::Routing;
int main()
{
    try {
        int checks=0;
        auto check=[&](bool ok){if(!ok)throw std::runtime_error("readback domain assertion failed");++checks;};
        auto rejects=[&](const std::function<void()>& action){
            try{action();}catch(const std::exception&){++checks;return;}
            throw std::runtime_error("readback domain accepted invalid output");
        };
        const std::vector<unsigned char> mixed{0,0,0,1,1};
        const std::vector<std::string> parts{"","","","2,3","3,1,2"};
        const std::vector<std::string> ratios{"","","","0.75,0.25","0.30,0.35,0.35"};
        const auto logical=source_logical_materials({"#111111","#222222","#333333","#444444","#555555"},mixed,parts,ratios);
        auto bindings=[](const std::vector<unsigned>& ids,const std::vector<unsigned>& tools){
            SourcePlanJson out=SourcePlanJson::array();
            for(size_t i=0;i<ids.size();++i)out.push_back({{"materialId",ids[i]},{"tool",tools[i]},{"slot",i},
                {"color","#FFFFFF"},{"purpose",ids[i]==7?"support":"model"}});
            return out;
        };
        const auto physical=bindings({0,1,2,5,6,7},{0,1,2,3,4,5});
        const auto execution=source_execution_materials(logical,physical,2);
        auto all_mixed=mixed;all_mixed.insert(all_mixed.end(),{0,0,0});
        auto all_parts=parts;all_parts.insert(all_parts.end(),{"","",""});
        auto all_ratios=ratios;all_ratios.insert(all_ratios.end(),{"","",""});
        const Routing route({1,2,3,2,3,4,5,6},all_mixed,all_parts,all_ratios);
        const SourceReadbackDomain v2(true,execution,physical,{4,7},&route);
        // Synthetic Native result IDs exercise the production SDK consumer,
        // not GCodeProcessor itself or target manufacturing.
        const std::map<size_t,double> stats{{0,1.25},{1,2.5},{2,3.75},{7,4.5}};
        for(const auto& row:stats)check(v2.usage_id(row.first,row.second)==row.first);
        for(const unsigned move_id:{0,1,2,7})check(v2.material_id(move_id)==move_id);
        check(route.logical(5)==7 && route.physical(7)==5);
        for(const unsigned bad:{3,4,5,6,8,32})rejects([&]{v2.material_id(bad);});
        for(const double bad:{-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
            rejects([&]{v2.usage_id(7,bad);});
        check(v2.usage_id(7,0)==7);
        auto swapped=bindings({0,1,2},{1,0,2});
        const Routing swapped_route({2,1,3,1,3},mixed,parts,ratios);
        const SourceReadbackDomain v1(true,logical,swapped,{0,1,2},&swapped_route);
        // The old second inverse silently swapped these IDs (no out-of-range).
        for(unsigned id=0;id<3;++id){check(v1.usage_id(id,1)==id);check(v1.material_id(id)==id);}
        const Routing sparse_route({5,6,1,6,1},mixed,parts,ratios);
        const SourceReadbackDomain sparse(true,logical,bindings({0,1,2},{4,5,0}),{4},&sparse_route);
        for(unsigned id=0;id<3;++id)check(sparse.material_id(id)==id);
        check(sparse_route.logical(4)==0 && sparse_route.logical(5)==1);
        const Routing reordered_route({6,3,1,3,1,2,4,5},all_mixed,all_parts,all_ratios);
        auto reordered=bindings({7,6,5,2,1,0},{4,3,1,0,2,5});
        const SourceReadbackDomain reorder(true,execution,reordered,{4,7},&reordered_route);
        for(const auto& row:stats)check(reorder.usage_id(row.first,row.second)==row.first);
        for(const unsigned move_id:{0,1,2,7})check(reorder.material_id(move_id)==move_id);
        rejects([&]{SourceReadbackDomain(true,execution,reordered,{4,7},&route);});
        for(const auto key:{"materialId","tool","slot"}){
            auto bad=physical;bad[1][key]=bad[0][key];
            rejects([&]{SourceReadbackDomain(true,execution,bad,{4,7},&route);});
        }
        auto missing=physical;missing.erase(missing.begin());
        rejects([&]{SourceReadbackDomain(true,execution,missing,{4,7},&route);});
        for(const auto value:SourcePlanJson::array({-1,true,6,32})){
            auto bad=physical;bad[0]["tool"]=value;
            rejects([&]{SourceReadbackDomain(true,execution,bad,{4,7},&route);});
        }
        auto virtual_binding=physical;virtual_binding[0]["materialId"]=4;
        rejects([&]{SourceReadbackDomain(true,execution,virtual_binding,{4,7},&route);});
        rejects([&]{SourceReadbackDomain(true,execution,physical,{8},&route);});
        auto bad_closure=execution;bad_closure[4]["components"]=SourcePlanJson::array({3});
        rejects([&]{SourceReadbackDomain(true,bad_closure,physical,{4},&route);});
        const SourceReadbackDomain non_honor_source(true,logical,swapped,{4});
        check(non_honor_source.material_id(0)==0 && non_honor_source.usage_id(1,1)==1);
        const SourceReadbackDomain ordinary(false,nullptr,nullptr,{},nullptr);
        check(ordinary.material_id(17)==17 && ordinary.usage_id(17,-1)==17);
        std::cout<<checks<<" production readback-domain checks passed; synthetic stats/moves, actual Core Routing; no processor/SDK/slice executed\n";
        return 0;
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
