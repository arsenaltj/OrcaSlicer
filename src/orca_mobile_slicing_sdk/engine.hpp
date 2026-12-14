#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <memory>
#include <nlohmann/json.hpp>
namespace orca::mobile::slicing {
using Json=nlohmann::json;
using EventSink=std::function<void(const Json&)>;
// Immutable descriptions for both the public C ABI and execute capabilities.
Json source_material_plan_capabilities();
Json textured_source_model_capabilities();
inline constexpr const char* sdk_version="orca-mobile-slicing-sdk/1.0.0";
Json sdk_capabilities();
class ProjectSessions;
class Engine {
public:
 explicit Engine(std::string workspace);
 ~Engine();
 Json execute(const Json& request,const EventSink& sink);
 // Signal only: safe from progress callbacks and other threads; never takes the
 // execute/Print lock. The budget monitor forwards it to Print::cancel().
 void cancel() noexcept;
private:
 std::string workspace_;
 std::atomic<bool> canceled_{false};
 std::unique_ptr<ProjectSessions> sessions_;
};
}
