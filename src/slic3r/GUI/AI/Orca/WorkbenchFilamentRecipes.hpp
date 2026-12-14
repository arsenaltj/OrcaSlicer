#pragma once

#include "../ModelGeneration/ModelPreviewPalette.hpp"
#include "slic3r/GUI/PrinterFilamentSlotRemap.hpp"
#include <set>
#include <string>
#include <vector>
namespace Slic3r { class PresetBundle; }
namespace Slic3r::GUI::WorkbenchFilamentRecipes {
PreviewPalette::Color color(const std::string& hex);
double distance(const std::string& a, const std::string& b);
double reconstruction_error(const std::vector<std::string>& targets, const std::vector<size_t>& bases);
std::vector<size_t> select_bases(const std::vector<std::string>& targets, size_t capacity);
bool compatible_components(const PresetBundle& bundle, const std::vector<unsigned>& ids);
bool valid_recipe(const PresetBundle& bundle, size_t slot);
std::set<size_t> slots_affected_by_spool(const PresetBundle& live, size_t slot);
std::set<size_t> changed_project_slots(const PresetBundle& live, const PresetBundle& draft,
    const std::vector<PrinterFilamentSlotRemap::Change>& changes);
void refresh_mixed_colors(PresetBundle& staged);
bool stage_targets(PresetBundle& staged, const std::vector<std::string>& targets,
    std::vector<size_t>& bindings, std::string& error, const std::vector<size_t>& preferred = {},
    const std::set<size_t>* retained_mixed = nullptr, const std::vector<std::string>& materials = {});
struct HonorMixTargets {
    std::shared_ptr<PresetBundle> configuration;
    std::vector<std::optional<size_t>> bindings;
    std::vector<PrinterFilamentSlotRemap::Change> changes;
};

std::optional<HonorMixTargets> stage_honor_mix_targets(const PresetBundle& live,
    const std::vector<size_t>& model_slots, const std::vector<PreviewPalette::Color>& colors,
    const std::vector<double>& eligible_area, size_t mix_limit, std::string& error,
    const std::set<size_t>& retained_slots = {});
} // namespace Slic3r::GUI::WorkbenchFilamentRecipes
