#include "orca_mobile_slicing_sdk/geometry_tools_support.hpp"
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

using namespace orca::mobile::slicing;
namespace {
LoadedProject geometry_fixture(bool disconnected=false)
{
    LoadedProject p;
    p.config=Slic3r::DynamicPrintConfig::full_print_config();
    auto mesh=Slic3r::make_cube(10.,10.,10.);
    if(disconnected) {auto other=Slic3r::make_cube(10.,10.,10.);other.translate(30.f,0.f,0.f);mesh.merge(other);}
    auto* object=p.model.add_object();object->add_volume(std::move(mesh),Slic3r::ModelVolumeType::MODEL_PART,false);object->add_instance();
    return p;
}
Json tool(const char* name)
{
    return Json{{"type","geometryTool"},{"tool",name},{"objectIndex",0},{"instanceIndex",0},{"volumeIndex",0}};
}
}

TEST_CASE("Geometry support edits share strict parameter scope and atomic validation", "[OrcaGeometryCandidate]")
{
    auto p=geometry_fixture();const auto global=config_json(p.config);
    auto support=tool("support");support["thresholdAngle"]=45;
    apply_geometry_tool(p,support,[]{});
    const auto* object=p.model.objects[0];
    CHECK(object->config.get().opt_bool("enable_support"));
    CHECK(object->config.get().opt_int("support_threshold_angle")==45);
    CHECK(config_json(p.config)==global);
    const auto before=config_json(object->config.get());
    for(const auto& bad:Json::array({30.5,"30junk",-1,nullptr})) {
        support["thresholdAngle"]=bad;
        CHECK_THROWS(apply_geometry_tool(p,support,[]{}));
        CHECK(config_json(object->config.get())==before);
        CHECK(config_json(p.config)==global);
    }
}

TEST_CASE("Native split requires confirmation and retains both disconnected components", "[OrcaGeometryCandidate]")
{
    auto p=geometry_fixture(true);auto command=tool("split");
    CHECK_THROWS(apply_geometry_tool(p,command,[]{}));
    REQUIRE(p.model.objects[0]->volumes.size()==1);
    const auto before=p.model.objects[0]->volumes[0]->mesh().its.indices.size();
    command["acceptTopologyChange"]=true;
    apply_project_commands(p,Json::array({command}));
    REQUIRE(p.model.objects[0]->volumes.size()==2);
    CHECK(p.model.objects[0]->volumes[0]->mesh().its.indices.size()+p.model.objects[0]->volumes[1]->mesh().its.indices.size()==before);
    CHECK(p.metadata.at("projectCommands")[0].at("tool")=="split");
}

TEST_CASE("Replay forwards a cooperative checkpoint before mutating support settings", "[OrcaGeometryCandidate]")
{
    auto p=geometry_fixture();const auto before=config_json(p.model.objects[0]->config.get());int checks=0;
    CHECK_THROWS(apply_project_commands(p,Json::array({tool("support")}),[&]{if(++checks==2)throw std::runtime_error("CANCELED");}));
    CHECK(checks==2);
    CHECK(config_json(p.model.objects[0]->config.get())==before);
    CHECK(geometry_tools_capabilities().at("geometryCandidateRequiresJournalCAS")==true);
    CHECK(geometry_tools_capabilities().at("midCutCooperativeCancellation")==false);
}
