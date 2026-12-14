#include "External3mfFilamentDraft.hpp"
#include "WorkbenchPrinterFilaments.hpp"

#include <boost/algorithm/string/predicate.hpp>
#include <boost/algorithm/string/case_conv.hpp>
#include <algorithm>
#include <limits>
#include <numeric>

namespace Slic3r::GUI {
namespace {

constexpr size_t heads = 6;
constexpr size_t capacity = size_t(EnforcerBlockerType::ExtruderMax);

std::string filament_type(const Preset& preset)
{
    const auto* type = preset.config.option<ConfigOptionStrings>("filament_type");
    return type && !type->values.empty() ? type->values.front() : std::string();
}

const Preset* local_filament(const PresetBundle& live, const std::string& material)
{
    const auto matches = [&](const Preset* preset) {
        return preset && preset->is_compatible && !filament_type(*preset).empty() &&
            (material.empty() || boost::iequals(material, filament_type(*preset)));
    };
    const auto* defaults = live.printers.get_edited_preset().config.option<ConfigOptionStrings>("default_filament_profile");
    if (defaults) for (const auto& name : defaults->values) {
        const auto* preset = live.filaments.find_preset(name, false);
        if (matches(preset)) return preset;
    }
    for (size_t slot = 0; slot < live.filament_presets.size(); ++slot) {
        if (live.is_mixed_filament(slot)) continue;
        const auto* preset = live.filaments.find_preset(live.filament_presets[slot], false);
        if (matches(preset)) return preset;
    }
    for (const auto& preset : live.filaments.get_presets())
        if (preset.is_visible && matches(&preset)) return &preset;
    return nullptr;
}

std::vector<size_t> select_physical_colors(const std::vector<std::string>& colors,
    const std::vector<std::string>& materials, const std::function<bool()>& canceled)
{
    using namespace WorkbenchFilamentRecipes;
    if (colors.size() <= heads) {
        std::vector<size_t> all(colors.size());
        std::iota(all.begin(), all.end(), size_t(0));
        return all;
    }
    struct Group {
        std::vector<size_t> indices;
        std::vector<std::string> colors;
        std::vector<size_t> bases;
    };
    std::map<std::string, Group> groups;
    for (size_t i = 0; i < colors.size(); ++i) {
        auto& group = groups[materials[i]];
        group.indices.push_back(i);
        group.colors.push_back(colors[i]);
    }
    if (groups.size() == 1) return select_bases(colors, heads);

    // Each material with surplus colors needs two compatible physical bases.
    size_t selected = 0;
    for (auto& [type, group] : groups) {
        if (canceled && canceled()) return {};
        const size_t required = std::min(size_t(2), group.colors.size());
        selected += required;
        if (selected > heads) return {};
        group.bases = select_bases(group.colors, required);
    }
    while (selected < heads) {
        Group* best_group = nullptr;
        std::vector<size_t> best_bases;
        double best_gain = -std::numeric_limits<double>::infinity();
        for (auto& [type, group] : groups) {
            if (canceled && canceled()) return {};
            if (group.bases.size() == group.colors.size()) continue;
            auto trial = select_bases(group.colors, group.bases.size() + 1);
            const double gain = reconstruction_error(group.colors, group.bases) - reconstruction_error(group.colors, trial);
            if (!best_group || gain > best_gain + 1e-7) {
                best_group = &group;
                best_gain = gain;
                best_bases = std::move(trial);
            }
        }
        if (!best_group) break;
        best_group->bases = std::move(best_bases);
        ++selected;
    }
    std::vector<size_t> bases;
    for (const auto& [type, group] : groups)
        for (const auto index : group.bases) bases.push_back(group.indices[index]);
    std::sort(bases.begin(), bases.end());
    return bases;
}

} // namespace

bool supports_external_3mf_filament_draft(const PresetBundle& bundle)
{
    const auto& printer = bundle.printers.get_edited_preset().config;
    const auto* model = printer.option<ConfigOptionString>("printer_model");
    const auto* nozzles = printer.option<ConfigOptionFloats>("nozzle_diameter");
    return model && model->value == "Honor Forge" && nozzles && nozzles->values.size() == heads &&
        !printer.opt_bool("single_extruder_multi_material");
}

External3mfFilamentDraft stage_external_3mf_filaments(const PresetBundle& live,
    std::vector<External3mfSourceFilament> source, std::set<size_t> references,
    const std::function<bool()>& canceled)
{
    namespace Config = PrinterFilamentConfig;
    External3mfFilamentDraft result;
    result.source_filaments = std::move(source);
    result.project_references = std::move(references);
    const auto current = Config::capture(live);
    result.configuration_signature = current.signature;
    if (result.source_filaments.empty()) return result;
    if (!supports_external_3mf_filament_draft(live)) {
        result.error = "外部 3MF 耗材草稿支持 Honor Forge 六头打印机。";
        return result;
    }
    if (current.physical_count > heads || live.filament_presets.size() > capacity) {
        result.error = "当前工程的实体耗材或原生槽位已超过容量。";
        return result;
    }

    std::map<std::pair<std::string, std::string>, size_t> unique;
    std::map<int, size_t> source_colors;
    std::vector<std::string> colors, materials, presets;
    for (auto& item : result.source_filaments) {
        if (canceled && canceled()) return result;
        if (item.slot < 0 || size_t(item.slot) >= capacity || !AI::is_rgb_hex_color(item.color)) {
            result.error = "3MF 实际引用了缺少有效原色的耗材槽。";
            return result;
        }
        const auto* preset = local_filament(live, item.material);
        if (!preset) {
            result.unmatched_material = item.material;
            result.error = "源色 " + item.color + " 缺少兼容耗材预设，请在本机配置 " + item.material + "。";
            return result;
        }
        boost::to_upper(item.color);
        const auto [found, inserted] = unique.emplace(std::make_pair(item.color, preset->name), colors.size());
        if (!source_colors.emplace(item.slot, found->second).second) {
            result.error = "3MF 源耗材槽重复。";
            return result;
        }
        if (inserted) {
            colors.push_back(item.color);
            materials.push_back(filament_type(*preset));
            presets.push_back(preset->name);
        }
    }
    const std::set<std::string> distinct_colors(colors.begin(), colors.end());
    if (distinct_colors.size() <= heads && colors.size() > heads) {
        result.error = "同色异材需要独立实体耗材槽，当前六头容量不足。";
        return result;
    }
    const auto bases = select_physical_colors(colors, materials, canceled);
    if (bases.size() != std::min(heads, colors.size())) {
        result.error = "源材料缺少可在六头容量内共同使用的叠色底色。";
        return result;
    }
    result.physical_colors = bases.size();

    auto staged = std::make_shared<PresetBundle>(live);
    Config::resize(*staged, staged->filament_presets.size());
    std::vector<size_t> retained_mixed;
    std::set<size_t> protected_spools;
    for (const auto slot : result.project_references) {
        if (slot >= live.filament_presets.size()) {
            result.error = "切片工程存在无效耗材引用。";
            return result;
        }
        if (!live.is_mixed_filament(slot)) protected_spools.insert(slot);
        else {
            retained_mixed.push_back(slot);
            for (const auto id : parse_mixed_components(live.project_config.opt_string("filament_mixed_components", unsigned(slot))))
                if (id > 0) protected_spools.insert(id - 1);
        }
    }
    const auto keep_physical = std::max(current.physical_count, bases.size());
    if (live.filament_presets.size() + keep_physical - current.physical_count > capacity &&
        !Config::trim_unused_mixed_slots(*staged, retained_mixed, retained_mixed.size(), result.changes, result.error))
        return result;

    std::vector<size_t> physical;
    for (const auto& slot : Config::capture(*staged).slots) physical.push_back(slot.slot);
    while (physical.size() < keep_physical) {
        if (staged->filament_presets.size() >= capacity) {
            result.error = "工程引用的耗材和叠色已占满原生 32 槽。";
            return result;
        }
        const size_t at = Config::add(*staged);
        if (staged->filament_presets.size() <= at || staged->is_mixed_filament(at)) {
            result.error = "无法建立六头实体耗材绑定。";
            return result;
        }
        result.changes.push_back({{at}, -1, -1});
        for (auto& slot : retained_mixed) if (slot >= at) ++slot;
        physical.push_back(at);
    }

    auto& swatches = staged->project_config.option<ConfigOptionStrings>("filament_colour")->values;
    auto& multi = staged->project_config.option<ConfigOptionStrings>("filament_multi_colour")->values;
    auto& color_types = staged->project_config.option<ConfigOptionStrings>("filament_colour_type")->values;
    constexpr size_t unbound = size_t(-1);
    std::vector<size_t> bindings(colors.size(), unbound);
    std::set<size_t> occupied;
    for (const auto base : bases) {
        for (const auto slot : physical) {
            if (!occupied.count(slot) && presets[base] == staged->filament_presets[slot] &&
                boost::iequals(colors[base], swatches[slot]) &&
                (multi[slot].empty() || boost::iequals(colors[base], multi[slot]))) {
                occupied.insert(slot);
                bindings[base] = slot;
                break;
            }
        }
    }
    for (const auto base : bases) {
        if (bindings[base] != unbound) continue;
        const auto free = std::find_if(physical.begin(), physical.end(), [&](size_t slot) {
            return !occupied.count(slot) && !protected_spools.count(slot);
        });
        if (free == physical.end()) {
            for (const auto slot : protected_spools) {
                const auto affected = WorkbenchFilamentRecipes::slots_affected_by_spool(live, slot);
                result.affected_slots.insert(affected.begin(), affected.end());
            }
            result.error = "当前切片盘或支撑仍引用需要变更的耗材，请处理占用后重试。";
            return result;
        }
        const size_t slot = *free;
        occupied.insert(slot);
        bindings[base] = slot;
        staged->filament_presets[slot] = presets[base];
        swatches[slot] = colors[base];
        multi[slot] = colors[base];
        color_types[slot] = "1";
    }
    const auto all_mixed = Config::capture(*staged).mixed;
    auto usable = retained_mixed;
    for (const auto& mix : all_mixed)
        if (mix.valid && std::find(usable.begin(), usable.end(), mix.slot) == usable.end())
            usable.push_back(mix.slot);
    if (!Config::trim_unused_mixed_slots(*staged, usable, usable.size(), result.changes, result.error)) return result;
    std::copy_n(usable.begin(), retained_mixed.size(), retained_mixed.begin());
    WorkbenchFilamentRecipes::refresh_mixed_colors(*staged);
    if (colors.size() > heads) {
        const auto previous_count = staged->filament_presets.size();
        const std::set<size_t> reserved(retained_mixed.begin(), retained_mixed.end());
        // Reserve exact physical bindings first. An estimated recipe must not
        // consume a physical or virtual identity reserved by an original color.
        std::vector<size_t> order = bases;
        for (size_t i = 0; i < colors.size(); ++i) if (bindings[i] == unbound) order.push_back(i);
        std::vector<std::string> targets, target_materials;
        std::vector<size_t> preferred, mapped;
        for (const auto index : order) {
            targets.push_back(colors[index]);
            target_materials.push_back(materials[index]);
            preferred.push_back(bindings[index]);
        }
        if (!WorkbenchFilamentRecipes::stage_targets(*staged, targets, mapped, result.error, preferred, &reserved, target_materials))
            return result;
        for (size_t slot = previous_count; slot < staged->filament_presets.size(); ++slot)
            result.changes.push_back({{slot}, -1, -1});
        for (size_t i = 0; i < order.size(); ++i) bindings[order[i]] = mapped[i];
    }

    auto retained = bindings;
    retained.insert(retained.end(), retained_mixed.begin(), retained_mixed.end());
    if (!Config::trim_unused_mixed_slots(*staged, retained, retained.size(), result.changes, result.error) ||
        !ProjectConfigRestore::validate(staged->project_config, staged->filament_presets, *staged, result.error))
        return result;
    for (const auto& [slot, index] : source_colors) result.source_slots.emplace(slot, int(retained[index]));
    result.affected_slots = WorkbenchFilamentRecipes::changed_project_slots(live, *staged, result.changes);
    result.configuration = std::move(staged);
    return result;
}

} // namespace Slic3r::GUI
