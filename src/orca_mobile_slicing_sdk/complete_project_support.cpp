#include "project_support.hpp"
#include "libslic3r/Format/bbs_3mf.hpp"
#include "libslic3r/Preset.hpp"
#include <miniz.h>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <memory>
#include <map>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>

namespace orca::mobile::slicing {
CompleteProjectSource::~CompleteProjectSource()
{
    Slic3r::release_PlateData_list(plates);
    for(auto* preset:presets) delete preset;
}

void require_distinct_project_output(const std::string& inputPath,const std::string& outputPath)
{
    namespace fs=std::filesystem;
    const auto input=fs::weakly_canonical(fs::u8path(inputPath));
    const auto output=fs::weakly_canonical(fs::u8path(outputPath));
    // equivalent also covers Windows case aliases and existing hard links.
    if(input==output || (fs::exists(output) && fs::equivalent(input,output)))
        throw std::runtime_error("SOURCE_OVERWRITE_FORBIDDEN");
}

std::set<std::pair<size_t,size_t>> active_plate_members(const LoadedProject& project)
{
    std::set<std::pair<size_t,size_t>> result;
    if(!project.completeSource) {
        for(size_t oi=0;oi<project.model.objects.size();++oi)
            for(size_t ii=0;ii<project.model.objects[oi]->instances.size();++ii) result.emplace(oi,ii);
        return result;
    }
    const auto& plates=project.metadata.at("nativePlates");
    auto selected=project.metadata.value("selectedPlateId",std::string());
    if(selected.empty() && plates.size()==1 && !project.metadata.value("explicitPlateJournal",false)) selected=plates.front().at("id").get<std::string>();
    auto plate=std::find_if(plates.begin(),plates.end(),[&](const Json& item){return item.at("id")==selected;});
    if(plate==plates.end()) throw std::runtime_error("PLATE_SELECTION_REQUIRED");
    for(const auto& member:plate->at("members")) {
        const auto oi=member.at("objectIndex").get<size_t>(),ii=member.at("instanceIndex").get<size_t>();
        if(oi>=project.model.objects.size() || ii>=project.model.objects[oi]->instances.size())
            throw std::runtime_error("COMPLETE_PROJECT_PLATE_MEMBERSHIP_STALE");
        if(!result.emplace(oi,ii).second) throw std::runtime_error("COMPLETE_PROJECT_DUPLICATE_PLATE_MEMBER");
    }
    return result;
}

namespace {
std::string lower(std::string value)
{
    std::transform(value.begin(),value.end(),value.begin(),[](unsigned char c){return char(std::tolower(c));});
    return value;
}

bool source_preset(const std::string& name)
{
    const auto key=lower(name);
    return key.rfind("metadata/filament_settings_",0)==0 ||
           key.rfind("metadata/process_settings_",0)==0 ||
           key.rfind("metadata/machine_settings_",0)==0;
}

bool stale_output(const std::string& name)
{
    const auto key=lower(name);
    const std::vector<std::string> thumbnailPrefixes{"metadata/plate_","metadata/plate_no_light_","metadata/top_","metadata/pick_"};
    for(const auto& prefix:thumbnailPrefixes) if(key.rfind(prefix,0)==0 && key.size()>prefix.size()+4 &&
        key.compare(key.size()-4,4,".png")==0) {
        auto index=key.substr(prefix.size(),key.size()-prefix.size()-4);
        if(index.size()>6 && index.compare(index.size()-6,6,"_small")==0) index.resize(index.size()-6);
        if(!index.empty() && std::all_of(index.begin(),index.end(),[](unsigned char c){return std::isdigit(c)!=0;})) return true;
    }
    return key=="metadata/slice_info.config" || (key.size()>=6 && (key.compare(key.size()-6,6,".gcode")==0 ||
           (key.size()>=10 && key.compare(key.size()-10,10,".gcode.md5")==0)));
}

struct Reader {
    mz_zip_archive zip{};
    explicit Reader(const std::string& path) {
        if(!mz_zip_reader_init_file(&zip,path.c_str(),0)) throw std::runtime_error("PROJECT_ARCHIVE_OPEN_FAILED");
    }
    ~Reader(){mz_zip_reader_end(&zip);}
};

using Xml=boost::property_tree::ptree;
Xml opc_document(Reader& archive,const std::string& name,const std::string& root,const std::string& xmlNamespace)
{
    const int index=mz_zip_reader_locate_file(&archive.zip,name.c_str(),nullptr,0);
    if(index<0) throw std::runtime_error("PROJECT_OPC_ENTRY_MISSING:"+name);
    mz_zip_archive_file_stat stat{};
    if(!mz_zip_reader_file_stat(&archive.zip,mz_uint(index),&stat) || stat.m_uncomp_size>8*1024*1024)
        throw std::runtime_error("PROJECT_OPC_SIZE_INVALID:"+name);
    size_t size=0;void* data=mz_zip_reader_extract_to_heap(&archive.zip,mz_uint(index),&size,0);
    if(!data) throw std::runtime_error("PROJECT_OPC_READ_FAILED:"+name);
    const std::string text(static_cast<const char*>(data),size);mz_free(data);
    if(lower(text).find("<!doctype")!=std::string::npos || lower(text).find("<!entity")!=std::string::npos)
        throw std::runtime_error("PROJECT_OPC_DTD_UNSUPPORTED:"+name);
    Xml document;std::istringstream input(text);
    boost::property_tree::read_xml(input,document,boost::property_tree::xml_parser::trim_whitespace);
    auto value=document.get_child_optional(root);
    if(!value || value->get<std::string>("<xmlattr>.xmlns","")!=xmlNamespace)
        throw std::runtime_error("UNSUPPORTED_COMPLETE_OPC_NAMESPACE:"+name);
    return *value;
}

void validate_opc_relationships(Reader& archive)
{
    const std::set<std::string> supported{
        "http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel",
        "http://schemas.openxmlformats.org/package/2006/relationships/metadata/thumbnail",
        "http://schemas.bambulab.com/package/2021/cover-thumbnail-middle",
        "http://schemas.bambulab.com/package/2021/cover-thumbnail-small"};
    for(mz_uint i=0;i<mz_zip_reader_get_num_files(&archive.zip);++i) {
        mz_zip_archive_file_stat stat{};
        if(!mz_zip_reader_file_stat(&archive.zip,i,&stat)) throw std::runtime_error("PROJECT_ARCHIVE_STAT_FAILED");
        const std::string name=stat.m_filename,key=lower(name);
        if(key.size()<5 || key.compare(key.size()-5,5,".rels")!=0) continue;
        const auto document=opc_document(archive,name,"Relationships","http://schemas.openxmlformats.org/package/2006/relationships");
        std::set<std::string> ids;
        for(const auto& item:document) {
            if(item.first=="<xmlattr>" || item.first=="<xmlcomment>") continue;
            if(item.first!="Relationship") throw std::runtime_error("UNSUPPORTED_COMPLETE_OPC_RELATIONSHIP:"+name);
            const auto& attributes=item.second.get_child("<xmlattr>");
            for(const auto& attr:attributes)
                if(attr.first!="Id" && attr.first!="Type" && attr.first!="Target" && attr.first!="TargetMode")
                    throw std::runtime_error("UNSUPPORTED_COMPLETE_OPC_RELATIONSHIP_ATTRIBUTE:"+attr.first);
            const auto id=attributes.get<std::string>("Id",""),type=attributes.get<std::string>("Type","");
            const auto target=attributes.get<std::string>("Target","");
            if(id.empty() || !ids.insert(id).second || target.empty() ||
               !supported.count(type) || attributes.get<std::string>("TargetMode","Internal")!="Internal")
                throw std::runtime_error("UNSUPPORTED_COMPLETE_OPC_RELATIONSHIP:"+name+":"+id+":"+type);
            if(key=="_rels/.rels" && type=="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel" &&
               lower(target)!="/3d/3dmodel.model" && lower(target)!="3d/3dmodel.model")
                throw std::runtime_error("UNSUPPORTED_COMPLETE_OPC_ROOT_MODEL:"+target);
        }
    }
}

std::string merge_content_types(Reader& original,Reader& generated,const std::set<std::string>& retainedParts)
{
    constexpr const char* xmlNamespace="http://schemas.openxmlformats.org/package/2006/content-types";
    const auto source=opc_document(original,"[Content_Types].xml","Types",xmlNamespace);
    const auto fresh=opc_document(generated,"[Content_Types].xml","Types",xmlNamespace);
    Xml result;result.put("<xmlattr>.xmlns",xmlNamespace);std::map<std::string,std::string> definitions;
    for(const auto* document:{&fresh,&source}) for(const auto& item:*document) {
        if(item.first=="<xmlattr>" || item.first=="<xmlcomment>") continue;
        if(item.first!="Default" && item.first!="Override") throw std::runtime_error("UNSUPPORTED_COMPLETE_OPC_CONTENT_TYPE");
        const auto keyName=item.first=="Default"?"Extension":"PartName";
        const auto& attributes=item.second.get_child("<xmlattr>");
        for(const auto& attr:attributes) if(attr.first!=keyName && attr.first!="ContentType")
            throw std::runtime_error("UNSUPPORTED_COMPLETE_OPC_CONTENT_ATTRIBUTE:"+attr.first);
        const auto key=lower(attributes.get<std::string>(keyName,""));
        const auto value=attributes.get<std::string>("ContentType","");
        if(key.empty() || value.empty()) throw std::runtime_error("PROJECT_OPC_CONTENT_TYPE_INVALID");
        if(item.first=="Override") {
            auto part=key;
            if(part.front()=='/') part.erase(0,1);
            part=std::filesystem::u8path(part).lexically_normal().generic_u8string();
            if(!retainedParts.count(part)) {
                if(document==&source && mz_zip_reader_locate_file(&original.zip,part.c_str(),nullptr,0)>=0) continue;
                throw std::runtime_error("PROJECT_OPC_CONTENT_TYPE_TARGET_MISSING:"+part);
            }
        }
        const auto identity=item.first+":"+key;
        auto found=definitions.find(identity);
        if(found!=definitions.end()) {
            if(found->second!=value) throw std::runtime_error("UNSUPPORTED_COMPLETE_OPC_CONTENT_TYPE_CONFLICT:"+identity);
            continue;
        }
        definitions.emplace(identity,value);result.push_back(item);
    }
    Xml document;document.add_child("Types",result);std::ostringstream output;
    boost::property_tree::write_xml(output,document);
    return output.str();
}

// Native IO owns interpreted geometry/config/plate records. Keep uninterpreted
// source payloads and unchanged embedded presets byte-for-byte, without ever
// extracting them or executing embedded content. Fresh native records win.
Json preserve_source_payloads(const std::string& source,const std::string& output,const std::function<void()>& check,
                              const Json& referencedParts)
{
    Reader original(source),generated(output);
    const auto merged=output+".merge";
    require_distinct_project_output(source,merged);
    validate_opc_relationships(original);
    std::set<std::string> consumedGeometry;
    for(const auto& path:referencedParts) consumedGeometry.insert(lower(path.get<std::string>()));
    mz_zip_archive writer{};
    if(!mz_zip_writer_init_file(&writer,merged.c_str(),0)) throw std::runtime_error("PROJECT_ARCHIVE_CREATE_FAILED");
    bool finalized=false;
    try {
        std::set<std::string> names;
        std::set<std::string> originalNames;
        Json preserved=Json::array(),invalidated=Json::array(),supersededGeometry=Json::array();
        for(mz_uint i=0;i<mz_zip_reader_get_num_files(&generated.zip);++i) {
            if(check) check();
            mz_zip_archive_file_stat stat{};
            if(!mz_zip_reader_file_stat(&generated.zip,i,&stat)) throw std::runtime_error("PROJECT_ARCHIVE_STAT_FAILED");
            const auto key=lower(stat.m_filename);
            if(key=="[content_types].xml") continue;
            // Preset files represent immutable source presets, not current edits.
            if(source_preset(key) && mz_zip_reader_locate_file(&original.zip,stat.m_filename,nullptr,0)>=0) continue;
            if(!names.insert(key).second) throw std::runtime_error("PROJECT_ARCHIVE_DUPLICATE_ENTRY");
            if(!mz_zip_writer_add_from_zip_reader(&writer,&generated.zip,i)) throw std::runtime_error("PROJECT_ARCHIVE_COPY_FAILED");
        }
        names.insert("[content_types].xml");
        for(mz_uint i=0;i<mz_zip_reader_get_num_files(&original.zip);++i) {
            if(check) check();
            mz_zip_archive_file_stat stat{};
            if(!mz_zip_reader_file_stat(&original.zip,i,&stat)) throw std::runtime_error("PROJECT_ARCHIVE_STAT_FAILED");
            const std::string name=stat.m_filename,key=lower(name);
            if(!originalNames.insert(key).second) throw std::runtime_error("SOURCE_ARCHIVE_DUPLICATE_ENTRY");
            if(stale_output(name)) {invalidated.push_back(name);continue;}
            if(names.count(key)) continue;
            // The native writer has rebuilt every consumed component from the
            // complete Model. Do not keep the old mesh a second time as an
            // unreferenced archive part. Unconsumed opaque source data stays.
            bool superseded=consumedGeometry.count(key)!=0;
            const auto sourcePath=std::filesystem::u8path(key);
            const auto filename=sourcePath.filename().generic_u8string();
            if(sourcePath.parent_path().filename()=="_rels" && filename.size()>5 &&
               filename.compare(filename.size()-5,5,".rels")==0) {
                const auto owner=(sourcePath.parent_path().parent_path()/filename.substr(0,filename.size()-5)).generic_u8string();
                superseded=names.count(owner)!=0 || consumedGeometry.count(owner)!=0;
            }
            if(superseded) {supersededGeometry.push_back(name);continue;}
            const auto path=std::filesystem::u8path(name).lexically_normal();
            if(path.is_absolute() || name.find(':')!=std::string::npos || path.generic_u8string().rfind("..",0)==0)
                throw std::runtime_error("PROJECT_ARCHIVE_UNSAFE_ENTRY");
            if(!mz_zip_writer_add_from_zip_reader(&writer,&original.zip,i)) throw std::runtime_error("PROJECT_ARCHIVE_COPY_FAILED");
            names.insert(key);preserved.push_back(name);
        }
        const auto contentTypes=merge_content_types(original,generated,names);
        if(!mz_zip_writer_add_mem(&writer,"[Content_Types].xml",contentTypes.data(),contentTypes.size(),MZ_BEST_SPEED))
            throw std::runtime_error("PROJECT_OPC_CONTENT_TYPE_SAVE_FAILED");
        if(check) check();
        if(!mz_zip_writer_finalize_archive(&writer)) throw std::runtime_error("PROJECT_ARCHIVE_FINALIZE_FAILED");
        finalized=true;
        mz_zip_writer_end(&writer);
        // Readers must close their handles before Windows can replace the file.
        mz_zip_reader_end(&generated.zip);generated.zip={};
        std::error_code error;
        std::filesystem::remove(std::filesystem::u8path(output),error);
        if(error) throw std::runtime_error("PROJECT_ARCHIVE_REPLACE_FAILED:"+error.message());
        std::filesystem::rename(std::filesystem::u8path(merged),std::filesystem::u8path(output));
        return Json{{"preservedSourceEntries",preserved},{"invalidatedSourceOutputs",invalidated},
            {"omittedSupersededGeometryEntries",supersededGeometry}};
    } catch(...) {
        if(!finalized) mz_zip_writer_end(&writer);
        std::error_code ignored;std::filesystem::remove(std::filesystem::u8path(merged),ignored);
        throw;
    }
}
}

Json save_complete_project(const LoadedProject& project,const std::string& outputPath,const std::function<void()>& check)
{
    using namespace Slic3r;
    if(!project.completeSource || !project.metadata.value("completeProject",false))
        throw std::runtime_error("COMPLETE_PROJECT_SNAPSHOT_REQUIRED");
    require_distinct_project_output(project.inputPath,outputPath);
    if(check) check();
    Json blocked=Json::array();
    for(const auto& feature:project.metadata.value("blockingFeatures",Json::array()))
        if(feature.value("id",std::string())!="multiple_plates") blocked.push_back(feature);
    if(!blocked.empty()) throw std::runtime_error("UNSUPPORTED_COMPLETE_PROJECT:"+blocked.dump());

    Model model(project.model);
    // Model copies retain ObjectID, so the default second/PID/ID cache name
    // could collide with the still-live import cache. Own an export namespace.
    model.set_backup_path((std::filesystem::u8path(temporary_dir())/"orcaslicer_model"/"exports"/
        json_sha256(Json{{"output",outputPath}})).u8string());
    if(model.model_info) {
        model.model_info=std::make_shared<ModelInfo>(*model.model_info);
        for(const char* key:{"Thumbnail_Small","Thumbnail_Middle","Thumbnail","Poster"})
            model.model_info->metadata_items.erase(key);
    }
    // Loaded label IDs and freshly allocated in-memory ObjectIDs use different
    // namespaces. Never let a new instance's ObjectID collide with a source ID.
    std::set<size_t> labels;
    for(const auto* object:model.objects) for(const auto* instance:object->instances) {
        if(instance->loaded_id>size_t(std::numeric_limits<int>::max()))
            throw std::runtime_error("COMPLETE_PROJECT_INSTANCE_LABEL_OUT_OF_RANGE");
        if(instance->loaded_id && !labels.insert(instance->loaded_id).second)
            throw std::runtime_error("COMPLETE_PROJECT_DUPLICATE_INSTANCE_LABEL");
    }
    size_t nextLabel=1;
    for(auto* object:model.objects) for(auto* instance:object->instances) if(!instance->loaded_id) {
        while(labels.count(nextLabel)) ++nextLabel;
        if(nextLabel>size_t(std::numeric_limits<int>::max()))
            throw std::runtime_error("COMPLETE_PROJECT_INSTANCE_LABEL_EXHAUSTED");
        instance->loaded_id=nextLabel;labels.insert(nextLabel++);
    }
    if(!project.configScopes)throw std::runtime_error("COMPLETE_PROJECT_CONFIG_SCOPES_REQUIRED");
    const auto selected=project.metadata.value("selectedPlateId",std::string());
    // A direct effective-config mutation has no declared scope. Never infer a
    // root/plate edit from a selected view or silently serialize an ambiguous edit.
    if(config_json(project.config)!=project.configScopes->effective(selected))
        throw std::runtime_error("COMPLETE_PROJECT_UNSCOPED_CONFIG_CHANGE");
    auto global=restore_effective_config(project.configScopes->root());
    std::vector<std::unique_ptr<PlateData>> owned;
    PlateDataPtrs plates;
    for(const auto& item:project.metadata.at("nativePlates")) {
        const auto index=item.at("plateIndex").get<int>();
        auto source=std::find_if(project.completeSource->plates.begin(),project.completeSource->plates.end(),
            [&](const auto* p){return p && p->plate_index==index;});
        owned.push_back(source==project.completeSource->plates.end()?std::make_unique<PlateData>():std::make_unique<PlateData>(**source));
        auto* plate=owned.back().get();
        plate->config=restore_effective_config(project.configScopes->plate(item.at("id").get<std::string>()));
        plate->plate_index=index;plate->plate_name=item.value("name",std::string());plate->locked=item.value("locked",false);
        plate->objects_and_instances.clear();
        std::set<std::pair<int,int>> unique;
        for(const auto& member:item.at("members")) {
            const auto pair=std::make_pair(member.at("objectIndex").get<int>(),member.at("instanceIndex").get<int>());
            if(!unique.insert(pair).second) throw std::runtime_error("COMPLETE_PROJECT_DUPLICATE_PLATE_MEMBER");
            plate->objects_and_instances.push_back(pair);
        }
        for(const auto& member:plate->objects_and_instances)
            if(member.first<0 || size_t(member.first)>=model.objects.size() || member.second<0 ||
               size_t(member.second)>=model.objects[size_t(member.first)]->instances.size())
                throw std::runtime_error("COMPLETE_PROJECT_PLATE_MEMBERSHIP_STALE");
        // Saved slices refer to the old geometry/config revision. Keep source
        // originals intact, and require slicing the edited project again.
        plate->gcode_file.clear();plate->gcode_file_md5.clear();plate->statistics.clear();plate->is_sliced_valid=false;
        plate->thumbnail_file.clear();plate->no_light_thumbnail_file.clear();plate->top_file.clear();plate->pick_file.clear();
        plate->pattern_bbox_file.clear();plate->plate_thumbnail=ThumbnailData{};
        plate->gcode_prediction.clear();plate->gcode_weight.clear();plate->first_layer_time.clear();
        plate->slice_filaments_info.clear();plate->warnings.clear();
        plates.push_back(plate);
    }
    if(plates.empty()&&!project.metadata.value("explicitPlateJournal",false)) {
        owned.push_back(std::make_unique<PlateData>());auto* plate=owned.back().get();plate->plate_index=0;
        for(size_t oi=0;oi<model.objects.size();++oi)
            for(size_t ii=0;ii<model.objects[oi]->instances.size();++ii) plate->objects_and_instances.emplace_back(int(oi),int(ii));
        plates.push_back(plate);
    }
    if(!selected.empty()) {
        auto found=std::find_if(plates.begin(),plates.end(),[&](const auto* p){return std::to_string(p->plate_index+1)==selected;});
        if(found==plates.end()) throw std::runtime_error("SELECTED_PLATE_NOT_FOUND");
    }
    bind_config_enum_definitions(global);
    for(auto* plate:plates)bind_config_enum_definitions(plate->config);
    for(auto* object:model.objects) {
        auto config=object->config.get();bind_config_enum_definitions(config);object->config.assign_config(config);
        for(auto* volume:object->volumes) {auto config=volume->config.get();bind_config_enum_definitions(config);volume->config.assign_config(config);}
        for(auto& range:object->layer_config_ranges) {auto config=range.second.get();bind_config_enum_definitions(config);range.second.assign_config(config);}
    }
    StoreParams params;
    params.path=outputPath;params.model=&model;params.config=&global;
    params.plate_data_list=plates;params.project_presets=project.completeSource->presets;
    params.strategy=SaveStrategy::Zip64|SaveStrategy::Silence|SaveStrategy::UseLoadedId;
    params.proFn=[&](int,int,int,bool& canceled){try{if(check) check();}catch(...){canceled=true;}};
    if(!store_bbs_3mf(params)) {if(check) check();throw std::runtime_error("COMPLETE_PROJECT_SAVE_FAILED:"+bbs_3mf_last_error());}
    if(check) check();
    Json result{{"exportScope","complete-native-project"},{"plateCount",plates.size()},
        {"objectCount",model.objects.size()},{"embeddedPresetCount",params.project_presets.size()},
        {"cachedSlicesInvalidated",true},{"cachedViewportThumbnailsInvalidated",true},{"warnings",Json::array()}};
    if(project.metadata.value("sourceFormat",std::string())==".3mf")
        result.update(preserve_source_payloads(project.inputPath,outputPath,check,
            project.metadata.at("threeMfInspection").value("referencedModelParts",Json::array())));
    if(check) check();
    if(file_sha256(project.inputPath)!=project.inputSha256) throw std::runtime_error("SOURCE_CHANGED_DURING_SAVE");
    return result;
}
} // namespace orca::mobile::slicing
