#include "orca_mobile_slicing_sdk/source_material_plan_contract.hpp"
#include "orca_mobile_slicing_sdk/textured_source_contract.hpp"
#include <iostream>
#include <fstream>
using namespace orca::mobile::slicing::detail;
int main(int argc,char** argv)
{
    int checked=0;auto check=[&](bool ok){if(!ok)throw std::runtime_error("source plan contract mismatch");++checked;};
    const std::vector<std::string> colors{"#282629","#F6F7F9","#EA9A92","#F3DCD8","#A28F94"};
    const std::vector<unsigned char> mixed{0,0,0,1,1};
    const std::vector<std::string> components{"","","","2,3","3,1,2"};
    const std::vector<std::string> ratios{"","","","0.750000,0.250000","0.300000,0.350000,0.350000"};
    auto plan=source_logical_materials(colors,mixed,components,ratios);
    check(plan.size()==5);check(plan[3]["components"]==SourcePlanJson::array({1,2}));
    check(plan[4]["sourceRatioText"]==ratios[4]);
    check(source_physical_closure(plan,{3,4})==std::set<unsigned int>({0,1,2}));
    check(source_physical_closure(plan,{1})==std::set<unsigned int>({1}));
    for(const auto& invalid:std::vector<std::string>{"nan,0.25","inf,0.25","-0.1,1.1","0,1","0.7,0.2","0.75,0.25,0.1","0.75x,0.25"}){
        auto values=ratios;values[3]=invalid;bool rejected=false;
        try{source_logical_materials(colors,mixed,components,values);}catch(const std::runtime_error&){rejected=true;}
        check(rejected);
    }
    for(const auto& invalid:std::vector<std::string>{"4,3","0,3","6,3","2,2","-1,3","2x,3","2"}){
        auto values=components;values[3]=invalid;bool rejected=false;
        try{source_logical_materials(colors,mixed,values,ratios);}catch(const std::runtime_error&){rejected=true;}
        check(rejected);
    }
    bool rejected=false;try{source_physical_closure(plan,{5});}catch(const std::runtime_error&){rejected=true;}check(rejected);
    SourcePlanJson bindings=SourcePlanJson::array();
    for(size_t id=0;id<3;++id)bindings.push_back({{"materialId",id},{"slot",id},{"tool",id},{"color",colors[id]},{"purpose","model"}});
    check(source_execution_materials(plan,bindings,1)==plan);
    auto legacySupport=bindings;legacySupport[2]["purpose"]="support";
    check(source_execution_materials(plan,legacySupport,1)==plan);
    bool v2LegacyDenied=false;try{source_execution_materials(plan,legacySupport,2);}catch(const std::runtime_error&){v2LegacyDenied=true;}check(v2LegacyDenied);
    check(source_plan_version(SourcePlanJson::object())==0);check(!source_plan_execution(SourcePlanJson::object()));
    for(const auto& version:std::vector<SourcePlanJson>{1,2,uint64_t(1),uint64_t(2)}){
        const SourcePlanJson request{{"sourceMaterialPlanVersion",version}};
        check(source_plan_version(request)==version.get<int>());check(source_plan_execution(request));
    }
    for(const auto& version:std::vector<SourcePlanJson>{0,-1,3,1.0,2.0,1.5,2.5,true,false,"1","2",nullptr,
            SourcePlanJson::array(),SourcePlanJson::object(),uint64_t(-1),int64_t(9223372036854775807LL),
            std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}){
        bool denied=false;try{source_plan_version({{"sourceMaterialPlanVersion",version}});}
        catch(const std::runtime_error& e){denied=std::string(e.what())=="SOURCE_MATERIAL_PLAN_VERSION_REQUIRED";}check(denied);
    }
    auto expanded=bindings;
    for(size_t i=0;i<3;++i)expanded.push_back({{"materialId",5+i},{"slot",3+i},{"tool",3+i},{"color","#FFFFFF"},{"purpose",i==2?"support":"model"}});
    const auto execution=source_execution_materials(plan,expanded,2);
    check(execution.size()==8);check(SourcePlanJson(execution.begin(),execution.begin()+5)==plan);
    check(source_physical_closure(execution,{3,4,7})==std::set<unsigned int>({0,1,2,7}));
    validate_source_support_routes({{"bodyMaterialId",0},{"interfaceMaterialId",7}},execution);check(true);
    // Exercise the exact production selector conversion used by assembly.
    for(const auto& body:SourcePlanJson::array({nullptr,0}))
      for(const auto& interface:SourcePlanJson::array({nullptr,7})){
        const SourcePlanJson routes{{"bodyMaterialId",body},{"interfaceMaterialId",interface}};
        validate_source_support_routes(routes,execution);
        check(source_support_native_selector(body)==(body.is_null()?0:1));
        check(source_support_native_selector(interface)==(interface.is_null()?0:8));
        check(SourcePlanJson::parse(routes.dump())==routes);
    }
    for(const auto* key:{"bodyMaterialId","interfaceMaterialId"})
      for(const auto& value:SourcePlanJson::array({-1,1.0,true,"0",SourcePlanJson::array(),SourcePlanJson::object(),3,4,8,33})){
        SourcePlanJson routes{{"bodyMaterialId",nullptr},{"interfaceMaterialId",nullptr}};routes[key]=value;
        bool denied=false;try{validate_source_support_routes(routes,execution);}catch(const std::exception&){denied=true;}check(denied);
    }
    for(const auto& routes:SourcePlanJson::array({nullptr,SourcePlanJson::array(),SourcePlanJson::object(),
        {{"bodyMaterialId",nullptr}},{{"interfaceMaterialId",nullptr}},
        {{"bodyMaterialId",nullptr},{"interfaceMaterialId",nullptr},{"extra",nullptr}}})){
        bool denied=false;try{validate_source_support_routes(routes,execution);}catch(const std::exception&){denied=true;}check(denied);
    }
    auto reverse=expanded;std::reverse(reverse.begin(),reverse.end());check(source_execution_materials(plan,reverse,2)==execution);
    for(int variant=0;variant<8;++variant){
        auto invalid=expanded;int version=2;
        if(variant==0)version=1;
        if(variant==1)invalid[3]["materialId"]=8;
        if(variant==2)invalid[3]["tool"]=6;
        if(variant==3)invalid[3]["slot"]=0;
        if(variant==4)invalid[3]["tool"]=0;
        if(variant==5)invalid.erase(invalid.begin());
        if(variant==6)invalid[3]["purpose"]="unknown";
        if(variant==7)invalid[0]["materialId"]=3;
        bool denied=false;try{source_execution_materials(plan,invalid,version);}catch(const std::exception&){denied=true;}check(denied);
    }
    for(const auto& routes:SourcePlanJson::array({{{"bodyMaterialId",3},{"interfaceMaterialId",7}},
        {{"bodyMaterialId",7},{"interfaceMaterialId",8}},{{"bodyMaterialId",7}},{{"bodyMaterialId",-1},{"interfaceMaterialId",7}}})){
        bool denied=false;try{validate_source_support_routes(routes,execution);}catch(const std::exception&){denied=true;}check(denied);
    }
    check(source_recipe_key("filament_mixed_gradient_range"));check(!source_recipe_key("filament_density"));
    const SourcePlanJson cap{{"processOverrideKeys",{"layer_height","enable_support"}},{"machineOverrideKeys",{"nozzle_diameter"}}};
    validate_source_plan_overrides({{"processOverrides",{{"layer_height",.2}}},{"machineOverrides",{{"nozzle_diameter",{.4}}}}},cap);check(true);
    for(const auto& request:SourcePlanJson::array({{{"processOverrides",{{"filament_colour",{"#FFFFFF"}}}}},
        {{"processOverrides",{{"filament_mixed_components",{"2,3"}}}}},{{"machineOverrides",{{"printer_settings_id","other"}}}},
        {{"processOverrides",SourcePlanJson::array()}}})){
        bool denied=false;try{validate_source_plan_overrides(request,cap);}catch(const std::runtime_error&){denied=true;}check(denied);
    }
    for(const auto& value:SourcePlanJson::array({1.5,1.0,-1,true,"1",nullptr,SourcePlanJson::array(),33})){
        bool denied=false;try{source_plan_index(value,"invalid");}catch(const std::runtime_error&){denied=true;}check(denied);
    }
    check(source_plan_index(0,"invalid")==0);check(source_plan_index(31,"invalid")==31);
    std::vector<unsigned char> png{137,80,78,71,13,10,26,10,0,0,0,13,'I','H','D','R',0,0,16,0,0,0,16,0};
    check(texture_image_dimensions(png,"image/png")==std::make_pair(uint32_t(4096),uint32_t(4096)));
    std::vector<unsigned char> jpeg{255,216,255,192,0,8,8,16,0,16,0,3};
    check(texture_image_dimensions(jpeg,"image/jpeg")==std::make_pair(uint32_t(4096),uint32_t(4096)));
    for(int variant=0;variant<6;++variant){
        auto image=png;std::string mime="image/png";
        if(variant==0)image[0]=0;
        if(variant==1)image[16]=1;
        if(variant==2)image.resize(23);
        if(variant==3){image=jpeg;image[8]=0;image[7]=0;}
        if(variant==4){image=jpeg;image[5]=255;}
        if(variant==5)mime="image/webp";
        bool denied=false;try{texture_image_dimensions(image,mime);}catch(const std::runtime_error&){denied=true;}check(denied);
    }
    SourcePlanJson glb{{"materials",SourcePlanJson::array({{{"pbrMetallicRoughness",{{"baseColorTexture",{{"index",0}}}}}}})},
        {"textures",SourcePlanJson::array({{{"source",0}}})},{"bufferViews",SourcePlanJson::array({{{"byteLength",36}},{{"byteLength",24}}})},
        {"accessors",SourcePlanJson::array({{{"count",3},{"type","VEC3"},{"componentType",5126},{"bufferView",0}},
            {{"count",3},{"type","VEC2"},{"componentType",5126},{"bufferView",1}}})},
        {"meshes",SourcePlanJson::array({{{"primitives",SourcePlanJson::array({{{"attributes",{{"POSITION",0},{"TEXCOORD_0",1}}},{"material",0}}})}}})},
        {"nodes",SourcePlanJson::array({{{"mesh",0}}})}};
    validate_glb_expansion(glb,{{4096,4096}},{100});check(true);
    auto graphError=[&](SourcePlanJson nodes){
        auto candidate=glb;candidate["nodes"]=std::move(nodes);
        try{validate_glb_expansion(candidate,{{4096,4096}},{100});return std::string();}
        catch(const std::exception& error){return std::string(error.what());}
    };
    auto chain=[&](const std::vector<size_t>& order){
        SourcePlanJson nodes=SourcePlanJson::array();
        for(size_t i=0;i<order.size();++i)nodes.push_back(SourcePlanJson::object());
        for(size_t i=1;i<order.size();++i)nodes[order[i-1]]["children"]=SourcePlanJson::array({order[i]});
        nodes[order.back()]["mesh"]=0;
        return nodes;
    };
    // The same 256-edge limit must hold regardless of serialized node order.
    for(const size_t count:{size_t(257),size_t(258)}){
        std::vector<size_t> rootFirst(count),reverse(count),permuted(count);
        for(size_t i=0;i<count;++i){rootFirst[i]=i;reverse[i]=count-1-i;permuted[i]=(i*37)%count;}
        for(const auto& order:{rootFirst,reverse,permuted})
            check(graphError(chain(order))==(count==257?"":"TEXTURED_SOURCE_NODE_GRAPH_INVALID"));
    }
    check(graphError(SourcePlanJson::array({{{"mesh",0}},{{"mesh",0}}})).empty());
    // A shallow root cannot mask a separate component over the depth bound.
    std::vector<size_t> detachedOrder(258);for(size_t i=0;i<258;++i)detachedOrder[i]=257-i;
    auto disconnected=chain(detachedOrder);disconnected.push_back({{"mesh",0}});
    check(graphError(disconnected)=="TEXTURED_SOURCE_NODE_GRAPH_INVALID");
    check(graphError(SourcePlanJson::array({{{"children",SourcePlanJson::array({1})}},{{"children",SourcePlanJson::array({0})}},{{"mesh",0}}}))=="TEXTURED_SOURCE_NODE_GRAPH_INVALID");
    check(graphError(SourcePlanJson::array({{{"children",SourcePlanJson::array({2})}},{{"children",SourcePlanJson::array({2})}},{{"mesh",0}}}))=="TEXTURED_SOURCE_NODE_GRAPH_INVALID");
    auto fourShared=glb;for(int i=0;i<3;++i)fourShared["materials"].push_back(glb["materials"][0]);
    validate_glb_expansion(fourShared,{{4096,4096}},{100});check(true);
    auto fiveDistinct=glb;
    for(int i=1;i<5;++i){auto material=glb["materials"][0];material["pbrMetallicRoughness"]["baseColorTexture"]["index"]=i;
        fiveDistinct["materials"].push_back(material);fiveDistinct["textures"].push_back({{"source",i}});}
    bool distinctDenied=false;try{validate_glb_expansion(fiveDistinct,std::vector<std::pair<uint32_t,uint32_t>>(5,{4096,4096}),std::vector<uint64_t>(5,100));}
    catch(const std::runtime_error&){distinctDenied=true;}check(distinctDenied);
    for(int variant=0;variant<9;++variant){
        auto invalid=glb;
        if(variant==0)invalid["meshes"][0]["primitives"][0]["attributes"].erase("TEXCOORD_0");
        if(variant==1){auto primitive=invalid["meshes"][0]["primitives"][0];primitive["attributes"].erase("TEXCOORD_0");invalid["meshes"][0]["primitives"].push_back(primitive);}
        if(variant==2)invalid["accessors"][1]["count"]=2;
        if(variant==3)invalid["materials"][0]["pbrMetallicRoughness"]["baseColorTexture"]["texCoord"]=1;
        if(variant==4)for(int i=0;i<4;++i)invalid["materials"].push_back(glb["materials"][0]);
        if(variant==5){invalid["accessors"][0]["count"]=999999;invalid["accessors"][1]["count"]=999999;invalid["bufferViews"][0]["byteLength"]=12000000;invalid["bufferViews"][1]["byteLength"]=8000000;invalid["nodes"].push_back({{"mesh",0}});invalid["nodes"].push_back({{"mesh",0}});}
        if(variant==6)invalid["nodes"][0]["children"]={0};
        if(variant==7)invalid["accessors"][1]["bufferView"]=0.5;
        if(variant==8)invalid["bufferViews"][1]["byteLength"]=20;
        bool denied=false;try{validate_glb_expansion(invalid,{{4096,4096}},{100});}catch(const std::exception&){denied=true;}check(denied);
    }
    int cancellations=0;bool canceled=false;
    try{validate_glb_expansion(glb,{{4096,4096}},{100},[&]{++cancellations;throw std::runtime_error("cancel");});}catch(const std::runtime_error&){canceled=true;}
    check(canceled && cancellations==1);
    // Actual source JSON admission can be exercised without allocating pixels.
    if(argc==2){std::ifstream source(argv[1]);SourcePlanJson original;source>>original;validate_glb_expansion(original,{{4096,4096}},{17000000});check(true);}
    if(argc==3 && std::string(argv[1])=="--expect-graph-reject"){
        std::ifstream source(argv[2]);SourcePlanJson rejectedGraph;source>>rejectedGraph;
        bool graphDenied=false;
        try{validate_glb_expansion(rejectedGraph,{{4096,4096}},{100});}
        catch(const std::runtime_error& error){graphDenied=std::string(error.what())=="TEXTURED_SOURCE_NODE_GRAPH_INVALID";}
        check(graphDenied);
    }
    const SourcePlanJson geometry{{"transforms",SourcePlanJson::array({{{"objectIndex",0},{"translation",{100.0,0.0,1e-7}},{"scale",{0.4,1.0,1.0}}}})},{"projectCommands",SourcePlanJson::array()}};
    check(SourcePlanJson::parse(geometry.dump())==geometry);
    if(argc==3 && std::string(argv[1])=="--canonical")std::ofstream(argv[2],std::ios::binary)<<geometry.dump();
    std::cout<<checked<<" source material plan boundary checks passed; no Core runtime exercised\n";
}
