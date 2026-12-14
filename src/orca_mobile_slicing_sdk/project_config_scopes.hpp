#pragma once
#include <nlohmann/json.hpp>
#include <set>
#include <stdexcept>
#include <string>

namespace orca::mobile::slicing {
// Canonical Native serializations, not another history. Typed parsing and
// validation remain at the caller boundary. Selection derives a fresh view;
// it never writes either independently owned source scope.
class ProjectConfigScopes {
    using Json=nlohmann::json;
    Json root_,plates_;
    std::set<std::string> writablePlateKeys_;
    void require_plate(const std::string& id) const {
        if(!plates_.contains(id)) throw std::invalid_argument("SELECTED_PLATE_NOT_FOUND");
    }
    void require_plate_key(const std::string& key) const {
        if(!writablePlateKeys_.count(key)) throw std::invalid_argument("PLATE_PROCESS_UNKNOWN_KEY:"+key);
    }
public:
    ProjectConfigScopes(Json root,Json plates,std::set<std::string> writablePlateKeys)
        :root_(std::move(root)),plates_(std::move(plates)),writablePlateKeys_(std::move(writablePlateKeys)) {
        if(!root_.is_object() || !plates_.is_object()) throw std::invalid_argument("CONFIG_SCOPES_MUST_BE_OBJECTS");
        for(const auto& plate:plates_.items()) if(!plate.value().is_object())
            throw std::invalid_argument("PLATE_CONFIG_MUST_BE_OBJECT");
    }
    const Json& root() const {return root_;}
    const Json& plate(const std::string& id) const {require_plate(id);return plates_.at(id);}
    const Json& plates() const {return plates_;}
    Json effective(const std::string& selected={}) const {
        Json result=root_;
        if(!selected.empty())result.update(plate(selected));
        return result;
    }
    void replace_root(Json root) {
        if(!root.is_object())throw std::invalid_argument("CONFIG_MUST_BE_OBJECT");
        root_=std::move(root);
    }
    void add_plate(const std::string& id) {
        if(plates_.contains(id))throw std::invalid_argument("PLATE_ID_ALREADY_EXISTS");
        plates_[id]=Json::object();
    }
    void erase_plate(const std::string& id) {require_plate(id);plates_.erase(id);}
    void set_plate(const std::string& id,const Json& typedPatch) {
        require_plate(id);
        if(!typedPatch.is_object() || typedPatch.empty())throw std::invalid_argument("EMPTY_PARAMETER_PATCH");
        for(const auto& item:typedPatch.items())require_plate_key(item.key());
        plates_[id].update(typedPatch);
    }
    void reset_plate(const std::string& id,const Json& keys) {
        require_plate(id);
        if(!keys.is_array() || keys.empty())throw std::invalid_argument("EMPTY_PARAMETER_PATCH");
        for(const auto& key:keys) {
            if(!key.is_string())throw std::invalid_argument("PARAMETER_KEY_INVALID");
            require_plate_key(key.get<std::string>());
        }
        for(const auto& key:keys)plates_[id].erase(key.get<std::string>());
    }
};
}
