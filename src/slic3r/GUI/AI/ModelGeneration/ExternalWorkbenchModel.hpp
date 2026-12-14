#pragma once

#include <boost/filesystem/path.hpp>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace Slic3r {
class Model;
class ModelObject;
struct PlateData;
enum class Desktop3mfIdentity;
namespace AI { struct ModelMatchedColors; }
namespace GUI {

// The original file and self-contained preview plates belong to one history
// asset. Native mesh addresses are rebuilt from the verified original.
boost::filesystem::path external_workbench_archive(const boost::filesystem::path& preview);

nlohmann::json archive_external_workbench_model(const boost::filesystem::path& source,
    const boost::filesystem::path& preview, const boost::filesystem::path& root,
    const std::function<bool()>& canceled, const std::string& default_color = {},
    std::optional<Desktop3mfIdentity> confirmed_geometry_fallback = {});

boost::filesystem::path external_workbench_path(const boost::filesystem::path& root,
    const std::string& relative);

bool external_workbench_model(const nlohmann::json& document);
bool external_workbench_is_3mf(const nlohmann::json& document);
struct External3mfSourceFilament {
    int slot; // Zero-based native source slot.
    std::string color;
    std::string material;
};
std::vector<External3mfSourceFilament> external_workbench_source_filaments(const nlohmann::json& document,
    const boost::filesystem::path& root, const std::function<bool()>& canceled);
bool external_workbench_has_texture(const nlohmann::json& document, size_t plate);
bool external_workbench_supports_base(const nlohmann::json& document, size_t plate);
size_t external_workbench_plate(const nlohmann::json& document, const boost::filesystem::path& root,
    const boost::filesystem::path& preview);

void bind_external_workbench_paint(nlohmann::json& plate, const std::string& source_hash,
    size_t source_face_count, const std::map<size_t, size_t>& source_face_extra_triangles);

// Verify and convert saved face and subface assignments to native paint before
// the working project is replaced or any objects are added. Returns variants
// already painted in project slots when appending an external 3MF.
std::set<const ModelObject*> apply_external_workbench_edits(Model& model, const nlohmann::json& document,
    const boost::filesystem::path& root, const std::vector<std::string>& filament_colors,
    const std::function<bool()>& canceled, const std::vector<PlateData*>& plates = {},
    std::optional<size_t> base_plate = {}, const AI::ModelMatchedColors* selected_match = nullptr,
    const std::map<int, int>* source_slots = nullptr);
void apply_external_workbench_base(Model& model, const nlohmann::json& document,
    size_t plate, const std::vector<PlateData*>& plates, const std::function<bool()>& canceled = {});

} // namespace GUI
} // namespace Slic3r
