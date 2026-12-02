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

namespace {
void paint_one(Slic3r::ModelVolume& volume,Slic3r::FacetsAnnotation& annotation)
{
    Slic3r::TriangleSelector selector(volume.mesh());selector.set_facet(0,Slic3r::EnforcerBlockerType::ENFORCER);
    REQUIRE(annotation.set(selector));
}
void annotate(Slic3r::ModelVolume& volume,int kind)
{
    switch(kind) {
    case 0:paint_one(volume,volume.supported_facets);break;
    case 1:paint_one(volume,volume.seam_facets);break;
    case 2:paint_one(volume,volume.mmu_segmentation_facets);break;
    case 3:paint_one(volume,volume.fuzzy_skin_facets);break;
    case 4:paint_one(volume,volume.painted_modifier_facets);break;
    case 13:volume.texture_uv.assign(volume.mesh().its.indices.size()*3,Slic3r::Vec2f(.25f,.75f));break;
    case 14:volume.cut_info.is_connector=true;volume.cut_info.is_processed=false;break;
    case 15:volume.text_configuration.emplace();break;
    case 16:volume.emboss_shape.emplace();break;
    default:paint_one(volume,volume.texture_displacement_facet(kind-5));break;
    }
}
}

TEST_CASE("Every native face family and UV requires loss consent and clears on split", "[OrcaGeometryCandidate]")
{
    for(int kind=0;kind<17;++kind) {
        INFO("annotation kind "<<kind);
        auto p=geometry_fixture(true);auto* volume=p.model.objects[0]->volumes[0];annotate(*volume,kind);
        auto* unrelated=p.model.add_object()->add_volume(Slic3r::make_cube(3.,3.,3.),Slic3r::ModelVolumeType::MODEL_PART,false);
        paint_one(*unrelated,unrelated->seam_facets);const auto unrelatedMesh=unrelated->mesh_ptr();
        const auto sourceMesh=volume->mesh_ptr();const auto sourceId=volume->id();
        p.metadata["sourceOpaque"]="retained";
        auto command=tool("split");command["acceptTopologyChange"]=true;
        CHECK_THROWS(apply_geometry_tool(p,command,[]{}));
        CHECK(volume->mesh_ptr()==sourceMesh);CHECK(volume->id()==sourceId);
        CHECK((volume->is_any_painted() || !volume->texture_uv.empty() || volume->cut_info.is_connector ||
               volume->text_configuration.has_value() || volume->emboss_shape.has_value()));
        REQUIRE(p.model.objects[0]->volumes.size()==1);
        command["acceptAppearanceLoss"]=true;
        apply_project_commands(p,Json::array({command}));
        REQUIRE(p.model.objects[0]->volumes.size()==2);
        for(const auto* piece:p.model.objects[0]->volumes) {
            CHECK_FALSE(piece->is_any_painted());CHECK(piece->texture_uv.empty());
            CHECK_FALSE(piece->cut_info.is_connector);CHECK_FALSE(piece->text_configuration.has_value());CHECK_FALSE(piece->emboss_shape.has_value());
        }
        CHECK(unrelated->mesh_ptr()==unrelatedMesh);CHECK_FALSE(unrelated->seam_facets.empty());
        CHECK(p.metadata.at("sourceOpaque")=="retained");
    }
}

TEST_CASE("Host topology invalidates only its dependent modifier masks and keeps links", "[OrcaGeometryCandidate]")
{
    auto p=geometry_fixture(true);auto* object=p.model.objects[0];auto* host=object->volumes[0];
    auto* dependent=object->add_painted_modifier(*host);paint_one(*dependent,dependent->painted_modifier_facets);
    dependent->config.set("wall_loops",7);const auto dependentConfig=config_json(dependent->config.get());
    const auto dependentId=dependent->id();
    auto* otherHost=object->add_volume(Slic3r::make_cube(3.,3.,3.),Slic3r::ModelVolumeType::MODEL_PART,false);
    auto* other=object->add_painted_modifier(*otherHost);paint_one(*other,other->painted_modifier_facets);
    const auto otherMesh=other->mesh_ptr();const auto otherPaint=other->painted_modifier_facets.get_triangle_as_string(0);
    auto command=tool("split");command["acceptTopologyChange"]=true;
    CHECK_THROWS(apply_geometry_tool(p,command,[]{}));
    CHECK_FALSE(dependent->painted_modifier_facets.empty());
    command["acceptAppearanceLoss"]=true;apply_geometry_tool(p,command,[]{});
    CHECK(dependent->id()==dependentId);CHECK(dependent->painted_modifier_host==host->id());
    CHECK(dependent->mesh_ptr()==host->mesh_ptr());CHECK_FALSE(dependent->is_any_painted());
    CHECK(config_json(dependent->config.get())==dependentConfig);
    CHECK(other->mesh_ptr()==otherMesh);CHECK(other->painted_modifier_facets.get_triangle_as_string(0)==otherPaint);
}

#ifdef ORCA_MOBILE_REAL_TRIANGULATION
TEST_CASE("Unmodified repair keeps annotations and UV in candidate and legacy paths", "[OrcaGeometryCandidate]")
{
    for(bool legacy:{false,true}) {
        auto p=geometry_fixture();auto* volume=p.model.objects[0]->volumes[0];
        paint_one(*volume,volume->seam_facets);annotate(*volume,13);
        const auto mesh=volume->mesh_ptr();const auto paint=volume->seam_facets.get_triangle_as_string(0);const auto uv=volume->texture_uv;
        auto command=tool("repair");command["acceptTopologyChange"]=true;command["acceptAppearanceLoss"]=true;
        if(legacy) {command["type"]="repairMesh";apply_project_commands(p,Json::array({command}));CHECK_FALSE(p.metadata.at("repairReports")[0].at("modified").get<bool>());}
        else {apply_geometry_tool(p,command,[]{});CHECK_FALSE(p.metadata.at("geometryToolReport").at("modified").get<bool>());}
        CHECK(volume->mesh_ptr()==mesh);CHECK(volume->seam_facets.get_triangle_as_string(0)==paint);CHECK(volume->texture_uv==uv);
    }
}
#endif
