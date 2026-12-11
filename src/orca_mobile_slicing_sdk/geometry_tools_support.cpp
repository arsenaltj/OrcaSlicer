#include "geometry_tools_support.hpp"
#include "libslic3r/TriangleMeshSlicer.hpp"
#include "libslic3r/MeshRepair.hpp"
#include "libslic3r/TriangleSelector.hpp"
#include "libslic3r/ModelPreparation.hpp"
#include <filesystem>
#include <fstream>
#include <cmath>
#include <map>
#ifndef ORCA_MOBILE_SLICING_SOURCE_COMMIT
#define ORCA_MOBILE_SLICING_SOURCE_COMMIT "unknown"
#endif

namespace orca::mobile::slicing {
namespace F=std::filesystem;
void require_geometry_topology_permission(const Slic3r::ModelVolume& volume,const Json& c,const char* annotationError)
{
    if(!c.value("acceptTopologyChange",false))throw std::runtime_error("TOPOLOGY_CHANGE_CONFIRMATION_REQUIRED");
    // Painted modifiers derive their mesh from a host. Editing that derived mesh
    // directly would be overwritten by native host synchronization.
    if(volume.is_painted_modifier())throw std::runtime_error("TOPOLOGY_REQUIRES_PAINTED_MODIFIER_HOST");
    const auto has_data=[](const Slic3r::ModelVolume& v) {
        return v.is_any_painted() || !v.texture_uv.empty() || v.text_configuration.has_value() ||
            v.emboss_shape.has_value() || v.cut_info.is_connector;
    };
    bool loss=has_data(volume);
    if(const auto* object=volume.get_object())for(const auto* v:object->volumes)
        if(v!=&volume && v->is_painted_modifier() && v->painted_modifier_host==volume.id())loss=loss||has_data(*v);
    if(loss && !c.value("acceptAppearanceLoss",false))throw std::runtime_error(annotationError);
}
void invalidate_geometry_topology_data(LoadedProject& p,Slic3r::ModelVolume& volume)
{
    volume.reset_extra_facets(); // All current face-mask families and triangle UV.
    volume.text_configuration.reset();volume.emboss_shape.reset();volume.invalidate_cut_info();
    volume.calculate_convex_hull();volume.clear_cache();
    if(auto* object=volume.get_object()) {
        for(auto* dependent:object->volumes)if(dependent!=&volume && dependent->is_painted_modifier() && dependent->painted_modifier_host==volume.id()) {
            // Explicit loss acknowledgement permits invalidating these masks.
            // Keep identity/configuration and synchronize only this host's links,
            // leaving modifiers attached to unrelated hosts untouched.
            dependent->reset_extra_facets();
            dependent->text_configuration.reset();dependent->emboss_shape.reset();dependent->invalidate_cut_info();
            auto mesh=volume.mesh_ptr();dependent->set_mesh(mesh);
            dependent->set_transformation(volume.get_transformation());
            dependent->calculate_convex_hull();dependent->clear_cache();
        }
        object->invalidate_bounding_box();
    }
    for(const char* key:{"appearanceManifestPath","appearanceManifestSha256","appearanceGeometrySha256"})p.metadata.erase(key);
    p.metadata["appearanceInvalidatedByTopologyChange"]=true;
}
namespace {
Slic3r::ModelVolume* append_piece(Slic3r::ModelObject& object,const Slic3r::ModelVolume& source,Slic3r::TriangleMesh&& mesh)
{
    // The copy-only overload preserves IDs. The new-mesh constructor creates
    // fresh volume/config/facet IDs without migrating the source's host links.
    auto* piece=object.add_volume(source,std::move(mesh),false);
    piece->texture_displacement_layers=source.texture_displacement_layers;
    piece->texture_displacement_options=source.texture_displacement_options;
    return piece;
}
size_t index(const Json& j,const char* key,size_t count) {
    if(!j.contains(key)||!j.at(key).is_number_integer()||
       (!j.at(key).is_number_unsigned()&&j.at(key).get<int64_t>()<0))throw std::runtime_error("INVALID_TOOL_SELECTION");
    const auto value=j.at(key).get<uint64_t>();
    if(value>=count)throw std::runtime_error("TOOL_ENTITY_NOT_FOUND");return size_t(value);
}
void topology_permission(const Slic3r::ModelVolume& volume,const Json& c) {
    require_geometry_topology_permission(volume,c);
}
void invalidate(LoadedProject& p,Slic3r::ModelVolume& volume) {
    invalidate_geometry_topology_data(p,volume);
}
void write_json(const F::path& p,const Json& value){std::ofstream s(p,std::ios::binary);s<<value.dump();s.close();if(!s)throw std::runtime_error("TOOL_ARTIFACT_WRITE_FAILED");}
void relocate_paths(Json& value,const F::path& source,const F::path& target) {
    if(value.is_object()||value.is_array()){for(auto& item:value)relocate_paths(item,source,target);return;}
    if(!value.is_string())return;
    const auto text=value.get<std::string>(),prefix=source.u8string()+char(F::path::preferred_separator);
    if(text.compare(0,prefix.size(),prefix)==0)value=(target/F::u8path(text.substr(prefix.size()))).u8string();
}
Json read_json(const F::path& path) {
    try { std::ifstream stream(path,std::ios::binary);Json value;stream>>value;return value; }
    catch(...) { throw std::runtime_error("TOOL_CACHE_INTEGRITY_FAILED"); }
}
bool inside(const F::path& path,const F::path& root) {
    const auto rel=path.lexically_relative(root);
    return !rel.empty()&&!rel.is_absolute()&&*rel.begin()!="..";
}
// This is an inventory of runtime filesystem references, not repository/3MF
// logical provenance paths. Every string, including logical paths, is also
// bound by the complete descriptor hash in the private receipt.
void collect_paths(const Json& value,std::map<std::string,F::path>& paths) {
    if(value.is_object()) {
        for(auto it=value.begin();it!=value.end();++it) {
            if(it.key().size()>=4&&it.key().compare(it.key().size()-4,4,"Path")==0&&it.value().is_string()&&
               !it.value().get<std::string>().empty()&&!F::u8path(it.value().get<std::string>()).is_absolute())
                throw std::runtime_error("TOOL_DEPENDENCY_ABSOLUTE_PATH_REQUIRED");
            collect_paths(it.value(),paths);
        }
        return;
    }
    if(value.is_array()){for(const auto& item:value)collect_paths(item,paths);return;}
    if(!value.is_string())return;
    const auto path=F::u8path(value.get<std::string>());
    if(path.is_absolute())paths.emplace(path.lexically_normal().u8string(),path);
}
Json path_closure(const Json& value,const F::path& finalRoot={},const F::path& actualRoot={}) {
    std::map<std::string,F::path> paths;collect_paths(value,paths);Json closure=Json::array();
    for(const auto& entry:paths) {
        auto path=entry.second;
        if(!finalRoot.empty()&&inside(path,finalRoot))path=actualRoot/path.lexically_relative(finalRoot);
        const auto canonical=F::weakly_canonical(path);
        if(F::is_symlink(path)||(!actualRoot.empty()&&inside(entry.second,finalRoot)&&!inside(canonical,actualRoot)))
            throw std::runtime_error("TOOL_WORKSPACE_ESCAPE");
        Json item{{"path",entry.first},{"resolvedPath",canonical.u8string()}};
        // Candidate references are relocated at publication; bind their final
        // identity, not the temporary staging directory's spelling.
        if(!finalRoot.empty()&&inside(entry.second,finalRoot))item["resolvedPath"]=entry.first;
        if(F::is_regular_file(path)){item["kind"]="file";item["sha256"]=file_sha256(path.u8string());item["sizeBytes"]=F::file_size(path);}
        else if(F::is_directory(path))item["kind"]="directory";
        else throw std::runtime_error("TOOL_DEPENDENCY_CHANGED");
        closure.push_back(std::move(item));
    }
    return closure;
}
Json candidate_files(const F::path& actualRoot,const F::path& finalRoot) {
    std::map<std::string,F::path> paths;
    for(const auto& entry:F::recursive_directory_iterator(actualRoot)) {
        if(entry.is_symlink())throw std::runtime_error("TOOL_WORKSPACE_ESCAPE");
        if(entry.is_regular_file()&&entry.path()!=actualRoot/"manifest.json")
            paths.emplace(entry.path().lexically_relative(actualRoot).generic_u8string(),entry.path());
    }
    Json files=Json::array();for(const auto& entry:paths)files.push_back(Json{
        {"path",(finalRoot/F::u8path(entry.first)).u8string()},{"sha256",file_sha256(entry.second.u8string())},{"sizeBytes",F::file_size(entry.second)}});
    return files;
}
Json sealed_result(Json result,const Json& receipt,const F::path& target) {
    result["integrity"]={{"manifestPath",(target/"manifest.json").u8string()},
        {"manifestSha256",receipt.at("manifestSha256")},{"candidateSha256",receipt.at("candidateSha256")},
        {"trustRoot","sdk-private-workspace-receipt-v1"}};
    return result;
}
}
Json geometry_tools_capabilities(){
    Json tools={"base","split","support"};
#ifdef ORCA_MOBILE_REAL_TRIANGULATION
    tools.push_back("repair");tools.push_back("cut");
#endif
    return Json{{"geometryCandidate",true},{"geometryCandidateContractVersion",1},{"geometryTools",tools},
        {"toolAuthority","caller-journal"},{"geometryCandidateRequiresJournalCAS",true},
        {"baseRequiresSingleInstance",true},{"midCutCooperativeCancellation",false},
        {"cutCoordinateSpace","volume-local"}};
}
void apply_geometry_tool(LoadedProject& p,const Json& c,const std::function<void()>& check) {
    using namespace Slic3r;
    check();const auto oi=index(c,"objectIndex",p.model.objects.size());auto& object=*p.model.objects[oi];
    index(c,"instanceIndex",object.instances.size());
    if(object.instances.size()>1&&c.value("sharedGeometryPolicy",std::string())!="allInstances")
        throw std::runtime_error("SHARED_GEOMETRY_CONFIRMATION_REQUIRED");
    const auto vi=index(c,"volumeIndex",object.volumes.size());auto* volume=object.volumes[vi];
    const auto tool=c.at("tool").get<std::string>();
    if(tool=="support") {
        Json config={{"enable_support",true}};
        if(c.contains("supportType"))config["support_type"]=c.at("supportType");
        if(c.contains("thresholdAngle"))config["support_threshold_angle"]=c.at("thresholdAngle");
        const auto scope=c.value("supportScope",std::string("object"));
        auto validated=p.config;apply_parameter_patch(validated,config,"project");
        if(scope=="project")p.config=std::move(validated);
        else if(scope=="object") {
            auto overrides=object.config.get();apply_parameter_patch(overrides,config,"object");
            object.config.assign_config(overrides);
        }
        else throw std::runtime_error("INVALID_SUPPORT_SCOPE");
        const auto& effectiveConfig=scope=="project"?p.config:object.config.get();
        Json effective=Json::object();for(auto it=config.begin();it!=config.end();++it)effective[it.key()]=config_json(effectiveConfig).at(it.key());
        p.metadata["geometryToolReport"]={{"tool","support"},{"scope",scope},{"objectIndex",oi},{"supportConfig",effective}};
        p.metadata["supportGenerationStage"]="native-slicing";
    } else if(tool=="base") {
        if(object.instances.size()!=1||c.at("instanceIndex")!=0)throw std::runtime_error("BASE_REQUIRES_SINGLE_INSTANCE");
        GUI::ModelPreparationOptions options;
        options.total_height_mm=c.at("totalHeightMm").get<double>();options.base_height_mm=c.at("baseHeightMm").get<double>();
        if(!std::isfinite(options.total_height_mm)||!std::isfinite(options.base_height_mm)||options.total_height_mm<=0||options.base_height_mm<=0)
            throw std::runtime_error("INVALID_BASE_DIMENSIONS");
        options.add_round_base=true;const auto type=c.value("baseTemplate",std::string("round"));
        if(type=="round")options.base_template=GUI::ModelBaseTemplate::Round;
        else if(type=="oval")options.base_template=GUI::ModelBaseTemplate::Oval;
        else if(type=="rectangle")options.base_template=GUI::ModelBaseTemplate::Rectangle;
        else throw std::runtime_error("INVALID_BASE_TEMPLATE");
        const auto candidate=GUI::prepare_model(object,options);check();GUI::apply_model_preparation(object,candidate);
    } else if(tool=="repair") {
#ifdef ORCA_MOBILE_REAL_TRIANGULATION
        topology_permission(*volume,c);TriangleMesh mesh(volume->mesh());MeshRepairStats stats;std::string error;
        if(!repair_mesh(mesh,&stats,&error,[&](int){check();}))throw std::runtime_error("NATIVE_REPAIR_FAILED:"+error);
        check();if(stats.modified){volume->set_mesh(std::move(mesh));invalidate(p,*volume);}
        p.metadata["geometryToolReport"]={{"modified",stats.modified},{"filledHoles",stats.filled_holes},{"removedTriangles",stats.removed_triangles}};
#else
        throw std::runtime_error("NATIVE_REPAIR_UNAVAILABLE");
#endif
    } else if(tool=="cut") {
#ifdef ORCA_MOBILE_REAL_TRIANGULATION
        topology_permission(*volume,c);
        if(c.value("coordinateSpace",std::string())!="volume-local"||c.value("units",std::string())!="mm")
            throw std::runtime_error("CUT_COORDINATE_SPACE_REQUIRED");
        const auto n=c.at("normal").get<std::array<double,3>>();Vec3d normal(n[0],n[1],n[2]);
        const double offset=c.at("offsetMm").get<double>();
        if(!normal.allFinite()||!std::isfinite(normal.norm())||normal.norm()<1e-10||!std::isfinite(offset)||std::abs(offset)>1e8)
            throw std::runtime_error("INVALID_CUT_PLANE");
        normal.normalize();const Eigen::Quaterniond rotation=Eigen::Quaterniond::FromTwoVectors(normal,Vec3d::UnitZ());
        TriangleMesh aligned(volume->mesh());aligned.transform(rotation.toRotationMatrix());
        indexed_triangle_set upper,lower;check();cut_mesh(aligned.its,float(offset),&upper,&lower,true);check();
        if(upper.indices.empty()||lower.indices.empty())throw std::runtime_error("CUT_DOES_NOT_INTERSECT");
        TriangleMesh top(std::move(upper)),bottom(std::move(lower));
        top.transform(rotation.inverse().toRotationMatrix());bottom.transform(rotation.inverse().toRotationMatrix());
        auto* additional=append_piece(object,*volume,std::move(bottom));additional->name=volume->name+" (lower)";
        volume->set_mesh(std::move(top));invalidate(p,*volume);invalidate(p,*additional);
#else
        throw std::runtime_error("NATIVE_CUT_UNAVAILABLE");
#endif
    } else if(tool=="split") {
        topology_permission(*volume,c);auto components=volume->mesh().split();check();
        if(components.size()<2)throw std::runtime_error("MESH_ALREADY_CONNECTED");
        for(size_t i=1;i<components.size();++i){check();auto* piece=append_piece(object,*volume,std::move(components[i]));invalidate(p,*piece);}
        volume->set_mesh(std::move(components[0]));invalidate(p,*volume);
    } else throw std::runtime_error("UNKNOWN_GEOMETRY_TOOL");
    object.invalidate_bounding_box();check();
}
Json geometry_candidate(LoadedProject& p,const Json& r,const std::string& workspace,const std::function<void()>& check) {
    for(const char* key:{"requestId","projectId","expectedRevision","expectedGeometryRevision","inputSha256"})
        if(!r.contains(key))throw std::runtime_error(std::string("TOOL_IDENTITY_REQUIRED:")+key);
    if(!r["requestId"].is_string()||r["requestId"].get<std::string>().empty()||r["requestId"].get<std::string>().size()>128)
        throw std::runtime_error("INVALID_TOOL_REQUEST_ID");
    if(r["inputSha256"]!=p.inputSha256||r["expectedRevision"]!=p.metadata.at("revision"))throw std::runtime_error("TOOL_SOURCE_IDENTITY_MISMATCH");
    if(r["expectedGeometryRevision"]!=r.at("geometryRevision"))throw std::runtime_error("TOOL_GEOMETRY_REVISION_MISMATCH");
    for(const char* key:{"expectedRevision","expectedGeometryRevision"})
        if(!r[key].is_number_integer()||r[key].get<int64_t>()<0||r[key].get<int64_t>()>=2147483647)
            throw std::runtime_error("INVALID_TOOL_REVISION");
    if(!r["projectId"].is_string()||r["projectId"].get<std::string>().empty()||r["projectId"].get<std::string>().size()>128)
        throw std::runtime_error("INVALID_TOOL_PROJECT_ID");
    const auto source=file_sha256(p.inputPath);if(source!=p.inputSha256)throw std::runtime_error("TOOL_SOURCE_CHANGED");
    const auto body_hash=json_sha256(r);
    Json command=r.at("command");command["type"]="geometryTool";if(command.at("tool")=="support"&&!command.contains("supportScope"))command["supportScope"]="object";
    const Json inputReferences{{"request",r},{"project",describe_project(p)}};
    const Json inputIdentity{{"requestSha256",body_hash},{"sourceCommit",ORCA_MOBILE_SLICING_SOURCE_COMMIT},{"geometryAlgorithmVersion",2},
        {"sourceDescriptorSha256",json_sha256(inputReferences.at("project"))},
        {"dependencies",path_closure(inputReferences)},{"command",command}};
    const auto root=F::weakly_canonical(F::u8path(workspace));const auto parent=F::weakly_canonical(root/"geometry-candidates");
    auto relative=parent.lexically_relative(root);if(relative.empty()||relative.is_absolute()||*relative.begin()=="..")throw std::runtime_error("TOOL_WORKSPACE_ESCAPE");
    const auto id=json_sha256(Json{{"projectId",r["projectId"]},{"requestId",r["requestId"]}});
    const auto target=parent/id,stage=parent/(id+".partial");
    const auto receipts=root/".geometry-candidate-receipts",receiptPath=receipts/(id+".json"),receiptStage=receipts/(id+".partial");
    if(F::is_symlink(receipts)||!inside(F::weakly_canonical(receipts),root))throw std::runtime_error("TOOL_WORKSPACE_ESCAPE");
    check();
    for(const auto& path:{target,stage}) {
        const auto rel=F::weakly_canonical(path).lexically_relative(parent);
        if(F::is_symlink(path)||rel.empty()||rel.is_absolute()||*rel.begin()=="..")throw std::runtime_error("TOOL_WORKSPACE_ESCAPE");
    }
    if(F::exists(target)||F::exists(receiptPath)) {
        // The receipt is an SDK-private, write-once trust anchor outside the
        // candidate's untrusted path closure. Never bootstrap it from a cache.
        if(F::is_symlink(receiptPath)||F::is_symlink(target/"candidate.json")||F::is_symlink(target/"manifest.json"))
            throw std::runtime_error("TOOL_WORKSPACE_ESCAPE");
        const auto receipt=read_json(receiptPath);
        if(receipt.at("inputIdentity").at("requestSha256")!=body_hash)throw std::runtime_error("TOOL_REQUEST_CONFLICT");
        if(receipt.at("inputIdentity")!=inputIdentity)throw std::runtime_error("TOOL_DEPENDENCY_CHANGED");
        if(file_sha256((target/"candidate.json").u8string())!=receipt.at("candidateSha256")||
           file_sha256((target/"manifest.json").u8string())!=receipt.at("manifestSha256"))throw std::runtime_error("TOOL_CACHE_INTEGRITY_FAILED");
        const auto manifest=read_json(target/"manifest.json"),result=read_json(target/"candidate.json");
        if(manifest.at("files")!=candidate_files(target,target))throw std::runtime_error("TOOL_ARTIFACT_CHANGED");
        if(manifest.at("pathClosure")!=path_closure(result))throw std::runtime_error("TOOL_DEPENDENCY_CHANGED");
        if(read_json(target/"project.json")!=result.at("project"))throw std::runtime_error("TOOL_CACHE_INTEGRITY_FAILED");
        if(inputIdentity.at("dependencies")!=path_closure(inputReferences))throw std::runtime_error("TOOL_DEPENDENCY_CHANGED");
        check();return sealed_result(result,receipt,target);
    }
    apply_geometry_tool(p,command,check);if(file_sha256(p.inputPath)!=source)throw std::runtime_error("TOOL_SOURCE_CHANGED");
    const bool topologyChanged=command.at("tool")=="repair"?
        p.metadata.at("geometryToolReport").at("modified").get<bool>():command.at("tool")!="support";
    F::create_directories(parent);F::create_directories(receipts);
    if(!F::create_directory(stage))throw std::runtime_error("TOOL_STAGING_BUSY");
    bool receiptOwned=false;
    try {
        p.metadata["revision"]=r["expectedRevision"].get<int64_t>()+1;
        p.metadata["geometryRevision"]=r["expectedGeometryRevision"].get<int64_t>()+(topologyChanged?1:0);
        const auto info=write_scene(p,(stage/"preview.scene").u8string());check();auto description=describe_project(p);description.update(info);
        description["revision"]=r["expectedRevision"].get<int64_t>()+1;
        description["geometryRevision"]=r["expectedGeometryRevision"].get<int64_t>()+(topologyChanged?1:0);
        auto commands=p.metadata.value("projectCommands",Json::array());commands.push_back(command);description["projectCommands"]=commands;
        description["scenePath"]=(target/"preview.scene").u8string();
        description["sceneSha256"]=file_sha256((stage/"preview.scene").u8string());
        description["sceneSize"]=F::file_size(stage/"preview.scene");
        relocate_paths(description,stage,target);
        write_json(stage/"project.json",description);
        Json artifacts=Json::array();
        for(const auto& entry:F::directory_iterator(stage))if(entry.is_regular_file())
            artifacts.push_back(Json{{"kind",entry.path().filename()=="preview.scene"?"candidateScene":"candidateDependency"},
                {"path",(target/entry.path().filename()).u8string()},{"sha256",file_sha256(entry.path().u8string())},{"sizeBytes",F::file_size(entry.path())}});
        Json result{{"schemaVersion",2},{"state","prepared"},{"candidateId",id},{"requestSha256",body_hash},
            {"requestId",r["requestId"]},{"activationGeneration",r.value("activationGeneration",Json())},
            {"jobId",r.value("jobId",Json())},{"attemptId",r.value("attemptId",Json())},
            {"projectId",r["projectId"]},{"sourceRevision",r["expectedRevision"]},{"sourceGeometryRevision",r["expectedGeometryRevision"]},
            {"inputSha256",source},{"command",command},{"project",description},{"committed",false},
            {"requiresJournalCAS",true},{"topologyChanged",topologyChanged},
            {"sourceCommit",ORCA_MOBILE_SLICING_SOURCE_COMMIT},{"geometryAlgorithmVersion",2},
            {"artifacts",std::move(artifacts)}};
        write_json(stage/"candidate.json",result);
        const Json manifest{{"schemaVersion",1},{"inputIdentity",inputIdentity},{"candidateId",id},
            {"files",candidate_files(stage,target)},{"pathClosure",path_closure(result,target,stage)}};
        write_json(stage/"manifest.json",manifest);
        const Json receipt{{"schemaVersion",1},{"candidateId",id},{"inputIdentity",inputIdentity},
            {"candidateSha256",file_sha256((stage/"candidate.json").u8string())},
            {"manifestSha256",file_sha256((stage/"manifest.json").u8string())}};
        // Recheck all live dependencies after output generation, before either
        // publication. A crash between the two renames leaves an unusable cache,
        // never a cache trusted from its own contents.
        if(inputIdentity.at("dependencies")!=path_closure(inputReferences))throw std::runtime_error("TOOL_DEPENDENCY_CHANGED");
        if(F::exists(receiptStage))throw std::runtime_error("TOOL_STAGING_BUSY");
        receiptOwned=true;write_json(receiptStage,receipt);check();F::rename(stage,target);F::rename(receiptStage,receiptPath);
        return sealed_result(std::move(result),receipt,target);
    }catch(...){std::error_code ec;F::remove_all(stage,ec);if(receiptOwned)F::remove(receiptStage,ec);throw;}
}
}
