#include "project_support.hpp"
#include "libslic3r/TriangleSelector.hpp"
#include <algorithm>
#include <filesystem>
#include <map>
#include <stdexcept>

namespace orca::mobile::slicing {
void import_prepared_model(LoadedProject& project,const Json& command)
{
 if(!project.completeSource)throw std::runtime_error("COMPLETE_PROJECT_REQUIRED");
 if(command.value("units",std::string())!="mm"||command.value("upAxis",std::string())!="Z"||
    command.value("inputRole",std::string())!="manufacturing-copy")throw std::runtime_error("PREPARED_MODEL_CONVENTION_REQUIRED");
 const auto target=command.at("targetPlateId").get<std::string>();auto& plates=project.metadata.at("nativePlates");
 auto plate=std::find_if(plates.begin(),plates.end(),[&](const Json& p){return p.at("id")==target;});
 if(plate==plates.end())throw std::runtime_error("SELECTED_PLATE_NOT_FOUND");
 if(plate->value("locked",false))throw std::runtime_error("PLATE_LOCKED");
 const auto path=command.at("inputPath").get<std::string>(),sha=command.at("inputSha256").get<std::string>();
 if(file_sha256(path)!=sha)throw std::runtime_error("PREPARED_MODEL_IDENTITY_MISMATCH");
 const auto& dependencies=command.at("dependencyRefs");if(!dependencies.is_array()||dependencies.size()>4096)throw std::runtime_error("INVALID_DEPENDENCY_REFS");
 for(const auto& dependency:dependencies) {
  const auto dependencyPath=dependency.at("path").get<std::string>();
  if(file_sha256(dependencyPath)!=dependency.at("sha256")||std::filesystem::file_size(std::filesystem::u8path(dependencyPath))!=dependency.at("sizeBytes").get<uint64_t>())
   throw std::runtime_error("IMPORT_DEPENDENCY_IDENTITY_MISMATCH");
 }
 auto imported=load_project(path,Json::object(),Json::array(),project.metadata.value("workspaceRoot",std::string()),Json::array(),{},{},Json::object(),true,true);
 if(imported.inputSha256!=sha)throw std::runtime_error("PREPARED_MODEL_IDENTITY_MISMATCH");
 if(!imported.metadata.value("blockingFeatures",Json::array()).empty())throw std::runtime_error("UNSUPPORTED_PREPARED_MODEL:"+imported.metadata.at("blockingFeatures").dump());
 if(imported.metadata.at("nativePlates").size()>1)throw std::runtime_error("PREPARED_MODEL_MULTIPLE_PLATES");
 const bool hasAppearance=command.contains("appearancePath");
 for(const auto& unsupported:imported.metadata.value("unsupportedFeatures",Json::array())) {
  const bool interpreted=hasAppearance&&unsupported.is_string()&&
   (unsupported=="OBJ_TEXTURE_OR_MATERIAL_SIDECAR"||unsupported=="OBJ_VERTEX_COLOR_IMPORT");
  if(!interpreted)throw std::runtime_error("UNSUPPORTED_PREPARED_MODEL:"+unsupported.dump());
 }
 // The manufacturing-copy command explicitly targets the current material
 // slots. Never adopt a supplier's printer or global process configuration.
 const auto* sourcePalette=imported.config.option<Slic3r::ConfigOptionStrings>("filament_colour");
 const auto* targetPalette=project.config.option<Slic3r::ConfigOptionStrings>("filament_colour");
 const Json sourceColors=sourcePalette?Json(sourcePalette->values):Json::array();
 const Json targetColors=targetPalette?Json(targetPalette->values):Json::array();
 if(command.contains("materialSlotMap")) {
  if(hasAppearance)throw std::runtime_error("PREPARED_MATERIAL_MAPPING_AMBIGUOUS");
  const auto& mapping=command.at("materialSlotMap");
  if(!mapping.is_array()||mapping.size()!=sourceColors.size()||mapping.empty())throw std::runtime_error("PREPARED_MATERIAL_MAP_INVALID");
  Slic3r::EnforcerBlockerStateMap states;
  std::vector<int> checkedSlots;
  for(size_t i=0;i<states.size();++i)states[i]=static_cast<Slic3r::EnforcerBlockerType>(i);
  for(size_t i=0;i<mapping.size();++i) {
   const auto value=checked_json_integer(mapping[i],1,std::min<uint64_t>(targetColors.size(),uint64_t(Slic3r::EnforcerBlockerType::ExtruderMax)),"PREPARED_MATERIAL_MAP_INVALID");
   if(i+1>=states.size())throw std::runtime_error("PREPARED_MATERIAL_MAP_INVALID");
   checkedSlots.push_back(static_cast<int>(value));
   states[i+1]=static_cast<Slic3r::EnforcerBlockerType>(value);
  }
  auto remapConfig=[&](Slic3r::DynamicPrintConfig& config) {
   for(const auto* key:{"extruder","support_filament","support_interface_filament","sparse_infill_filament_id","internal_solid_filament_id","top_surface_filament_id","bottom_surface_filament_id","outer_wall_filament_id","inner_wall_filament_id"})
    if(const auto* value=config.option<Slic3r::ConfigOptionInt>(key);value&&value->value>0) {
     if(size_t(value->value)>mapping.size())throw std::runtime_error("PREPARED_MATERIAL_MAP_INVALID");
     config.set(key,checkedSlots[size_t(value->value-1)]);
    }
  };
  for(auto* object:imported.model.objects) {
   auto objectConfig=object->config.get();remapConfig(objectConfig);object->config.assign_config(objectConfig);
   for(auto& range:object->layer_config_ranges) {auto rangeConfig=range.second.get();remapConfig(rangeConfig);range.second.assign_config(rangeConfig);}
   for(auto* volume:object->volumes) {
    auto partConfig=volume->config.get();remapConfig(partConfig);volume->config.assign_config(partConfig);
    if(!volume->mmu_segmentation_facets.empty()) {
     for(auto state:Slic3r::TriangleSelector::extract_used_facet_states(volume->mmu_segmentation_facets.get_data()))
      if(size_t(state)>mapping.size())throw std::runtime_error("PREPARED_MATERIAL_MAP_INVALID");
     Slic3r::TriangleSelector selector(volume->mesh());selector.deserialize(volume->mmu_segmentation_facets.get_data(),false);
     selector.remap_triangle_state(states);volume->mmu_segmentation_facets.set(selector);
    }
   }
  }
 } else if(!hasAppearance&&imported.metadata.value("sourceFormat",std::string())==".3mf"&&
    sourceColors!=targetColors)throw std::runtime_error("PREPARED_MODEL_MATERIAL_REMAP_REQUIRED");
 imported.config=project.config;
 if(hasAppearance) {
  if(imported.model.objects.size()!=1||imported.model.objects.front()->volumes.size()!=1)throw std::runtime_error("PREPARED_APPEARANCE_REQUIRES_SINGLE_PART");
  apply_project_commands(imported,Json::array({Json{{"type","applyAppearance"},{"appearancePath",command.at("appearancePath")},
   {"appearanceSha256",command.at("appearanceSha256")},{"objectIndex",0},{"volumeIndex",0}}}));
 }
 const size_t first=project.model.objects.size();
 std::map<Slic3r::t_model_material_id,Slic3r::t_model_material_id> materialIds;
 for(const auto& material:imported.model.materials) {
  const auto id="import-"+std::to_string(first)+"-"+sha.substr(0,16)+"-"+material.first;
  if(project.model.get_material(id))throw std::runtime_error("PREPARED_MATERIAL_ID_COLLISION");
  project.model.add_material(id,*material.second);materialIds.emplace(material.first,id);
 }
 Json added=Json::array();
 for(const auto* source:imported.model.objects) {
  const auto oi=project.model.objects.size();auto* object=project.model.add_object(*source);
  for(auto* volume:object->volumes)if(!volume->material_id().empty()) {
   auto material=materialIds.find(volume->material_id());if(material==materialIds.end())throw std::runtime_error("PREPARED_MATERIAL_REFERENCE_MISSING");
   volume->set_material_id(material->second);
  }
  for(size_t ii=0;ii<object->instances.size();++ii) {
   object->instances[ii]->loaded_id=0;
   plate->at("members").push_back(Json{{"objectIndex",oi},{"instanceIndex",ii}});
  }
  added.push_back(Json{{"objectIndex",oi},{"objectId","object-"+std::to_string(oi)},{"instanceCount",object->instances.size()}});
 }
 validate_material_assignments(project);
 project.metadata["importedManufacturingCopies"].push_back(Json{{"inputPath",path},{"inputSha256",sha},
  {"targetPlateId",target},{"firstObjectIndex",first},{"objects",added},{"dependencyRefs",dependencies},
  {"appearancePath",command.value("appearancePath",std::string())},{"appearanceSha256",command.value("appearanceSha256",std::string())},
  {"units","mm"},{"upAxis","Z"},{"globalConfigurationPreserved",true}});
}
}
