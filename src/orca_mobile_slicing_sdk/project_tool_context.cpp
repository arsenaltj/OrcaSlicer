#include "project_tool_context.hpp"
#include <cmath>
#include <algorithm>
#include <limits>
#include <set>
#include <cctype>
#include <filesystem>
#include <stdexcept>
namespace orca::mobile::slicing {
namespace {
using Slic3r::Transform3d;
using Slic3r::Vec3d;
void demand(bool value,const char* error) {if(!value)throw std::runtime_error(error);}
Json matrix_json(const Transform3d& m) {
 Json a=Json::array();for(int col=0;col<4;++col)for(int row=0;row<4;++row) {
  const double value=m.matrix()(row,col);
  if(std::isfinite(value)&&std::abs(value)<=1e6&&std::floor(value)==value)a.push_back(int64_t(value));
  else a.push_back(value);
 }return a;
}
Transform3d matrix(const Json& a) {
 demand(a.is_array()&&a.size()==16,"INVALID_TOOL_MATRIX");
 Transform3d m=Transform3d::Identity();
 for(int i=0;i<16;++i) {
  demand(a[i].is_number(),"INVALID_TOOL_MATRIX");
  double v=a[i].get<double>();demand(std::isfinite(v)&&std::abs(v)<=1e6,"INVALID_TOOL_MATRIX");
  m.matrix()(i%4,i/4)=v;
 }
 demand(m.matrix()(3,0)==0&&m.matrix()(3,1)==0&&m.matrix()(3,2)==0&&m.matrix()(3,3)==1,"INVALID_TOOL_AFFINE");
 demand(std::abs(m.linear().determinant())>1e-12,"SINGULAR_TOOL_MATRIX");return m;
}
void validate_supported_matrix(const Transform3d& m) {
 matrix(matrix_json(m));
 for(int i=0;i<3;++i)for(int j=i+1;j<3;++j)
  demand(std::abs(m.linear().col(i).normalized().dot(m.linear().col(j).normalized()))<=1e-9,"TOOL_SHEAR_UNSUPPORTED_POLICY");
}
bool alias_preserving(const Json& c) {
 if(!c.is_object())return false;
 const auto t=c.value("type",std::string());
 return t=="applyInstanceMatrixCanonicalV1"||t=="setParameters"||t=="applyPreset"||t=="assignMaterial"||t=="material"||
        t=="createPlate"||t=="selectPlate"||t=="updatePlate"||t=="assignPlateMembers";
}
const Json& alias(const LoadedProject& p) {
 if(p.metadata.contains("instanceToolUnsupportedReason"))throw std::runtime_error(p.metadata.at("instanceToolUnsupportedReason").get<std::string>());
 demand(p.metadata.contains("entityAliasTableV1")&&p.metadata.at("entityAliasTableV1").is_object(),"ENTITY_ALIAS_UNPROVABLE");
 return p.metadata.at("entityAliasTableV1");
}
void selection(const Json& s,const Json& a) {
 demand(s.is_object()&&s.value("scope",s.value("selectionScope",std::string("instance")))=="instance","TOOL_SELECTION_SCOPE_UNSUPPORTED");
 for(const auto* k:{"objectId","instanceId"})demand(s.contains(k)&&s.at(k)==a.at(k),"TOOL_ALIAS_MISMATCH");
 for(const auto* k:{"objectIndex","instanceIndex"})
  demand(s.contains(k)&&checked_json_integer(s.at(k),0,0,"TOOL_SLOT_MISMATCH")==0,"TOOL_SLOT_MISMATCH");
}
void fields(const Json& c) {
 demand(c.value("space",std::string())=="world"&&c.value("matrixLayout",std::string())=="columnMajor"&&
        c.value("lengthUnit",std::string())=="mm","TOOL_MATRIX_CONTRACT_MISMATCH");
}
}
Json tool_semantic_json(const Json& value) {
 if(value.is_number()) {
  const double number=value.get<double>();
  demand(std::isfinite(number)&&std::abs(number)<=9007199254740991.0,"TOOL_CANONICAL_NUMBER_RANGE");
  if(std::floor(number)==number)return Json(int64_t(number));
  return Json(number);
 }
 if(value.is_array()) {Json result=Json::array();for(const auto& v:value)result.push_back(tool_semantic_json(v));return result;}
 if(value.is_object()) {Json result=Json::object();for(const auto& v:value.items())result[v.key()]=tool_semantic_json(v.value());return result;}
 return value;
}
std::string tool_canonical_hash(const Json& value) {return json_sha256(tool_semantic_json(value));}
bool has_tool_canonical(const Json& commands) {
 for(const auto& c:commands)if(c.is_object()&&c.value("type",std::string())=="applyInstanceMatrixCanonicalV1")return true;
 return false;
}
std::string project_journal_hash(const Json& commands) {return has_tool_canonical(commands)?tool_canonical_hash(commands):json_sha256(commands);}
void initialize_instance_alias(LoadedProject& p) {
 p.metadata.erase("entityAliasTableV1");
 size_t triangles=0;for(const auto* o:p.model.objects)for(const auto* v:o->volumes)triangles+=v->mesh().its.indices.size();
 if(triangles>200000) {p.metadata["instanceToolUnsupportedReason"]="TOOL_ALIAS_QUALIFICATION_SIZE_LIMIT";return;}
 if(std::filesystem::u8path(p.inputPath).extension()!=".stl"||p.model.objects.size()!=1||
    p.model.objects.front()->instances.size()!=1)return;
 const auto* o=p.model.objects.front();Json topology=Json::array();
 for(const auto* v:o->volumes) {
  if(!v->is_model_part())return;
  Json vertices=Json::array(),faces=Json::array();
  for(const auto& x:v->mesh().its.vertices)vertices.push_back(Json::array({x[0],x[1],x[2]}));
  for(const auto& f:v->mesh().its.indices)faces.push_back(Json::array({f[0],f[1],f[2]}));
  topology.push_back(Json{{"vertices",vertices},{"faces",faces},{"volumeMatrix",matrix_json(v->get_matrix())}});
 }
 if(topology.empty())return;
 const auto fingerprint=json_sha256(topology);
 const auto occurrence=json_sha256(Json{{"inputSha256",p.inputSha256},{"format","stl"},{"sourceOccurrence","stl-file-aggregate/unique-native-object-instance"},
  {"topology",fingerprint},{"baseMatrix",matrix_json(o->instances.front()->get_matrix())}});
 const auto initialConfigHash=tool_canonical_hash(config_json(p.config));
 const auto source=tool_canonical_hash(Json{{"sourceOccurrenceDigest",occurrence},{"initialConfigHash",initialConfigHash}});
 p.metadata["entityAliasTableV1"]=Json{{"contractVersion",1},{"toolCanonicalEncoding",tool_canonical_encoding},{"sourceIdentityDigest",source},{"inputSha256",p.inputSha256},{"sourceOccurrenceDigest",occurrence},{"initialConfigHash",initialConfigHash},
  {"sourceOccurrence","stl-file-aggregate/unique-native-object-instance"},{"targetTopologyFingerprint",fingerprint},{"objectIndex",0},{"instanceIndex",0},
  {"objectId","source-object-"+occurrence},{"instanceId","source-instance-"+occurrence},
  {"baseMatrix16",matrix_json(o->instances.front()->get_matrix())}};
}
Json instance_tool_descriptor(const LoadedProject& p) {
 const auto& a=alias(p);tool_semantic_json(p.metadata.value("projectCommands",Json::array()));
 for(const auto& c:p.metadata.value("projectCommands",Json::array()))
  demand(alias_preserving(c),"ENTITY_ALIAS_UNPROVABLE");
 demand(p.model.objects.size()==1&&p.model.objects.front()->instances.size()==1,"ENTITY_ALIAS_UNPROVABLE");
 const auto* o=p.model.objects.front();const auto m=o->instances.front()->get_matrix();validate_supported_matrix(m);
 Vec3d lo=Vec3d::Constant(std::numeric_limits<double>::infinity()),hi=-lo;size_t count=0;
 for(const auto* v:o->volumes)if(v->is_model_part()) {
  const Transform3d world=m*v->get_matrix();
  for(const auto& x:v->mesh().its.vertices) {const Vec3d t=world*x.cast<double>();demand(t.allFinite(),"INVALID_TOOL_BOUNDS");lo=lo.cwiseMin(t);hi=hi.cwiseMax(t);++count;}
 }
 demand(count>0,"INVALID_TOOL_BOUNDS");const Vec3d pivot=(lo+hi)*0.5;demand(pivot.allFinite()&&pivot.cwiseAbs().maxCoeff()<=1e6,"INVALID_TOOL_PIVOT");
 Json target=a;target["transformMatrix"]=matrix_json(m);
 return Json{{"selectionScope","instance"},{"targets",Json::array({target})},{"pivotWorld",Json::array({pivot[0],pivot[1],pivot[2]})},
  {"pivotSource","nativeCanonical"},{"canonicalBoundsWorld",Json{{"min",Json::array({lo[0],lo[1],lo[2]})},{"max",Json::array({hi[0],hi[1],hi[2]})}}},
  {"entityAliasTableV1",a}};
}
Json normalize_instance_matrix(const LoadedProject& p,const Json& command,const Json& context,const Json& request,const std::string& bodyHash) {
 const std::set<std::string> rawAllowed{"type","selectionScope","space","matrixLayout","lengthUnit","nativeContextId","nativeContextHash","sourceIdentity","target","deltaMatrix16","pivotWorld","pivotSource"};
 for(const auto& entry:command.items())demand(rawAllowed.count(entry.key())!=0,"RAW_TOOL_FIELD_FORBIDDEN");
 const auto& a=alias(p);fields(command);selection(command.at("target"),a);
 demand(command.value("selectionScope",std::string())=="instance","TOOL_SELECTION_SCOPE_UNSUPPORTED");
 demand(command.at("nativeContextId")==context.at("nativeContextId")&&command.at("nativeContextHash")==context.at("nativeContextHash"),"NATIVE_TOOL_CONTEXT_MISMATCH");
 demand(command.at("sourceIdentity")==context.at("sourceIdentity"),"NATIVE_TOOL_SOURCE_MISMATCH");
 demand(command.value("pivotSource",std::string())=="nativeCanonical"&&command.at("pivotWorld")==context.at("pivotWorld"),"NATIVE_TOOL_PIVOT_MISMATCH");
 for(const auto& v:command.at("pivotWorld"))demand(v.is_number()&&std::isfinite(v.get<double>())&&std::abs(v.get<double>())<=1e6,"INVALID_TOOL_PIVOT");
 const auto before=p.model.objects.front()->instances.front()->get_matrix();const Transform3d after=matrix(command.at("deltaMatrix16"))*before;validate_supported_matrix(after);
 demand(request.contains("originBodyHash")&&request.at("originBodyHash").is_string()&&request.at("originBodyHash").get<std::string>().size()==64,"ORIGIN_BODY_HASH_REQUIRED");
 const auto origin=request.at("originBodyHash").get<std::string>();
 demand(std::all_of(origin.begin(),origin.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');}),"ORIGIN_BODY_HASH_REQUIRED");
 Json c{{"type","applyInstanceMatrixCanonicalV1"},{"contractVersion",1},{"space","world"},{"matrixLayout","columnMajor"},{"lengthUnit","mm"},
  {"canonicalCommandId",request.at("requestId").get<std::string>()+":0"},{"originRequestId",request.at("requestId")},{"originBodyHash",request.at("originBodyHash")},
  {"nativeRequestHash",bodyHash},{"targetAlias",a.at("instanceId")},{"objectAlias",a.at("objectId")},{"sourceIdentityDigest",a.at("sourceIdentityDigest")},
  {"targetTopologyFingerprint",a.at("targetTopologyFingerprint")},{"logicalPrefixHash",tool_canonical_hash(p.metadata.value("projectCommands",Json::array()))},
  {"beforeMatrix16",matrix_json(before)},{"absoluteAfterMatrix16",matrix_json(after)}};
 // nativeRequestHash is audit binding only: do not persist session-dependent fields in canonical content.
 c.erase("nativeRequestHash");c["toolCanonicalEncoding"]=tool_canonical_encoding;c["canonicalCommandHash"]=tool_canonical_hash(c);return c;
}
void replay_instance_matrix(LoadedProject& p,const Json& c,const Json& prefix) {
 for(const auto& prior:prefix)demand(alias_preserving(prior),"ENTITY_ALIAS_UNPROVABLE");
 const std::set<std::string> allowed{"type","contractVersion","toolCanonicalEncoding","space","matrixLayout","lengthUnit","canonicalCommandId","originRequestId","originBodyHash","targetAlias","objectAlias","sourceIdentityDigest","targetTopologyFingerprint","logicalPrefixHash","beforeMatrix16","absoluteAfterMatrix16","canonicalCommandHash"};
 for(const auto& entry:c.items())demand(allowed.count(entry.key())!=0,"CANONICAL_FIELD_FORBIDDEN");
 const auto& a=alias(p);fields(c);demand(c.at("contractVersion")==1,"CANONICAL_CONTRACT_MISMATCH");
 demand(c.at("toolCanonicalEncoding")==tool_canonical_encoding,"CANONICAL_ENCODING_MISMATCH");
 demand(c.at("logicalPrefixHash")==tool_canonical_hash(prefix),"CANONICAL_PREFIX_MISMATCH");
 demand(c.at("sourceIdentityDigest")==a.at("sourceIdentityDigest")&&c.at("targetTopologyFingerprint")==a.at("targetTopologyFingerprint"),"CANONICAL_SOURCE_MISMATCH");
 demand(c.at("targetAlias")==a.at("instanceId")&&c.at("objectAlias")==a.at("objectId"),"CANONICAL_ALIAS_MISMATCH");
 Json payload=c;payload.erase("canonicalCommandHash");demand(c.at("canonicalCommandHash")==tool_canonical_hash(payload),"CANONICAL_HASH_MISMATCH");
 const auto before=matrix(c.at("beforeMatrix16")),after=matrix(c.at("absoluteAfterMatrix16"));validate_supported_matrix(after);
 auto* object=p.model.objects.front();auto* instance=object->instances.front();
 demand((instance->get_matrix().matrix()-before.matrix()).cwiseAbs().maxCoeff()<=1e-9,"CANONICAL_BASE_MATRIX_MISMATCH");
 instance->set_transformation(Slic3r::Geometry::Transformation(after));object->invalidate_bounding_box();
 demand((instance->get_matrix().matrix()-after.matrix()).cwiseAbs().maxCoeff()<=1e-9,"MATRIX_NOT_REPRESENTABLE");
}
}
