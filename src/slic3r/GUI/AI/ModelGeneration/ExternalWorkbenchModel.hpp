#pragma once

#include <boost/filesystem/path.hpp>
#include <functional>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace Slic3r {
class Model;
namespace GUI {

// The original file and self-contained preview plates belong to one history
// asset. Native mesh addresses are rebuilt from the verified original.
boost::filesystem::path external_workbench_archive(const boost::filesystem::path& preview);

nlohmann::json archive_external_workbench_model(const boost::filesystem::path& source,
    const boost::filesystem::path& preview, const boost::filesystem::path& root,
    const std::function<bool()>& canceled, const std::string& default_color = {});

boost::filesystem::path external_workbench_path(const boost::filesystem::path& root,
    const std::string& relative);

bool external_workbench_model(const nlohmann::json& document);
bool external_workbench_has_texture(const nlohmann::json& document, size_t plate);
size_t external_workbench_plate(const nlohmann::json& document, const boost::filesystem::path& root,
    const boost::filesystem::path& preview);

// Verify and convert saved face and subface assignments to native paint before
// the working project is replaced or any objects are added.
void apply_external_workbench_edits(Model& model, const nlohmann::json& document,
    const boost::filesystem::path& root, const std::vector<std::string>& filament_colors,
    const std::function<bool()>& canceled);

} // namespace GUI
} // namespace Slic3r
