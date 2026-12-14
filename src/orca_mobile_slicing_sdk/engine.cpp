#include "project_tool_context.hpp"
#include "engine.hpp"
#include "project_sessions.hpp"
#include "geometry_tools_support.hpp"
#include "project_support.hpp"
#include "recommendation_support.hpp"
#include "smart_slice_bridge.hpp"
#include "resident_memory.hpp"
#include "resource_limits.hpp"
#include "parameter_contract.hpp"
#include "material_variant_layout.hpp"
#include "source_material_plan_contract.hpp"
#include "source_execution_config.hpp"
#include "source_readback_domain.hpp"
#include "material_selector_domain.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/Exception.hpp"
#include "libslic3r/GCode/GCodeProcessor.hpp"
#include "libslic3r/Format/bbs_3mf.hpp"
#include "libslic3r/TriangleSelector.hpp"
#include "libslic3r/Preset.hpp"
#include "libslic3r/FilamentFlushLayout.hpp"
#include "libslic3r/HonorForgeToolRouting.hpp"
#include <tbb/global_control.h>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include <stdexcept>
#include <set>
#include <optional>
#include <iomanip>
#include <array>
#include <cmath>
#include <map>
#if defined(__linux__) || defined(__ANDROID__)
#include <unistd.h>
#endif
#ifndef ORCA_MOBILE_SLICING_SOURCE_COMMIT
#define ORCA_MOBILE_SLICING_SOURCE_COMMIT "unknown"
#endif
namespace stdfs=std::filesystem;
namespace orca::mobile::slicing {
namespace {
using Clock=std::chrono::steady_clock;
std::mutex workerMutex;
std::string text(const Json& j,const char* key,const std::string& fallback={})
{ return j.contains(key)&&j[key].is_string()?j[key].get<std::string>():fallback; }
void emit(const EventSink& sink,const Json& request,const std::string& phase,int progress,
          const std::string& message,const Json& extra=Json::object())
{
    if (!sink) return;
    Json event=extra;
    event["type"]="progress"; event["schemaVersion"]=2;
    event["jobId"]=text(request,"jobId"); event["attemptId"]=text(request,"attemptId");
    event["phase"]=phase; event["progress"]=progress/100.0; event["message"]=message;
    event["timestampMs"]=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    sink(event);
}

// A single monitor owns the Print pointer under a SHORT lock. No callback enters
// this lock. Cancellation, budget and timeout remain effective between callbacks.
class Budget {
    std::atomic<bool>& canceled;
    Clock::time_point deadline;
    uint64_t memoryLimit;
    std::mutex mutex;
    std::condition_variable wake;
    bool done=false;
    Slic3r::Print* active=nullptr;
    std::atomic<int> reason{0}; // 1 timeout, 2 memory, 3 explicit cancel, 4 memory measurement unavailable
    std::thread monitor;
    static std::optional<uint64_t> resident_bytes() {
#if defined(__linux__) || defined(__ANDROID__)
        std::ifstream status("/proc/self/status");
        return detail::resident_bytes_from_status(status);
#else
        return 0;
#endif
    }
public:
    Budget(std::atomic<bool>& flag,int64_t maxMs,uint64_t maxBytes):canceled(flag),
        deadline(maxMs>0?Clock::now()+std::chrono::milliseconds(maxMs):Clock::time_point::max()),memoryLimit(maxBytes) {
        monitor=std::thread([this] {
            std::unique_lock<std::mutex> lock(mutex);
            while (!done) {
                int why=canceled.load()?3:0;
                if (!why && Clock::now()>=deadline) why=1;
                if (!why && memoryLimit) {
                    const auto resident = resident_bytes();
                    if (!resident) why=4;
                    else if (*resident>memoryLimit) why=2;
                }
                if (why) { int expected=0; reason.compare_exchange_strong(expected,why); if (active) active->cancel(); }
                wake.wait_for(lock,std::chrono::milliseconds(25),[this]{return done;});
            }
        });
    }
    ~Budget() { {std::lock_guard<std::mutex> lock(mutex);done=true;} wake.notify_one();monitor.join(); }
    void attach(Slic3r::Print* print) { std::lock_guard<std::mutex> lock(mutex);active=print; }
    void check() const {
        const int why=reason.load();
        if (why==1) throw std::runtime_error("RECOMMENDATION_TIMEOUT");
        if (why==2) throw std::runtime_error("MEMORY_LIMIT");
        if (why==4) throw std::runtime_error("MEMORY_USAGE_UNAVAILABLE");
        if (why==3 || canceled.load()) throw std::runtime_error("SLICING_CANCELED");
        if (Clock::now()>=deadline) throw std::runtime_error("RECOMMENDATION_TIMEOUT");
    }
};
struct PrintScope {
    Budget& budget;
    PrintScope(Budget& b,Slic3r::Print& print):budget(b) {budget.attach(&print);}
    ~PrintScope() {budget.attach(nullptr);}
};

void commit_file(const stdfs::path& source,const stdfs::path& target)
{
    // Same-directory rename is the commit boundary. Never delete a failed copy
    // or announce a result before every artifact has been closed and hashed.
    std::error_code error;
    stdfs::rename(source,target,error);
    if (error) {
        if (stdfs::is_regular_file(target) && file_sha256(source.u8string())==file_sha256(target.u8string())) {
            stdfs::remove(source); return;
        }
        throw std::runtime_error("ARTIFACT_COMMIT_FAILED:"+error.message());
    }
}
void write_json(const stdfs::path& path,const Json& value)
{
    auto partial=path; partial+=".partial";
    std::ofstream output(partial,std::ios::binary|std::ios::trunc);
    output<<value.dump(2); output.flush();
    if (!output) throw std::runtime_error("SNAPSHOT_WRITE_FAILED");
    output.close(); commit_file(partial,path);
}
Json request_snapshot(const Json& request)
{
    Json effective=Json::object();
    if (request.contains("snapshotPath")) {
        std::ifstream input(stdfs::u8path(request.at("snapshotPath").get<std::string>()));
        if (!input) throw std::runtime_error("PROJECT_SNAPSHOT_NOT_FOUND");
        input>>effective;
        if (!effective.is_object() || effective.value("schemaVersion",0)!=2) throw std::runtime_error("INVALID_PROJECT_SNAPSHOT");
    }
    effective.update(request);
    return effective;
}
void restore_source_execution_config(LoadedProject& project,const Json& request);
LoadedProject load(const Json& request,const std::string& workspace,const std::function<void()>& check={})
{
    const int sourceVersion=detail::source_plan_version(request);
    const auto operation=text(request,"operation");
    const bool sourceExecution=sourceVersion!=0 &&
        operation!="prepareSourceMaterialPlan" && operation!="inspectSourceMaterials";
    const auto journal=request.value("projectCommands",Json::array());
    const bool canonical=has_tool_canonical(journal);
    if(canonical&&request.value("commandPrefixHashVersion",std::string())!=tool_canonical_encoding)throw std::runtime_error("CANONICAL_PREFIX_VERSION_REQUIRED");
    const auto executionJournal=canonical?tool_semantic_json(journal):journal;
    // Source model/paint/commands are reconstructed independently. A complete
    // source-plan execution image must not merge missing original machine keys.
    LoadedProject project=load_project(text(request,"inputPath"),sourceExecution?Json::object():request.value("config",Json::object()),
        request.value("transforms",Json::array()),workspace,executionJournal,text(request,"selectedPlateId"),check,
        request.value("texturedSource",Json::object()),request.value("completeProject",false),request.value("explicitPlateJournal",false));
    if (request.contains("inputSha256") && request["inputSha256"]!=project.inputSha256) throw std::runtime_error("INPUT_IDENTITY_MISMATCH");
    project.metadata["projectCommands"]=journal;
    if(canonical&&!request.contains("entityAliasTableV1"))throw std::runtime_error("CANONICAL_ALIAS_TABLE_REQUIRED");
    if(request.contains("entityAliasTableV1")) {
        const auto& a=request.at("entityAliasTableV1");
        if(!a.is_object()||!a.contains("objectIndex")||!a.contains("instanceIndex"))throw std::runtime_error("CANONICAL_ALIAS_TABLE_MISMATCH");
        if(!project.metadata.contains("entityAliasTableV1")||tool_semantic_json(a)!=tool_semantic_json(project.metadata.at("entityAliasTableV1")))throw std::runtime_error("CANONICAL_ALIAS_TABLE_MISMATCH");
    }
    project.metadata["projectId"]=request.value("projectId",Json());
    project.metadata["revision"]=request.value("projectRevision",request.value("revision",Json(1)));
    project.metadata["geometryRevision"]=request.value("geometryRevision",project.metadata["revision"]);
    if(!project.metadata.contains("processPresetId"))project.metadata["quality"]=project.metadata.value("quality",text(request,"quality","standard"));
    for(const char* key:{"devicePresetId","materialPresetId","devicePresetSourceRefs","materialPresetSourceRefs","devicePresetUnsupportedSourceOptions","materialPresetUnsupportedSourceOptions","presetCatalogVersion","costCurrency","smartSliceContext","multiMaterialConfirmed"})
        if(request.contains(key)&&!project.metadata.contains(key)) project.metadata[key]=request[key];
    // Plan recomputation reads project identity, including revision, through
    // prepare_color_config. Initialize metadata before restoring the plan.
    if(sourceExecution)restore_source_execution_config(project,request);
    return project;
}
stdfs::path root(const Json& request,const std::string& workspace)
{
    auto path=stdfs::u8path(text(request,"outputDir",(stdfs::u8path(workspace)/"results").u8string()));
    stdfs::create_directories(path); return path;
}
std::string artifact_key(const Json& request,const LoadedProject& project)
{
    return json_sha256(Json{{"job",text(request,"jobId")},{"attempt",text(request,"attemptId")},
        {"project",project.metadata},{"input",project.inputSha256},{"config",config_json(project.config)}}).substr(0,32);
}
Json scene_and_snapshot(LoadedProject& project,const stdfs::path& prefix)
{
    auto scene=prefix; scene+=".scene";
    auto partial=scene; partial+=".partial";
    const auto sceneInfo=write_scene(project,partial.u8string());
    commit_file(partial,scene);
    Json description=describe_project(project);
    description.update(sceneInfo);
    bool aliasQualified=false;
    try {instance_tool_descriptor(project);aliasQualified=true;description["instanceToolAvailability"]=Json{{"supported",true}};}
    catch(const std::runtime_error& error) {description["instanceToolAvailability"]=Json{{"supported",false},{"reason",error.what()}};}
    if(aliasQualified) {
        const auto aliasPath=prefix.parent_path()/"entity-alias-table.json";
        write_json(aliasPath,project.metadata.at("entityAliasTableV1"));
        description["entityAliasTableV1"]=project.metadata.at("entityAliasTableV1");
        description["aliasTablePath"]=aliasPath.u8string();description["aliasTableSha256"]=file_sha256(aliasPath.u8string());
    }
    if(!project.sourceConfig.empty()) {
        const Json source{{"schemaVersion",2},{"inputPath",project.inputPath},{"inputSha256",project.inputSha256},
            {"config",project.sourceConfig},{"configSha256",json_sha256(project.sourceConfig)}};
        const auto sourcePath=prefix.parent_path()/(json_sha256(source)+".source-profile.json");
        write_json(sourcePath,source);
        description["sourceProfilePath"]=sourcePath.u8string();
        description["sourceProfileSha256"]=file_sha256(sourcePath.u8string());
    }
    description["scenePath"]=scene.u8string();
    description["sceneSha256"]=file_sha256(scene.u8string());
    description["sceneSize"]=stdfs::file_size(scene);
    description["projectRevision"]=project.metadata.at("revision");
    description["geometryRevision"]=project.metadata.value("geometryRevision",project.metadata.at("revision"));
    description["entityMapVersion"]=json_sha256(Json{{"inputSha256",project.inputSha256},
        {"geometryRevision",description["geometryRevision"]},{"sceneSha256",description["sceneSha256"]},{"ranges",description["sceneRanges"]},
        {"canonicalFaceMappingSha256",description.at("canonicalFaceMapping").at("sha256")}});
    auto snapshot=prefix; snapshot+=".project.json";
    description["snapshotPath"]=snapshot.u8string();
    description["sceneMetadataPath"]=snapshot.u8string();
    description["sourceCommit"]=ORCA_MOBILE_SLICING_SOURCE_COMMIT;
    description["engineVersion"]=sdk_version;
    write_json(snapshot,description);
    return description;
}

Json export_native_project(LoadedProject& project,const Json& request,const std::string& workspace,Budget& budget)
{
    const auto exportMode=text(request,"exportMode","derived");
    if(exportMode!="derived" && exportMode!="complete")
        throw std::runtime_error("PROJECT_EXPORT_MODE_UNSUPPORTED");
    if(exportMode=="complete") {
        auto directory=root(request,workspace);
        const auto prefix=directory/artifact_key(request,project);
        auto partial=prefix;partial+=".complete.partial.3mf";
        auto target=prefix;target+=".complete.3mf";
        require_distinct_project_output(project.inputPath,target.u8string());
        auto result=save_complete_project(project,partial.u8string(),[&]{budget.check();});
        budget.check();
        require_distinct_project_output(project.inputPath,target.u8string());
        commit_file(partial,target);
        result.update(Json{{"schemaVersion",2},{"state","succeeded"},{"projectId",request.value("projectId",Json())},
            {"projectRevision",project.metadata.at("revision")},{"inputSha256",project.inputSha256},
            {"sourceOriginalPreserved",true},{"derivative",false},
            {"artifacts",Json::array({{{"kind","manufacturingProject"},{"format","3mf"},{"path",target.u8string()},
                {"sha256",file_sha256(target.u8string())},{"sizeBytes",stdfs::file_size(target)}}})}});
        return result;
    }
    if(!request.value("confirmDerivedProject",false))
        throw std::runtime_error("DERIVED_PROJECT_CONFIRMATION_REQUIRED");
    if(!project.metadata.value("blockingFeatures",Json::array()).empty())
        throw std::runtime_error("UNSUPPORTED_3MF_EXPORT:"+project.metadata.at("blockingFeatures").dump());
    auto directory=root(request,workspace);
    const auto prefix=directory/artifact_key(request,project);
    auto partial=prefix;partial+=".partial.3mf";
    auto target=prefix;target+=".3mf";
    require_distinct_project_output(project.inputPath,partial.u8string());
    require_distinct_project_output(project.inputPath,target.u8string());
    budget.check();
    // Save a detached native model/config through the existing 3MF writer.
    // The unchanged source archive remains authoritative for excluded plates,
    // auxiliary payloads and vendor presets that this derivative does not copy.
    Slic3r::Model model(project.model);
    model.set_backup_path((stdfs::u8path(Slic3r::temporary_dir())/"orcaslicer_model"/"exports"/
        json_sha256(Json{{"output",partial.u8string()}})).u8string());
    Slic3r::PlateData plate;
    plate.plate_index=0;
    Slic3r::DynamicPrintConfig config(project.config);bind_config_enum_definitions(config);
    plate.config=config;
    for(size_t oi=0;oi<model.objects.size();++oi)
        for(size_t ii=0;ii<model.objects[oi]->instances.size();++ii)
            plate.objects_and_instances.emplace_back(int(oi),int(ii));
    Slic3r::StoreParams params;
    params.path=partial.u8string();params.model=&model;params.config=&config;
    params.plate_data_list={&plate};params.strategy=Slic3r::SaveStrategy::Zip64|Slic3r::SaveStrategy::Silence;
    params.proFn=[&](int,int,int,bool& canceled){try{budget.check();}catch(...){canceled=true;}};
    if(!Slic3r::store_bbs_3mf(params))
        {budget.check();throw std::runtime_error("NATIVE_3MF_EXPORT_FAILED:"+Slic3r::bbs_3mf_last_error());}
    budget.check();
    require_distinct_project_output(project.inputPath,target.u8string());
    commit_file(partial,target);
    const auto bytes=stdfs::file_size(target);
    return Json{{"schemaVersion",2},{"state","succeeded"},{"projectId",request.value("projectId",Json())},
        {"projectRevision",project.metadata.at("revision")},{"inputSha256",project.inputSha256},
        {"sourceOriginalPreserved",true},{"derivative",true},
        {"sourcePlateId",project.metadata.value("selectedPlateId",Json())},
        {"exportScope","loaded-native-model-and-effective-config"},
        {"warnings",Json::array({"DERIVED_PROJECT_EXCLUDES_UNLOADED_PLATES_AUXILIARY_AND_VENDOR_PRESET_PAYLOADS"})},
        {"artifacts",Json::array({{{"kind","manufacturingProject"},{"format","3mf"},{"path",target.u8string()},
                                   {"sha256",file_sha256(target.u8string())},{"sizeBytes",bytes}}})}};
}

#include "color_manufacturing_config.inc"
#include "source_material_plan.inc"
void restore_source_execution_config(LoadedProject& project,const Json& request)
{
    if(!request.value("executeEffectiveConfig",false) || !request.contains("config") ||
       !request.contains("expectedPlanSha256") || !request.at("expectedPlanSha256").is_string())
        throw std::runtime_error("SOURCE_MATERIAL_EXECUTION_IDENTITY_REQUIRED");
    auto restored=restore_effective_config(request.at("config"));
    // Recompute from the unchanged original source and explicit current routing,
    // recipes, process and machine overrides. Never accept the supplied config
    // merely because it can deserialize or a caller supplied its matching hash.
    const auto native=prepare_source_material_plan(project,request);
    if(request.at("expectedPlanSha256")!=native.at("planSha256"))throw std::runtime_error("SOURCE_MATERIAL_PLAN_CHANGED");
    if(config_json(restored)!=native.at("manufacturingConfig"))throw std::runtime_error("SOURCE_MATERIAL_EXECUTION_CONFIG_CHANGED");
    project.config=std::move(restored);
    const auto* colors=project.config.option<Slic3r::ConfigOptionStrings>("filament_colour");
    const auto* mapping=project.config.option<Slic3r::ConfigOptionInts>("filament_map");
    if(colors)project.metadata["colors"]=colors->values;
    if(mapping)project.metadata["filamentMap"]=mapping->values;
}
#include "color_document_export.inc"

void validate_material_compatibility(const LoadedProject& project)
{
    const auto* diameters=project.config.option<Slic3r::ConfigOptionFloats>("nozzle_diameter");
    const auto* presets=project.config.option<Slic3r::ConfigOptionStrings>("filament_settings_id");
    if (!diameters || diameters->values.empty()) throw std::runtime_error("NOZZLE_CONFIGURATION_REQUIRED");
    // Imported serialized enum columns are generic vectors. Print::apply uses
    // their first entry while resolving extruder variants; an empty column is
    // not the same as an absent/default typed column and would dereference an
    // empty vector before Print::validate. Preserve it for inspection/save,
    // but require an explicit printer profile before manufacturing it.
    auto extruderKeys=Slic3r::print_config_def.extruder_option_keys();
    extruderKeys.push_back("nozzle_volume_type");
    for(const auto& key:extruderKeys)
        if(const auto* column=dynamic_cast<const Slic3r::ConfigOptionEnumsGeneric*>(project.config.option(key));
           column && column->values.empty())
            throw std::runtime_error("EMPTY_EXTRUDER_VARIANT:"+key+":Select an explicit printer profile before slicing");
    if (!presets || presets->values.empty()) return;
    const auto* maps=project.config.option<Slic3r::ConfigOptionInts>("filament_map");
    const auto* types=dynamic_cast<const Slic3r::ConfigOptionInts*>(project.config.option("nozzle_volume_type"));
    const auto model=slicing_model(project);
    std::set<int> used;
    for(const auto* object:model.objects) for(const auto* volume:object->volumes) if(volume->is_model_part())
        used.insert(std::max(1,volume->extruder_id()>0?volume->extruder_id():object->config.extruder())-1);
    for(int logical:used) {
        const int physical=maps && !maps->values.empty()?maps->values[std::min<size_t>(logical,maps->values.size()-1)]-1:0;
        if(physical<0 || size_t(physical)>=diameters->values.size()) throw std::runtime_error("INVALID_MATERIAL_TOOL_MAPPING");
        std::optional<Slic3r::NozzleVolumeType> kind;
        if(types && size_t(physical)<types->values.size()) kind=static_cast<Slic3r::NozzleVolumeType>(types->values[physical]);
        const auto incompatible=Slic3r::Print::get_incompatible_filaments_by_nozzle(float(diameters->values[physical]),kind);
        std::string alias=presets->values[std::min<size_t>(logical,presets->values.size()-1)];
        alias=alias.substr(0,alias.find('@'));
        const auto first=alias.find_first_not_of(" \t\r\n"),last=alias.find_last_not_of(" \t\r\n");
        if(first==std::string::npos) continue;
        alias=alias.substr(first,last-first+1);
        if(std::find(incompatible.begin(),incompatible.end(),alias)!=incompatible.end())
            throw std::runtime_error("MATERIAL_NOZZLE_INCOMPATIBLE:"+alias);
    }
}

struct PrintPreparation {
    Json requestedConfig;
    Json actualMaterialEvidence;
    std::vector<Slic3r::StringObjectException> warnings;
};

PrintPreparation prepare_print(LoadedProject& project,const Json& request,const EventSink& sink,
                               Budget& budget,Slic3r::Print& print)
{
    budget.check();
    if(project.metadata.contains("texturedSourceCandidate") && !project.metadata.at("texturedSourceCandidate").value("accepted",false))
        throw std::runtime_error("TEXTURED_SOURCE_COLOR_SIZE_CONFIRMATION_REQUIRED");
    Json actualMaterialEvidence;
    const bool sourcePlan=detail::source_plan_execution(request);
    if(sourcePlan){
        actualMaterialEvidence=prepare_source_material_plan(project,request);
        if(request.value("expectedPlanSha256",std::string())!=actualMaterialEvidence.at("planSha256"))
            throw std::runtime_error("SOURCE_MATERIAL_PLAN_CHANGED");
        if(config_json(project.config)!=actualMaterialEvidence.at("manufacturingConfig"))
            throw std::runtime_error("SOURCE_MATERIAL_EXECUTION_CONFIG_CHANGED");
        if(!request.value("confirmMaterialMapping",false))throw std::runtime_error("ACTUAL_FILAMENT_LOADING_REQUIRED");
    }
    validate_output_capabilities(project);
    validate_material_assignments(project);
    validate_material_compatibility(project);
    validate_project_bounds(project);
    project.metadata["quality"]=text(request,"quality","standard");
    const Json requestedConfig=config_json(project.config);
    if(!sourcePlan && (requestedConfig.value("printer_settings_id",std::string())=="Honor Forge 0.4 nozzle" || request.value("devicePresetId",std::string())=="honor/forge-6-head-0.4")) {
        if(!request.value("confirmMaterialMapping",false)||!request.contains("bindings"))
            throw std::runtime_error("ACTUAL_FILAMENT_LOADING_REQUIRED");
        actualMaterialEvidence=prepare_color_config(project,request);
        if(actualMaterialEvidence.at("manufacturingConfig")!=requestedConfig)
            throw std::runtime_error("ACTUAL_FILAMENT_CONFIG_CHANGED");
    }
    // Ordinary/manual execution requires the same logical-material integrity.
    // This does not assert native preset authority for a generic configuration.
    const auto expectedMaterials=detail::checked_execution_materials(project.config);
    project.config=expectedMaterials;
    emit(sink,request,"validating",20,"校验实际生效配置与模型");
    print.set_status_silent();
    print.set_status_callback([&budget,&sink,&request](const Slic3r::PrintBase::SlicingStatus& status) {
        budget.check(); emit(sink,request,"slicing",std::clamp(status.percent,0,100),status.text);
    });
    auto model=slicing_model(project);
    emit(sink,request,"validating",21,"应用并归一化打印配置",Json{{"nativeStage","print_apply.started"}});
    print.apply(model,project.config);
    detail::verify_execution_materials(expectedMaterials,print.full_print_config());
    emit(sink,request,"validating",22,"打印配置归一化完成",Json{{"nativeStage","print_apply.completed"}});
    // Print::apply normalizes a by-value copy (e.g. vase walls/top/infill).
    // Identity, snapshots and confirmed candidate configs must describe that
    // actual normalized config, not the caller's requested values.
    validate_material_plan(project,print.extruders(true));
    project.config=print.full_print_config();
    validate_output_capabilities(project);
    std::vector<Slic3r::StringObjectException> warnings;
    emit(sink,request,"validating",25,"执行原生打印校验",Json{{"nativeStage","print_validate.started"}});
    const auto validation=print.validate(&warnings);
    if (!validation.string.empty()) throw std::runtime_error("VALIDATION_FAILED:"+validation.string);
    emit(sink,request,"validating",26,"原生打印校验通过",Json{{"nativeStage","print_validate.completed"}});
    budget.check();
    return {requestedConfig,actualMaterialEvidence,std::move(warnings)};
}

Json validate_print(LoadedProject& project,const Json& request,const EventSink& sink,Budget& budget)
{
    Slic3r::Print print;
    PrintScope registration(budget,print);
    const auto prepared=prepare_print(project,request,sink,budget,print);
    const auto effective=config_json(project.config);
    Json warnings=Json::array();
    for(const auto& warning:prepared.warnings) warnings.push_back(describe_warning(project,warning));
    budget.check();
    return Json{{"schemaVersion",2},{"state","succeeded"},{"validationPassed",true},
        {"nativePrintValidationVersion",1},{"validationScope","selected-plate-print-apply-and-validate"},
        {"manufacturingExecuted",false},{"projectId",request.value("projectId",Json())},
        {"sourceRevision",project.metadata.at("revision")},{"inputSha256",project.inputSha256},
        {"requestedConfig",prepared.requestedConfig},{"requestedConfigSha256",json_sha256(prepared.requestedConfig)},
        {"effectiveConfig",effective},{"configSha256",json_sha256(effective)},{"warnings",warnings}};
}

Json slice_one(LoadedProject& project,const Json& request,const EventSink& sink,Budget& budget,
               const std::string& workspace)
{
    const auto started=Clock::now();
    Slic3r::Print print;
    PrintScope registration(budget,print);
    const auto prepared=prepare_print(project,request,sink,budget,print);
    const auto& requestedConfig=prepared.requestedConfig;
    const auto& actualMaterialEvidence=prepared.actualMaterialEvidence;
    const auto prefix=root(request,workspace)/artifact_key(request,project);
    emit(sink,request,"validating",27,"写入场景及有效配置快照",Json{{"nativeStage","scene_snapshot.started"}});
    Json description=scene_and_snapshot(project,prefix);
    emit(sink,request,"validating",28,"场景及有效配置快照已提交",Json{{"nativeStage","scene_snapshot.completed"}});
    const auto gcodePartial=stdfs::u8path(prefix.u8string()+".gcode.partial");
    const auto gcodeFinal=stdfs::u8path(prefix.u8string()+".gcode");
    const auto previewPartial=stdfs::u8path(prefix.u8string()+".orcapv.partial");
    const auto previewFinal=stdfs::u8path(prefix.u8string()+".orcapv");
    budget.check();
    emit(sink,request,"slicing",30,"执行原生切片",Json{{"nativeStage","print_process.started"}});
    try { print.process(); }
    catch (const Slic3r::CanceledException&) { budget.check(); throw std::runtime_error("SLICING_CANCELED"); }
    budget.check();
    Slic3r::GCodeProcessorResult gcode;
    std::string generated;
    try { generated=print.export_gcode(gcodePartial.u8string(),&gcode,nullptr); }
    catch (const Slic3r::CanceledException&) {budget.check();throw std::runtime_error("SLICING_CANCELED");}
    if (generated.empty() || !stdfs::is_regular_file(stdfs::u8path(generated))) throw std::runtime_error("GCODE_NOT_CREATED");
    budget.check();
    const bool physicalToolReadback=Slic3r::HonorForgeToolRouting::enabled(project.config);
    if(physicalToolReadback){
        // Validate the final emitted physical tool commands through the same
        // native file-import path used when a G-code preview is reopened.
        Slic3r::GCodeProcessor readback;
        readback.apply_config(print.config());
        readback.process_file(generated,[&]{budget.check();});
        gcode=readback.extract_result();
    }
    std::vector<unsigned int> activeMaterialIds;
    const int sourceVersion=detail::source_plan_version(request);
    const bool sourcePlan=sourceVersion!=0;
    const auto logicalMaterials=print.extruders(true);
    const auto routing=physicalToolReadback?Slic3r::HonorForgeToolRouting::from_config(print.config()):Slic3r::HonorForgeToolRouting::Routing();
    const detail::SourceReadbackDomain readbackDomain(sourcePlan,
        sourcePlan?actualMaterialEvidence.at(sourceVersion==2?"executionMaterials":"logicalMaterials"):Json(),
        sourcePlan?actualMaterialEvidence.at("physicalBindings"):Json(),logicalMaterials,physicalToolReadback?&routing:nullptr);
    std::map<unsigned int,double> physicalUsage;
    for(const auto& usage:gcode.print_statistics.total_volumes_per_extruder){
        const unsigned int id=unsigned(readbackDomain.usage_id(usage.first,usage.second));
        physicalUsage[id]+=usage.second;
    }
    for(const auto& usage:physicalUsage)
        if(std::isfinite(usage.second) && usage.second>1e-9) activeMaterialIds.push_back(usage.first);
    validate_material_plan(project,activeMaterialIds);
    Json activeMaterialRoutes=Json::array();
    if(activeMaterialIds.size()>1 && actualMaterialEvidence.is_null())
        throw std::runtime_error("ACTUAL_MULTI_MATERIAL_EVIDENCE_REQUIRED");
    if(!actualMaterialEvidence.is_null()) {
        for(const auto id:activeMaterialIds) {
            const auto& bindings=actualMaterialEvidence.at("bindings");
            const auto binding=std::find_if(bindings.begin(),bindings.end(),[&](const auto& x){return x.at("materialId")==id;});
            if(binding==bindings.end())throw std::runtime_error("ACTUAL_MATERIAL_BINDING_MISSING");
            const auto& materials=actualMaterialEvidence.at("resolvedMaterialPresets");
            const auto material=std::find_if(materials.begin(),materials.end(),[&](const auto& x){return x.at("materialId")==id;});
            if(material==materials.end())throw std::runtime_error("ACTUAL_MATERIAL_PRESET_IDENTITY_MISSING");
            activeMaterialRoutes.push_back(Json{{"materialId",id},{"physicalSlot",binding->at("slot")},{"toolId",binding->at("tool")},
                {"materialPresetId",binding->at("materialPresetId")},{"materialPresetVersion",material->at("presetVersion")},
                {"family",material->at("family")},{"color",binding->at("color")},{"purpose",binding->at("purpose")}});
        }
    }
    auto plannedMaterials=logicalMaterials;
    if(sourcePlan){
        const auto closure=detail::source_physical_closure(actualMaterialEvidence.at(sourceVersion==2?"executionMaterials":"logicalMaterials"),logicalMaterials);
        plannedMaterials.assign(closure.begin(),closure.end());
    }
    for(const auto actual:activeMaterialIds)
        if(std::find(plannedMaterials.begin(),plannedMaterials.end(),actual)==plannedMaterials.end())
            throw std::runtime_error("UNPLANNED_EXTRUSION_MATERIAL:Actual output uses a logical material absent from the validated Print plan");
    // Native preview moves already carry the same logical filament domain as
    // usage. Preserve IDs and validate the same direct/plan/binding constraints.
    for(const auto& move:gcode.moves)if(move.type==Slic3r::EMoveType::Extrude)
        readbackDomain.material_id(move.extruder_id);
    Json preview=write_preview(gcode,previewPartial.u8string());
    budget.check();
    commit_file(stdfs::u8path(generated),gcodeFinal);
    commit_file(previewPartial,previewFinal);
    preview["previewPath"]=previewFinal.u8string();
    double volume=0,grams=0;
    const auto* densities=project.config.option<Slic3r::ConfigOptionFloats>("filament_density");
    for (const auto& usage:physicalUsage) {
        volume+=usage.second;
        if (!densities || usage.first>=densities->values.size() || densities->values[usage.first]<=0)
            throw std::runtime_error("FILAMENT_DENSITY_REQUIRED_FOR_METRICS");
        grams+=usage.second*densities->values[usage.first]/1000.0;
    }
    Json sourceEvidence;
    if(sourcePlan){
        Json usage=Json::array();
        for(const auto& route:activeMaterialRoutes){
            auto row=route;row["volumeMm3"]=physicalUsage.at(route.at("materialId").get<unsigned int>());usage.push_back(row);
        }
        sourceEvidence=Json{{"schemaVersion",sourceVersion},{"planSha256",actualMaterialEvidence.at("planSha256")},
            {"sourceIdentity",actualMaterialEvidence.at("sourceIdentity")},{"recipeSha256",actualMaterialEvidence.at("recipeSha256")},
            {"configSha256",json_sha256(config_json(project.config))},{"requestedConfigSha256",actualMaterialEvidence.at("configSha256")},
            {"globalSnapshotSha256",actualMaterialEvidence.at("globalSnapshotSha256")},{"logicalUsedIds",logicalMaterials},
            {"logicalUsageEvidenceSource","validated-print-plan"},{"actualPhysicalMaterialRoutes",activeMaterialRoutes},
            {"actualPhysicalUsage",usage},{"evidenceSource",physicalToolReadback?"gcode-processor-physical-tool-readback":"gcode-processor-logical-filament"}};
        if(sourceVersion==2)
            sourceEvidence["supportRoutes"]=actualMaterialEvidence.at("supportRoutes");
    }
    description["applyQualityPreset"]=false;
    Json out=preview;
    out.update(Json{{"schemaVersion",2},{"projectId",request.value("projectId",Json())},
        {"projectRevision",project.metadata.at("revision")},{"inputSha256",project.inputSha256},
        {"configSha256",json_sha256(config_json(project.config))},{"effectiveConfig",config_json(project.config)},
        {"requestedConfig",requestedConfig},{"requestedConfigSha256",json_sha256(requestedConfig)},
        {"materialPlanValidationVersion",activeMaterialIds.size()>1?2:1},{"activeMaterialIds",activeMaterialIds},
        {"activeMaterialRoutes",activeMaterialRoutes},{"actualFilamentLoadingVerified",false},
        {"actualSourceMaterialEvidence",sourceEvidence},
        {"previewMaterialIdDomain",sourcePlan?(sourceVersion==2?"source-execution-logical":"source-direct-logical"):"native-processor"},
        {"nativeMaterialConfigurationVerified",!actualMaterialEvidence.is_null()},
        {"filamentConfirmationSource",actualMaterialEvidence.is_null()?Json():Json("operator")},
        {"physicalToolGcodeReparsed",physicalToolReadback},
        {"materialFingerprint",actualMaterialEvidence.is_null()?Json():actualMaterialEvidence.at("materialFingerprint")},
        {"processFingerprint",actualMaterialEvidence.is_null()?Json():actualMaterialEvidence.at("processFingerprint")},
        {"jobId",text(request,"jobId")},{"attemptId",text(request,"attemptId")},{"state","succeeded"},
        {"quality",text(request,"quality","standard")},{"qualityPresetVersion","p1-v2"},
        {"outputMode",project.metadata.value("outputMode",Json("native"))},
        {"singleMaterialFilamentIndex",project.metadata.value("singleMaterialFilamentIndex",Json())},
        {"sourceColorCount",description["model"]["colors"].size()},
        {"engineVersion",sdk_version},{"sourceCommit",ORCA_MOBILE_SLICING_SOURCE_COMMIT},
        {"algorithmVersion",SMART_SLICE_ALGORITHM_VERSION},
        {"profileHash",request.value("smartSliceContext",Json::object()).value("profileHash",std::string())},
        {"capabilityHash",request.value("smartSliceContext",Json::object()).value("capabilityHash",std::string())},
        {"effectiveConfigHash",json_sha256(config_json(project.config))},
        {"sourceIdentityValidated",std::string(ORCA_MOBILE_SLICING_SOURCE_COMMIT)!="unknown"},
        {"gcodePath",gcodeFinal.u8string()},{"gcodeSize",stdfs::file_size(gcodeFinal)},
        {"gcodeSha256",file_sha256(gcodeFinal.u8string())},{"scenePath",description.at("scenePath")},
        {"sceneSha256",description.at("sceneSha256")},{"sceneSize",description.at("sceneSize")},
        {"snapshotPath",description.at("snapshotPath")},{"sceneMetadataPath",description.at("sceneMetadataPath")},
        {"sceneRanges",description.at("sceneRanges")},{"printVolume",description.at("printVolume")},
        {"colors",description["model"]["colors"]},{"palette",Json::array()},
        {"filamentVolumeMm3",volume},{"filamentGrams",grams},
        {"printTimeSeconds",gcode.print_statistics.modes[size_t(Slic3r::PrintEstimatedStatistics::ETimeMode::Normal)].time},
        {"calculationElapsedMs",std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-started).count()},
        {"warnings",Json::array()},{"project",description}});
    out["algorithmVersion"]=SMART_SLICE_ALGORITHM_VERSION;
    out["effectiveConfigHash"]=out.at("configSha256");
    const auto smartContext=request.value("smartSliceContext",Json::object());
    out["profileHash"]=smartContext.value("profileHash",std::string());
    out["capabilityHash"]=smartContext.value("capabilityHash",std::string());
    if(const auto* colors=project.config.option<Slic3r::ConfigOptionStrings>("filament_colour"))
        out["palette"]=colors->values;
    Json usages=Json::object();
    for(const auto& usage:physicalUsage) usages[std::to_string(usage.first)]=usage.second;
    out["filamentVolumePerSlotMm3"]=usages;
    out.update(filament_cost(project.config,usages,project.metadata.value("costCurrency",std::string())));
    for (const auto& warning:prepared.warnings) out["warnings"].push_back(describe_warning(project,warning));
    budget.check();
    auto manifest=prefix; manifest+=".result.json";
    out["manifestPath"]=manifest.u8string();
    write_json(manifest,out);
    emit(sink,request,"committed",100,"原生切片与预览产物已提交");
    return out;
}
} // namespace
Json source_material_plan_capabilities()
{
#ifdef ORCA_MOBILE_REAL_TRIANGULATION
    return source_plan_capabilities();
#else
    return Json();
#endif
}
Json textured_source_model_capabilities()
{
#ifdef ORCA_MOBILE_TEXTURE_IMPORT
    return Json{{"version",1},{"prepareOperation","prepareTexturedSourceModel"},
        {"sourceFormats",Json::array({"glb"})},{"modes",Json::array({"base-color-face-palette-v1"})},
        {"unitPolicies",Json::array({"source-units-as-mm","gltf-meters-to-mm"})},{"requiresCandidateConfirmation",true},
        {"embeddedImageCodecs",Json::array({"png","jpeg"})},{"externalResources",false},
        {"requiresUvColorTexture",true},
        {"maxFileBytes",268435456},{"maxImageDimension",8192},{"maxImagePixels",33554432}};
#else
    return Json();
#endif
}


Json describe_warning(const LoadedProject& project,const Slic3r::StringObjectException& warning)
{
    Json item{{"message",warning.string},{"kind","global"}};
    if(!warning.opt_key.empty()) {item["configKey"]=warning.opt_key;item["kind"]="config";}
    if(!warning.object) return item;
    // IDs survive slicing_model/Print copies. Use native identities, never text
    // guesses. Sequential-print clearance warnings can point to an instance.
    for(size_t oi=0;oi<project.model.objects.size();++oi) {
        const auto* object=project.model.objects[oi];
        if(warning.object->id()==object->id()) {item["objectIndex"]=oi;item["kind"]="object";return item;}
        for(size_t ii=0;ii<object->instances.size();++ii)
            if(warning.object->id()==object->instances[ii]->id()) {
                item["objectIndex"]=oi;item["instanceIndex"]=ii;item["kind"]="object";return item;
            }
        for(size_t vi=0;vi<object->volumes.size();++vi)
            if(warning.object->id()==object->volumes[vi]->id()) {
                item["objectIndex"]=oi;item["volumeIndex"]=vi;item["kind"]="object";return item;
            }
    }
    return item;
}

Json sdk_capabilities()
{
    Json metadata{{"schemaVersion",2},{"abiVersion","1.0"},{"contractVersion","1.2"},
        {"engineVersion",sdk_version},{"sourceCommit",ORCA_MOBILE_SLICING_SOURCE_COMMIT},
        {"sourceIdentityRequiresManifest",true},{"available",true},{"nativeSlicing",true},
#ifdef ORCA_MOBILE_REAL_TRIANGULATION
        {"executableTriangulation",true},{"multiMaterialRequiresConfirmation",true},{"selectedPlateId",true},
#endif
        {"nativeRecommendation",true},{"nativeProjectExport",true},{"completeProjectExport",true},{"strictMeshRepair",false},
        {"fullParameterSchema",true},{"remoteAI",false},{"nativeCheckpointResume",false},
        {"projectSessions",true},{"projectSessionHistoryOwner","caller"},{"maxProjectSessions",2},{"explicitPlateJournal",true},
        {"restoreProjectSnapshot",true},{"importPreparedModel",true},{"projectSessionSourceMaterialPlan",false},
        {"projectPresetCommands",true},
        {"projectGeometryTools",geometry_tools_capabilities().at("geometryTools")},
        {"instanceToolContractVersion",1},{"instanceToolShearPolicy","unsupported"},{"instanceToolMaxSourceTriangles",200000},{"instanceToolContextV1",true},{"worldInstanceMatrixCandidateV1",true},{"instanceToolQualification","unique-single-instance-stl-qualified-prefix"},
        {"projectGeometryHistoryOwner","caller"},{"geometryToolReplay",true},
        {"projectSessionOperations",Json::array({"openProjectSession","getProjectToolContext","getProjectSnapshot","prepareProjectTransaction","adoptProjectRevision","discardProjectTransaction","closeProjectSession"})},
        {"maxWorkers",1},{"formats",Json::array({"stl","obj","3mf"})},
        {"qualities",Json::array({"standard","fine","fast","smart"})}};
    metadata.update(geometry_tools_capabilities());
    metadata.update(detail::resource_limit_capabilities());
    metadata.update(parameter_command_capabilities());
    metadata.update(Json{{"nativeColorDocumentExport",true},{"nativeColorManufacturingConfig",true},
        {"printColorBridgeVersion",1},{"nativePrintValidationVersion",1}});
#ifdef ORCA_MOBILE_REAL_TRIANGULATION
    metadata["nativeColorDocumentRebind"]=true;
    metadata["materialPlanValidationVersions"]=Json::array({1,2});
    metadata["sourceMaterialPlan"]=source_material_plan_capabilities();
#else
    metadata["nativeColorDocumentRebind"]=false;
    metadata["materialPlanValidationVersions"]=Json::array({1});
#endif
#ifdef ORCA_MOBILE_TEXTURE_IMPORT
    metadata["texturedSourceModel"]=textured_source_model_capabilities();
    metadata["formats"].push_back("glb");
#endif
    return metadata;
}

Engine::Engine(std::string workspace):workspace_(std::move(workspace)),sessions_(std::make_unique<ProjectSessions>()) {}
Engine::~Engine() {cancel();}
void Engine::cancel() noexcept {canceled_.store(true);}
Json Engine::execute(const Json& raw,const EventSink& sink)
{
    if (text(raw,"operation")=="presets") return project_presets(raw);
    std::unique_lock<std::mutex> worker(workerMutex,std::try_to_lock);
    if (!worker.owns_lock()) throw std::runtime_error("BUSY:Only one native worker may execute");
    canceled_.store(false);
    const Json request=request_snapshot(raw);
    (void)detail::source_plan_version(request);
    const std::string operation=text(request,"operation","slice");
    if(request.contains("replayMode")||(request.contains("command")&&request["command"].is_object()&&request["command"].value("type",std::string())=="applyInstanceMatrixCanonicalV1"))
        throw std::runtime_error("EXTERNAL_CANONICAL_FORBIDDEN");
    if (operation=="capabilities") return sdk_capabilities();
    const auto limits=detail::resource_limits(request);
    tbb::global_control threads(tbb::global_control::max_allowed_parallelism,size_t(limits.maxThreads));
    Budget budget(canceled_,operation=="recommend"?limits.maxRecommendationMs:0,limits.maxMemoryBytes);
    if(operation=="openProjectSession" || operation=="getProjectToolContext" || operation=="getProjectSnapshot" || operation=="prepareProjectTransaction" ||
       operation=="adoptProjectRevision" || operation=="discardProjectTransaction" || operation=="closeProjectSession")
        return sessions_->execute(request,[&](const Json& r){return load(r,workspace_,[&]{budget.check();});},
            [&](LoadedProject& p,const std::string& key){
                // One opaque directory avoids repeating session and candidate
                // identities in every filename (notably Windows path budgets).
                const auto directory=stdfs::u8path(workspace_)/"session-artifacts"/json_sha256(key).substr(0,32);
                stdfs::create_directories(directory);
                return scene_and_snapshot(p,directory/"snapshot");
            },[&]{budget.check();});
    emit(sink,request,"importing",2,"读取工程快照");
    LoadedProject project=load(request,workspace_,[&]{budget.check();});
    budget.check();
    if(operation=="geometryCandidate") return geometry_candidate(project,request,workspace_,[&]{budget.check();});
    if(operation=="exportProject") return export_native_project(project,request,workspace_,budget);
    if(operation=="exportColorDocument") return export_color_document(project,request,workspace_,budget);
    if(operation=="prepareColorManufacturingConfig") return prepare_color_config(project,request);
    if(operation=="prepareSourceMaterialPlan") return prepare_source_material_plan(project,request);
    if(operation=="inspectSourceMaterials"){
        Json descriptorRequest=request;descriptorRequest["descriptorOnly"]=true;descriptorRequest["sourceMaterialPlanVersion"]=1;
        return prepare_source_material_plan(project,descriptorRequest);
    }
#ifdef ORCA_MOBILE_TEXTURE_IMPORT
    if(operation=="prepareTexturedSourceModel"){
        if(!project.metadata.contains("texturedSourceCandidate"))throw std::runtime_error("TEXTURED_SOURCE_GLB_REQUIRED");
        const auto description=scene_and_snapshot(project,root(request,workspace_)/artifact_key(request,project));
        return Json{{"schemaVersion",1},{"kind","textured-source-candidate-v1"},{"state","succeeded"},
            {"candidate",project.metadata.at("texturedSourceCandidate")},{"project",description}};
    }
#endif
    if(operation=="applyColorDocument") {
        apply_color_document(project,request,workspace_,budget);
        budget.check();
        // Persist a native 3MF derivative to retain objects, volumes, instances,
        // current effective configuration and applied native paint together.
        Json exportedRequest=request;exportedRequest["confirmDerivedProject"]=true;
        return export_native_project(project,exportedRequest,workspace_,budget);
    }
    if(operation=="preset") {
        apply_preset(project,text(request,"kind"),text(request,"presetId"));
        budget.check();
        Json description=scene_and_snapshot(project,root(request,workspace_)/artifact_key(request,project));
        return Json{{"schemaVersion",2},{"state","succeeded"},{"project",description}};
    }
    if(operation=="orientationPreview") {
        if(request.contains("sourceRevision") && request["sourceRevision"]!=project.metadata["revision"])
            throw std::runtime_error("ORIENTATION_SOURCE_REVISION_MISMATCH");
        Json out=orientation_preview(project,request);
        budget.check();
        // Temp project artifacts only; Android must not commit this description
        // until the user confirms command against sourceRevision/inputSha256.
        Json description=scene_and_snapshot(project,root(request,workspace_)/artifact_key(request,project));
        out["previewProject"]=description;out["schemaVersion"]=2;out["state"]="succeeded";
        return out;
    }
    if (operation=="import" || operation=="analyze" || operation=="update" || operation=="projectCommand") {
        // update callers submit the full durable command history; an optional
        // single command is appended once to that history before replay.
        if (request.contains("command")) {
            Json commands=request.value("projectCommands",Json::array()); commands.push_back(request["command"]);
            Json replay=request; replay["projectCommands"]=commands; replay.erase("command");
            project=load(replay,workspace_,[&]{budget.check();});
        }
        // Import may expose an off-bed source for preparation, but an update
        // cannot commit invalid placement and slicing always enforces the gate.
        if (operation=="update" || operation=="projectCommand") validate_project_bounds(project);
        if (request.value("applyQualityPreset",false) && !request.value("executeEffectiveConfig",false))
            project.config=smart_slice_config(project,request,text(request,"quality","standard"));
        Json description=scene_and_snapshot(project,root(request,workspace_)/artifact_key(request,project));
        description["applyQualityPreset"]=false;
        budget.check();
        return Json{{"schemaVersion",2},{"state","succeeded"},{"project",description},
            {"scenePath",description.at("scenePath")},{"inputSha256",project.inputSha256}};
    }
    if (operation=="slice" || operation=="validate" || operation=="validateProject") {
        const std::string quality=text(request,"quality","standard");
        if (quality!="standard" && quality!="fine" && quality!="fast" && quality!="smart") throw std::invalid_argument("QUALITY_UNSUPPORTED");
        if (quality=="smart" && !request.value("executeEffectiveConfig",false))
            throw std::invalid_argument("SMART_REQUIRES_CONFIRMED_EFFECTIVE_CONFIG");
        if (!request.value("executeEffectiveConfig",false)) project.config=smart_slice_config(project,request,quality);
        if(operation=="validateProject") return validate_print(project,request,sink,budget);
        return slice_one(project,request,sink,budget,workspace_);
    }
    if (operation=="recommend") {
        const Json analysis=smart_slice_plans(project,request);
        const Json baselineConfig=config_json(project.config);
        const auto baselineConfigSha=json_sha256(baselineConfig);
        Json out{{"schemaVersion",2},{"jobId",text(request,"jobId")},{"attemptId",text(request,"attemptId")},
            {"state","succeeded"},{"recommendationState","proposed"},{"projectId",request.value("projectId",Json())},
            {"sourceRevision",project.metadata.at("revision")},{"inputSha256",project.inputSha256},
            {"sourceConfigSha256",baselineConfigSha},{"candidates",Json::array()}};
        out["smartSliceAnalysis"]=analysis;
        out["algorithmVersion"]=SMART_SLICE_ALGORITHM_VERSION;
        out["profileHash"]=analysis.at("profileHash");out["capabilityHash"]=analysis.at("capabilityHash");
        out["effectiveConfigHash"]=analysis.at("effectiveConfigHash");
        const auto candidates=recommendation_candidates(project,request);
        for (const auto& plan:candidates) {
            budget.check();
            Json trial=describe_candidate(plan);
            trial["algorithmVersion"]=SMART_SLICE_ALGORITHM_VERSION;
            trial["profileHash"]=analysis.at("profileHash");trial["capabilityHash"]=analysis.at("capabilityHash");
            trial["sourceRevision"]=project.metadata.at("revision"); trial["sourceConfigSha256"]=baselineConfigSha;
            trial["inputSha256"]=project.inputSha256; trial["configSha256"]=json_sha256(config_json(plan.config));
            trial["schemaVersion"]=2; trial["sourceCommit"]=ORCA_MOBILE_SLICING_SOURCE_COMMIT;
            Json trialRequest=request;
            trialRequest["attemptId"]=text(request,"attemptId")+"-"+plan.candidateId;
            trialRequest["quality"]=plan.quality; trialRequest["executeEffectiveConfig"]=true;
            project.config=plan.config;
            emit(sink,request,"trial",int(out["candidates"].size()*25),"真实试切："+plan.candidateId,Json{{"candidateId",plan.candidateId}});
            try {
                const Json result=slice_one(project,trialRequest,EventSink{},budget,workspace_);
                trial["validated"]=true; trial["state"]="succeeded";
                // Complete requested/effective configs are archived in the trial
                // manifest. The aggregate transports each effective config once.
                trial["requestedConfigSha256"]=result.at("requestedConfigSha256");
                trial["config"]=result.at("effectiveConfig"); trial["configSha256"]=result.at("configSha256");
                trial["effectiveConfigHash"]=result.at("configSha256");
                trial["configDiff"]=Json::object();
                for (auto option=trial["config"].begin();option!=trial["config"].end();++option)
                    if (!baselineConfig.contains(option.key()) || baselineConfig[option.key()]!=option.value())
                        trial["configDiff"][option.key()]=Json{{"before",baselineConfig.value(option.key(),Json())},{"after",option.value()}};
                for (const char* key:{"gcodePath","gcodeSize","gcodeSha256","scenePath","sceneSha256","previewPath","previewSha256","layerCount","layerHeights","manifestPath"}) trial[key]=result.at(key);
                for(const char* key:{"filamentCost","costCurrency","costStatus"}) if(result.contains(key)) trial[key]=result.at(key);
                for(const char* key:{"materialPlanValidationVersion","activeMaterialIds","activeMaterialRoutes","actualFilamentLoadingVerified","nativeMaterialConfigurationVerified","filamentConfirmationSource","materialFingerprint","processFingerprint"})trial[key]=result.at(key);
                trial["metrics"]=Json{{"printTimeSeconds",result["printTimeSeconds"]},{"filamentVolumeMm3",result["filamentVolumeMm3"]},
                    {"filamentGrams",result["filamentGrams"]},{"calculationElapsedMs",result["calculationElapsedMs"]}};
                for (const auto& warning:result["warnings"]) trial["warnings"].push_back(warning);
            } catch (const std::exception& error) {
                budget.check(); // Timeout, memory or user cancellation ends the operation.
                trial["validated"]=false; trial["state"]="failed"; trial["error"]=error.what(); trial["warnings"].push_back(error.what());
            }
            out["candidates"].push_back(std::move(trial));
        }
        try {out.update(select_recommendation(out["candidates"],text(request,"preference","balanced")));}
        catch (const std::exception&) {throw std::runtime_error("NO_VALIDATED_RECOMMENDATION:"+out.dump());}
        emit(sink,request,"recommendation",100,"真实试切候选已完成",out);
        return out;
    }
    throw std::invalid_argument("OPERATION_UNSUPPORTED");
}
} // namespace orca::mobile::slicing
