#include "orca_mobile_slicing_sdk/project_support.hpp"
#include <catch2/catch_test_macros.hpp>
#include <limits>

using namespace orca::mobile::slicing;
namespace {
LoadedProject fixture()
{
    LoadedProject p;
    p.config=Slic3r::DynamicPrintConfig::full_print_config();
    auto* object=p.model.add_object();
    object->add_volume(Slic3r::make_cube(10.,10.,10.),Slic3r::ModelVolumeType::MODEL_PART,false);
    // Config editing is independent of the number of placed instances.
    return p;
}
Json edit(const char* scope,const Json& values)
{
    return Json{{"type","setParameters"},{"scope",scope},{"objectIndex",0},{"volumeIndex",0},{"values",values}};
}
void apply_command(LoadedProject& p,const Json& command) { apply_project_commands(p,Json::array({command})); }
}

TEST_CASE("Scoped config uses sparse Core overrides and reset restores inheritance", "[OrcaScopedParameters]")
{
    auto p=fixture();
    apply_command(p,edit("project",Json{{"wall_loops",2}}));
    apply_command(p,edit("object",Json{{"wall_loops",3}}));
    apply_command(p,edit("part",Json{{"wall_loops",4}}));
    auto* object=p.model.objects[0];auto* part=object->volumes[0];
    CHECK(p.config.opt_int("wall_loops")==2);
    CHECK(object->config.get().opt_int("wall_loops")==3);
    CHECK(part->config.get().opt_int("wall_loops")==4);
    CHECK(object->config.size()==1);
    CHECK(part->config.size()==1);
    const auto snapshot=describe_project(p);
    CHECK(snapshot["objects"][0]["config"]["wall_loops"]=="3");
    CHECK(snapshot["objects"][0]["parts"][0]["config"]["wall_loops"]=="4");
    apply_command(p,Json{{"type","resetParameters"},{"scope","part"},{"objectIndex",0},{"volumeIndex",0},{"keys",{"wall_loops"}}});
    CHECK(part->config.empty());
    CHECK(object->config.get().opt_int("wall_loops")==3);
    apply_command(p,Json{{"type","resetParameters"},{"scope","object"},{"objectIndex",0},{"keys",{"wall_loops"}}});
    CHECK(object->config.empty());
    CHECK(p.config.opt_int("wall_loops")==2);
}

TEST_CASE("Invalid scoped patch cannot partially modify native config", "[OrcaScopedParameters]")
{
    auto p=fixture();
    auto* object=p.model.objects[0];
    const auto before=config_json(object->config.get());
    for(const auto& values:Json::array({Json{{"wall_loops",3},{"zz_unknown_key",1}},
        Json{{"wall_loops",-1}},Json{{"wall_loops",nullptr}},Json{{"start_end_points","0,0"}}})) {
        CHECK_THROWS(apply_command(p,edit("object",values)));
        CHECK(config_json(object->config.get())==before);
    }
    for(const auto& value:Json::array({Json(-1),Json(0.5),Json(true),Json(std::numeric_limits<uint64_t>::max())})) {
        auto command=edit("object",Json{{"wall_loops",3}});command["objectIndex"]=value;
        CHECK_THROWS(apply_command(p,command));
        CHECK(config_json(object->config.get())==before);
    }
    CHECK_THROWS(apply_command(p,edit("plate",Json{{"wall_loops",3}})));
    CHECK_THROWS(apply_command(p,edit("part",Json{{"nozzle_diameter",0.6}})));
    CHECK_THROWS(apply_command(p,edit("project",Json{{"post_process",{"run-script"}}})));
}

TEST_CASE("Schema distinguishes eligible Core scope from SDK write scope", "[OrcaScopedParameters]")
{
    const auto metadata=project_presets(Json{{"parameterScope","all"}}).at("parameterMetadata");
    const auto& parameters=metadata.at("parameters");
    CHECK(metadata.at("parameterCommandVersion")==1);
    CHECK(metadata.at("parameterSetScopes")==Json::array({"project","object","part"}));
    CHECK(metadata.at("parameterResetScopes")==Json::array({"object","part"}));
    CHECK(parameters.size()==Slic3r::print_config_def.options.size());
    for(auto i=parameters.begin();i!=parameters.end();++i) {
        CHECK(i->contains("dependencies"));
        CHECK(i->at("dependencyCoverage")=="ratio_over_only");
        for(const auto& scope:i->at("sdkWriteScopes")) CHECK(scope!="plate");
        if(i->at("readonly").get<bool>()) CHECK(i->at("sdkWriteScopes").empty());
    }
    CHECK(parameters.at("post_process").at("platformWritePolicy")=="clear-only");
    CHECK(parameters.at("bed_mesh_probe_distance").at("type")=="coPoint");
}

TEST_CASE("Strict editing rejects truncated integers and composite out of range values", "[OrcaScopedParameters]")
{
    auto p=fixture();const auto before=config_json(p.config);
    for(const auto& values:Json::array({Json{{"wall_loops",3.5}},Json{{"wall_loops","3junk"}},
        Json{{"wall_loops","2147483648"}},Json{{"wall_loops",Json::array({3})}},
        Json{{"small_perimeter_speed","-1%"}},Json{{"bed_mesh_probe_distance","-1,50"}},
        Json{{"nozzle_temperature","200,201junk"}},Json{{"small_perimeter_speed","50%,nan"}},
        Json{{"inner_wall_line_width","11"}}})) {
        CHECK_THROWS(apply_command(p,edit("project",values)));
        CHECK(config_json(p.config)==before);
    }
    apply_command(p,edit("project",Json{{"wall_loops","3"},{"nozzle_temperature",Json::array({200,210})},
        {"small_perimeter_speed",Json::array({"nil","50%"})},{"bed_mesh_probe_distance",Json::array({45,55})},
        {"inner_wall_line_width","11%"}}));
    CHECK(p.config.opt_int("wall_loops")==3);
    CHECK(config_json(p.config).at("small_perimeter_speed")=="nil,50%");
    CHECK(config_json(p.config).at("bed_mesh_probe_distance")=="45,55");
    CHECK(config_json(p.config).at("inner_wall_line_width")=="11%");
}
