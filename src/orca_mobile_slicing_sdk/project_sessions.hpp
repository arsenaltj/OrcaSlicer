#pragma once
#include "project_support.hpp"
#include <functional>
#include <map>

namespace orca::mobile::slicing {
// A disposable execution cache. SQLite/projectCommands owns all durable history.
class ProjectSessions {
public:
 using Loader=std::function<LoadedProject(const Json&)>;
 using Describer=std::function<Json(LoadedProject&,const std::string&)>;
 Json execute(const Json&,const Loader&,const Describer&,const std::function<void()>&);
private:
 struct Candidate {
  std::string id, bodyHash;
  Json request, reply;
  std::unique_ptr<LoadedProject> project;
 };
 struct Session {
  Json source, identity;
  std::unique_ptr<LoadedProject> project;
  Json snapshot;
  std::map<std::string,Candidate> requests;
  Json toolContext;
 };
 std::map<std::string,Session> sessions_;
};
}
