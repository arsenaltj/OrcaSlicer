// Exercises the production scope owner and actual upstream key registry.
// No Core/SDK library is linked; typed Native parsing and 3MF IO are not tested.
#include "orca_mobile_slicing_sdk/project_config_scopes.hpp"
#include "libslic3r/Format/PlateProcess.hpp"
#include <iostream>
using nlohmann::json;
using orca::mobile::slicing::ProjectConfigScopes;
int main()
{
    int checks=0;
    const auto check=[&](bool ok){if(!ok)throw std::runtime_error("scope ownership mismatch");++checks;};
    std::set<std::string> keys;
    for(const auto key:Slic3r::PlateProcess::keys)keys.emplace(key);
    const json root={{"layer_height","0.20"},{"nozzle_diameter","0.4"},{"opaque_root","preserved"}};
    const json plates={{"1",{{"layer_height","0.12"}}},{"2",{{"layer_height","0.24"}}},{"3",json::object()}};
    ProjectConfigScopes state(root,plates,keys);
    const auto reopen=[&](const ProjectConfigScopes& s){
        // Same root and sparse per-plate serialized values consumed by the
        // native writer/reader adapters; this is not a 3MF archive round trip.
        return ProjectConfigScopes(json::parse(s.root().dump()),json::parse(s.plates().dump()),keys);
    };
    auto noEdit=reopen(state);
    check(noEdit.root()==root);check(noEdit.plates()==plates);
    check(state.effective("2").at("layer_height")=="0.24");
    auto onlySelectSave=reopen(state);
    check(onlySelectSave.root()==root);check(onlySelectSave.effective("1").at("layer_height")=="0.12");
    check(onlySelectSave.effective("3").at("layer_height")=="0.20");
    state.effective("1");state.effective("2");
    check(state.effective("3").at("layer_height")=="0.20");
    check(state.plate("3").empty());check(state.root()==root);
    // Explicit project set after selecting a plate edits the canonical root.
    auto project=state.root();project["layer_height"]="0.18";state.replace_root(project);
    auto edited=reopen(state);
    check(edited.root().at("layer_height")=="0.18");
    check(edited.effective("1").at("layer_height")=="0.12");
    check(edited.effective("2").at("layer_height")=="0.24");
    check(edited.effective("3").at("layer_height")=="0.18");
    // Internal typed plate-owner operations are not public setParameters scope
    // support. Source/native adapters may preserve sparse per-plate values.
    state.set_plate("2",{{"layer_height","0.28"}});
    check(state.root()==project);check(state.effective("2").at("layer_height")=="0.28");
    check(state.effective("3").at("layer_height")=="0.18");
    state.reset_plate("2",json::array({"layer_height"}));
    auto reset=reopen(state);
    check(reset.plate("2").empty());check(reset.effective("2").at("layer_height")=="0.18");
    check(reset.effective("1").at("layer_height")=="0.12");
    // Every current PlateProcess key is inherited, isolated and reset through
    // the same production owner; there is no second eleven-key whitelist.
    for(const auto& key:keys) {
        ProjectConfigScopes all({{key,"root-native-value"}},{{"1",json::object()},{"2",json::object()},{"3",json::object()}},keys);
        all.set_plate("2",{{key,"plate-native-value"}});
        check(all.effective("1").at(key)=="root-native-value");
        check(all.effective("2").at(key)=="plate-native-value");
        check(all.effective("3").at(key)=="root-native-value");
        auto saved=reopen(all);check(saved.plates()==all.plates());
        saved.reset_plate("2",json::array({key}));check(saved.effective("2").at(key)=="root-native-value");
    }
    const auto before=state.plates();bool rejected=false;
    try{state.set_plate("2",{{"layer_height","0.3"},{"unknown_semantics","x"}});}catch(const std::invalid_argument&){rejected=true;}
    check(rejected);check(state.plates()==before);check(state.root()==project);
    rejected=false;try{state.reset_plate("1",json::array({"layer_height","unknown_semantics"}));}catch(const std::invalid_argument&){rejected=true;}
    check(rejected);check(state.plates()==before);
    auto candidate=state;candidate.set_plate("1",{{"layer_height","0.3"}});
    check(state.plates()==before);check(candidate.plate("1")!=state.plate("1"));
    candidate.add_plate("4");check(candidate.effective("4")==candidate.root());
    candidate.erase_plate("4");check(!candidate.plates().contains("4"));
    std::cout<<checks<<" production scope ownership checks passed; "<<keys.size()
             <<" upstream keys; no Core/SDK runtime or 3MF IO exercised\n";
}
