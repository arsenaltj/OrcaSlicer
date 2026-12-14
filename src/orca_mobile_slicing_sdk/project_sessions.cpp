#include "project_tool_context.hpp"
#include "project_sessions.hpp"
#include <atomic>
#include <chrono>
#include <filesystem>
#include <limits>
#include <random>
#include <stdexcept>

namespace orca::mobile::slicing {
namespace {
std::atomic<uint64_t> serial{0};
std::string required_text(const Json& j,const char* k) {
 if(!j.contains(k)||!j[k].is_string()||j[k].get_ref<const std::string&>().empty()||j[k].get_ref<const std::string&>().size()>4096)
  throw std::runtime_error(std::string("SESSION_IDENTITY_REQUIRED:")+k);
 return j[k].get<std::string>();
}
uint64_t number(const Json& j,const char* k) {
 if(!j.contains(k)||!j[k].is_number_integer()||j[k].get<int64_t>()<0) throw std::runtime_error(std::string("SESSION_REVISION_REQUIRED:")+k);
 return j[k].get<uint64_t>();
}
std::string fresh() {
 static const auto nonce=std::to_string(std::random_device{}())+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
 return json_sha256(Json::array({nonce,++serial})).substr(0,32);
}
Json authority(const Json& r) {
 Json a;for(const auto* k:{"workspaceId","projectId","inputSha256"})a[k]=required_text(r,k);
 a["revision"]=number(r,"revision");a["geometryRevision"]=number(r,"geometryRevision");
 a["activationGeneration"]=number(r,"activationGeneration");return a;
}
void bound(const Json& r,const Json& a) {
 for(const auto* k:{"workspaceId","projectId","inputSha256","activationGeneration"})
  if(!r.contains(k)||r[k]!=a.at(k))throw std::runtime_error(std::string("SESSION_IDENTITY_MISMATCH:")+k);
}
void expected(const Json& r,const Json& a) {
 if(number(r,"expectedRevision")!=a.at("revision")||number(r,"expectedGeometryRevision")!=a.at("geometryRevision"))
  throw std::runtime_error("PROJECT_REVISION_CONFLICT");
}
Json verified_dependencies(const Json& r) {
 Json refs=r.value("dependencyRefs",Json::array());
 if(!refs.is_array()||refs.size()>4096)throw std::runtime_error("INVALID_DEPENDENCY_REFS");
 for(auto& ref:refs) {
  if(!ref.is_object())throw std::runtime_error("INVALID_DEPENDENCY_REF");
  const auto path=required_text(ref,"path"),sha=required_text(ref,"sha256");
  if(sha.size()!=64||file_sha256(path)!=sha)throw std::runtime_error("DEPENDENCY_IDENTITY_MISMATCH");
  const auto size=std::filesystem::file_size(std::filesystem::u8path(path));
  if(!ref.contains("sizeBytes")||!ref["sizeBytes"].is_number_integer()||ref["sizeBytes"].get<int64_t>()<0||ref["sizeBytes"].get<uint64_t>()!=size)
   throw std::runtime_error("DEPENDENCY_SIZE_MISMATCH");
  if(ref.contains("kind"))required_text(ref,"kind");else ref["kind"]="dependency";
 }
 return refs;
}
void bind_command_dependencies(Json& source) {
 Json refs=verified_dependencies(source);
 auto append=[&](const Json& ref) {
  const auto path=std::filesystem::weakly_canonical(std::filesystem::u8path(ref.at("path").get<std::string>()));
  for(const auto& old:refs)if(std::filesystem::weakly_canonical(std::filesystem::u8path(old.at("path").get<std::string>()))==path) {
   if(old.at("sha256")!=ref.at("sha256")||old.at("sizeBytes")!=ref.at("sizeBytes"))throw std::runtime_error("DEPENDENCY_REFERENCE_CONFLICT");
   return;
  }
  refs.push_back(ref);
 };
 for(const auto& raw:source.at("projectCommands")) {
 const auto command=has_tool_canonical(source.at("projectCommands"))?tool_semantic_json(raw):raw;
 if(command.is_object()&&command.value("type",std::string())=="importPreparedModel") {
  if(!command.contains("dependencyRefs"))throw std::runtime_error("IMPORT_DEPENDENCY_REFS_REQUIRED");
  for(const auto& ref:verified_dependencies(command))append(ref);
  for(const auto* key:{"inputPath","appearancePath"})if(command.contains(key)) {
   const auto path=required_text(command,key);const auto sha=required_text(command,std::string(key)=="inputPath"?"inputSha256":"appearanceSha256");
   if(file_sha256(path)!=sha)throw std::runtime_error("IMPORT_DEPENDENCY_IDENTITY_MISMATCH");
   append(Json{{"path",path},{"sha256",sha},{"sizeBytes",std::filesystem::file_size(std::filesystem::u8path(path))},{"kind",std::string(key)=="inputPath"?"preparedModel":"appearance"}});
  }
 }
 }
 source["dependencyRefs"]=refs;
}
void verify_tool_publication(const Json& snapshot) {
 try {
  for(const auto& keys:std::vector<std::pair<std::string,std::string>>{{"scenePath","sceneSha256"},{"aliasTablePath","aliasTableSha256"},{"sourceProfilePath","sourceProfileSha256"}})
   if(snapshot.contains(keys.first)&&file_sha256(snapshot.at(keys.first).get<std::string>())!=snapshot.at(keys.second))
    throw std::runtime_error("TOOL_PUBLICATION_ARTIFACT_CHANGED");
  const auto& map=snapshot.at("canonicalFaceMapping");
  if(file_sha256(map.at("path").get<std::string>())!=map.at("sha256"))throw std::runtime_error("TOOL_PUBLICATION_ARTIFACT_CHANGED");
 } catch(const std::exception&) {throw std::runtime_error("TOOL_PUBLICATION_ARTIFACT_CHANGED");}
}
void verify_artifacts(const Json& refs) {
 for(const auto& ref:refs) {
  const auto path=ref.at("path").get<std::string>();
  if(file_sha256(path)!=ref.at("sha256")||std::filesystem::file_size(std::filesystem::u8path(path))!=ref.at("sizeBytes").get<uint64_t>())
   throw std::runtime_error("CANDIDATE_ARTIFACT_IDENTITY_MISMATCH");
 }
}
Json artifact_refs(const Json& p,const Json& source) {
 Json a=source.at("dependencyRefs");
 const auto input=source.at("inputPath").get<std::string>();
 a.push_back(Json{{"kind","sourceInput"},{"path",input},{"sha256",source.at("inputSha256")},{"sizeBytes",std::filesystem::file_size(std::filesystem::u8path(input))}});
 for(const auto* key:{"scenePath","snapshotPath","sourceProfilePath","aliasTablePath"})if(p.contains(key)&&p[key].is_string()) {
  auto path=p[key].get<std::string>();a.push_back(Json{{"kind",key},{"path",path},{"sha256",file_sha256(path)},{"sizeBytes",std::filesystem::file_size(std::filesystem::u8path(path))}});
 }
 if(p.contains("canonicalFaceMapping")) {
  const auto& map=p.at("canonicalFaceMapping");const auto path=map.at("path").get<std::string>();
  a.push_back(Json{{"kind","canonicalFaceMapping"},{"path",path},{"sha256",file_sha256(path)},{"sizeBytes",std::filesystem::file_size(std::filesystem::u8path(path))}});
 }
 return a;
}
}
Json ProjectSessions::execute(const Json& r,const Loader& load,const Describer& describe,const std::function<void()>& check) {
 const auto op=required_text(r,"operation");
 if(r.contains("replayMode"))throw std::runtime_error("EXTERNAL_REPLAY_MODE_FORBIDDEN");
 if(op=="openProjectSession") {
  if(r.contains("sourceMaterialPlanVersion") || r.contains("texturedSource"))
   throw std::runtime_error("SOURCE_MATERIAL_SESSION_UNSUPPORTED");
  auto a=authority(r);Json source=r;source["projectRevision"]=a["revision"];source["completeProject"]=true;source["explicitPlateJournal"]=true;
  source["executeEffectiveConfig"]=true;source["applyQualityPreset"]=false;
  source["projectCommands"]=r.value("projectCommands",Json::array());
  source["dependencyRefs"]=verified_dependencies(r);
  if(!source["projectCommands"].is_array())throw std::runtime_error("PROJECT_COMMANDS_MUST_BE_ARRAY");
  bind_command_dependencies(source);
  if(has_tool_canonical(source["projectCommands"])) {
   if(source.value("commandPrefixHashVersion",std::string())!=tool_canonical_encoding)throw std::runtime_error("CANONICAL_PREFIX_VERSION_REQUIRED");
   a["commandPrefixHashVersion"]=tool_canonical_encoding;
  }
  a["commandPrefixHash"]=project_journal_hash(source["projectCommands"]);
  if(r.contains("commandPrefixHash")&&r["commandPrefixHash"]!=a["commandPrefixHash"])throw std::runtime_error("COMMAND_PREFIX_MISMATCH");
  // Reopening explicitly replaces only the cache; failed load keeps old sessions.
  if(sessions_.size()>=2)throw std::runtime_error("SESSION_RESOURCE_LIMIT");
  auto project=std::make_unique<LoadedProject>(load(source));check();
  if(project->metadata.contains("entityAliasTableV1"))source["entityAliasTableV1"]=project->metadata.at("entityAliasTableV1");
  const auto id=fresh();a["sessionId"]=id;
  auto snapshot=describe(*project,id+"/committed");snapshot["sessionAuthority"]=a;check();
  sessions_.emplace(id,Session{source,a,std::move(project),snapshot,{}});
  return Json{{"state","succeeded"},{"authority",a},{"project",snapshot},{"durableHistoryOwner","caller"}};
 }
 const auto id=required_text(r,"sessionId");auto it=sessions_.find(id);
 if(it==sessions_.end())throw std::runtime_error("PROJECT_SESSION_NOT_FOUND");auto& s=it->second;
 if(op!="getProjectToolContext"||r.contains("workspaceId")||r.contains("projectId")||r.contains("inputSha256")||r.contains("activationGeneration"))bound(r,s.identity);check();
 if(op=="closeProjectSession") {sessions_.erase(it);return Json{{"state","closed"},{"sessionId",id}};}
 if(file_sha256(s.project->inputPath)!=s.identity.at("inputSha256"))throw std::runtime_error("INPUT_IDENTITY_MISMATCH");
 if(op=="getProjectSnapshot") {
  verified_dependencies(s.source);
  return Json{{"state","succeeded"},{"authority",s.identity},{"project",s.snapshot},{"durableHistoryOwner","caller"}};
 }
 if(op=="getProjectToolContext") {
  verified_dependencies(s.source);verify_tool_publication(s.snapshot);
  auto d=instance_tool_descriptor(*s.project);const auto& a=d.at("entityAliasTableV1");
  const auto& selected=r.at("selection");
  if(selected.value("scope",std::string())!="instance")throw std::runtime_error("TOOL_SELECTION_SCOPE_UNSUPPORTED");
  for(const auto* k:{"objectId","instanceId"})if(selected.at(k)!=a.at(k))throw std::runtime_error("TOOL_ALIAS_MISMATCH");
  for(const auto* k:{"objectIndex","instanceIndex"})checked_json_integer(selected.at(k),0,0,"TOOL_SLOT_MISMATCH");
  const auto& caller=r.at("callerBinding");
  for(const auto* k:{"workspaceId","projectId","inputSha256","revision","geometryRevision"})if(caller.at(k)!=s.identity.at(k))throw std::runtime_error("TOOL_CALLER_BINDING_MISMATCH");
  for(const auto* k:{"sceneSha256","entityMapVersion"})if(caller.at(k)!=s.snapshot.at(k))throw std::runtime_error("TOOL_PUBLICATION_MISMATCH");
  d["sourceIdentity"]=Json{{"actualInputSha256",s.project->inputSha256},{"canonicalReplayHash",tool_canonical_hash(s.source.at("projectCommands"))},
   {"sceneSha256",s.snapshot.at("sceneSha256")},{"entityMapVersion",s.snapshot.at("entityMapVersion")}};
  d["toolCanonicalEncoding"]=tool_canonical_encoding;
  d["effectiveConfigHash"]=json_sha256(config_json(s.project->config));
  d["nativeContextHash"]=json_sha256(d);d["nativeContextId"]=fresh();d["callerBindingEcho"]=caller;
  d["state"]="succeeded";d["durableHistoryOwner"]="caller";
  s.toolContext=d;return d;
 }
 const auto requestId=required_text(r,"requestId");
 if(op=="prepareProjectTransaction") {
  const auto bodyHash=json_sha256(r);auto prior=s.requests.find(requestId);
  if(prior!=s.requests.end()) {
   if(prior->second.bodyHash!=bodyHash)throw std::runtime_error("REQUEST_ID_CONFLICT");
   if(prior->second.project)verify_artifacts(prior->second.reply.at("artifacts"));
   return prior->second.reply;
  }
  expected(r,s.identity);
  if(s.identity.at("revision").get<uint64_t>()>=uint64_t(std::numeric_limits<int64_t>::max())||
     s.identity.at("geometryRevision").get<uint64_t>()>=uint64_t(std::numeric_limits<int64_t>::max()))throw std::runtime_error("PROJECT_REVISION_OVERFLOW");
  if(s.requests.size()>=128)throw std::runtime_error("SESSION_RECEIPT_CACHE_LIMIT_REOPEN_REQUIRED");
  for(const auto& item:s.requests)if(item.second.project)throw std::runtime_error("PROJECT_CANDIDATE_BUSY");
  const bool restoring=r.contains("restoreRequest");
  if(!restoring)verified_dependencies(s.source);
  Json next=s.source;
  if(restoring) {
   const auto& restore=r.at("restoreRequest");
   if(restore.contains("sourceMaterialPlanVersion") || restore.contains("texturedSource"))
    throw std::runtime_error("SOURCE_MATERIAL_SESSION_UNSUPPORTED");
   if(!restore.is_object()||r.contains("commands")||r.contains("config"))throw std::runtime_error("RESTORE_REQUEST_EXCLUSIVE");
   for(const auto* k:{"workspaceId","projectId","inputSha256"})
    if(!restore.contains(k)||restore.at(k)!=s.identity.at(k))throw std::runtime_error("RESTORE_IDENTITY_MISMATCH");
   if(std::filesystem::weakly_canonical(std::filesystem::u8path(required_text(restore,"inputPath")))!=
      std::filesystem::weakly_canonical(std::filesystem::u8path(s.source.at("inputPath").get<std::string>())))throw std::runtime_error("RESTORE_SOURCE_PATH_MISMATCH");
   for(const auto* k:{"sessionId","authority","sessionAuthority","committedAuthority","snapshotPath"})
    if(restore.contains(k))throw std::runtime_error("RESTORE_AUTHORITY_OVERRIDE_FORBIDDEN");
   if(!restore.contains("projectCommands")||!restore.at("projectCommands").is_array()||!restore.contains("config")||!restore.at("config").is_object()||!restore.contains("dependencyRefs"))
    throw std::runtime_error("RESTORE_REQUEST_INCOMPLETE");
   if(restore.contains("commandPrefixHash")&&restore.at("commandPrefixHash")!=project_journal_hash(restore.at("projectCommands")))throw std::runtime_error("COMMAND_PREFIX_MISMATCH");
   next=Json::object();
   for(const auto* k:{"inputPath","inputSha256","projectCommands","config","entityAliasTableV1","commandPrefixHashVersion","transforms","selectedPlateId","quality","devicePresetId","materialPresetId","devicePresetSourceRefs","materialPresetSourceRefs","devicePresetUnsupportedSourceOptions","materialPresetUnsupportedSourceOptions","presetCatalogVersion","costCurrency","smartSliceContext","multiMaterialConfirmed"})
    if(restore.contains(k))next[k]=restore.at(k);
   next["dependencyRefs"]=verified_dependencies(restore);
   next["operation"]="openProjectSession";next["schemaVersion"]=2;next["completeProject"]=true;next["explicitPlateJournal"]=true;
   next["executeEffectiveConfig"]=true;next["applyQualityPreset"]=false;
   for(const auto* k:{"workspaceId","projectId","activationGeneration"})next[k]=s.identity.at(k);
  }
  auto commands=next.value("projectCommands",Json::array());
  const auto delta=r.value("commands",Json::array());
  if(!delta.is_array()||delta.size()>64)throw std::runtime_error("INVALID_TRANSACTION_COMMANDS");
  Json normalization;
  for(const auto& command:delta) {
   const auto type=command.is_object()?command.value("type",std::string()):std::string();
   if(command.contains("replayMode")||type=="applyInstanceMatrixCanonicalV1")throw std::runtime_error("EXTERNAL_CANONICAL_FORBIDDEN");
   if(type=="transformMatrix") {
    if(delta.size()!=1||r.contains("config")||s.toolContext.is_null())throw std::runtime_error("NATIVE_TOOL_CONTEXT_REQUIRED");
    verify_tool_publication(s.snapshot);
    auto canonical=normalize_instance_matrix(*s.project,command,s.toolContext,r,bodyHash);
    normalization=Json{{"originRequestId",requestId},{"originBodyHash",r.at("originBodyHash")},{"nativeRequestHash",bodyHash},
     {"toolCanonicalEncoding",tool_canonical_encoding},{"priorCanonicalPrefixHash",tool_canonical_hash(commands)},{"canonicalCommandHashes",Json::array({canonical.at("canonicalCommandHash")})},
     {"sourceIdentityDigest",canonical.at("sourceIdentityDigest")},{"targetAlias",canonical.at("targetAlias")},{"objectAlias",canonical.at("objectAlias")},{"targetTopologyFingerprint",canonical.at("targetTopologyFingerprint")},
     {"beforeMatrix16",canonical.at("beforeMatrix16")},{"absoluteAfterMatrix16",canonical.at("absoluteAfterMatrix16")}};
    commands.push_back(canonical);
   } else commands.push_back(command);
  }
  bool edited=restoring||!delta.empty();
  if(r.contains("config")&&!r["config"].is_object())throw std::runtime_error("INVALID_CONFIG_OVERRIDE");
  if(r.contains("config")&&!r["config"].empty()) {
   validate_parameter_patch(r["config"],"project");
   // Keep edits in chronological journal order, including after a preset reset.
   commands.push_back(Json{{"type","setParameters"},{"scope","project"},{"values",r["config"]}});edited=true;
  }
  next["projectCommands"]=commands;
  if(has_tool_canonical(commands))next["commandPrefixHashVersion"]=tool_canonical_encoding;else next.erase("commandPrefixHashVersion");
  if(!edited)throw std::runtime_error("EMPTY_PROJECT_TRANSACTION");
  next["projectRevision"]=s.identity.at("revision").get<uint64_t>()+1;
  bind_command_dependencies(next);
  auto project=std::make_unique<LoadedProject>(load(next));
  if(!project->metadata.value("selectedPlateId",std::string()).empty())validate_project_bounds(*project);
  else for(const auto* object:project->model.objects)for(size_t ii=0;ii<object->instances.size();++ii) {
   const auto bounds=object->instance_bounding_box(ii);
   if(!bounds.defined||!bounds.min.allFinite()||!bounds.max.allFinite())throw std::runtime_error("INVALID_MODEL_BOUNDS");
  }
  check();
  Json a=s.identity;a["revision"]=next["projectRevision"];
  // Conservative invalidation is safe for material/placement changes too.
  a["geometryRevision"]=s.identity.at("geometryRevision").get<uint64_t>()+((restoring||!delta.empty())?1:0);
  a["commandPrefixHash"]=project_journal_hash(commands);
  if(has_tool_canonical(commands))a["commandPrefixHashVersion"]=tool_canonical_encoding;else a.erase("commandPrefixHashVersion");
  next["revision"]=a["revision"];next["geometryRevision"]=a["geometryRevision"];next["commandPrefixHash"]=a["commandPrefixHash"];
  project->metadata["geometryRevision"]=a["geometryRevision"];
  const auto candidate=fresh();auto snapshot=describe(*project,id+"/"+candidate);snapshot["sessionAuthority"]=a;check();
  Json reply{{"state","prepared"},{"candidateId",candidate},{"requestId",requestId},{"requestHash",bodyHash},
   {"authority",a},{"project",snapshot},{"normalizedRequest",next},{"normalizedCommands",commands},
   {"artifacts",artifact_refs(snapshot,next)},{"requiresCallerCommit",true},{"durableHistoryOwner","caller"}};
  if(!normalization.is_null()) {normalization["candidateId"]=candidate;reply["normalizationBinding"]=normalization;}
  s.toolContext=Json();
  s.requests.emplace(requestId,Candidate{candidate,bodyHash,next,reply,std::move(project)});return reply;
 }
 if(op=="discardProjectTransaction") {
  auto ci=s.requests.find(requestId);if(ci==s.requests.end())throw std::runtime_error("PROJECT_CANDIDATE_NOT_FOUND");auto& c=ci->second;
  if(required_text(r,"candidateId")!=c.id||required_text(r,"requestHash")!=c.bodyHash)throw std::runtime_error("PROJECT_CANDIDATE_IDENTITY_MISMATCH");
  if(c.reply.value("state",std::string())=="adopted")throw std::runtime_error("PROJECT_ALREADY_COMMITTED");
  c.project.reset();c.reply["state"]="discarded";
  return Json{{"state","discarded"},{"requestId",requestId},{"authority",s.identity}};
 }
 if(op=="adoptProjectRevision") {
  auto ci=s.requests.find(requestId);if(ci==s.requests.end())throw std::runtime_error("PROJECT_CANDIDATE_NOT_FOUND");auto& c=ci->second;
  if(required_text(r,"candidateId")!=c.id||required_text(r,"requestHash")!=c.bodyHash)throw std::runtime_error("PROJECT_CANDIDATE_IDENTITY_MISMATCH");
  if(c.reply.value("state",std::string())=="discarded")throw std::runtime_error("PROJECT_CANDIDATE_DISCARDED");
  if(r.value("committedAuthority",Json())!=c.reply.at("authority"))throw std::runtime_error("COMMITTED_AUTHORITY_MISMATCH");
  if(!c.project) {
   if(s.identity!=c.reply.at("authority"))throw std::runtime_error("PROJECT_REVISION_CONFLICT");
   return Json{{"state","adopted"},{"requestId",requestId},{"authority",s.identity},{"project",s.snapshot},{"durableHistoryOwner","caller"}};
  }
  expected(r,s.identity);verify_artifacts(c.reply.at("artifacts"));check();
  s.toolContext=Json();
  s.source=c.request;s.identity=c.reply.at("authority");s.snapshot=c.reply.at("project");s.project=std::move(c.project);
  c.reply["state"]="adopted";
  return Json{{"state","adopted"},{"requestId",requestId},{"authority",s.identity},{"project",s.snapshot},{"durableHistoryOwner","caller"}};
 }
 throw std::runtime_error("PROJECT_SESSION_OPERATION_UNSUPPORTED");
}
}
