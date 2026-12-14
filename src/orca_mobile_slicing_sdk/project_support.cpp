#include "project_tool_context.hpp"
#include "project_support.hpp"
#include "geometry_tools_support.hpp"
#include "smart_slice_bridge.hpp"
#include <climits>
#include "preset_catalog.generated.hpp"
#include "three_mf_inspection.hpp"
#include "parameter_tokens.hpp"
#include "typed_config_restore.hpp"
#include "parameter_contract.hpp"
#include "material_selector_domain.hpp"
#include "textured_source_contract.hpp"
#include "libslic3r/Format/bbs_3mf.hpp"
#include "libslic3r/Preset.hpp"
#include "libslic3r/MeshRepair.hpp"
#include "libslic3r/ModelPreparation.hpp"
#ifdef ORCA_MOBILE_TEXTURE_IMPORT
#include "libslic3r/Format/AssimpImport.hpp"
#include "libslic3r/TexturePainting.hpp"
#include "libslic3r/TriangleSelector.hpp"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <set>
#include <map>
#include <memory>
#include <cstring>
#include "libslic3r/GCode/GCodeProcessor.hpp"
#include "libslic3r/ClipperUtils.hpp"
#include "libslic3r/Format/objparser.hpp"
#include <stdexcept>
#include <unordered_map>
#include <utility>

#include "libslic3r/Sha256Digest.hpp"
#include "libslic3r/Utils.hpp"

namespace orca::mobile::slicing {
namespace {

using namespace Slic3r;
#include "textured_source_model.inc"
void orient_instance(ModelObject& object,size_t ii,const Json& command,const DynamicPrintConfig& config);
const std::array<Vec3d,6>& cardinal_rotations();

std::unique_ptr<ConfigOption> enum_option_with_definition(const DynamicPrintConfig& config,
    const std::string& key, const ConfigOption& option)
{
    std::unique_ptr<ConfigOption> copy(option.clone());
    const auto* definition=config.def()->get(key);
    const auto* mapping=definition ? definition->enum_keys_map : nullptr;
    if (auto* value=dynamic_cast<ConfigOptionEnumGeneric*>(copy.get())) {
        if (!value->keys_map) value->keys_map=mapping;
        if (!value->keys_map) throw std::invalid_argument("ENUM_DEFINITION_MISSING:"+key);
    }
    if (auto* value=dynamic_cast<ConfigOptionEnumsGeneric*>(copy.get())) {
        if (!value->keys_map) value->keys_map=mapping;
        if (!value->keys_map && !value->values.empty()) throw std::invalid_argument("ENUM_DEFINITION_MISSING:"+key);
    }
    if (auto* value=dynamic_cast<ConfigOptionEnumsGenericNullable*>(copy.get())) {
        if (!value->keys_map) value->keys_map=mapping;
        if (!value->keys_map && !value->values.empty()) throw std::invalid_argument("ENUM_DEFINITION_MISSING:"+key);
    }
    return copy;
}
std::string serialized_option(const DynamicPrintConfig& config,const std::string& key,const ConfigOption& option)
{
    if (option.type()==coEnum || option.type()==coEnums)
        return enum_option_with_definition(config,key,option)->serialize();
    return option.serialize();
}

std::string native_value(const Json& value)
{
    if (value.is_string())
        return value.get<std::string>();
    if (value.is_boolean())
        return value.get<bool>() ? "1" : "0";
    if (value.is_number())
        return value.dump();
    if (value.is_array()) {
        std::string result;
        for (size_t i = 0; i < value.size(); ++i) {
            if (i != 0)
                result.push_back(',');
            result += native_value(value[i]);
        }
        return result;
    }
    throw std::invalid_argument("configuration override must be a scalar or array: " + value.dump());
}

std::string sha256_file(const std::string& path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input)
        throw std::runtime_error("cannot open project: " + path);

    Sha256Digest digest;
    std::array<char, 64 * 1024> buffer{};
    while (input) {
        input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const std::streamsize count = input.gcount();
        if (count > 0 && !digest.update(buffer.data(), static_cast<size_t>(count)))
            throw std::runtime_error("cannot hash project: " + path);
    }
    if (!input.eof())
        throw std::runtime_error("cannot read project: " + path);
    const std::string result = digest.final_hex();
    if (result.empty())
        throw std::runtime_error("cannot finalize project hash: " + path);
    return result;
}

Vec3d json_vec3(const Json& value, const Vec3d& fallback)
{
    if (!value.is_array() || value.size() != 3)
        throw std::invalid_argument("TRANSFORM_REQUIRES_THREE_COMPONENTS");
    Vec3d result(value[0].get<double>(), value[1].get<double>(), value[2].get<double>());
    if (!result.allFinite()) throw std::invalid_argument("NONFINITE_TRANSFORM");
    return result;
}

void apply_transforms(Model& model, const Json& transforms)
{
    if (transforms.is_null() || transforms.empty())
        return;
    if (!transforms.is_array())
        throw std::invalid_argument("transforms must be an array");

    for (const Json& entry : transforms) {
        if (!entry.is_object())
            throw std::invalid_argument("each transform must be an object");
        const int object_index = static_cast<int>(checked_json_integer(entry.value("objectIndex",Json(-1)),-1,INT_MAX,"TRANSFORM_OBJECT_INDEX_INVALID"));
        const int instance_index = static_cast<int>(checked_json_integer(entry.value("instanceIndex",Json(-1)),-1,INT_MAX,"TRANSFORM_INSTANCE_INDEX_INVALID"));
        const size_t object_begin = object_index < 0 ? 0 : static_cast<size_t>(object_index);
        const size_t object_end = object_index < 0 ? model.objects.size() : object_begin + 1;
        if (object_end > model.objects.size())
            throw std::out_of_range("transform objectIndex is outside the project");

        for (size_t oi = object_begin; oi < object_end; ++oi) {
            ModelObject* object = model.objects[oi];
            const size_t instance_begin = instance_index < 0 ? 0 : static_cast<size_t>(instance_index);
            const size_t instance_end = instance_index < 0 ? object->instances.size() : instance_begin + 1;
            if (instance_end > object->instances.size())
                throw std::out_of_range("transform instanceIndex is outside the object");
            for (size_t ii = instance_begin; ii < instance_end; ++ii) {
                ModelInstance* instance = object->instances[ii];
                if (entry.contains("translation"))
                    instance->set_offset(json_vec3(entry["translation"], instance->get_offset()));
                if (entry.contains("rotation"))
                    instance->set_rotation(json_vec3(entry["rotation"], instance->get_rotation()));
                if (entry.contains("scale"))
                    {
                    const Vec3d scale = json_vec3(entry["scale"], instance->get_scaling_factor());
                    if (scale.minCoeff() <= 0) throw std::invalid_argument("SCALE_MUST_BE_POSITIVE");
                    instance->set_scaling_factor(scale);
                }
            }
            object->invalidate_bounding_box();
        }
    }
}

Json bounds_json(const BoundingBoxf3& bounds)
{
    if (!bounds.defined)
        return Json{{"min", Json::array({0.0, 0.0, 0.0})}, {"max", Json::array({0.0, 0.0, 0.0})}};
    return Json{{"min", Json::array({bounds.min.x(), bounds.min.y(), bounds.min.z()})},
                {"max", Json::array({bounds.max.x(), bounds.max.y(), bounds.max.z()})}};
}

Json colors_json(const DynamicPrintConfig& config)
{
    Json colors = Json::array();
    if (const auto* option = config.option<ConfigOptionStrings>("filament_colour"))
        for (const auto& color : option->values)
            colors.push_back(color);
    return colors;
}

Json filament_map_json(const DynamicPrintConfig& config)
{
    Json result = Json::array();
    if (const auto* option = config.option<ConfigOptionInts>("filament_map"))
        for (const int value : option->values)
            result.push_back(value);
    return result;
}

std::array<std::uint8_t, 4> parse_color(std::string value)
{
    if (!value.empty() && value.front() == '#')
        value.erase(value.begin());
    if (value.size() == 8) {
        // Orca color strings are normally RGB; accept RGBA for imported projects.
    } else if (value.size() == 6) {
        value += "ff";
    } else {
        return {255, 255, 255, 255};
    }
    std::array<std::uint8_t, 4> rgba{};
    for (size_t i = 0; i < rgba.size(); ++i) {
        unsigned int byte = 0;
        std::istringstream stream(value.substr(i * 2, 2));
        stream >> std::hex >> byte;
        if (stream.fail())
            return {255, 255, 255, 255};
        rgba[i] = static_cast<std::uint8_t>(byte);
    }
    return rgba;
}


#ifdef ORCA_MOBILE_ANDROID
Model load_mobile_obj(const std::string& path, Json& unsupported)
{
    ObjParser::ObjData data{};
    if (!ObjParser::objparse(path.c_str(),data)) throw std::runtime_error("OBJ_PARSE_FAILED");
    indexed_triangle_set mesh;
    for (size_t i=0;i+OBJ_VERTEX_LENGTH<=data.coordinates.size();i+=OBJ_VERTEX_LENGTH) {
        const Vec3f vertex(data.coordinates[i],data.coordinates[i+1],data.coordinates[i+2]);
        if (!vertex.allFinite()) throw std::runtime_error("OBJ_NONFINITE_VERTEX");
        mesh.vertices.push_back(vertex);
    }
    std::vector<int> face;
    auto flush=[&] {
        if (face.empty()) return;
        if (face.size()<3 || face.size()>4) throw std::runtime_error("OBJ_REQUIRES_TRIANGLES_OR_QUADS");
        for (size_t i=1;i+1<face.size();++i) mesh.indices.emplace_back(face[0],face[i],face[i+1]);
        face.clear();
    };
    for (const auto& vertex:data.vertices) {
        if (vertex.coordIdx==-1) {flush();continue;}
        if (vertex.coordIdx<0 || size_t(vertex.coordIdx)>=mesh.vertices.size()) throw std::runtime_error("OBJ_VERTEX_INDEX_OUT_OF_RANGE");
        face.push_back(vertex.coordIdx);
    }
    flush();
    if (mesh.vertices.empty() || mesh.indices.empty()) throw std::runtime_error("OBJ_EMPTY_GEOMETRY");
    TriangleMesh geometry(std::move(mesh));
    if (geometry.volume()<0) geometry.flip_triangles();
    Model model;
    auto* object=model.add_object(); object->name=std::filesystem::u8path(path).stem().u8string(); object->input_file=path;
    object->add_volume(std::move(geometry),ModelVolumeType::MODEL_PART,false);
    model.add_default_instances();
    if (data.has_vertex_color) unsupported.push_back("OBJ_VERTEX_COLOR_IMPORT");
    if (!data.textureCoordinates.empty() || !data.mtllibs.empty()) unsupported.push_back("OBJ_TEXTURE_OR_MATERIAL_SIDECAR");
    return model;
}
#endif

} // namespace

Json inspect_three_mf(const std::string& inputPath) {return detail::inspect_archive(inputPath);}

LoadedProject load_project(const std::string& inputPath, const Json& configOverrides,
                           const Json& transforms, const std::string& workspaceRoot, const Json& projectCommands,
                           const std::string& selectedPlateId, const std::function<void()>& check,const Json& texturedSource, bool completeProject, bool explicitPlateJournal)
{
    if(check) check();
    if (inputPath.empty())
        throw std::invalid_argument("inputPath is empty");
    if (!std::filesystem::is_regular_file(std::filesystem::u8path(inputPath)))
        throw std::runtime_error("project file does not exist: " + inputPath);

    DynamicPrintConfig config;
    ConfigSubstitutionContext substitutions{ForwardCompatibilitySubstitutionRule::EnableSilent};
    Model model;
    Json unsupported=Json::array();
    Json inspection;
    Json texturedEvidence;
    auto sourceData=std::make_shared<CompleteProjectSource>();
    auto& plates=sourceData->plates;
    auto& presets=sourceData->presets;
    std::string sourceExtension=std::filesystem::u8path(inputPath).extension().u8string();
    int nativePlateId=0;
    std::transform(sourceExtension.begin(),sourceExtension.end(),sourceExtension.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    if(sourceExtension==".3mf") {
        inspection=inspect_three_mf(inputPath);
        if(!selectedPlateId.empty()) {
            const auto& sourcePlates=inspection.at("plates");
            const auto selected=std::find_if(sourcePlates.begin(),sourcePlates.end(),[&](const Json& plate){return plate.value("id",std::string())==selectedPlateId;});
            if(selected==sourcePlates.end() && !completeProject) throw std::runtime_error("SELECTED_PLATE_NOT_FOUND");
            if(selected!=sourcePlates.end()) {
            size_t consumed=0;
            try { nativePlateId=std::stoi(selectedPlateId,&consumed); }
            catch(...) { throw std::runtime_error("SELECTED_PLATE_ID_NOT_NATIVE"); }
            if(consumed!=selectedPlateId.size() || nativePlateId<1 || size_t(nativePlateId)>sourcePlates.size())
                throw std::runtime_error("SELECTED_PLATE_ID_NOT_NATIVE");
            for(const char* list:{"features","blockedFeatures"}) {
                auto& features=inspection[list];
                features.erase(std::remove_if(features.begin(),features.end(),[](const Json& feature){return feature.value("id",std::string())=="multiple_plates";}),features.end());
            }
            inspection["currentPlate"]=selectedPlateId;
            inspection["selectedPlateId"]=selectedPlateId;
            inspection["features"].push_back(Json{{"id","selected_plate"},{"status","supported_native"},{"path",inputPath},{"message","Native importer filters the explicitly selected source plate; all original source bytes and plate metadata retained"}});
            }
        }
        substitutions.rule=ForwardCompatibilitySubstitutionRule::Enable; // retain default-substitution evidence
    }
    if (!workspaceRoot.empty())
        set_temporary_dir((std::filesystem::u8path(workspaceRoot) / "native-temp").u8string());
    try {
#ifdef ORCA_MOBILE_TEXTURE_IMPORT
        if(sourceExtension==".glb"){
            auto policy=texturedSource;
            policy["placementContext"]=Json{{"transforms",transforms},{"projectCommands",projectCommands}};
            model=load_textured_source_model(inputPath,policy,config,texturedEvidence,check);
        }
        else
#endif
#ifdef ORCA_MOBILE_ANDROID
        if (sourceExtension==".obj") model=load_mobile_obj(inputPath,unsupported);
        else
#endif
        model = Model::read_from_file(inputPath, &config, &substitutions,
                                      LoadStrategy::AddDefaultInstances | LoadStrategy::LoadModel |
                                      LoadStrategy::LoadConfig | LoadStrategy::LoadAuxiliary,&plates,&presets,
                                      nullptr,nullptr,nullptr,nullptr,nullptr,completeProject?0:nativePlateId);
    } catch (const std::exception& error) {
        const std::string detail = bbs_3mf_last_error();
        throw std::runtime_error(std::string(error.what()) + (detail.empty() ? std::string() : "; " + detail) +
            (inspection.is_object() && !inspection["blockedFeatures"].empty()?"; 3MF_FEATURES:"+inspection["blockedFeatures"].dump():std::string()));
    }
    if (model.objects.empty()) {
        const std::string detail = bbs_3mf_last_error();
        throw std::runtime_error("project contains no model objects: " + inputPath + (detail.empty() ? std::string() : "; " + detail) +
            (inspection.is_object() && !inspection["blockedFeatures"].empty()?"; 3MF_FEATURES:"+inspection["blockedFeatures"].dump():std::string()));
    }

    // Verify inspection and actual Native PlateData agree before any request
    // override. An override cannot erase malformed or dropped source semantics.
    if(sourceExtension==".3mf") {
        for(const auto& declared:inspection.at("plates")) {
            const auto id=declared.value("id",std::string());
            if(!completeProject && ((nativePlateId>0 && id!=selectedPlateId) || (nativePlateId==0 && plates.size()!=1))) continue;
            if(!declared.contains("validatedNativeProcess") && !declared.contains("validatedNativeSkirtStartAngle")) continue;
            const auto found=std::find_if(plates.begin(),plates.end(),[&](const auto* plate){
                return plate && std::to_string(plate->plate_index+1)==id;
            });
            if(found==plates.end()) throw std::runtime_error("PLATE_PROCESS_NATIVE_METADATA_MISSING");
            if(declared.contains("validatedNativeSkirtStartAngle")) {
                const auto* actual=(*found)->config.option<ConfigOptionFloat>("skirt_start_angle");
                if(!actual || !std::isfinite(actual->value) || actual->value!=declared.at("validatedNativeSkirtStartAngle").get<double>())
                    throw std::runtime_error("PLATE_NATIVE_SKIRT_START_ANGLE_INSPECTION_MISMATCH");
            }
            if(!declared.contains("validatedNativeProcess")) continue;
            for(auto it=declared.at("validatedNativeProcess").begin();it!=declared.at("validatedNativeProcess").end();++it) {
                const auto* actual=(*found)->config.option(it.key());
                if(!actual || actual->serialize()!=it.value().get<std::string>())
                    throw std::runtime_error("PLATE_PROCESS_NATIVE_INSPECTION_MISMATCH:"+it.key());
            }
        }
    }

    if(sourceExtension==".3mf") {
        // Check a sourced plate layer against its source profile before explicit
        // overrides. Native zero is serializable but is not an executable layer.
        const auto& sourcePlates=inspection.at("plates");
        // Physical limits require a profile actually present in the source.
        // Do not confuse missing source nozzle data with an invalid target.
        const bool sourceHasNozzleProfile=config.has("nozzle_diameter");
        for(const auto& plate:sourcePlates) {
            if(!plate.contains("validatedNativeProcess")) continue;
            DynamicPrintConfig sourcePlate=DynamicPrintConfig::full_print_config();
            sourcePlate.apply(config);
            for(auto it=plate.at("validatedNativeProcess").begin();it!=plate.at("validatedNativeProcess").end();++it)
                sourcePlate.apply(Slic3r::PlateProcess::parse(it.key(),it.value().get<std::string>()));
            // NAT-PLATE-SOURCE-PHYS-01: use Native semantic validation before
            // request overrides, for exactly the options carried by this plate.
            // In particular a 9mm literal is type-valid but cannot be used with
            // the source's real 0.4mm nozzle. A later 0.4mm override cannot erase it.
            for(const auto& invalid:sourcePlate.validate()) {
                if(!plate.at("validatedNativeProcess").contains(invalid.first)) continue;
                if(!sourceHasNozzleProfile && (invalid.first=="outer_wall_line_width" || invalid.first=="layer_height")) continue;
                throw std::runtime_error("PLATE_PROCESS_SOURCE_NATIVE_INVALID:"+invalid.first+":"+invalid.second);
            }
            if(!plate.at("validatedNativeProcess").contains("layer_height")) continue;
            const double layer=sourcePlate.opt_float("layer_height");
            const auto* diameters=sourcePlate.option<ConfigOptionFloats>("nozzle_diameter");
            const auto* minima=sourcePlate.option<ConfigOptionFloats>("min_layer_height");
            const auto* maxima=sourcePlate.option<ConfigOptionFloats>("max_layer_height");
            if(!std::isfinite(layer) || layer<=0 || !diameters || diameters->values.empty())
                throw std::runtime_error("PLATE_PROCESS_SOURCE_LAYER_INVALID");
            if(!sourceHasNozzleProfile) continue;
            for(size_t i=0;i<diameters->values.size();++i) {
                const double nozzle=diameters->values[i];
                const double minimum=minima && !minima->values.empty()?minima->values[std::min(i,minima->values.size()-1)]:nozzle*.1;
                const double maximum=maxima && !maxima->values.empty()?maxima->values[std::min(i,maxima->values.size()-1)]:nozzle*.7;
                if(!std::isfinite(nozzle) || nozzle<=0 || !std::isfinite(minimum) || !std::isfinite(maximum) ||
                   layer<std::max(.02,minimum) || layer>std::min(nozzle*.75,maximum>0?maximum:nozzle*.7))
                    throw std::runtime_error("PLATE_PROCESS_SOURCE_LAYER_OUT_OF_PROFILE");
            }
        }
    }
    // Preserve the root scope independently from an explicitly selected plate.
    sourceData->globalConfig=DynamicPrintConfig::full_print_config();
    sourceData->globalConfig.apply(config);
    // Single-plate settings are part of the original profile, before user
    // overrides. Multi-plate projects are inspected but never silently flattened.
    if(sourceExtension==".3mf" && plates.size()==1 && !completeProject) config.apply(plates.front()->config);
    if(sourceExtension==".3mf" && nativePlateId>0) {
        auto selected=std::find_if(plates.begin(),plates.end(),[&](const auto* plate){return plate && plate->plate_index==nativePlateId-1;});
        if(selected==plates.end()) throw std::runtime_error("SELECTED_PLATE_NATIVE_METADATA_MISSING");
        if(!completeProject) config.apply((*selected)->config);
        model.curr_plate_index=nativePlateId-1;
    }
    if(sourceExtension==".3mf") {
        if(!bbs_3mf_last_error().empty()) {
            Json feature{{"id","native_import_warning"},{"status","blocked"},{"path",inputPath},{"message",bbs_3mf_last_error()}};
            inspection["features"].push_back(feature);inspection["blockedFeatures"].push_back(feature);
        }
        for(const auto& key:substitutions.unrecogized_keys) {
            const bool retiredDisabled=key=="silent_mode" && std::any_of(inspection["features"].begin(),inspection["features"].end(),[](const Json& feature){return feature.at("id")=="retired_disabled_silent_mode";});
            if(retiredDisabled) continue;
            Json feature{{"id","unknown_import_setting:"+key},{"status","blocked"},{"path",inputPath},
                {"message","Native importer could not preserve this source setting"}};
            inspection["features"].push_back(feature);inspection["blockedFeatures"].push_back(feature);
        }
        for(const auto& changed:substitutions.substitutions) {
            Json feature{{"id","substituted_import_setting:"+(changed.opt_def?changed.opt_def->opt_key:std::string("unknown"))},
                {"status","blocked"},{"path",inputPath},{"message","Unknown source value was substituted; output is blocked"}};
            inspection["features"].push_back(feature);inspection["blockedFeatures"].push_back(feature);
        }
    }
    DynamicPrintConfig complete = DynamicPrintConfig::full_print_config();
    std::string extension=std::filesystem::u8path(inputPath).extension().u8string();
    std::transform(extension.begin(),extension.end(),extension.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    const bool offlinePreset=extension==".stl" || extension==".obj" || extension==".glb";
    if (offlinePreset) {
        // The generated bundle and catalog metadata have identical versioned sources.
        apply_config_overrides(complete, offline_presets()["devices"][1]["config"]);
    }
    complete.apply(config);
    config = std::move(complete);
    const Json sourceColors = colors_json(config);
    const Json sourceConfig = config_json(config);
    apply_config_overrides(config, configOverrides);
    apply_transforms(model, transforms);

    LoadedProject project{std::move(model), std::move(config), inputPath, sha256_file(inputPath), Json::object()};
    project.sourceConfig=sourceConfig;
    if(!texturedEvidence.is_null()){
        project.metadata["texturedSourceCandidate"]=texturedEvidence;
        project.metadata["texturedSource"]=texturedSource;
    }
    if(completeProject) {
        project.completeSource=std::move(sourceData);
        project.metadata["completeProject"]=true;
        project.metadata["projectScope"]="complete";
        project.metadata["nativePlates"]=Json::array();
        project.metadata["explicitPlateJournal"]=explicitPlateJournal;
        const bool sourcePlates=inspection.is_object()&&inspection.value("plateCount",0)>0;
        for(const auto* plate:project.completeSource->plates) {
            if(explicitPlateJournal&&!sourcePlates)continue;
            if(!plate) throw std::runtime_error("COMPLETE_PROJECT_PLATE_MISSING");
            if(plate->objects_and_instances.size()!=plate->source_object_instances.size())
                throw std::runtime_error("COMPLETE_PROJECT_PLATE_MEMBERSHIP_UNRESOLVED");
            Json members=Json::array();
            for(const auto& member:plate->objects_and_instances)
                members.push_back(Json{{"objectIndex",member.first},{"instanceIndex",member.second}});
            project.metadata["nativePlates"].push_back(Json{{"id",std::to_string(plate->plate_index+1)},
                {"plateIndex",plate->plate_index},{"name",plate->plate_name},{"locked",plate->locked},{"members",members},{"origin",sourcePlates?"source":"legacy-default"}});
        }
        if(project.metadata["nativePlates"].empty()&&!explicitPlateJournal) {
            Json members=Json::array();
            for(size_t oi=0;oi<project.model.objects.size();++oi)
                for(size_t ii=0;ii<project.model.objects[oi]->instances.size();++ii)
                    members.push_back(Json{{"objectIndex",oi},{"instanceIndex",ii}});
            project.metadata["nativePlates"].push_back(Json{{"id","1"},{"plateIndex",0},{"name",""},{"locked",false},{"members",members},{"origin","legacy-default"}});
        }
    }
    if (offlinePreset) {
        const Json catalog=offline_presets();
        project.metadata["basePreset"]=catalog["devices"][1];
        project.metadata["basePreset"]["version"]=catalog.at("version");
    }
    project.metadata["sourceInspectionVersion"]=1;
    project.metadata["unsupportedFeatures"] = unsupported;
    project.metadata["blockingFeatures"]=Json::array();
    project.metadata["unsupportedOutputFeatures"]=Json::array();
    for(const auto& id:unsupported) project.metadata["unsupportedOutputFeatures"].push_back(Json{{"id",id},{"status","requires_single_material"},{"path",inputPath},
        {"message","OBJ appearance is retained in the original source; geometry-only output requires explicit consent"},{"blocksAllOutputModes",false},{"requiresExplicitSingleMaterial",true}});
    if(!inspection.is_null()) {
        project.metadata["threeMfInspection"]=inspection;
        for(auto& feature:inspection["features"]) {
            const auto status=feature.value("status",std::string());
            feature["blocksAllOutputModes"]=status=="blocked";feature["requiresExplicitSingleMaterial"]=status=="requires_single_material";
            if(status=="blocked" || status=="requires_single_material") {
                project.metadata["unsupportedFeatures"].push_back(feature.at("id"));
                project.metadata["unsupportedOutputFeatures"].push_back(feature);
                if(status=="blocked") project.metadata["blockingFeatures"].push_back(feature);
            }
        }
        inspection["blockedFeatures"]=project.metadata["blockingFeatures"];
        project.metadata["threeMfInspection"]=inspection;
        project.metadata["plateCount"]=inspection["plateCount"];
        project.metadata["currentPlate"]=inspection["currentPlate"];
        if(nativePlateId>0) project.metadata["selectedPlateId"]=selectedPlateId;
        project.metadata["plates"]=inspection["plates"];
        project.metadata["previewCompleteness"]=inspection["blockedFeatures"].empty()?"native-model":"partial-unsupported-content";
    }
    project.metadata["sourceColors"] = sourceColors;
    project.metadata["workspaceRoot"] = workspaceRoot;
    project.metadata["transforms"] = transforms.is_null() ? Json::array() : transforms;
    project.metadata["sourceFormat"] = sourceExtension;
    if(project.completeSource) {
        Json plateConfigs=Json::object();
        for(const auto& item:project.metadata.at("nativePlates")) {
            const auto id=item.at("id").get<std::string>();
            plateConfigs[id]=Json::object();
            for(const auto* plate:project.completeSource->plates)
                if(plate && std::to_string(plate->plate_index+1)==id)plateConfigs[id]=config_json(plate->config);
        }
        std::set<std::string> writable;
        for(const auto key:Slic3r::PlateProcess::keys)writable.emplace(key);
        project.configScopes.emplace(config_json(project.config),plateConfigs,std::move(writable));
        const auto selected=project.metadata.value("selectedPlateId",std::string());
        if(!selected.empty())project.config=restore_effective_config(project.configScopes->effective(selected));
    }
    project.metadata["colors"] = colors_json(project.config);
    project.metadata["filamentMap"] = filament_map_json(project.config);
    initialize_instance_alias(project);
    apply_project_commands(project, projectCommands, check);
    if(project.metadata.contains("texturedSourceCandidate")){
        auto& candidate=project.metadata["texturedSourceCandidate"];
        candidate.erase("candidateSha256");candidate.erase("accepted");
        // Include actual final world bounds after every explicit placement,
        // scale and command. A previous acceptance cannot approve stale sizes.
        candidate["boundsMm"]=bounds_json(project.model.bounding_box_exact());
        candidate["candidateSha256"]=json_sha256(candidate);
        candidate["accepted"]=texturedSource.value("acceptedCandidateSha256",std::string())==candidate.at("candidateSha256");
    }
    if(completeProject&&!selectedPlateId.empty() && !project.metadata.contains("selectedPlateId")) {
        const auto& all=project.metadata.at("nativePlates");
        if(std::none_of(all.begin(),all.end(),[&](const Json& p){return p.at("id")==selectedPlateId;}))throw std::runtime_error("SELECTED_PLATE_NOT_FOUND");
        project.metadata["selectedPlateId"]=selectedPlateId;
        project.config=restore_effective_config(project.configScopes->effective(selectedPlateId));
    }
    for(const char* key:{"post_process","plugins","slicing_pipeline_plugin","print_plugin_config_overrides","printer_plugin_config_overrides","filament_plugin_config_overrides"}) {
        bool active=false;
        const ConfigOption* rawOption=project.config.option(key);
        if(const auto* scripts=dynamic_cast<const ConfigOptionStrings*>(rawOption)) {
            for(const auto& script:scripts->values) active=active||detail::ThreeMfScan::active(Json(script));
        } else if(const auto* script=dynamic_cast<const ConfigOptionString*>(rawOption)) active=detail::ThreeMfScan::active(Json(script->value));
        const std::string id=std::string("external_processing:")+key;
        bool explicitClear=configOverrides.is_object()&&configOverrides.contains(key);
        for(const auto& command:projectCommands)if(command.is_object()&&command.value("type",std::string())=="setParameters"&&
            command.value("scope",std::string("project"))=="project"&&command.value("values",Json::object()).contains(key))explicitClear=true;
        if(!active&&explicitClear) {
            bool removed=false;
            for(const auto* list:{"blockingFeatures","unsupportedOutputFeatures"}) {
                auto& features=project.metadata[list];
                features.erase(std::remove_if(features.begin(),features.end(),[&](const Json& feature){
                    const bool match=feature.value("id",std::string())==id&&detail::ThreeMfScan::lower(feature.value("path",std::string()))=="metadata/project_settings.config";
                    removed=removed||match;return match;
                }),features.end());
            }
            if(removed) {
                project.metadata["resolvedSourceFeatures"].push_back(Json{{"id",id},{"resolution","explicit-clear"},{"scope","project"}});
                const bool remains=std::any_of(project.metadata["blockingFeatures"].begin(),project.metadata["blockingFeatures"].end(),[&](const Json& f){return f.value("id",std::string())==id;});
                if(!remains) {auto& unsupported=project.metadata["unsupportedFeatures"];unsupported.erase(std::remove(unsupported.begin(),unsupported.end(),Json(id)),unsupported.end());}
            }
        }
        if(active && std::none_of(project.metadata["blockingFeatures"].begin(),project.metadata["blockingFeatures"].end(),[&](const Json& item){return item.value("id",std::string())==id;})) {
            Json feature{{"id",id},{"status","blocked"},{"path",inputPath},{"message","Android does not execute external scripts/Python plugins"},
                {"blocksAllOutputModes",true},{"requiresExplicitSingleMaterial",false}};
            project.metadata["unsupportedFeatures"].push_back(id);project.metadata["blockingFeatures"].push_back(feature);
            project.metadata["unsupportedOutputFeatures"].push_back(feature);
        }
    }
    return project;
}


Json offline_presets()
{
    // Function-local immutable data is safe for synchronous reads while a slice
    // owns global workerMutex. No source files, workspace, temp dirs or TBB calls.
    static const Json catalog=Json::parse(kOfflinePresetCatalog);
    return catalog;
}
Json print_volume(const DynamicPrintConfig& config)
{
    Json result{{"polygon",Json::array()},{"exclusions",Json::array()},{"height",0.0}};
    if (const auto* area=config.option<ConfigOptionPoints>("printable_area"))
        for (const auto& point:area->values) result["polygon"].push_back({point.x(),point.y()});
    if (const auto* excluded=config.option<ConfigOptionPoints>("bed_exclude_area"); excluded && excluded->values.size()>=3) {
        // The native bounds gate interprets each successive four points as an
        // independent rectangle, not one polygon joining unrelated exclusions.
        const size_t stride=excluded->values.size()%4==0?4:excluded->values.size();
        for(size_t first=0;first<excluded->values.size();first+=stride) {
            Json polygon=Json::array();
            for(size_t n=first;n<first+stride;++n) polygon.push_back({excluded->values[n].x(),excluded->values[n].y()});
            result["exclusions"].push_back(polygon);
        }
    }
    if (const auto* height=config.option<ConfigOptionFloat>("printable_height")) result["height"]=height->value;
    return result;
}
void validate_material_assignments(const LoadedProject& project)
{
    const auto* colors=project.config.option<ConfigOptionStrings>("filament_colour");
    const auto* density=project.config.option<ConfigOptionFloats>("filament_density");
    const auto* diameters=project.config.option<ConfigOptionFloats>("nozzle_diameter");
    const size_t slots=density?density->values.size():0;
    if(!slots || !colors || colors->values.size()!=slots) throw std::runtime_error("MATERIAL_REMAP_REQUIRED:palette/density slot mismatch");
    const auto* maps=project.config.option<ConfigOptionInts>("filament_map");
    if(maps && !maps->values.empty()) {
        if(maps->values.size()!=slots) throw std::runtime_error("MATERIAL_REMAP_REQUIRED:logical slot map mismatch");
        for(int physical:maps->values) if(physical<1 || !diameters || size_t(physical)>diameters->values.size())
            throw std::runtime_error("MATERIAL_REMAP_REQUIRED:physical tool out of range");
    }
    std::map<std::pair<size_t,size_t>,int> assignments;
    for(const auto& assignment:project.metadata.value("materialAssignments",Json::array()))
        assignments[{assignment.at("objectIndex").get<size_t>(),assignment.at("volumeIndex").get<size_t>()}]=assignment.at("filamentIndex").get<int>();
    for(const auto& assignment:assignments)
        if(assignment.second<0 || size_t(assignment.second)>=slots) throw std::runtime_error("MATERIAL_REMAP_REQUIRED:assigned slot out of range");
    const auto allMapped=[&assignments](const Slic3r::ModelObject& object,size_t oi) {
        bool any=false;for(size_t vi=0;vi<object.volumes.size();++vi) if(object.volumes[vi]->is_model_part()) {any=true;if(!assignments.count({oi,vi})) return false;}return any;
    };
    bool allPartsMapped=!project.model.objects.empty();
    for(size_t oi=0;oi<project.model.objects.size();++oi) allPartsMapped=allPartsMapped&&allMapped(*project.model.objects[oi],oi);
    // PrintObject/PrintRegion normalize invalid selectors to material 1. Reject
    // raw global/object/part/range values before Print::apply can hide them.
    const auto validateRoutes=[slots](const DynamicPrintConfig& config,const std::string& scope,bool baseExplicitlyRemapped=false) {
        for(const char* key:detail::material_selector_keys) {
            if(baseExplicitlyRemapped && std::string_view(key)=="extruder") continue;
            const auto* raw=config.option(key);if(!raw) continue;
            const auto* selector=dynamic_cast<const ConfigOptionInt*>(raw);
            if(!selector || selector->value<0 || size_t(selector->value)>slots)
                throw std::runtime_error("MATERIAL_ROUTE_OUT_OF_RANGE:"+scope+":"+key+" (0 inherits; logical slots="+std::to_string(slots)+")");
        }
    };
    validateRoutes(project.config,"global",allPartsMapped);
    for(size_t oi=0;oi<project.model.objects.size();++oi) {
        const auto* object=project.model.objects[oi];const std::string scope="object/"+std::to_string(oi);
        validateRoutes(object->config.get(),scope,allMapped(*object,oi));
        for(size_t vi=0;vi<object->volumes.size();++vi) validateRoutes(object->volumes[vi]->config.get(),scope+"/part/"+std::to_string(vi),object->volumes[vi]->is_model_part()&&assignments.count({oi,vi}));
        for(const auto& range:object->layer_config_ranges) validateRoutes(range.second.get(),scope+"/height-range");
    }

    // Scene palette size is not active material usage. Explicit per-part user
    // assignments replace paint only on the slicing copy; unused source colors
    // must stay visible and must not create false material index errors.
    for(size_t oi=0;oi<project.model.objects.size();++oi) {
        const auto* object=project.model.objects[oi];
        for(size_t vi=0;vi<object->volumes.size();++vi) {
            const auto* volume=object->volumes[vi]; if(!volume->is_model_part()) continue;
            if(assignments.count({oi,vi})) continue;
            const int logical=std::max(1,volume->extruder_id()>0?volume->extruder_id():object->config.extruder());
            if(size_t(logical)>slots) throw std::runtime_error("MATERIAL_REMAP_REQUIRED:part slot out of range");
            for(const auto state:TriangleSelector::extract_used_facet_states(volume->mmu_segmentation_facets.get_data()))
                if(int(state)>int(slots)) throw std::runtime_error("MATERIAL_REMAP_REQUIRED:painted slot out of range; explicitly reassign or consent to singleMaterial");
        }
    }
}

namespace {
Json common_parameter_metadata(bool full=false)
{
    Json result{{"version",full?"native-full-v1":"p1-common-v1"},{"parameters",Json::object()}};
    result.update(parameter_command_capabilities());
#ifdef ORCA_MOBILE_SLICING_SOURCE_COMMIT
    result["sourceCommit"]=ORCA_MOBILE_SLICING_SOURCE_COMMIT;
#endif
    // Schema references are the same pinned source used by the offline catalog.
    const Json catalog=offline_presets();
    for(const auto& source:catalog["sourceRefs"])
        if(source.at("path")=="src/libslic3r/PrintConfig.cpp") result["sourceRef"]=source;
    const auto type_name=[](ConfigOptionType type)->const char* {
        switch(type) {
        case coFloat:return "coFloat";case coFloats:return "coFloats";case coInt:return "coInt";case coInts:return "coInts";
        case coPercent:return "coPercent";case coPercents:return "coPercents";case coBool:return "coBool";case coBools:return "coBools";
        case coString:return "coString";case coStrings:return "coStrings";case coEnum:return "coEnum";case coEnums:return "coEnums";
        case coFloatOrPercent:return "coFloatOrPercent";case coFloatsOrPercents:return "coFloatsOrPercents";
        case coPoint:return "coPoint";case coPoints:return "coPoints";case coPoint3:return "coPoint3";
        case coPointsGroups:return "coPointsGroups";case coIntsGroups:return "coIntsGroups";default:return "nativeSerialized";
        }
    };
    DynamicPrintConfig schema; // Definition lookup only, no full-config clone or worker state.
    std::vector<std::string> keys={"layer_height","wall_loops","top_shell_layers","bottom_shell_layers","sparse_infill_density","enable_support",
        "support_type","support_threshold_angle","nozzle_diameter","nozzle_temperature","nozzle_temperature_initial_layer",
        "filament_density","filament_flow_ratio","inner_wall_acceleration","machine_max_acceleration_extruding","outer_wall_acceleration"};
    if(full) { keys.clear();for(const auto& definition:print_config_def.options) keys.push_back(definition.first); }
    static const auto objectKeys=PrintObjectConfig().keys(),partKeys=PrintRegionConfig().keys();
    for(const auto& key:keys) {
        const auto* definition=print_config_def.get(key);if(!definition) continue;
        const char* type=type_name(definition->type);if(!type) continue;
        Json item{{"key",key},{"type",type},{"typeId",int(definition->type)},{"nullable",definition->nullable},
            {"vector",!definition->is_scalar()},{"readonly",definition->readonly},{"sidetext",definition->sidetext},
            {"mode",int(definition->mode)},{"isCode",definition->is_code},
            {"editable",!definition->readonly},{"nativeValidationRequired",true},
            {"category",definition->category},{"tooltip",definition->tooltip},
            {"serialization","native"},{"multiline",definition->multiline||definition->is_code},
            {"dependencies",definition->ratio_over.empty()?Json::array():Json::array({definition->ratio_over})},
            {"dependencyCoverage","ratio_over_only"}};
        item["scopes"]=Json::array({"project"});
        if(std::find(objectKeys.begin(),objectKeys.end(),key)!=objectKeys.end() ||
           std::find(partKeys.begin(),partKeys.end(),key)!=partKeys.end()) item["scopes"].push_back("object");
        if(std::find(partKeys.begin(),partKeys.end(),key)!=partKeys.end()) item["scopes"].push_back("part");
        item["sdkWriteScopes"]=definition->readonly?Json::array():item["scopes"];
        if(std::set<std::string>{"curr_bed_type","print_sequence","first_layer_print_sequence","other_layers_print_sequence",
            "other_layers_print_sequence_nums","spiral_mode","imex_parallel_mode","imex_head_filament_map",
            "filament_map_mode","filament_map","filament_volume_map"}.count(key)) item["scopes"].push_back("plate");
        if(definition->is_code) item["validationPhase"]="native-slice";
        // Same explicit-mm rule as desktop Field.cpp. Percentage values use
        // the ordinary min/max; max_literal is not a percent limit.
        if((definition->type==coFloatOrPercent || definition->type==coFloatsOrPercents) &&
           definition->sidetext.rfind("mm ")!=std::string::npos) item["literalMax"]=definition->max_literal;
        if(std::set<std::string>{"post_process","plugins","slicing_pipeline_plugin","print_plugin_config_overrides",
            "printer_plugin_config_overrides","filament_plugin_config_overrides"}.count(key)) {
            item["platformWritePolicy"]="clear-only";
            item["platformRestriction"]="PORTABLE_EXTERNAL_PROCESSING_UNAVAILABLE";
        }
        if(!definition->label.empty()) item["label"]=definition->label;
        if(!definition->sidetext.empty()) item["unit"]=definition->sidetext;
        // FLT_MAX is the schema's unset-limit sentinel, not an invented edit limit.
        if(definition->min>-std::numeric_limits<float>::max()) item["min"]=definition->min;
        if(definition->max<std::numeric_limits<float>::max()) item["max"]=definition->max;
        if(!definition->ratio_over.empty()) item["ratioOver"]=definition->ratio_over;
        if(definition->nullable) item["nilToken"]="nil";
        if(!definition->enum_values.empty()) item["enumValues"]=definition->enum_values;
        if(!definition->enum_labels.empty()) item["enumLabels"]=definition->enum_labels;
        if(const auto* option=definition->default_value.get()) {
            item["defaultSerialized"]=serialized_option(schema,key,*option);
            if(definition->type==coEnum) item["default"]=item["defaultSerialized"];
            else if(const auto* values=dynamic_cast<const ConfigOptionVector<double>*>(option)) {
                Json array=Json::array();const auto* vector=dynamic_cast<const ConfigOptionVectorBase*>(option);
                for(size_t i=0;i<values->values.size();++i) array.push_back(vector->is_nil(i)?Json():Json(values->values[i]));
                item["default"]=array;
            } else if(const auto* values=dynamic_cast<const ConfigOptionVector<int>*>(option)) {
                Json array=Json::array();const auto* vector=dynamic_cast<const ConfigOptionVectorBase*>(option);
                for(size_t i=0;i<values->values.size();++i) array.push_back(vector->is_nil(i)?Json():Json(values->values[i]));
                item["default"]=array;
            } else if(const auto* values=dynamic_cast<const ConfigOptionVector<unsigned char>*>(option)) {
                Json array=Json::array();const auto* vector=dynamic_cast<const ConfigOptionVectorBase*>(option);
                for(size_t i=0;i<values->values.size();++i) array.push_back(vector->is_nil(i)?Json():Json(values->values[i]!=0));
                item["default"]=array;
            } else if(const auto* value=dynamic_cast<const ConfigOptionFloatOrPercent*>(option)) item["default"]=Json{{"value",value->value},{"percent",value->percent}};
            else if(const auto* value=dynamic_cast<const ConfigOptionSingle<double>*>(option)) item["default"]=value->value;
            else if(const auto* value=dynamic_cast<const ConfigOptionSingle<int>*>(option)) item["default"]=value->value;
            else if(const auto* value=dynamic_cast<const ConfigOptionSingle<bool>*>(option)) item["default"]=value->value;
            else if(const auto* value=dynamic_cast<const ConfigOptionSingle<std::string>*>(option)) item["default"]=value->value;
        }
        result["parameters"][key]=std::move(item);
    }
    return result;
}
Json source_material_options(const Json& original)
{
    Json options=Json::object();
    const Json catalog=offline_presets();
    for(const auto& material:catalog["materials"]) if(material.contains("config"))
        for(auto it=material["config"].begin();it!=material["config"].end();++it)
            if(original.contains(it.key())) options[it.key()]=original.at(it.key());
    for(const char* key:{"filament_colour","filament_map"})
        if(original.contains(key)) options[key]=original.at(key);
    return options;
}
}
Json project_presets(const Json& request)
{
    Json result=offline_presets();
    result["processes"]=Json::array();
    for(const auto* id:{"standard","fine","fast"})result["processes"].push_back(Json{{"id",id},{"kind","process"},{"algorithmVersion",SMART_SLICE_ALGORITHM_VERSION},{"nativeDerived",true}});
    result["parameterMetadata"]=common_parameter_metadata(request.value("parameterScope",std::string("common"))=="all");
    for(const char* group:{"devices","materials"}) {
        result[group][0]["available"]=false;
        result[group][0]["reason"]="Refresh this project to capture the original source profile before restoring it.";
    }
    if(!request.contains("sourceProfilePath") || !request["sourceProfilePath"].is_string() || request["sourceProfilePath"].get<std::string>().empty()) return result;
    const auto path=request.at("sourceProfilePath").get<std::string>();
    if(!request.contains("sourceProfileSha256") || file_sha256(path)!=request.at("sourceProfileSha256"))
        throw std::runtime_error("SOURCE_PROFILE_IDENTITY_MISMATCH");
    Json source; std::ifstream input(std::filesystem::u8path(path));
    if(!input) throw std::runtime_error("SOURCE_PROFILE_NOT_FOUND"); input>>source;
    if(source.value("schemaVersion",0)!=2 || !source.contains("config") || !source["config"].is_object() ||
       !request.contains("inputSha256") || source.at("inputSha256")!=request.at("inputSha256") ||
       source.at("configSha256")!=json_sha256(source.at("config"))) throw std::runtime_error("SOURCE_PROFILE_IDENTITY_MISMATCH");
    const Json refs=Json::array({Json{{"path",source.at("inputPath")},{"sha256",source.at("inputSha256")},{"hashFormat","binary"}}});
    for(const char* group:{"devices","materials"}) {
        auto& entry=result[group][0];entry["available"]=true;entry.erase("reason");entry["sourceRefs"]=refs;
        entry["config"]=std::string(group)=="devices"?source.at("config"):source_material_options(source.at("config"));
    }
    return result;
}

void apply_preset(LoadedProject& project,const std::string& kind,const std::string& presetId)
{
    if(kind!="device" && kind!="material") throw std::invalid_argument("PRESET_KIND_UNSUPPORTED");
    const Json catalog=offline_presets();
    const Json& entries=catalog.at(kind=="device"?"devices":"materials");
    auto match=std::find_if(entries.begin(),entries.end(),[&](const Json& item){return item.at("id")==presetId;});
    if(match==entries.end()) throw std::invalid_argument("PRESET_NOT_FOUND:"+presetId);
    if(project.configScopes)project.config=restore_effective_config(project.configScopes->root());
    Json provenance=match->value("sourceRefs",Json::array());
    if(kind=="device") {
        for(const auto* key:{"materialPresetId","materialPresetSourceRefs","materialPresetUnsupportedSourceOptions","processPresetId","processPresetSourceRefs","processPresetDerivation","processPresetCatalogVersion"})project.metadata.erase(key);
        if(project.metadata.contains("presetBaselines")) {project.metadata["presetBaselines"].erase("material");project.metadata["presetBaselines"].erase("process");}
        project.metadata["quality"]="standard";project.metadata["applyQualityPreset"]=false;
    }
    if(presetId=="source/current") {
        // Reload unchanged source; do not use the current overrides as a source.
        const auto source=load_project(project.inputPath,Json::object(),Json::array(),project.metadata.value("workspaceRoot",std::string()),Json::array(),{},{},Json::object(),true,true);
        if(kind=="device") project.config=source.config;
        else {
            const Json options=source_material_options(config_json(source.config));
            apply_config_overrides(project.config,options);
        }
        provenance=Json::array({Json{{"path",project.inputPath},{"sha256",project.inputSha256}}});
    } else if(kind=="device") {
        auto config=DynamicPrintConfig::full_print_config();
        apply_config_overrides(config,match->at("config"));
        project.config=std::move(config);
        // A real device reset replaces machine, material AND process. The UI
        // must confirm resetScopes; this is never silently applied as a rename.
        project.metadata["quality"]="standard";
        project.metadata["applyQualityPreset"]=false;
    } else {
        // This bundle replaces one logical slot set. Keep geometry/paint intact.
        // Existing nonzero assignments must be remapped explicitly, not clamped.
        apply_config_overrides(project.config,match->at("config"));
    }
    if(presetId!="source/current" && !(kind=="device" && presetId=="honor/forge-6-head-0.4")) {
        // The generated material is a one-slot profile; preserve a usable source
        // color for this slot, while scene/sourceColors remains the original set.
        const auto source=project.metadata.value("sourceColors",Json::array());
        project.config.set_key_value("filament_colour",new ConfigOptionStrings({source.empty()?"#FFFFFF":source.front().get<std::string>()}));
        int physical=1;
        if(kind=="material") if(const auto* maps=project.config.option<ConfigOptionInts>("filament_map"); maps && !maps->values.empty()) physical=maps->values.front();
        project.config.set_key_value("filament_map",new ConfigOptionInts({physical}));
    }
    if(kind=="device" && presetId=="honor/forge-6-head-0.4") {
        // The preset describes six tools, not six known loaded spool colors.
        // Keep the source display color as an unconfirmed placeholder; the
        // manufacturing helper requires explicit per-slot actual bindings.
        const auto source=project.metadata.value("sourceColors",Json::array());
        const std::string display=source.empty()?"#FFFFFF":source.front().get<std::string>();
        project.config.set_key_value("filament_colour",new ConfigOptionStrings(std::vector<std::string>(6,display)));
        project.metadata["actualFilamentLoadingVerified"]=false;
    }
    // Retain user consent across a profile reset, but never manufacture it.
    if(project.metadata.value("outputMode",std::string())=="singleMaterial") project.config.set("enable_prime_tower",false,true);
    if(project.configScopes) {
        project.configScopes->replace_root(config_json(project.config));
        project.config=restore_effective_config(project.configScopes->effective(project.metadata.value("selectedPlateId",std::string())));
    }
    validate_material_assignments(project);
    project.metadata[kind+"PresetId"]=presetId;
    project.metadata[kind+"PresetSourceRefs"]=provenance;
    project.metadata[kind+"PresetUnsupportedSourceOptions"]=match->value("unsupportedSourceOptions",Json::object());
    project.metadata["colors"]=colors_json(project.config);
    project.metadata["filamentMap"]=filament_map_json(project.config);
    project.metadata["presetCatalogVersion"]=catalog.at("version");
    project.metadata["executeEffectiveConfig"]=false;
    project.metadata["presetBaselines"][kind]=kind=="material"?source_material_options(config_json(project.config)):config_json(project.config);
}
Json orientation_preview(LoadedProject& temporary,const Json& request)
{
    const int oi=static_cast<int>(checked_json_integer(request.value("objectIndex",Json(0)),0,INT_MAX,"COMMAND_OBJECT_NOT_FOUND")), ii=static_cast<int>(checked_json_integer(request.value("instanceIndex",Json(0)),0,INT_MAX,"COMMAND_INSTANCE_NOT_FOUND"));
    if(oi<0 || size_t(oi)>=temporary.model.objects.size()) throw std::out_of_range("COMMAND_OBJECT_NOT_FOUND");
    auto& object=*temporary.model.objects[oi];
    if(ii<0 || size_t(ii)>=object.instances.size()) throw std::out_of_range("COMMAND_INSTANCE_NOT_FOUND");
    auto* instance=object.instances[ii];
    const Vec3d originalRotation=instance->get_rotation(), originalOffset=instance->get_offset();
    Json candidates=Json::array();
    const std::array<const char*,6> labels{{"Object +Z up","Object +Y up","Object -Y up","Object -Z up","Object -X up","Object +X up"}};
    size_t lowest=0;bool hasValid=false;
    for(size_t n=0;n<cardinal_rotations().size();++n) {
        instance->set_rotation(originalRotation);instance->set_offset(originalOffset);object.invalidate_bounding_box();
        Json command{{"type","orient"},{"objectIndex",oi},{"instanceIndex",ii},{"candidateIndex",n}};
        Json candidate{{"index",n},{"label",labels[n]},{"command",command},{"valid",false}};
        try {
            orient_instance(object,size_t(ii),command,temporary.config);
            validate_project_bounds(temporary);
            candidate["valid"]=true;
        } catch(const std::exception& error) {candidate["error"]=error.what();}
        const double height=object.instance_bounding_box(ii).size().z();candidate["height"]=height;
        candidates.push_back(candidate);
        if(candidate["valid"].get<bool>() && (!hasValid||height<candidates[lowest]["height"].get<double>()-1e-6)) {
            lowest=n;hasValid=true;
        }
    }
    instance->set_rotation(originalRotation);instance->set_offset(originalOffset);object.invalidate_bounding_box();
    int selected=-1;Json command;
    if(request.contains("normal")) command=Json{{"type","faceOrient"},{"objectIndex",oi},{"instanceIndex",ii},{"normal",request.at("normal")}};
    else {
        selected=request.value("candidateIndex",hasValid?int(lowest):-1);
        if(selected<0) throw std::runtime_error("NO_VALID_ORIENTATION");
        if(selected>=int(candidates.size())) throw std::out_of_range("ORIENTATION_CANDIDATE_NOT_FOUND");
        if(!candidates[size_t(selected)]["valid"].get<bool>()) throw std::runtime_error(candidates[size_t(selected)]["error"].get<std::string>());
        command=candidates[size_t(selected)]["command"];
    }
    orient_instance(object,size_t(ii),command,temporary.config);
    validate_project_bounds(temporary);
    Json commands=temporary.metadata.value("projectCommands",Json::array()); commands.push_back(command);
    temporary.metadata["projectCommands"]=commands;
    return Json{{"projectId",temporary.metadata.value("projectId",Json())},{"sourceRevision",temporary.metadata.value("revision",Json())},
        {"inputSha256",temporary.inputSha256},{"candidates",candidates},{"selectedIndex",selected},{"command",command}};
}
Json filament_cost(const DynamicPrintConfig& config,const Json& volumePerFilament,const std::string& currency)
{
    const auto* densities=config.option<ConfigOptionFloats>("filament_density");
    const auto* prices=config.option<ConfigOptionFloats>("filament_cost");
    bool missingPrice=false; double amount=0;
    for(auto usage=volumePerFilament.begin();usage!=volumePerFilament.end();++usage) {
        const size_t index=std::stoull(usage.key()); const double volume=usage.value().get<double>();
        if(!std::isfinite(volume) || volume<0) throw std::invalid_argument("INVALID_FILAMENT_USAGE");
        if(volume==0) continue;
        if(!densities || index>=densities->values.size() || !std::isfinite(densities->values[index]) || densities->values[index]<=0)
            throw std::runtime_error("FILAMENT_DENSITY_REQUIRED_FOR_COST");
        if(!prices || index>=prices->values.size() || !std::isfinite(prices->values[index]) || prices->values[index]<=0) {missingPrice=true;continue;}
        // mm3 * (g/cm3) / 1e6 = kg; prices are configured currency/kg.
        amount+=volume*densities->values[index]*prices->values[index]/1000000.0;
    }
    Json result{{"costStatus",missingPrice?(currency.empty()?"missing_price_and_currency":"missing_price"):(currency.empty()?"missing_currency":"estimated")}};
    if(!currency.empty()) result["costCurrency"]=currency;
    if(!missingPrice) result["filamentCost"]=amount;
    return result;
}

Json config_json(const DynamicPrintConfig& config)
{
    Json result = Json::object();
    for (const auto& key : config.keys()) {
        if (const ConfigOption* option = config.option(key))
            result[key] = serialized_option(config,key,*option);
    }
    return result;
}

DynamicPrintConfig restore_effective_config(const Json& serialized)
{
    if(!serialized.is_object() || serialized.empty())throw std::invalid_argument("SOURCE_EFFECTIVE_CONFIG_REQUIRED");
    // A source-plan receipt is a complete config_json output. Missing static
    // fields cannot turn a partial patch into an authoritative execution image.
    for(const auto& key:DynamicPrintConfig::full_print_config().keys())
        if(!serialized.contains(key))throw std::invalid_argument("SOURCE_EFFECTIVE_CONFIG_INCOMPLETE:"+key);
    DynamicPrintConfig restored;
    for(auto it=serialized.begin();it!=serialized.end();++it) {
        if(!it.value().is_string())throw std::invalid_argument("SOURCE_EFFECTIVE_CONFIG_NOT_SERIALIZED:"+it.key());
        const auto* definition=print_config_def.get(it.key());
        if(!definition || !definition->shortcut.empty())throw std::invalid_argument("SOURCE_EFFECTIVE_CONFIG_KEY_INVALID:"+it.key());
        ConfigOption* option=restored.option(it.key(),true);
        if(!option)throw std::invalid_argument("SOURCE_EFFECTIVE_CONFIG_KEY_INVALID:"+it.key());
        if(option->type()==coEnum || option->type()==coEnums) {
            restored.set_key_value(it.key(),enum_option_with_definition(restored,it.key(),*option).release());
            option=restored.option(it.key());
        }
        // deserialize() is the actual concrete ConfigOption parser. Calling
        // ConfigBase::set_deserialize here would migrate canonical option text
        // a second time (for example Normal -> Standard inside variant names).
        detail::restore_typed_option(*option,it.value().get<std::string>());
    }
    if(config_json(restored)!=serialized)throw std::runtime_error("SOURCE_EFFECTIVE_CONFIG_READBACK_MISMATCH");
    return restored;
}

Json describe_project(const LoadedProject& project)
{
    size_t vertices = 0;
    size_t triangles = 0;
    for (const ModelObject* object : project.model.objects) {
        for (const ModelVolume* volume : object->volumes) {
            if (!volume->is_model_part())
                continue;
            vertices += volume->mesh().its.vertices.size();
            triangles += volume->mesh().its.indices.size();
        }
    }

    Json result = project.metadata.is_object() ? project.metadata : Json::object();
    result["schemaVersion"] = 2;
    if(result.contains("nativePlates"))result["plateCount"]=result["nativePlates"].size();
    result["effectiveConfigSha256"]=json_sha256(config_json(project.config));
    result["presetUserDifferences"]=Json::object();
    const Json baselines=result.value("presetBaselines",Json::object());
    for(const auto& baseline:baselines.items()) {
        Json changes=Json::object();const auto current=config_json(project.config);
        for(const auto& item:baseline.value().items())if(current.contains(item.key())&&current.at(item.key())!=item.value())
            changes[item.key()]=Json{{"preset",item.value()},{"current",current.at(item.key())}};
        result["presetUserDifferences"][baseline.key()]=changes;
    }
    result["inputPath"] = project.inputPath;
    result["inputSha256"] = project.inputSha256;
    result["name"] = project.model.objects.empty() ? std::filesystem::u8path(project.inputPath).stem().u8string()
                                                    : project.model.objects.front()->name;
    result["model"] = Json{{"vertices", vertices}, {"triangles", triangles},
                            {"bounds", bounds_json(project.model.bounding_box_exact())},
                            {"colors", project.metadata.value("sourceColors",colors_json(project.config))},
                            {"filamentMap", filament_map_json(project.config)}};
    result["objects"] = Json::array();
    for (size_t oi = 0; oi < project.model.objects.size(); ++oi) {
        const auto* object = project.model.objects[oi];
        Json item{{"objectId", "object-" + std::to_string(oi)}, {"objectIndex", oi},
                  {"config",config_json(object->config.get())},
                  {"name", object->name}, {"bounds", bounds_json(object->bounding_box_exact())},
                  {"parts", Json::array()}, {"instances", Json::array()}, {"config",config_json(object->config.get())}};
        for (size_t vi = 0; vi < object->volumes.size(); ++vi) {
            const auto* volume = object->volumes[vi];
            item["parts"].push_back(Json{{"volumeIndex", vi}, {"name", volume->name},
                {"partId","object-"+std::to_string(oi)+"-part-"+std::to_string(vi)},
                {"material", volume->extruder_id()}, {"isModelPart", volume->is_model_part()}, {"config",config_json(volume->config.get())},
                {"painted", !volume->mmu_segmentation_facets.empty()},
                {"bounds", bounds_json(volume->mesh().transformed_bounding_box(volume->get_matrix()))},{"boundsSpace","object"}});
        }
        for (size_t ii = 0; ii < object->instances.size(); ++ii) {
            const auto* instance = object->instances[ii];
            auto vector_json = [](const Vec3d& v) { return Json::array({v.x(),v.y(),v.z()}); };
            item["instances"].push_back(Json{{"instanceIndex", ii},
                {"instanceId", "object-" + std::to_string(oi) + "-instance-" + std::to_string(ii)},
                {"translation", vector_json(instance->get_offset())},
                {"rotation", vector_json(instance->get_rotation())},
                {"scale", vector_json(instance->get_scaling_factor())},
                {"bounds", bounds_json(object->instance_bounding_box(ii))}});
        }
        result["objects"].push_back(std::move(item));
    }
    result["printVolume"] = print_volume(project.config);
    result["config"] = config_json(project.config);
    result["configSha256"] = json_sha256(result["config"]);
    if (!result.contains("transforms"))
        result["transforms"] = Json::array();
    return result;
}

Json write_scene(const LoadedProject& project, const std::string& outputPath)
{
    if (outputPath.empty())
        throw std::invalid_argument("outputPath is empty");
    // SC01 renders the current logical material palette. Original colors stay
    // in sourceColors metadata for provenance; they cannot override edits or
    // an explicit host material palette used by the same manufacturing job.
    const Json colors = colors_json(project.config);
    const size_t palette_count = std::max<size_t>(1, colors.size());
    std::vector<std::array<std::uint8_t, 4>> palette;
    palette.reserve(palette_count);
    for (const auto& color : colors)
        palette.push_back(parse_color(color.get<std::string>()));
    while (palette.size() < palette_count)
        palette.push_back({255, 255, 255, 255});

    std::vector<stl_vertex> vertices;
    std::vector<stl_triangle_vertex_indices> triangles;
    std::vector<std::uint16_t> face_palettes;
    std::vector<std::uint32_t> canonical_faces;
    Json ranges=Json::array();
    for (size_t oi=0;oi<project.model.objects.size();++oi) {
        const ModelObject* object=project.model.objects[oi];
        const size_t instance_count = object->instances.empty() ? 1 : object->instances.size();
        for (size_t ii = 0; ii < instance_count; ++ii) {
            const Transform3d instance_matrix = object->instances.empty() ? Transform3d::Identity() : object->instances[ii]->get_matrix();
            for (size_t vi=0;vi<object->volumes.size();++vi) {
                const ModelVolume* volume=object->volumes[vi];
                if (!volume->is_model_part())
                    continue;
                const size_t firstTriangle=triangles.size();
                std::string plateId=project.metadata.value("selectedPlateId",std::string());
                size_t memberships=0;
                for(const auto& plate:project.metadata.value("nativePlates",Json::array()))if(plate.value("origin",std::string("source"))!="legacy-default")for(const auto& member:plate.at("members"))
                    if(member.at("objectIndex")==oi&&member.at("instanceIndex")==ii) {plateId=plate.at("id").get<std::string>();++memberships;}
                if(memberships>1)throw std::runtime_error("SCENE_PLATE_MEMBERSHIP_AMBIGUOUS");
                const Transform3d matrix = instance_matrix * volume->get_matrix();
                const bool reverseWinding=matrix.linear().determinant()<0;
                const int defaultMaterial=std::max(1,volume->extruder_id());
                auto append_mesh = [&](const indexed_triangle_set& mesh, size_t color, const std::vector<int>* origins=nullptr) {
                    if(origins && origins->size()!=mesh.indices.size())throw std::runtime_error("SCENE_FACE_MAPPING_INVALID");
                    if (mesh.vertices.size()>UINT32_MAX-vertices.size() || mesh.indices.size()>UINT32_MAX-triangles.size())
                        throw std::overflow_error("SCENE_TOO_LARGE");
                    const uint32_t vertex_offset=static_cast<uint32_t>(vertices.size());
                    for (const auto& vertex:mesh.vertices) {
                        const Vec3d transformed=matrix*vertex.cast<double>();
                        vertices.emplace_back(transformed.cast<float>());
                    }
                    size_t faceIndex=0;
                    for (const auto& triangle:mesh.indices) {
                        const auto sourceFace=origins?origins->at(faceIndex):int(faceIndex);
                        if(sourceFace<0 || size_t(sourceFace)>=volume->mesh().its.indices.size())throw std::runtime_error("SCENE_FACE_MAPPING_INVALID");
                        stl_triangle_vertex_indices output_triangle;
                        output_triangle << static_cast<int>(triangle[0]+vertex_offset),static_cast<int>(triangle[1]+vertex_offset),static_cast<int>(triangle[2]+vertex_offset);
                        // A reflection reverses geometric winding. Restore the
                        // outward normal used by GPU picking without touching
                        // source meshes, painted leaf identity or face palettes.
                        if(reverseWinding) std::swap(output_triangle[1],output_triangle[2]);
                        triangles.push_back(output_triangle);
                        face_palettes.push_back(static_cast<uint16_t>(std::min(color,palette_count-1)));
                        canonical_faces.push_back(uint32_t(sourceFace));++faceIndex;
                    }
                };
                if (volume->mmu_segmentation_facets.empty()) {
                    append_mesh(volume->mesh().its,size_t(defaultMaterial-1));
                } else {
                    // Render the real painted leaf triangles, including split
                    // facets. Matching painted leaves back to original vertices
                    // silently lost partial-face colors. Source mesh stays intact.
                    TriangleSelector selector(volume->mesh());
                    selector.deserialize(volume->mmu_segmentation_facets.get_data(),false);
                    auto states=TriangleSelector::extract_used_facet_states(volume->mmu_segmentation_facets.get_data());
                    states.push_back(EnforcerBlockerType::NONE);
                    std::sort(states.begin(),states.end());states.erase(std::unique(states.begin(),states.end()),states.end());
                    for(const auto state:states) {
                        std::vector<int> origins;
                        auto group=selector.get_facets_strict(state,&origins);
                        if(!group.indices.empty())append_mesh(group,int(state)==0?size_t(defaultMaterial-1):size_t(int(state)-1),&origins);
                    }
                }
                if (triangles.size()>firstTriangle) ranges.push_back(Json{{"firstTriangle",firstTriangle},
                    {"triangleCount",triangles.size()-firstTriangle},{"objectIndex",oi},{"instanceIndex",ii},{"volumeIndex",vi},
                    {"objectId","object-"+std::to_string(oi)},
                    {"partId","object-"+std::to_string(oi)+"-part-"+std::to_string(vi)},
                    {"instanceId","object-"+std::to_string(oi)+"-instance-"+std::to_string(ii)},
                    {"entityId","object-"+std::to_string(oi)+"-part-"+std::to_string(vi)+"-instance-"+std::to_string(ii)},
                    {"plateId",memberships?Json(plateId):Json()}, {"plateAssignment",memberships?"assigned":"unassigned"},
                    {"canonicalTriangleCount",volume->mesh().its.indices.size()},
                    {"canonicalFaceMapping",true},
                    {"bounds",bounds_json(volume->mesh().transformed_bounding_box(matrix))},{"boundsSpace","world"}});
            }
        }
    }
    if (vertices.size() > std::numeric_limits<std::uint32_t>::max() || triangles.size() > std::numeric_limits<std::uint32_t>::max())
        throw std::overflow_error("scene exceeds ORCASC01 uint32 limits");

    const std::filesystem::path path = std::filesystem::u8path(outputPath);
    if (path.has_parent_path())
        std::filesystem::create_directories(path.parent_path());
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        throw std::runtime_error("cannot create scene: " + outputPath);
    const char magic[8] = {'O', 'R', 'C', 'A', 'S', 'C', '0', '1'};
    output.write(magic, sizeof(magic));
    const std::uint32_t vertex_count = static_cast<std::uint32_t>(vertices.size());
    const std::uint32_t triangle_count = static_cast<std::uint32_t>(triangles.size());
    const std::uint32_t palette_size = static_cast<std::uint32_t>(palette.size());
    const std::uint32_t flags = 1u;
    const std::uint64_t reserved = 0;
    output.write(reinterpret_cast<const char*>(&vertex_count), sizeof(vertex_count));
    output.write(reinterpret_cast<const char*>(&triangle_count), sizeof(triangle_count));
    output.write(reinterpret_cast<const char*>(&palette_size), sizeof(palette_size));
    output.write(reinterpret_cast<const char*>(&flags), sizeof(flags));
    output.write(reinterpret_cast<const char*>(&reserved), sizeof(reserved));
    for (const auto& vertex : vertices)
        output.write(reinterpret_cast<const char*>(vertex.data()), sizeof(float) * 3);
    for (const auto& triangle : triangles)
        output.write(reinterpret_cast<const char*>(triangle.data()), sizeof(std::uint32_t) * 3);
    for (const std::uint16_t value : face_palettes)
        output.write(reinterpret_cast<const char*>(&value), sizeof(value));
    for (const auto& color : palette)
        output.write(reinterpret_cast<const char*>(color.data()), color.size());
    if (!output)
        throw std::runtime_error("cannot write scene: " + outputPath);
    output.close();
    const auto mapPath=outputPath+".faces";
    require_distinct_project_output(project.inputPath,mapPath);
    std::ofstream mapping(std::filesystem::u8path(mapPath),std::ios::binary|std::ios::trunc);
    mapping.write("ORCAFM01",8);
    const auto little=[&](uint64_t value,int bytes){for(int i=0;i<bytes;++i){const char byte=char((value>>(8*i))&255);mapping.write(&byte,1);}};
    little(canonical_faces.size(),8);
    for(const auto face:canonical_faces)little(face,4);
    mapping.close();if(!mapping)throw std::runtime_error("SCENE_FACE_MAPPING_WRITE_FAILED");

    return Json{{"scenePath", outputPath}, {"vertexCount", vertex_count}, {"triangleCount", triangle_count},
                {"paletteCount", palette_size}, {"flags", flags}, {"bounds", bounds_json(project.model.bounding_box_exact())},
                {"sceneRanges",ranges},{"printVolume",print_volume(project.config)},
                {"canonicalFaceMapping",Json{{"path",mapPath},{"sha256",file_sha256(mapPath)},
                    {"format","ORCAFM01"},{"entryCount",canonical_faces.size()},{"complete",true}}}};
}


std::string file_sha256(const std::string& path) { return sha256_file(path); }
std::string json_sha256(const Json& value)
{
    const std::string text = value.dump();
    Sha256Digest digest;
    if (!digest.update(text.data(), text.size())) throw std::runtime_error("HASH_FAILED");
    const auto result = digest.final_hex();
    if (result.empty()) throw std::runtime_error("HASH_FAILED");
    return result;
}

int64_t checked_json_integer(const Json& value,int64_t minimum,int64_t maximum,const char* error)
{
    if(minimum>maximum||!value.is_number_integer())throw std::invalid_argument(error);
    if(value.is_number_unsigned()) {
        const auto number=value.get<uint64_t>();
        if(maximum<0||number>uint64_t(maximum)||(minimum>0&&number<uint64_t(minimum)))throw std::invalid_argument(error);
        return static_cast<int64_t>(number);
    }
    const auto number=value.get<int64_t>();
    if(number<minimum||number>maximum)throw std::invalid_argument(error);
    return number;
}

void apply_config_overrides(DynamicPrintConfig& config, const Json& overrides)
{
    if (overrides.is_null()) return;
    if (!overrides.is_object()) throw std::invalid_argument("CONFIG_MUST_BE_OBJECT");
    ConfigSubstitutionContext substitutions{ForwardCompatibilitySubstitutionRule::Disable};
    for (auto it = overrides.begin(); it != overrides.end(); ++it) {
        const auto* definition=print_config_def.get(it.key());
        if(definition && definition->type==coStrings && it.value().is_array()) {
            // Native string vectors use escaped semicolon serialization, not
            // numeric comma-vector syntax. Preserve structured JSON values.
            config.set_key_value(it.key(),new ConfigOptionStrings(it.value().get<std::vector<std::string>>()));
            continue;
        }
        const std::string value=native_value(it.value());
        const bool physicalVariant=it.key()=="extruder_type" || it.key()=="nozzle_volume_type";
        if (physicalVariant && it.value().is_array() && it.value().empty())
            throw std::invalid_argument("EMPTY_EXTRUDER_VARIANT:"+it.key());
        // Preserve concrete option types for an unchanged serialized snapshot.
        // Re-deserializing optional empty enum vectors can create generic options
        // where legacy Print code expects an absent/typed variant column.
        const ConfigOption* existing=config.option(it.key());
        if (existing && serialized_option(config,it.key(),*existing)==value) continue;
        if (physicalVariant && value.empty()) throw std::invalid_argument("EMPTY_EXTRUDER_VARIANT:"+it.key());
        if (!config.option(it.key(), true)) throw std::invalid_argument("UNKNOWN_CONFIG:" + it.key());
        if (const ConfigOption* target=config.option(it.key()); target && (target->type()==coEnum || target->type()==coEnums))
            config.set_key_value(it.key(),enum_option_with_definition(config,it.key(),*target).release());
        config.set_deserialize(it.key(), value, substitutions);
    }
}

void bind_config_enum_definitions(DynamicPrintConfig& config)
{
    for(const auto& key:config.keys())if(const auto* option=config.option(key);option&&(option->type()==coEnum||option->type()==coEnums))
        config.set_key_value(key,enum_option_with_definition(config,key,*option).release());
}

void validate_parameter_patch(const Json& values,const std::string& scope)
{
    DynamicPrintConfig candidate;
    apply_parameter_patch(candidate,values,scope);
}

namespace {
void place_on_bed(ModelObject& object, size_t ii)
{
    const auto bounds = object.instance_bounding_box(ii);
    auto* instance = object.instances.at(ii);
    Vec3d offset = instance->get_offset();
    offset.z() -= bounds.min.z();
    instance->set_offset(offset);
    object.invalidate_bounding_box();
}


const std::array<Vec3d,6>& cardinal_rotations()
{
    constexpr double pi=3.14159265358979323846;
    static const std::array<Vec3d,6> rotations{{{0,0,0},{pi/2,0,0},{-pi/2,0,0},{pi,0,0},{0,pi/2,0},{0,-pi/2,0}}};
    return rotations;
}
void orient_instance(ModelObject& object,size_t ii,const Json& command,const DynamicPrintConfig& config)
{
    auto* instance=object.instances.at(ii);
    const Vec3d originalCenter=object.instance_bounding_box(ii).center();
    if (command.value("type",std::string())=="faceOrient") {
        const Vec3d normal=json_vec3(command.at("normal"),Vec3d::Zero());
        if (!normal.allFinite() || normal.norm()<1e-9) throw std::invalid_argument("INVALID_FACE_NORMAL");
        // The picked normal is already in WORLD space. Pre-multiply the current
        // rotation, preserving nonuniform scale/mirror and the selected instance.
        const Matrix3d delta=Eigen::Quaterniond::FromTwoVectors(normal.normalized(),-Vec3d::UnitZ()).toRotationMatrix();
        const Matrix3d current=instance->get_transformation().get_rotation_matrix().linear();
        const Vec3d zyx=(delta*current).eulerAngles(2,1,0);
        instance->set_rotation(Vec3d(zyx.z(),zyx.y(),zyx.x()));
    } else {
        const auto& rotations=cardinal_rotations();
        int selected=static_cast<int>(checked_json_integer(command.value("candidateIndex",Json(-1)),-1,INT_MAX,"ORIENTATION_CANDIDATE_INVALID"));
        if (selected<-1 || selected>=int(rotations.size())) throw std::out_of_range("ORIENTATION_CANDIDATE_NOT_FOUND");
        if (selected<0) {
            double height=std::numeric_limits<double>::infinity();
            for (size_t n=0;n<rotations.size();++n) {
                instance->set_rotation(rotations[n]); object.invalidate_bounding_box();
                const double z=object.instance_bounding_box(ii).size().z();
                if(z<height-1e-6) {height=z;selected=int(n);}
            }
        }
        instance->set_rotation(rotations.at(size_t(selected)));
    }
    object.invalidate_bounding_box();
    const Vec3d rotatedCenter=object.instance_bounding_box(ii).center();
    Vec3d offset=instance->get_offset();
    offset.x()+=originalCenter.x()-rotatedCenter.x();
    offset.y()+=originalCenter.y()-rotatedCenter.y();
    instance->set_offset(offset);object.invalidate_bounding_box();place_on_bed(object,ii);
    // Preserve the user's center whenever possible. On a rectangular bed,
    // clamping the final footprint applies the minimum necessary XY translation.
    // Nonrectangular beds/exclusions remain subject to the existing bounds gate.
    if(const auto* bed=config.option<ConfigOptionPoints>("printable_area");bed && bed->values.size()==4) {
        Vec2d lo=bed->values.front(),hi=lo;
        for(const auto& point:bed->values) {lo=lo.cwiseMin(point);hi=hi.cwiseMax(point);}
        std::set<int> corners;
        bool rectangle=(hi-lo).minCoeff()>0;
        for(size_t n=0;n<4;++n) {
            const auto& point=bed->values[n];const auto edge=bed->values[(n+1)%4]-point;
            const bool xLow=std::abs(point.x()-lo.x())<1e-9,xHigh=std::abs(point.x()-hi.x())<1e-9;
            const bool yLow=std::abs(point.y()-lo.y())<1e-9,yHigh=std::abs(point.y()-hi.y())<1e-9;
            rectangle=rectangle && (xLow||xHigh) && (yLow||yHigh) && (std::abs(edge.x())<1e-9||std::abs(edge.y())<1e-9);
            corners.insert((xHigh?1:0)+(yHigh?2:0));
        }
        if(rectangle && corners.size()==4) {
            const auto bounds=object.instance_bounding_box(ii);offset=instance->get_offset();
            for(int axis=0;axis<2;++axis) {
                const double size=bounds.size()[axis];
                if(size>hi[axis]-lo[axis]+1e-9) throw std::runtime_error("ORIENTATION_DOES_NOT_FIT_PRINTABLE_AREA");
                const double target=std::clamp(bounds.min[axis],lo[axis],std::max(lo[axis],hi[axis]-size));
                offset[axis]+=target-bounds.min[axis];
            }
            instance->set_offset(offset);object.invalidate_bounding_box();
        }
    }
}

bool inside_polygon(const Vec2d& p, const Pointfs& polygon)
{
    bool inside = false;
    if (polygon.size() < 3) return false;
    for (size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        const auto& a = polygon[i]; const auto& b = polygon[j];
        const Vec2d ab = b-a, ap = p-a;
        const double cross = ab.x()*ap.y()-ab.y()*ap.x();
        if (std::abs(cross) < 1e-6 && ap.dot(ab) >= -1e-6 && ap.dot(ab) <= ab.squaredNorm()+1e-6) return true;
        if ((a.y() > p.y()) != (b.y() > p.y()) &&
            p.x() < (b.x()-a.x())*(p.y()-a.y())/(b.y()-a.y())+a.x()) inside = !inside;
    }
    return inside;
}

void arrange_project(LoadedProject& project, double gap)
{
    const auto* bed = project.config.option<ConfigOptionPoints>("printable_area");
    if (!bed || bed->values.size() < 3 || !std::isfinite(gap) || gap < 0)
        throw std::invalid_argument("ARRANGE_REQUIRES_VALID_BED_AND_GAP");
    Vec2d lo = bed->values.front(), hi = lo;
    for (const auto& p : bed->values) { lo = lo.cwiseMin(p); hi = hi.cwiseMax(p); }
    double x = lo.x()+gap, y = lo.y()+gap, row = 0;
    struct Placement { ModelObject* object; size_t instance; Vec3d offset; };
    std::vector<Placement> placements;
    const auto members=active_plate_members(project);
    for (size_t oi=0;oi<project.model.objects.size();++oi) for (size_t ii=0; ii<project.model.objects[oi]->instances.size(); ++ii) {
        if(!members.count({oi,ii})) continue;
        auto* object=project.model.objects[oi];
        const auto bb = object->instance_bounding_box(ii);
        const Vec3d size = bb.size();
        if (x+size.x() > hi.x()-gap) { x=lo.x()+gap; y+=row+gap; row=0; }
        if (y+size.y() > hi.y()-gap) throw std::runtime_error("ARRANGE_BED_OVERFLOW");
        for (const Vec2d& corner : std::array<Vec2d,4>{{{x,y},{x+size.x(),y},{x,y+size.y()},{x+size.x(),y+size.y()}}})
            if (!inside_polygon(corner, bed->values)) throw std::runtime_error("ARRANGE_BED_OVERFLOW");
        // Rectangular shelf packing is deterministic; reject bed exclusion regions too.
        if (const auto* excluded = project.config.option<ConfigOptionPoints>("bed_exclude_area")) {
            if (excluded->values.size() >= 3) {
                Vec2d elo=excluded->values.front(), ehi=elo;
                for (const auto& p : excluded->values) { elo=elo.cwiseMin(p); ehi=ehi.cwiseMax(p); }
                if (x<ehi.x() && x+size.x()>elo.x() && y<ehi.y() && y+size.y()>elo.y())
                    throw std::runtime_error("ARRANGE_EXCLUDED_AREA");
            }
        }
        placements.push_back({object,ii,object->instances[ii]->get_offset()+Vec3d(x-bb.min.x(),y-bb.min.y(),-bb.min.z())});
        x+=size.x()+gap; row=std::max(row,size.y());
    }
    for (const auto& p : placements) {
        p.object->instances[p.instance]->set_offset(p.offset); p.object->invalidate_bounding_box();
    }
}
}

void apply_parameter_patch(DynamicPrintConfig& config, const Json& input, const std::string& scope)
{
    if(!input.is_object() || input.empty()) throw std::invalid_argument("EMPTY_PARAMETER_PATCH");
    Json values=input;
    const auto metadata=common_parameter_metadata(true).at("parameters");
    for(auto i=values.begin();i!=values.end();++i) {
        if(!metadata.contains(i.key())) throw std::invalid_argument("UNKNOWN_CONFIG:"+i.key());
        const auto& item=metadata.at(i.key());
        if(item.at("readonly").get<bool>()) throw std::invalid_argument("PARAMETER_READ_ONLY:"+i.key());
        const auto& scopes=item.at("sdkWriteScopes");
        if(std::find(scopes.begin(),scopes.end(),scope)==scopes.end()) throw std::invalid_argument("PARAMETER_SCOPE_INVALID:"+i.key());
        if(item.value("platformWritePolicy",std::string())=="clear-only" && detail::ThreeMfScan::active(i.value()))
            throw std::invalid_argument("PORTABLE_EXTERNAL_PROCESSING_UNAVAILABLE:"+i.key());
        {
            const auto type=item.at("type").get<std::string>();
            if(type=="coString" || type=="coEnum") {
                if(!i.value().is_string()) throw std::invalid_argument("PARAMETER_VALUE_INVALID:"+i.key());
            } else if(type=="coStrings" || type=="coEnums") {
                if(!i.value().is_string() && !i.value().is_array()) throw std::invalid_argument("PARAMETER_VALUE_INVALID:"+i.key());
                if(i.value().is_array()) for(const auto& v:i.value()) if(!v.is_string()) throw std::invalid_argument("PARAMETER_VALUE_INVALID:"+i.key());
            } else i.value()=detail::parameter_tokens(i.value(),type,item.value("nullable",false));
        }
    }
    DynamicPrintConfig candidate=config;
    apply_config_overrides(candidate,values);
    for(auto i=values.begin();i!=values.end();++i) {
        const auto& item=metadata.at(i.key());
        const auto check=[&](double value) {
            if(std::isnan(value) && item.value("nullable",false)) return;
            if(!std::isfinite(value) || (item.contains("min") && value<item["min"].get<double>()) ||
               (item.contains("max") && value>item["max"].get<double>())) throw std::invalid_argument("PARAMETER_RANGE_INVALID:"+i.key());
        };
        const auto* option=candidate.option(i.key());
        const auto check_ratio=[&](double value,bool percent) {
            check(value);
            if(!percent && item.contains("literalMax") && value>item["literalMax"].get<double>())
                throw std::invalid_argument("PARAMETER_LITERAL_RANGE_INVALID:"+i.key());
        };
        if(const auto* n=dynamic_cast<const ConfigOptionFloatOrPercent*>(option)) check_ratio(n->value,n->percent);
        else if(const auto* n=dynamic_cast<const ConfigOptionSingle<double>*>(option)) check(n->value);
        else if(const auto* n=dynamic_cast<const ConfigOptionSingle<int>*>(option)) check(n->value);
        else if(const auto* n=dynamic_cast<const ConfigOptionVector<double>*>(option)) {for(size_t k=0;k<n->values.size();++k) if(!n->is_nil(k)) check(n->values[k]);}
        else if(const auto* n=dynamic_cast<const ConfigOptionVector<int>*>(option)) {for(size_t k=0;k<n->values.size();++k) if(!n->is_nil(k)) check(n->values[k]);}
        else if(const auto* n=dynamic_cast<const ConfigOptionVector<FloatOrPercent>*>(option)) {for(size_t k=0;k<n->values.size();++k) if(!n->is_nil(k)) check_ratio(n->values[k].value,n->values[k].percent);}
        else if(const auto* n=dynamic_cast<const ConfigOptionSingle<Vec2d>*>(option)) {check(n->value.x());check(n->value.y());}
        else if(const auto* n=dynamic_cast<const ConfigOptionSingle<Vec3d>*>(option)) {check(n->value.x());check(n->value.y());check(n->value.z());}
        else if(const auto* n=dynamic_cast<const ConfigOptionVector<Vec2d>*>(option)) for(const auto& v:n->values) {check(v.x());check(v.y());}
        else if(const auto* n=dynamic_cast<const ConfigOptionVector<Vec2ds>*>(option)) for(const auto& group:n->values) for(const auto& v:group) {check(v.x());check(v.y());}
        else if(const auto* n=dynamic_cast<const ConfigOptionVector<std::vector<int>>*>(option)) for(const auto& group:n->values) for(const auto v:group) check(v);
    }
    config=std::move(candidate);
}

void apply_project_commands(LoadedProject& project, const Json& commands, const std::function<void()>& check)
{
    const auto checkpoint=[&]{if(check)check();};
    checkpoint();
    if (!commands.is_array()) throw std::invalid_argument("PROJECT_COMMANDS_MUST_BE_ARRAY");
    project.metadata["projectCommands"] = commands;
    project.metadata["materialAssignments"] = Json::array();
    Json appliedPrefix=Json::array();
    for (const auto& raw : commands) {
        checkpoint();
        appliedPrefix.push_back(raw);
        const Json cmd = raw.is_string() ? Json{{"type",raw}} : raw;
        if (!cmd.is_object()) throw std::invalid_argument("INVALID_PROJECT_COMMAND");
        const std::string type = cmd.value("type", std::string());
        if(type=="applyInstanceMatrixCanonicalV1") {
            Json prior=appliedPrefix;prior.erase(prior.end()-1);replay_instance_matrix(project,cmd,prior);continue;
        }
        if(type=="geometryTool") {
            const auto before=config_json(project.config);
            apply_geometry_tool(project, cmd, checkpoint);
            if(project.configScopes) {
                auto root=project.configScopes->root();const auto after=config_json(project.config);
                for(const auto& item:after.items())if(!before.contains(item.key()) || before.at(item.key())!=item.value())root[item.key()]=item.value();
                project.configScopes->replace_root(std::move(root));
                project.config=restore_effective_config(project.configScopes->effective(project.metadata.value("selectedPlateId",std::string())));
            }
            continue;
        }
        if(type=="applyPreset") {
            const auto kind=cmd.at("kind").get<std::string>(),id=cmd.at("presetId").get<std::string>();
            if(kind=="process") {
                const auto mode=id=="fast"?"speed":id=="fine"?"quality":id=="standard"?"balanced":"";
                if(!*mode)throw std::runtime_error("QUALITY_UNSUPPORTED");
                if(project.configScopes)project.config=restore_effective_config(project.configScopes->root());
                const auto before=config_json(project.config);
                const auto plans=smart_slice_plans(project,cmd);
                Json patch;
                for(const auto& plan:plans.at("plans"))if(plan.at("mode")==mode)patch=plan.at("patch");
                if(!patch.is_object())throw std::runtime_error("SMART_SLICE_PLAN_MISSING");
                apply_config_overrides(project.config,patch);
                const auto after=config_json(project.config);Json baseline=Json::object();
                for(const auto& item:patch.items())baseline[item.key()]=after.at(item.key());
                project.metadata["quality"]=id;project.metadata["processPresetId"]=id;
                project.metadata["processPresetSourceRefs"]=Json::array({Json{{"path",project.inputPath},{"sha256",project.inputSha256}}});
                project.metadata["processPresetDerivation"]=Json{{"algorithmVersion",plans.at("algorithmVersion")},{"inputConfigSha256",json_sha256(before)},
                    {"commandPrefixHash",json_sha256(appliedPrefix)},{"context",cmd.value("smartSliceContext",Json::object())}};
                project.metadata["presetBaselines"][kind]=baseline;
                project.metadata["processPresetCatalogVersion"]=plans.at("algorithmVersion");
                if(project.configScopes) {
                    project.configScopes->replace_root(config_json(project.config));
                    project.config=restore_effective_config(project.configScopes->effective(project.metadata.value("selectedPlateId",std::string())));
                }
            } else apply_preset(project,kind,id);
            project.metadata["applyQualityPreset"]=false;project.metadata["executeEffectiveConfig"]=true;
            continue;
        }
        if(type=="importPreparedModel") {import_prepared_model(project,cmd);continue;}
        if(type=="createPlate" || type=="assignImportedMembers" || type=="assignPlateMembers" || type=="selectPlate" || type=="deletePlate" || type=="updatePlate") {
            if(!project.completeSource)throw std::runtime_error("COMPLETE_PROJECT_REQUIRED");
            auto& plates=project.metadata["nativePlates"];const auto id=cmd.at("plateId").get<std::string>();
            auto found=std::find_if(plates.begin(),plates.end(),[&](const Json& p){return p.at("id")==id;});
            if(type=="createPlate") {
                if(found!=plates.end())throw std::runtime_error("PLATE_ID_ALREADY_EXISTS");
                size_t used=0;int number=0;try{number=std::stoi(id,&used);}catch(...){throw std::runtime_error("PLATE_ID_INVALID");}
                if(number<1 || used!=id.size() || std::to_string(number)!=id)throw std::runtime_error("PLATE_ID_INVALID");
                plates.push_back(Json{{"id",id},{"plateIndex",number-1},{"name",cmd.value("name",std::string())},{"locked",false},{"members",Json::array()},{"origin","workspace-default"}});
                project.configScopes->add_plate(id);continue;
            }
            if(found==plates.end())throw std::runtime_error("SELECTED_PLATE_NOT_FOUND");
            if(type=="selectPlate") {
                project.metadata["selectedPlateId"]=id;
                project.config=restore_effective_config(project.configScopes->effective(id));
                continue;
            }
            if(type=="updatePlate") {if(cmd.contains("name"))(*found)["name"]=cmd.at("name").get<std::string>();if(cmd.contains("locked"))(*found)["locked"]=cmd.at("locked").get<bool>();continue;}
            if(found->value("locked",false))throw std::runtime_error("PLATE_LOCKED");
            if(type=="deletePlate") {
                if(!found->at("members").empty())throw std::runtime_error("PLATE_NOT_EMPTY");plates.erase(found);
                project.configScopes->erase_plate(id);
                if(project.metadata.value("selectedPlateId",std::string())==id) {
                    project.metadata.erase("selectedPlateId");project.config=restore_effective_config(project.configScopes->root());
                }
                continue;
            }
            Json members=Json::array();
            if(type=="assignImportedMembers") {
                for(const auto& plate:plates)if(plate.at("id")!=id&&!plate.at("members").empty())throw std::runtime_error("IMPORTED_MEMBERS_ALREADY_ASSIGNED");
                for(size_t oi=0;oi<project.model.objects.size();++oi)for(size_t ii=0;ii<project.model.objects[oi]->instances.size();++ii)members.push_back(Json{{"objectIndex",oi},{"instanceIndex",ii}});
            } else members=cmd.at("members");
            if(!members.is_array()||members.empty())throw std::runtime_error("PLATE_MEMBERS_REQUIRED");
            std::set<std::pair<size_t,size_t>> moving;
            for(const auto& member:members) {
                const auto oi=size_t(checked_json_integer(member.at("objectIndex"),0,int64_t(project.model.objects.size())-1,"PLATE_MEMBER_INVALID")),ii=size_t(checked_json_integer(member.at("instanceIndex"),0,int64_t(project.model.objects[oi]->instances.size())-1,"PLATE_MEMBER_INVALID"));
                if(oi>=project.model.objects.size()||ii>=project.model.objects[oi]->instances.size()||!moving.emplace(oi,ii).second)throw std::runtime_error("PLATE_MEMBER_INVALID");
            }
            for(auto& plate:plates) {
                auto& current=plate["members"];
                for(const auto& member:current)if(moving.count({member.at("objectIndex").get<size_t>(),member.at("instanceIndex").get<size_t>()})&&plate.value("locked",false)&&plate.at("id")!=id)throw std::runtime_error("PLATE_LOCKED");
                current.erase(std::remove_if(current.begin(),current.end(),[&](const Json& m){return moving.count({m.at("objectIndex").get<size_t>(),m.at("instanceIndex").get<size_t>()});}),current.end());
            }
            found=std::find_if(plates.begin(),plates.end(),[&](const Json& p){return p.at("id")==id;});
            for(const auto& member:members)(*found)["members"].push_back(member);
            continue;
        }
        if(type=="setParameters" || type=="resetParameters") {
            const auto scope=cmd.value("scope",std::string("project"));
            // Validate against the actual Core catalog. Do not synthesize defaults
            // into sparse object/part configs: absence carries inheritance.
            const auto metadata=common_parameter_metadata(true).at("parameters");
            const bool reset=type=="resetParameters";
            if(reset && scope=="project") throw std::invalid_argument("PARAMETER_RESET_REQUIRES_OVERRIDE_SCOPE");
            if(scope!="project" && scope!="object" && scope!="part") throw std::invalid_argument("PARAMETER_SCOPE_INVALID");
            Json values=Json::object();
            if(reset) {
                const auto& keys=cmd.at("keys");
                if(!keys.is_array() || keys.empty()) throw std::invalid_argument("EMPTY_PARAMETER_PATCH");
                for(const auto& key:keys) {
                    if(!key.is_string()) throw std::invalid_argument("PARAMETER_KEY_INVALID");
                    values[key.get<std::string>()]="";
                }
            } else {
                values=cmd.at("values");
                if(!values.is_object() || values.empty()) throw std::invalid_argument("EMPTY_PARAMETER_PATCH");
            }
            if(reset) for(auto i=values.begin();i!=values.end();++i) {
                if(!metadata.contains(i.key())) throw std::invalid_argument("UNKNOWN_CONFIG:"+i.key());
                const auto& item=metadata.at(i.key());
                if(item.at("readonly").get<bool>()) throw std::invalid_argument("PARAMETER_READ_ONLY:"+i.key());
                const auto& scopes=item.at("sdkWriteScopes");
                if(std::find(scopes.begin(),scopes.end(),scope)==scopes.end()) throw std::invalid_argument("PARAMETER_SCOPE_INVALID:"+i.key());
            }
            const auto index=[](const Json& value,size_t count,const char* error)->size_t {
                if(!value.is_number_integer()) throw std::invalid_argument(error);
                if(value.is_number_unsigned()) {
                    const auto n=value.get<uint64_t>();if(n>=count) throw std::out_of_range(error);return size_t(n);
                }
                const auto n=value.get<int64_t>();if(n<0 || uint64_t(n)>=count) throw std::out_of_range(error);return size_t(n);
            };
            Slic3r::ModelConfig* target=nullptr;
            if(scope!="project") {
                auto* object=project.model.objects[index(cmd.at("objectIndex"),project.model.objects.size(),"COMMAND_OBJECT_NOT_FOUND")];
                target=scope=="object"?&object->config:&object->volumes[index(cmd.at("volumeIndex"),object->volumes.size(),"COMMAND_VOLUME_NOT_FOUND")]->config;
            }
            DynamicPrintConfig candidate=target?target->get():project.configScopes?restore_effective_config(project.configScopes->root()):project.config;
            if(reset) for(auto i=values.begin();i!=values.end();++i) candidate.erase(i.key());
            else apply_parameter_patch(candidate,values,scope);
            if(target) target->assign_config(candidate);
            else if(project.configScopes) {
                project.configScopes->replace_root(config_json(candidate));
                project.config=restore_effective_config(project.configScopes->effective(project.metadata.value("selectedPlateId",std::string())));
            } else project.config=std::move(candidate);
            continue;
        }
        if (type == "arrange") { arrange_project(project,cmd.value("gapMm",5.0)); continue; }
        if (type == "singleMaterial") {
            const int filament=static_cast<int>(checked_json_integer(cmd.value("filamentIndex",Json(-1)),0,INT_MAX-1,"INVALID_FILAMENT_INDEX"));
            if (filament<0) throw std::out_of_range("INVALID_FILAMENT_INDEX");
            for (size_t oi=0;oi<project.model.objects.size();++oi)
                for (size_t vi=0;vi<project.model.objects[oi]->volumes.size();++vi)
                    if (project.model.objects[oi]->volumes[vi]->is_model_part())
                        project.metadata["materialAssignments"].push_back(Json{{"objectIndex",oi},{"volumeIndex",vi},{"filamentIndex",filament}});
            // This is an explicit persisted USER COMMAND. Never call on import,
            // quality changes or a failed multi-material validation as fallback.
            project.config.set("enable_prime_tower",false,true);
            if(project.configScopes) {
                auto root=project.configScopes->root();root["enable_prime_tower"]=project.config.option("enable_prime_tower")->serialize();
                project.configScopes->replace_root(std::move(root));
                project.config=restore_effective_config(project.configScopes->effective(project.metadata.value("selectedPlateId",std::string())));
            }
            project.metadata["outputMode"]="singleMaterial";
            project.metadata["singleMaterialFilamentIndex"]=filament;
            continue;
        }
        const int oi=static_cast<int>(checked_json_integer(cmd.value("objectIndex",Json(0)),0,INT_MAX,"COMMAND_OBJECT_NOT_FOUND"));
        if (oi<0 || size_t(oi)>=project.model.objects.size()) throw std::out_of_range("COMMAND_OBJECT_NOT_FOUND");
        auto& object=*project.model.objects[oi];
        const int ii=static_cast<int>(checked_json_integer(cmd.value("instanceIndex",Json(0)),0,INT_MAX,"COMMAND_INSTANCE_NOT_FOUND"));
        if (ii<0 || size_t(ii)>=object.instances.size()) throw std::out_of_range("COMMAND_INSTANCE_NOT_FOUND");
        auto* instance=object.instances[ii];
        if(type=="applyAppearance") {
#ifdef ORCA_MOBILE_REAL_TRIANGULATION
            const auto path=cmd.at("appearancePath").get<std::string>();
            if(file_sha256(path)!=cmd.at("appearanceSha256").get<std::string>())
                throw std::runtime_error("APPEARANCE_IDENTITY_MISMATCH");
            if(std::filesystem::file_size(std::filesystem::u8path(path))>100ULL*1024*1024)
                throw std::runtime_error("APPEARANCE_RESOURCE_LIMIT");
            std::ifstream stream(std::filesystem::u8path(path));Json appearance;stream>>appearance;
            if(appearance.value("schemaVersion",0)!=1 || appearance.value("units",std::string())!="mm" ||
               appearance.value("upAxis",std::string())!="Z" || appearance.at("geometrySha256")!=project.inputSha256)
                throw std::runtime_error("APPEARANCE_GEOMETRY_MISMATCH");
            const auto vi=static_cast<int>(checked_json_integer(cmd.value("volumeIndex",Json(0)),0,INT_MAX,"COMMAND_VOLUME_NOT_FOUND"));
            if(vi<0||size_t(vi)>=object.volumes.size())throw std::runtime_error("COMMAND_VOLUME_NOT_FOUND");
            auto* volume=object.volumes[size_t(vi)];
            const auto& ids=appearance.at("materialIds");
            if(!ids.is_array() || ids.size()!=volume->mesh().its.indices.size())
                throw std::runtime_error("APPEARANCE_FACE_COUNT_MISMATCH");
            const auto* slots=project.config.option<ConfigOptionStrings>("filament_colour");
            if(!slots||slots->values.empty())throw std::runtime_error("MATERIAL_REMAP_REQUIRED");
            TriangleSelector selector(volume->mesh());
            for(size_t face=0;face<ids.size();++face){
                const auto material=static_cast<int>(checked_json_integer(ids.at(face),0,int64_t(slots->values.size())-1,"APPEARANCE_MATERIAL_OUT_OF_RANGE"));
                if(material<0||size_t(material)>=slots->values.size()||material+1>int(EnforcerBlockerType::ExtruderMax))
                    throw std::runtime_error("APPEARANCE_MATERIAL_OUT_OF_RANGE");
                selector.set_facet(int(face),static_cast<EnforcerBlockerType>(material+1));
            }
            volume->mmu_segmentation_facets.set(selector);
            project.metadata["appearanceManifestPath"]=path;
            project.metadata["appearanceManifestSha256"]=cmd.at("appearanceSha256");
            project.metadata["appearanceGeometrySha256"]=project.inputSha256;
#else
            throw std::runtime_error("NATIVE_APPEARANCE_UNAVAILABLE");
#endif
        } else if(type=="prepareModel") {
            if(ii!=0 || object.instances.size()!=1)throw std::runtime_error("PREPARATION_REQUIRES_SINGLE_INSTANCE");
            Slic3r::GUI::ModelPreparationOptions options;
            options.total_height_mm=cmd.value("totalHeightMm",120.0);
            options.add_round_base=cmd.value("addBase",false);
            options.base_height_mm=cmd.value("baseHeightMm",3.0);
            const auto base=cmd.value("baseTemplate",std::string("round"));
            if(base=="round")options.base_template=Slic3r::GUI::ModelBaseTemplate::Round;
            else if(base=="oval")options.base_template=Slic3r::GUI::ModelBaseTemplate::Oval;
            else if(base=="rectangle")options.base_template=Slic3r::GUI::ModelBaseTemplate::Rectangle;
            else throw std::runtime_error("INVALID_BASE_TEMPLATE");
            const auto proposal=Slic3r::GUI::prepare_model(object,options);
            Slic3r::GUI::apply_model_preparation(object,proposal);
        } else if(type=="repairMesh") {
#ifdef ORCA_MOBILE_REAL_TRIANGULATION
            if(!cmd.value("acceptTopologyChange",false))throw std::runtime_error("TOPOLOGY_CHANGE_CONFIRMATION_REQUIRED");
            const auto vi=static_cast<int>(checked_json_integer(cmd.value("volumeIndex",Json(0)),0,INT_MAX,"COMMAND_VOLUME_NOT_FOUND"));
            if(vi<0 || size_t(vi)>=object.volumes.size())throw std::runtime_error("COMMAND_VOLUME_NOT_FOUND");
            auto* volume=object.volumes[size_t(vi)];
            require_geometry_topology_permission(*volume,cmd,
                "REPAIR_ANNOTATION_REMAP_REQUIRED:Topology-changing repair needs explicit acknowledgement for native annotations/UV");
            TriangleMesh candidate(volume->mesh());MeshRepairStats stats;std::string error;
            if(!repair_mesh(candidate,&stats,&error))throw std::runtime_error("NATIVE_REPAIR_FAILED:"+error);
            if(stats.modified) {
                volume->set_mesh(std::move(candidate));
                invalidate_geometry_topology_data(project,*volume);
            }
            project.metadata["repairReports"].push_back(Json{{"objectIndex",oi},{"volumeIndex",vi},{"modified",stats.modified},
                {"weldedVertices",stats.welded_vertices},{"removedTriangles",stats.removed_triangles},{"filledHoles",stats.filled_holes},
                {"selfIntersections",stats.self_intersections},{"topologyChanged",stats.modified},{"sourcePreserved",true}});
#else
            throw std::runtime_error("NATIVE_REPAIR_UNAVAILABLE");
#endif
        } else if (type == "transform") {
            Json transform=cmd; transform["objectIndex"]=oi; transform["instanceIndex"]=ii;
            apply_transforms(project.model,Json::array({transform}));
            if (cmd.contains("sizeMm")) {
                const Vec3d wanted=json_vec3(cmd["sizeMm"],Vec3d::Zero());
                const Vec3d current=object.instance_bounding_box(ii).size();
                if (wanted.minCoeff()<=0 || current.minCoeff()<=0) throw std::invalid_argument("INVALID_SIZE_MM");
                // World-axis dimensions are only independent for cardinal rotations.
                const auto r=instance->get_rotation();
                constexpr double halfPi=1.57079632679489661923;
                for (int axis=0;axis<3;++axis)
                    if (std::abs(r[axis]/halfPi-std::round(r[axis]/halfPi))>1e-6)
                        throw std::invalid_argument("SIZE_REQUIRES_CARDINAL_ROTATION_USE_SCALE");
                Vec3d factors=wanted.cwiseQuotient(current);
                const Matrix3d rotation=instance->get_transformation().get_rotation_matrix().linear().cwiseAbs();
                instance->set_scaling_factor(instance->get_scaling_factor().cwiseProduct(rotation.transpose()*factors));
            }
        } else if (type == "duplicate") {
            Vec3d shift(object.instance_bounding_box(ii).size().x()+5.0,0,0);
            if (cmd.contains("offset")) shift=json_vec3(cmd["offset"],shift);
            auto* copy=object.add_instance(*instance);
            copy->set_offset(instance->get_offset()+shift);
            copy->loaded_id=0; // A new instance must not reuse the source label identity.
            if(project.completeSource) {
                auto selected=project.metadata.value("selectedPlateId",std::string());
                auto& plates=project.metadata.at("nativePlates");
                if(selected.empty())for(const auto& plate:plates)for(const auto& member:plate.at("members"))
                    if(member.at("objectIndex")==oi&&member.at("instanceIndex")==ii) {
                        if(!selected.empty()&&selected!=plate.at("id"))throw std::runtime_error("PLATE_MEMBERSHIP_AMBIGUOUS");
                        selected=plate.at("id").get<std::string>();
                    }
                if(selected.empty() && plates.size()==1 && !project.metadata.value("explicitPlateJournal",false)) selected=plates.front().at("id").get<std::string>();
                auto plate=std::find_if(plates.begin(),plates.end(),[&](const Json& item){return item.at("id")==selected;});
                if(plate==plates.end()) {if(!project.metadata.value("explicitPlateJournal",false))throw std::runtime_error("PLATE_SELECTION_REQUIRED");}
                else {
                    if(plate->value("locked",false))throw std::runtime_error("PLATE_LOCKED");
                    (*plate)["members"].push_back(Json{{"objectIndex",oi},{"instanceIndex",object.instances.size()-1}});
                }
            }
        } else if (type == "orient" || type == "faceOrient") {
            orient_instance(object,size_t(ii),cmd,project.config);
        } else if (type == "assignMaterial" || type == "material") {
            const int vi=static_cast<int>(checked_json_integer(cmd.value("volumeIndex",Json(-1)),-1,INT_MAX,"COMMAND_VOLUME_NOT_FOUND")), filament=static_cast<int>(checked_json_integer(cmd.value("filamentIndex",Json(-1)),0,INT_MAX-1,"INVALID_FILAMENT_INDEX"));
            if (filament<0) throw std::out_of_range("INVALID_FILAMENT_INDEX");
            if (vi < -1 || (vi>=0 && size_t(vi)>=object.volumes.size())) throw std::out_of_range("COMMAND_VOLUME_NOT_FOUND");
            for (size_t v=0;v<object.volumes.size();++v) if (vi<0 || int(v)==vi) {
                object.volumes[v]->config.set("extruder",filament+1);
                project.metadata["materialAssignments"].push_back(Json{{"objectIndex",oi},{"volumeIndex",v},{"filamentIndex",filament}});
            }
        } else throw std::invalid_argument("PROJECT_COMMAND_UNSUPPORTED:"+type);
        object.invalidate_bounding_box();
    }
    std::map<std::pair<size_t,size_t>,int> finalAssignments;
    for(const auto& assignment:project.metadata["materialAssignments"])
        finalAssignments[{assignment.at("objectIndex").get<size_t>(),assignment.at("volumeIndex").get<size_t>()}]=assignment.at("filamentIndex").get<int>();
    project.metadata["materialAssignments"]=Json::array();
    for(const auto& assignment:finalAssignments)
        project.metadata["materialAssignments"].push_back(Json{{"objectIndex",assignment.first.first},{"volumeIndex",assignment.first.second},{"filamentIndex",assignment.second}});
    if(!finalAssignments.empty()) validate_material_assignments(project);
}

Model slicing_model(const LoadedProject& project)
{
    Model model(project.model);
    for (const auto& assignment : project.metadata.value("materialAssignments",Json::array())) {
        auto* volume=model.objects.at(assignment.at("objectIndex").get<size_t>())->volumes.at(assignment.at("volumeIndex").get<size_t>());
        volume->mmu_segmentation_facets.reset();
        volume->config.set("extruder",assignment.at("filamentIndex").get<int>()+1);
    }
    if(project.completeSource) {
        const auto members=active_plate_members(project);
        for(size_t oi=model.objects.size();oi-->0;) {
            auto* object=model.objects[oi];
            for(size_t ii=object->instances.size();ii-->0;)
                if(!members.count({oi,ii})) object->delete_instance(ii);
            if(object->instances.empty()) model.delete_object(oi);
        }
        if(model.objects.empty()) throw std::runtime_error("SELECTED_PLATE_EMPTY");
    }
    return model;
}

void validate_material_plan(const LoadedProject& project,const std::vector<unsigned int>& logicalIds)
{
    const std::set<unsigned int> used(logicalIds.begin(),logicalIds.end());
    if(used.empty()) throw std::runtime_error("NO_EXTRUSION_MATERIAL:No actual printable material usage");
    const auto* colors=project.config.option<Slic3r::ConfigOptionStrings>("filament_colour");
    for(const auto id:used) if(!colors || id>=colors->values.size())
        throw std::runtime_error("MATERIAL_ROUTE_OUT_OF_RANGE:Support/surface/custom tool exceeds the logical material slots");
#ifdef ORCA_MOBILE_REAL_TRIANGULATION
    if(used.size()>1) {
        if(!project.metadata.value("multiMaterialConfirmed",false))
            throw std::runtime_error("MULTI_MATERIAL_CONFIRMATION_REQUIRED:Explicitly confirm the material/tool mapping before execution");
        const auto* maps=project.config.option<ConfigOptionInts>("filament_map");
        const auto* nozzles=project.config.option<ConfigOptionFloats>("nozzle_diameter");
        if(!maps || maps->values.size()!=colors->values.size() || !nozzles || nozzles->values.empty())
            throw std::runtime_error("MULTI_MATERIAL_MAPPING_REQUIRED");
        for(auto id:used) if(maps->values[id]<1 || size_t(maps->values[id])>nozzles->values.size())
            throw std::runtime_error("MULTI_MATERIAL_TOOL_OUT_OF_RANGE");
    }
#else
    if(used.size()!=1) throw std::runtime_error("UNSUPPORTED_MATERIAL_SWITCH:Support, surface or custom routing uses multiple materials; select a supported single-material configuration");
#endif
    if(project.metadata.value("outputMode",std::string())=="singleMaterial" &&
        (used.size()!=1 || *used.begin()!=project.metadata.at("singleMaterialFilamentIndex").get<unsigned int>()))
        throw std::runtime_error("SINGLE_MATERIAL_ROUTE_MISMATCH:Support/surface routing differs from the explicitly selected material");
}

void validate_output_capabilities(const LoadedProject& project)
{
    // Geometry/project semantics never become safe merely by assigning one
    // material. Derive this list from the original archive on every load.
    if(!project.metadata.value("blockingFeatures",Json::array()).empty())
        throw std::runtime_error("UNSUPPORTED_3MF_OUTPUT:"+project.metadata.at("blockingFeatures").dump());
    for(const char* key:{"post_process","plugins","slicing_pipeline_plugin","print_plugin_config_overrides","printer_plugin_config_overrides","filament_plugin_config_overrides"}) {
        const ConfigOption* rawOption=project.config.option(key);
        if(const auto* scripts=dynamic_cast<const ConfigOptionStrings*>(rawOption)) {
            for(const auto& script:scripts->values) if(detail::ThreeMfScan::active(Json(script)))
                throw std::runtime_error(std::string("UNSUPPORTED_EXTERNAL_PROCESSING:")+key);
        } else if(const auto* script=dynamic_cast<const ConfigOptionString*>(rawOption);script && detail::ThreeMfScan::active(Json(script->value)))
            throw std::runtime_error(std::string("UNSUPPORTED_EXTERNAL_PROCESSING:")+key);
    }
#ifdef ORCA_MOBILE_ANDROID
    if (project.metadata.value("sourceFormat",std::string())==".obj" &&
        !project.metadata.value("unsupportedFeatures",Json::array()).empty() &&
        project.metadata.value("outputMode",std::string())!="singleMaterial")
        throw std::runtime_error("UNSUPPORTED_OBJ_APPEARANCE:Original is preserved; explicitly confirm geometry-only single-material output");
#ifndef ORCA_MOBILE_REAL_TRIANGULATION
    if (const auto* prime=project.config.option<ConfigOptionBool>("enable_prime_tower"))
        if (prime->value) throw std::runtime_error("UNSUPPORTED_PRIME_TOWER:Android triangulation is unavailable; explicitly configure a supported single-material job");
    const Model model=slicing_model(project);
    std::set<int> materials;
    for (const auto* object:model.objects) for (const auto* volume:object->volumes) if (volume->is_model_part()) {
        if (!volume->mmu_segmentation_facets.empty())
            throw std::runtime_error("UNSUPPORTED_PAINTED_MATERIAL_SWITCH:Assign an explicit single material to each part to export; original colors are retained");
        int material=volume->extruder_id();
        if (material<=0) material=object->config.extruder();
        materials.insert(std::max(1,material));
    }
    if (materials.size()>1) throw std::runtime_error("UNSUPPORTED_MATERIAL_SWITCH:Android P1 requires explicit single-material assignment");
#else
    // Actual Print validation and planned/actual material validation run both
    // before process() and after export_gcode(). No preview color implies a tool.
    validate_material_assignments(project);
#endif
#endif
}



void validate_project_bounds(const LoadedProject& project)
{
    const auto* bed=project.config.option<ConfigOptionPoints>("printable_area");
    const auto* height=project.config.option<ConfigOptionFloat>("printable_height");
    if (!bed || bed->values.size()<3 || !height || !std::isfinite(height->value) || height->value<=0)
        throw std::runtime_error("INVALID_PRINT_VOLUME");
    Polygon printable=Polygon::new_scale(bed->values); printable.make_counter_clockwise();
    Polygons excluded;
    if (const auto* areas=project.config.option<ConfigOptionPoints>("bed_exclude_area")) {
        // Orca encodes exclusion rectangles as successive groups of four points.
        // FullPrintConfig uses a single origin point as the disabled-area sentinel.
        const bool disabled = areas->values.size()==1 && areas->values.front().isZero();
        if (!disabled && !areas->values.empty() && areas->values.size()%4!=0) throw std::runtime_error("INVALID_EXCLUDED_AREAS");
        for (size_t i=0;!disabled && i<areas->values.size();i+=4) {
            Pointfs region(areas->values.begin()+i,areas->values.begin()+i+4);
            Polygon polygon=Polygon::new_scale(region); polygon.make_counter_clockwise(); excluded.push_back(std::move(polygon));
        }
    }
    const auto activeMembers=active_plate_members(project);
    for (size_t oi=0;oi<project.model.objects.size();++oi) {
        const auto& object=*project.model.objects[oi];
        for (size_t ii=0;ii<object.instances.size();++ii) {
            if(!activeMembers.count({oi,ii})) continue;
            const auto bounds=object.instance_bounding_box(ii);
            if (!bounds.defined || !bounds.min.allFinite() || !bounds.max.allFinite()) throw std::runtime_error("INVALID_MODEL_BOUNDS");
            if (bounds.min.z() < -0.001) throw std::runtime_error("MODEL_BELOW_BED");
            if (bounds.max.z() > height->value+0.001) throw std::runtime_error("MODEL_EXCEEDS_PRINTABLE_HEIGHT");
            for (const auto* volume:object.volumes) if (volume->is_model_part()) {
                // Conservatively validate the complete projected volume hull.
                // No outside instance/part may be silently dropped by Print.
                const Polygon& footprint=volume->get_convex_hull_2d(object.instances[ii]->get_matrix());
                if (footprint.points.size()<3) throw std::runtime_error("DEGENERATE_PRINT_FOOTPRINT");
                if (!diff(footprint,printable).empty()) throw std::runtime_error("MODEL_OUTSIDE_PRINTABLE_AREA");
                if (!excluded.empty() && !intersection(Polygons{footprint},excluded).empty())
                    throw std::runtime_error("MODEL_INTERSECTS_EXCLUDED_AREA");
            }
        }
    }
}

Json write_preview(const GCodeProcessorResult& gcode, const std::string& path)
{
    struct Layer { float z=0; std::vector<std::pair<size_t,size_t>> moves; uint32_t first=0; };
    std::map<unsigned int,Layer> layers;
    for (size_t i=1; i<gcode.moves.size(); ++i) {
        const auto& m=gcode.moves[i];
        if (m.type==EMoveType::Extrude && !m.internal_only && m.extrusion_role!=erCustom &&
            m.extrusion_role!=erNone && m.delta_extruder>0 && m.width>0 && m.position.allFinite()) {
            auto& layer=layers[m.layer_id];
            const float z=m.print_z>0 ? m.print_z : m.position.z();
            if (layer.z==0 || z<layer.z) layer.z=z;
        }
    }
    if (layers.empty()) throw std::runtime_error("PREVIEW_NO_PRINT_LAYERS");
    size_t previousIndex=0;
    for (size_t i=1; i<gcode.moves.size(); ++i) {
        const auto& m=gcode.moves[i];
        if (m.internal_only || (m.type!=EMoveType::Travel && m.type!=EMoveType::Wipe && m.type!=EMoveType::Extrude)) continue;
        const size_t from=previousIndex; previousIndex=i;
        const auto& previous=gcode.moves[from];
        auto layer=layers.find(m.layer_id);
        if (layer==layers.end() || !m.position.allFinite() || !previous.position.allFinite() ||
            (m.position-previous.position).squaredNorm()<1e-12f) continue;
        if (m.type==EMoveType::Travel || m.type==EMoveType::Wipe ||
            (m.type==EMoveType::Extrude && m.extrusion_role!=erNone && m.extrusion_role!=erCustom && m.delta_extruder>0))
            layer->second.moves.emplace_back(i,from);
    }
    uint64_t total=0;
    Json heights=Json::array();
    for (auto& entry:layers) {
        auto& layer=entry.second;
        if (total>UINT32_MAX || layer.moves.size()>UINT32_MAX-total) throw std::overflow_error("PREVIEW_TOO_LARGE");
        layer.first=static_cast<uint32_t>(total); total+=layer.moves.size(); heights.push_back(layer.z);
    }
    const auto outputPath=std::filesystem::u8path(path);
    if (outputPath.has_parent_path()) std::filesystem::create_directories(outputPath.parent_path());
    std::ofstream output(outputPath,std::ios::binary|std::ios::trunc);
    if (!output) throw std::runtime_error("PREVIEW_CREATE_FAILED");
    auto integer=[&](uint64_t value,size_t bytes) { for (size_t i=0;i<bytes;++i) output.put(static_cast<char>((value>>(8*i))&255)); };
    auto real=[&](float value) { uint32_t bits; std::memcpy(&bits,&value,4); integer(bits,4); };
    output.write("ORCAPV01",8); integer(layers.size(),4); integer(total,4); integer(32,8); integer(32+16*layers.size(),8);
    for (const auto& entry:layers) {
        const auto& layer=entry.second;
        real(layer.z); integer(layer.first,4); integer(layer.moves.size(),4); integer(0,4);
    }
    for (const auto& entry:layers) for (const auto& indices:entry.second.moves) {
        const auto& m=gcode.moves[indices.first]; const auto& a=gcode.moves[indices.second].position;
        for (int axis=0;axis<3;++axis) real(a[axis]);
        for (int axis=0;axis<3;++axis) real(m.position[axis]);
        real(m.width); integer(m.extruder_id,2); integer(static_cast<uint8_t>(m.extrusion_role),1);
        integer(m.type==EMoveType::Extrude?1:m.type==EMoveType::Travel?2:4,1);
    }
    output.flush();
    if (!output) throw std::runtime_error("PREVIEW_WRITE_FAILED");
    output.close();
    return Json{{"previewPath",path},{"previewSize",std::filesystem::file_size(outputPath)},
        {"previewSha256",file_sha256(path)},{"layerCount",layers.size()},{"layerHeights",heights},
        {"segmentCount",total},{"previewFlags",{{"extrusion",1},{"travel",2},{"wipe",4}}}};
}

DynamicPrintConfig quality_config(const DynamicPrintConfig& base, const std::string& quality)
{
    if (quality != "standard" && quality != "fine" && quality != "fast")
        throw std::invalid_argument("QUALITY_REQUIRES_CONFIRMED_EFFECTIVE_CONFIG");
    double nozzle = 0.4;
    if (const auto* diameters = base.option<ConfigOptionFloats>("nozzle_diameter"))
        if (!diameters->values.empty()) nozzle = diameters->values.front();
    if (!std::isfinite(nozzle) || nozzle <= 0) throw std::invalid_argument("INVALID_NOZZLE_DIAMETER");
    DynamicPrintConfig result(base);
    result.set("layer_height", nozzle * (quality == "fine" ? 0.30 : quality == "fast" ? 0.70 : 0.50), true);
    return result;
}

} // namespace orca::mobile::slicing
