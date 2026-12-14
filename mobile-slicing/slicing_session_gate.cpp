#include "orca/mobile/slicing_sdk_c.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <map>
using Json=nlohmann::json;

// Portable public-ABI consumer: resolve typed prior-response references in a
// script, never construct a private engine or use internal test operations.
Json resolved(Json value,const std::vector<Json>& previous) {
 if(value.is_object()&&value.size()==1&&value.contains("$ref")) {
  const auto path=value.at("$ref").get<std::string>();const auto slash=path.find('/');
  const auto index=std::stoull(path.substr(0,slash));
  if(index>=previous.size())throw std::runtime_error("reference is not a prior response");
  return slash==std::string::npos?previous[index]:previous[index].at(Json::json_pointer(path.substr(slash)));
 }
 if(value.is_object())for(auto& item:value.items())item.value()=resolved(item.value(),previous);
 else if(value.is_array())for(auto& item:value)item=resolved(item,previous);
 return value;
}

int main(int argc,char** argv) {
 if(argc!=4){std::cerr<<"usage: session_gate WORKSPACE SCRIPT_JSON RESULT_JSON\n";return 64;}
 Json report{{"consumer","public-cabi-session-batch"},{"calls",Json::array()}};
 try {
  Json script;std::ifstream input(argv[2]);input>>script;
  if(!script.at("requests").is_array()||script.at("requests").size()>256)throw std::runtime_error("invalid batch");
  using Context=std::unique_ptr<orca_mobile_slicing_context,decltype(&orca_mobile_slicing_destroy)>;
  std::map<std::string,Context> contexts;
  std::vector<Json> replies;
  for(const auto& item:script.at("requests")) {
   const Json request=resolved(item.at("request"),replies);const auto text=request.dump();char* result=nullptr;
   const auto name=item.value("context",std::string("default"));
   if(!contexts.count(name)) {
    auto* raw=orca_mobile_slicing_create(argv[1]);if(!raw)throw std::runtime_error("context creation failed");
    contexts.emplace(name,Context(raw,orca_mobile_slicing_destroy));
   }
   const int code=orca_mobile_slicing_execute(contexts.at(name).get(),text.c_str(),nullptr,nullptr,&result);
   std::unique_ptr<char,decltype(&orca_mobile_slicing_free_string)> memory(result,orca_mobile_slicing_free_string);
   if(!result)throw std::runtime_error("missing native response");const Json reply=Json::parse(result);
   const auto expected=item.value("expectError",std::string());
   bool pass=expected.empty()?code==0:code!=0&&reply.value("error",Json::object()).value("message",std::string()).find(expected)!=std::string::npos;
   for(const auto& check:item.value("checks",Json::array()))
    pass=pass&&reply.at(Json::json_pointer(check.at("pointer").get<std::string>()))==resolved(check.at("equals"),replies);
   report["calls"].push_back(Json{{"request",request},{"code",code},{"response",reply},{"passed",pass}});
   replies.push_back(reply);
   if(!pass)throw std::runtime_error("unexpected public ABI result");
  }
  report["passed"]=true;
 }catch(const std::exception& error){report["passed"]=false;report["error"]=error.what();}
 std::ofstream output(argv[3]);output<<report.dump(2);output.close();
 if(!output)return 74;std::cout<<Json{{"passed",report.at("passed")},{"calls",report["calls"].size()}}.dump()<<'\n';
 return report.value("passed",false)?0:1;
}
