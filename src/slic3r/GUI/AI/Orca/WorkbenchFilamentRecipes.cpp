#include "WorkbenchPrinterFilaments.hpp"

#include "libslic3r/PresetBundle.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/ColorDecomposeRecipe.hpp"
#include "libslic3r/FilamentMixer.hpp"
#include "slic3r/GUI/ProjectConfigRestore.hpp"
#include "../ModelGeneration/ModelPreviewPalette.hpp"
#include <map>
#include <numeric>
#include <limits>
#include <optional>
#include <set>
#include <stdexcept>

namespace Slic3r::GUI::WorkbenchFilamentRecipes {

PreviewPalette::Color color(const std::string& hex)
{
    ColorDecomposeRgb rgb;
    if (!color_decompose_hex_to_rgb(hex, rgb)) throw std::runtime_error("无效耗材颜色");
    return {rgb.r / 255.f, rgb.g / 255.f, rgb.b / 255.f};
}

double distance(const std::string& a, const std::string& b)
{
    return PreviewPalette::distance(PreviewPalette::to_lab(color(a)), PreviewPalette::to_lab(color(b)));
}

// Evaluate the native recommender, with pure colours also available. The
// singleton fallback is used only while selecting bases, never to invent a mix.
double reconstruction_error(const std::vector<std::string>& targets, const std::vector<size_t>& bases)
{
    std::vector<ColorDecomposePhysicalFilament> physical;
    for (size_t at : bases) physical.push_back({targets[at], "", "PLA", false, unsigned(at + 1)});
    double sum = 0;
    std::map<std::string, double> target_errors;
    for (const auto& target : targets) {
        const auto previous = target_errors.find(target);
        if (previous != target_errors.end()) { sum += previous->second; continue; }
        double best = std::numeric_limits<double>::max();
        for (size_t at : bases) best = std::min(best, distance(target, targets[at]));
        if (best > 0 && physical.size() > 1) {
            ColorDecomposeRgb rgb; color_decompose_hex_to_rgb(target, rgb);
            const auto recipe = recommend_from_physical_filaments(rgb, physical, "PLA");
            if (recipe.valid) best = std::min(best, distance(target, recipe.matched_color_hex));
        }
        target_errors.emplace(target, best);
        sum += best;
    }
    return sum;
}

// Stable ordering and lexicographic tie-breaking retain colour-pack identities,
// including duplicate RGB entries. No deduplication is performed.
std::vector<size_t> select_bases(const std::vector<std::string>& targets, size_t capacity)
{
    if (!capacity || targets.empty()) return {};
    capacity = std::min(capacity, targets.size());
    if (targets.size() == capacity) {
        std::vector<size_t> all(capacity); std::iota(all.begin(), all.end(), 0); return all;
    }
    std::map<std::vector<std::string>, double> cache;
    auto score = [&](const std::vector<size_t>& bases) {
        std::vector<std::string> key;
        for (size_t at : bases) key.push_back(targets[at]);
        const auto found = cache.find(key);
        if (found != cache.end()) return found->second;
        return cache.emplace(std::move(key), reconstruction_error(targets, bases)).first->second;
    };
    auto better = [](double value, const auto& indices, double best, const auto& chosen) {
        return value < best - 1e-7 || (std::abs(value - best) <= 1e-7 && indices < chosen);
    };
    std::vector<size_t> chosen;
    double best = std::numeric_limits<double>::max();
    if (targets.size() <= 8) {
        const unsigned end = 1u << unsigned(targets.size());
        for (unsigned mask = 1; mask < end; ++mask) {
            std::vector<size_t> indices;
            for (size_t i = 0; i < targets.size(); ++i) if (mask & (1u << unsigned(i))) indices.push_back(i);
            if (indices.size() != capacity) continue;
            const double value = score(indices);
            if (better(value, indices, best, chosen)) { chosen = indices; best = value; }
        }
        return chosen;
    }
    while (chosen.size() < capacity) {
        std::vector<size_t> next;
        best = std::numeric_limits<double>::max();
        for (size_t i = 0; i < targets.size(); ++i) {
            if (std::binary_search(chosen.begin(), chosen.end(), i)) continue;
            auto trial = chosen; trial.push_back(i); std::sort(trial.begin(), trial.end());
            const double value = score(trial);
            if (better(value, trial, best, next)) { next = std::move(trial); best = value; }
        }
        chosen = std::move(next);
    }
    // At most 256 swaps, in deterministic original-pack order.
    size_t budget = 256;
    for (size_t pass = 0; pass < 2 && budget; ++pass) {
        auto next = chosen; best = score(chosen);
        for (size_t at = 0; at < chosen.size() && budget; ++at)
            for (size_t i = 0; i < targets.size() && budget; ++i) {
                if (std::binary_search(chosen.begin(), chosen.end(), i)) continue;
                --budget;
                auto trial = chosen; trial[at] = i; std::sort(trial.begin(), trial.end());
                const double value = score(trial);
                if (better(value, trial, best, next)) { next = std::move(trial); best = value; }
            }
        if (next == chosen) break;
        chosen = std::move(next);
    }
    return chosen;
}

bool compatible_components(const PresetBundle& bundle, const std::vector<unsigned>& ids)
{
    if (ids.size() < 2 || std::set<unsigned>(ids.begin(), ids.end()).size() != ids.size()) return false;
    std::vector<std::string> types;
    std::vector<int> temperatures, lows, highs;
    for (unsigned id : ids) {
        if (!id || id > bundle.filament_presets.size() || bundle.is_mixed_filament(id - 1)) return false;
        const auto* preset = bundle.filaments.find_preset(bundle.filament_presets[id - 1], false);
        if (!preset || !preset->is_compatible) return false;
        const auto* type = preset->config.option<ConfigOptionStrings>("filament_type");
        if (!type || type->values.empty() || type->get_at(0).empty()) return false;
        types.push_back(type->get_at(0));
        if (types.back() != types.front()) return false;
        for (const auto& option : {std::make_pair("nozzle_temperature", &temperatures),
            std::make_pair("nozzle_temperature_range_low", &lows), std::make_pair("nozzle_temperature_range_high", &highs)}) {
            const auto* values = preset->config.option<ConfigOptionInts>(option.first);
            option.second->push_back(values && !values->values.empty() ? values->get_at(0) : 0);
        }
    }
    return Print::check_multi_filaments_compatibility(types, temperatures, lows, highs) == FilamentCompatibilityType::Compatible;
}

bool valid_recipe(const PresetBundle& bundle, size_t slot)
{
    if (!bundle.is_mixed_filament(slot) || bundle.project_config.opt_bool("filament_mixed_gradient", slot)) return false;
    const auto ids = parse_mixed_components(bundle.project_config.opt_string("filament_mixed_components", slot));
    if (!compatible_components(bundle, ids)) return false;
    const auto text = bundle.project_config.opt_string("filament_mixed_sublayer_ratios", slot);
    if (text.empty()) return false;
    return validate_mixed_filament_params(bundle.project_config.option<ConfigOptionBools>("filament_is_mixed")->values,
        bundle.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values,
        bundle.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values,
        bundle.project_config.option<ConfigOptionBools>("filament_mixed_gradient")->values,
        bundle.project_config.option<ConfigOptionStrings>("filament_mixed_gradient_range")->values,
        bundle.project_config.option<ConfigOptionStrings>("filament_mixed_gradient_curve")->values).empty();
}

std::set<size_t> slots_affected_by_spool(const PresetBundle& live, size_t slot)
{
    if (slot >= live.filament_presets.size()) return {};
    std::set<size_t> affected {slot};
    if (live.is_mixed_filament(slot)) return affected;
    for (size_t mixed = 0; mixed < live.filament_presets.size(); ++mixed) {
        if (!live.is_mixed_filament(mixed)) continue;
        const auto ids = parse_mixed_components(
            live.project_config.opt_string("filament_mixed_components", unsigned(mixed)));
        if (std::find(ids.begin(), ids.end(), slot + 1) != ids.end()) affected.insert(mixed);
    }
    return affected;
}

std::set<size_t> changed_project_slots(const PresetBundle& live, const PresetBundle& draft,
    const std::vector<PrinterFilamentSlotRemap::Change>& changes)
{
    // A deleted slot has no surviving identity. Its remap replacement may
    // have the same color and preset, but serves a different logical slot.
    const auto surviving = [&](size_t slot) -> std::optional<size_t> {
        for (const auto& change : changes) {
            for (const size_t inserted : change.inserted) if (slot >= inserted) ++slot;
            if (change.removed < 0) continue;
            const auto removed = size_t(change.removed);
            if (slot == removed) return {};
            if (slot > removed) --slot;
        }
        return slot;
    };
    const auto value = [](const PresetBundle& bundle, const char* key, size_t slot) {
        const auto* option = bundle.project_config.option<ConfigOptionStrings>(key);
        return option && slot < option->values.size() ? option->values[slot] : std::string{};
    };
    const auto appearance = [&](const PresetBundle& bundle, size_t slot) {
        auto head = value(bundle, "filament_colour", slot);
        auto colors = value(bundle, "filament_multi_colour", slot);
        if (colors.empty()) colors = head;
        for (auto* text : {&head, &colors}) {
            std::transform(text->begin(), text->end(), text->begin(),
                [](unsigned char character) { return char(std::toupper(character)); });
        }
        const bool gradient = colors.find(' ') != std::string::npos &&
            value(bundle, "filament_colour_type", slot) == "0";
        return std::make_tuple(std::move(head), std::move(colors), gradient);
    };

    std::set<size_t> affected;
    for (size_t slot = 0; slot < live.filament_presets.size(); ++slot) {
        const auto next = surviving(slot);
        const bool mixed = live.is_mixed_filament(slot);
        const bool appearance_changed = !next || *next >= draft.filament_presets.size() ||
            mixed != draft.is_mixed_filament(*next) ||
            live.filament_presets[slot] != draft.filament_presets[*next] ||
            (!mixed && appearance(live, slot) != appearance(draft, *next));
        if (appearance_changed) {
            const auto dependencies = slots_affected_by_spool(live, slot);
            affected.insert(dependencies.begin(), dependencies.end());
            continue;
        }
        if (!mixed) continue;
        auto components = parse_mixed_components(value(live, "filament_mixed_components", slot));
        for (auto& component : components) {
            const auto mapped = component > 0 ? surviving(component - 1) : std::nullopt;
            component = mapped ? unsigned(*mapped + 1) : 0;
        }
        const auto next_components = parse_mixed_components(value(draft, "filament_mixed_components", *next));
        if (components != next_components ||
            parse_mixed_ratios(value(live, "filament_mixed_sublayer_ratios", slot), components.size()) !=
                parse_mixed_ratios(value(draft, "filament_mixed_sublayer_ratios", *next), next_components.size()) ||
            live.project_config.opt_bool("filament_mixed_gradient", slot) !=
                draft.project_config.opt_bool("filament_mixed_gradient", *next) ||
            live.project_config.opt_bool("filament_mixed_gradient_per_part", slot) !=
                draft.project_config.opt_bool("filament_mixed_gradient_per_part", *next) ||
            value(live, "filament_mixed_gradient_range", slot) != value(draft, "filament_mixed_gradient_range", *next) ||
            value(live, "filament_mixed_gradient_curve", slot) != value(draft, "filament_mixed_gradient_curve", *next))
            affected.insert(slot);
    }
    return affected;
}

// Use the same estimate as the native sidebar after base colours change.
void refresh_mixed_colors(PresetBundle& staged)
{
    auto& single = staged.project_config.option<ConfigOptionStrings>("filament_colour")->values;
    auto& multi = staged.project_config.option<ConfigOptionStrings>("filament_multi_colour")->values;
    for (size_t slot = 0; slot < staged.filament_presets.size() && slot < single.size(); ++slot) {
        if (!staged.is_mixed_filament(slot)) continue;
        const auto ids = parse_mixed_components(
            staged.project_config.opt_string("filament_mixed_components", unsigned(slot)));
        if (!compatible_components(staged, ids)) continue;
        const auto ratios = parse_mixed_ratios(
            staged.project_config.opt_string("filament_mixed_sublayer_ratios", unsigned(slot)), ids.size());
        std::vector<std::string> colors;
        std::vector<int> weights;
        for (size_t i = 0; i < ids.size(); ++i) {
            colors.push_back(staged.project_config.opt_string("filament_colour", ids[i] - 1));
            weights.push_back(int(std::lround(ratios[i] * 100)));
        }
        const auto estimated = blend_color_multi(colors, weights);
        if (single[slot] != estimated) {
            single[slot] = estimated;
            if (slot < multi.size()) multi[slot] = estimated;
        }
    }
}

static std::optional<size_t> append_recipe(PresetBundle& candidate, const std::vector<unsigned>& ids,
    const std::vector<double>& ratios, std::string appearance, std::string& error,
    std::optional<size_t> recycled_slot = {})
{
    const size_t slot = recycled_slot.value_or(candidate.filament_presets.size());
    if (slot >= size_t(EnforcerBlockerType::ExtruderMax)) {
        error = "叠色配方超过原生32槽上限";
        return {};
    }
    if (ids.size() != ratios.size() || !compatible_components(candidate, ids) ||
        std::any_of(ratios.begin(), ratios.end(), [](double ratio) { return ratio <= 0.; })) {
        error = "没有材料及温度兼容的叠色配方";
        return {};
    }
    if (!recycled_slot) {
        const auto multi = candidate.project_config.option<ConfigOptionStrings>("filament_multi_colour")->values;
        candidate.set_num_filaments(unsigned(slot + 1), appearance);
        std::copy(multi.begin(), multi.end(),
            candidate.project_config.option<ConfigOptionStrings>("filament_multi_colour")->values.begin());
    } else {
        candidate.project_config.option<ConfigOptionBools>("filament_mixed_gradient")->values[slot] = false;
        candidate.project_config.option<ConfigOptionBools>("filament_mixed_gradient_per_part")->values[slot] = false;
        candidate.project_config.option<ConfigOptionStrings>("filament_mixed_gradient_range")->values[slot].clear();
        candidate.project_config.option<ConfigOptionStrings>("filament_mixed_gradient_curve")->values[slot].clear();
        if (slot < candidate.ams_multi_color_filment.size())
            candidate.ams_multi_color_filment[slot].clear();
    }
    candidate.filament_presets[slot] = candidate.filament_presets[ids.front() - 1];
    candidate.project_config.option<ConfigOptionBools>("filament_is_mixed")->values[slot] = true;
    std::string components, percentages;
    for (size_t i = 0; i < ids.size(); ++i) {
        if (i) { components += ','; percentages += ','; }
        components += std::to_string(ids[i]);
        percentages += std::to_string(ratios[i]);
    }
    candidate.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[slot] = components;
    candidate.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[slot] = percentages;
    candidate.project_config.option<ConfigOptionStrings>("filament_colour_type")->values[slot] = "1";
    candidate.project_config.option<ConfigOptionStrings>("filament_colour")->values[slot] = appearance;
    candidate.project_config.option<ConfigOptionStrings>("filament_multi_colour")->values[slot] = appearance;
    if (!valid_recipe(candidate, slot)) {
        error = "新叠色配方验证失败";
        return {};
    }
    return slot;
}

// Append only virtual slots. All generated recipes are validated against real
// identities and material/temperature compatibility before publishing the copy.
bool stage_targets(PresetBundle& staged, const std::vector<std::string>& targets,
    std::vector<size_t>& bindings, std::string& error, const std::vector<size_t>& preferred,
    const std::set<size_t>* retained_mixed, const std::vector<std::string>& materials)
{
    if (!materials.empty() && materials.size() != targets.size()) {
        error = "目标色与材料数量不一致";
        return false;
    }
    PresetBundle candidate(staged);
    std::vector<size_t> result;
    // A color-card entry represents one independent output slot. Never bind
    // two entries to the same native physical or virtual slot; duplicate RGB
    // entries therefore retain their separate card identities.
    std::set<size_t> used_slots;
    std::vector<ColorDecomposePhysicalFilament> physical;
    for (size_t i = 0; i < candidate.filament_presets.size(); ++i) if (!candidate.is_mixed_filament(i)) {
        const auto* preset = candidate.filaments.find_preset(candidate.filament_presets[i], false);
        const auto* type = preset ? preset->config.option<ConfigOptionStrings>("filament_type") : nullptr;
        ColorDecomposeRgb rgb;
        if (!preset || !preset->is_compatible || !type || type->values.empty() ||
            !color_decompose_hex_to_rgb(candidate.project_config.opt_string("filament_colour", unsigned(i)), rgb)) {
            error = "请先补选兼容预设和实际装料颜色，才能生成叠色配方"; return false;
        }
        physical.push_back({candidate.project_config.opt_string("filament_colour", unsigned(i)), preset->name, type->get_at(0), false, unsigned(i + 1)});
    }
    auto allocate_recipe = [&](const std::vector<unsigned>& ids, const std::vector<double>& ratios,
                               const std::string& appearance) -> std::optional<size_t> {
        std::optional<size_t> recycle;
        if (retained_mixed && candidate.filament_presets.size() >= size_t(EnforcerBlockerType::ExtruderMax)) {
            for (size_t slot = candidate.filament_presets.size(); slot-- > 0;) {
                if (candidate.is_mixed_filament(slot) && !retained_mixed->count(slot) && !used_slots.count(slot)) {
                    recycle = slot;
                    break;
                }
            }
        }
        return append_recipe(candidate, ids, ratios, appearance, error, recycle);
    };
    refresh_mixed_colors(candidate);
    for (size_t target_index = 0; target_index < targets.size(); ++target_index) {
        const auto& target = targets[target_index];
        const auto matches_type = [&](unsigned id) {
            return materials.empty() || std::any_of(physical.begin(), physical.end(), [&](const auto& spool) {
                return spool.filament_index == id && spool.type == materials[target_index];
            });
        };
        const auto matches_recipe = [&](size_t slot) {
            if (!valid_recipe(candidate, slot)) return false;
            const auto ids = parse_mixed_components(
                candidate.project_config.opt_string("filament_mixed_components", unsigned(slot)));
            return !ids.empty() && matches_type(ids.front());
        };
        ColorDecomposeRgb rgb;
        if (!color_decompose_hex_to_rgb(target, rgb)) { error = "目标色无效"; return false; }
        std::optional<size_t> exact;
        for (const auto& spool : physical) if (matches_type(spool.filament_index) &&
            !used_slots.count(spool.filament_index - 1) && distance(target, spool.color_hex) == 0) {
            if (!exact) exact = spool.filament_index - 1;
            if (target_index < preferred.size() && preferred[target_index] == spool.filament_index - 1)
                exact = preferred[target_index];
        }
        if (exact) { used_slots.insert(*exact); result.push_back(*exact); continue; }

        // Reuse an unused exact virtual identity before cloning a duplicate.
        // This matters when a saved configuration already contains multiple
        // legal recipes with the same displayed RGB: preferred bindings must
        // keep those native slot identities stable.
        std::optional<size_t> exact_recipe;
        for (size_t i = 0; i < candidate.filament_presets.size(); ++i) {
            if (used_slots.count(i) || !matches_recipe(i) ||
                distance(target, candidate.project_config.opt_string("filament_colour", unsigned(i))) != 0.)
                continue;
            exact_recipe = i;
            if (target_index < preferred.size() && preferred[target_index] == i) break;
        }
        if (exact_recipe) {
            used_slots.insert(*exact_recipe);
            result.push_back(*exact_recipe);
            continue;
        }

        // Equal RGB entries are distinct workbench identities. Once the only
        // exact physical slot is consumed, clone the preceding legal recipe or
        // synthesize a near-pure two-spool recipe instead of binding the same
        // native slot twice. The latter is needed because the native
        // recommender intentionally returns a one-component exact match.
        std::optional<size_t> duplicate_slot;
        for (size_t earlier = target_index; earlier-- > 0;) {
            if (targets[earlier] == target && earlier < result.size() &&
                (materials.empty() || materials[earlier] == materials[target_index])) {
                duplicate_slot = result[earlier];
                break;
            }
        }
        if (duplicate_slot && *duplicate_slot < candidate.filament_presets.size()) {
            std::optional<size_t> appended;
            if (candidate.is_mixed_filament(*duplicate_slot) && valid_recipe(candidate, *duplicate_slot)) {
                const auto ids = parse_mixed_components(
                    candidate.project_config.opt_string("filament_mixed_components", unsigned(*duplicate_slot)));
                const auto ratios = parse_mixed_ratios(
                    candidate.project_config.opt_string("filament_mixed_sublayer_ratios", unsigned(*duplicate_slot)), ids.size());
                appended = allocate_recipe(ids, ratios,
                    candidate.project_config.opt_string("filament_colour", unsigned(*duplicate_slot)));
            } else if (!candidate.is_mixed_filament(*duplicate_slot)) {
                const auto primary = std::find_if(physical.begin(), physical.end(), [&](const auto& spool) {
                    return spool.filament_index - 1 == *duplicate_slot;
                });
                std::optional<unsigned> partner;
                std::string estimated;
                double best_delta = std::numeric_limits<double>::max();
                if (primary != physical.end()) for (const auto& spool : physical) {
                    if (spool.filament_index == primary->filament_index ||
                        !compatible_components(candidate, {primary->filament_index, spool.filament_index})) continue;
                    const bool same = distance(primary->color_hex, spool.color_hex) == 0.;
                    const std::vector<int> percentages = same ? std::vector<int>{50, 50} : std::vector<int>{99, 1};
                    const auto blended = blend_color_multi({primary->color_hex, spool.color_hex}, percentages);
                    const double delta = distance(target, blended);
                    if (!partner || delta < best_delta - 1e-7 ||
                        (std::abs(delta - best_delta) <= 1e-7 && spool.filament_index < *partner)) {
                        partner = spool.filament_index;
                        estimated = blended;
                        best_delta = delta;
                    }
                }
                if (primary != physical.end() && partner) {
                    const bool same = distance(primary->color_hex,
                        candidate.project_config.opt_string("filament_colour", *partner - 1)) == 0.;
                    appended = allocate_recipe({primary->filament_index, *partner},
                        same ? std::vector<double>{0.5, 0.5} : std::vector<double>{0.99, 0.01}, estimated);
                }
            }
            if (appended) {
                used_slots.insert(*appended);
                result.push_back(*appended);
                continue;
            }
            if (!error.empty()) return false;
        }
        ColorDecomposeRecipeResult best;
        double best_error = std::numeric_limits<double>::max();
        for (size_t seed = 0; seed < physical.size(); ++seed) {
            if (!matches_type(physical[seed].filament_index)) continue;
            std::vector<ColorDecomposePhysicalFilament> group {physical[seed]};
            std::vector<unsigned> ids {physical[seed].filament_index};
            for (size_t at = 0; at < physical.size(); ++at) if (at != seed) {
                auto proposed = ids; proposed.push_back(physical[at].filament_index);
                if (compatible_components(candidate, proposed)) { ids = std::move(proposed); group.push_back(physical[at]); }
            }
            // Prevent the native recommender's cross-material fallback by
            // supplying only a mutually compatible group.
            if (group.size() < 2) continue;
            const auto recipe = recommend_from_physical_filaments(rgb, group, group.front().type);
            if (!recipe.valid || recipe.components.size() < 2) continue;
            const double delta = distance(target, recipe.matched_color_hex);
            if (delta < best_error) { best = recipe; best_error = delta; }
        }
        // Prefer existing legal recipes when they reproduce this target at
        // least as well as a new estimate, retaining native slot identities.
        std::optional<size_t> existing;
        for (size_t i = 0; i < candidate.filament_presets.size(); ++i) if (!used_slots.count(i) && matches_recipe(i)) {
            ColorDecomposeRgb stored;
            const auto hex = candidate.project_config.opt_string("filament_colour", unsigned(i));
            if (!color_decompose_hex_to_rgb(hex, stored)) continue;
            const double delta = distance(target, hex);
            const bool preferred_slot = target_index < preferred.size() && preferred[target_index] == i;
            if (delta < best_error - 1e-7 || (std::abs(delta - best_error) <= 1e-7 && (!existing || preferred_slot))) {
                best_error = delta; existing = i;
            }
        }
        if (existing) { used_slots.insert(*existing); result.push_back(*existing); continue; }
        if (!best.valid) {
            error = "目标色 " + target + " 没有材料/温度兼容的叠色配方；请调整实体耗材"; return false;
        }
        std::vector<std::pair<unsigned, int>> normalized;
        for (const auto& component : best.components) normalized.emplace_back(component.filament_index, component.ratio);
        std::sort(normalized.begin(), normalized.end());
        std::optional<size_t> reused;
        for (size_t i = 0; i < candidate.filament_presets.size(); ++i) if (!used_slots.count(i) && valid_recipe(candidate, i)) {
            const auto ids = parse_mixed_components(candidate.project_config.opt_string("filament_mixed_components", unsigned(i)));
            const auto ratios = parse_mixed_ratios(candidate.project_config.opt_string("filament_mixed_sublayer_ratios", unsigned(i)), ids.size());
            std::vector<std::pair<unsigned, int>> stored;
            for (size_t j = 0; j < ids.size(); ++j) stored.emplace_back(ids[j], int(std::lround(ratios[j] * 100)));
            std::sort(stored.begin(), stored.end());
            if (stored == normalized) { reused = i; break; }
        }
        if (reused) { used_slots.insert(*reused); result.push_back(*reused); continue; }
        std::vector<unsigned> ids;
        std::vector<double> ratios;
        // Keep the recommender's component order, which controls the sublayers.
        for (const auto& component : best.components) {
            ids.push_back(component.filament_index);
            ratios.push_back(component.ratio / 100.0);
        }
        const auto slot = allocate_recipe(ids, ratios, best.matched_color_hex);
        if (!slot) return false;
        used_slots.insert(*slot);
        result.push_back(*slot);
    }
    if (!ProjectConfigRestore::validate(candidate.project_config, candidate.filament_presets, candidate, error)) return false;
    staged.project_config = std::move(candidate.project_config);
    staged.filament_presets = std::move(candidate.filament_presets);
    bindings = std::move(result);
    return true;
}
std::optional<HonorMixTargets> stage_honor_mix_targets(const PresetBundle& live,
    const std::vector<size_t>& model_slots, const std::vector<PreviewPalette::Color>& colors,
    const std::vector<double>& eligible_area, size_t mix_limit, std::string& error,
    const std::set<size_t>& retained_slots)
{
    HonorMixTargets result;
    result.bindings.resize(colors.size());
    if (colors.size() != eligible_area.size() || model_slots.size() != 5 ||
        std::set<size_t>(model_slots.begin(), model_slots.end()).size() != model_slots.size()) {
        error = "荣耀套装叠色槽位或目标色无效";
        return {};
    }
    std::vector<ColorDecomposePhysicalFilament> physical;
    std::set<unsigned> allowed;
    for (const size_t slot : model_slots) {
        if (slot >= live.filament_presets.size() || live.is_mixed_filament(slot)) return {};
        const auto* preset = live.filaments.find_preset(live.filament_presets[slot], false);
        const auto* type = preset ? preset->config.option<ConfigOptionStrings>("filament_type") : nullptr;
        const auto hex = live.project_config.opt_string("filament_colour", unsigned(slot));
        ColorDecomposeRgb rgb;
        if (!preset || !preset->is_compatible || !type || type->values.empty() ||
            !color_decompose_hex_to_rgb(hex, rgb)) return {};
        allowed.insert(unsigned(slot + 1));
        physical.push_back({hex, preset->name, type->get_at(0), false, unsigned(slot + 1)});
    }

    std::vector<std::vector<ColorDecomposePhysicalFilament>> compatible;
    std::vector<unsigned> ids(allowed.begin(), allowed.end());
    if (compatible_components(live, ids)) {
        compatible.push_back(physical);
    } else {
        // A set can fail the thermal check while one of its subsets can print.
        for (unsigned mask = 1; mask < (1u << physical.size()); ++mask) {
            std::vector<ColorDecomposePhysicalFilament> group;
            ids.clear();
            for (size_t i = 0; i < physical.size(); ++i) if (mask & (1u << i)) {
                group.push_back(physical[i]);
                ids.push_back(physical[i].filament_index);
            }
            if (group.size() >= 2 && group.size() <= 3 && compatible_components(live, ids))
                compatible.push_back(std::move(group));
        }
    }

    auto draft = std::make_shared<PresetBundle>(live);
    refresh_mixed_colors(*draft);
    const auto reserved = std::count_if(retained_slots.begin(), retained_slots.end(),
        [&](size_t slot) { return live.is_mixed_filament(slot); });
    const size_t occupied = PrinterFilamentConfig::capture(live).physical_count + reserved;
    const size_t capacity = size_t(EnforcerBlockerType::ExtruderMax);
    if (occupied > capacity || (!retained_slots.empty() && *retained_slots.rbegin() >= live.filament_presets.size())) {
        error = "荣耀套装包含无效耗材槽位引用";
        return {};
    }

    struct Mix {
        std::string hex;
        std::optional<size_t> slot;
        ColorDecomposeRecipeResult recipe;
    };
    std::vector<Mix> existing;
    if (mix_limit > 0) for (size_t slot = 0; slot < draft->filament_presets.size(); ++slot) {
        if (!valid_recipe(*draft, slot)) continue;
        const auto ids = parse_mixed_components(draft->project_config.opt_string("filament_mixed_components", unsigned(slot)));
        if (std::any_of(ids.begin(), ids.end(), [&](unsigned id) { return !allowed.count(id); })) continue;
        existing.push_back({draft->project_config.opt_string("filament_colour", unsigned(slot)), slot, {}});
    }

    constexpr double tolerance = 1e-7;
    struct Candidate {
        double benefit;
        size_t target;
        Mix best;
    };
    std::vector<std::string> targets;
    std::vector<double> pure_errors;
    std::vector<Candidate> candidates;
    for (size_t i = 0; i < colors.size(); ++i) {
        const auto& rgb = colors[i];
        const ColorDecomposeRgb target {static_cast<unsigned char>(std::lround(rgb[0] * 255)),
            static_cast<unsigned char>(std::lround(rgb[1] * 255)),
            static_cast<unsigned char>(std::lround(rgb[2] * 255))};
        const auto hex = color_decompose_rgb_to_hex(target);
        targets.push_back(hex);
        double pure_error = std::numeric_limits<double>::max();
        for (const auto& spool : physical) pure_error = std::min(pure_error, distance(hex, spool.color_hex));
        pure_errors.push_back(pure_error);
        if (!mix_limit || eligible_area[i] <= 0 || pure_error <= tolerance) continue;

        std::optional<Mix> preferred;
        double best = pure_error;
        for (const auto& mix : existing) {
            const double delta = distance(hex, mix.hex);
            if (delta + tolerance < best) {
                preferred = mix;
                best = delta;
            }
        }
        Mix chosen = preferred.value_or(Mix{});
        for (const auto& group : compatible) {
            auto recipe = recommend_from_physical_filaments(target, group, group.front().type);
            if (!recipe.valid || recipe.components.size() < 2) continue;
            const double delta = distance(hex, recipe.matched_color_hex);
            if (delta + tolerance < best) {
                best = delta;
                chosen = {recipe.matched_color_hex, {}, std::move(recipe)};
            }
        }
        if (best + tolerance >= pure_error) continue;
        candidates.push_back({eligible_area[i] * (pure_error - best), i, std::move(chosen)});
    }
    std::stable_sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
        return a.benefit > b.benefit;
    });

    std::vector<Mix> selected;
    std::set<size_t> keep = retained_slots;
    size_t available = capacity - occupied;
    for (const auto& candidate : candidates) {
        if (selected.size() == mix_limit) break;
        const auto consumes_slot = [&](const Mix& mix) { return !mix.slot || !keep.count(*mix.slot); };
        const Mix* chosen = &candidate.best;
        if (!available && consumes_slot(*chosen)) {
            // All remaining native slots belong to existing plates. A legal
            // retained mix may still improve this target.
            double best = pure_errors[candidate.target];
            chosen = nullptr;
            for (const auto& retained : existing) {
                if (consumes_slot(retained)) continue;
                const double delta = distance(targets[candidate.target], retained.hex);
                if (delta + tolerance < best) {
                    best = delta;
                    chosen = &retained;
                }
            }
            if (!chosen) continue;
        }
        if (std::any_of(selected.begin(), selected.end(), [&](const Mix& mix) { return mix.hex == chosen->hex; }))
            continue;
        if (consumes_slot(*chosen)) --available;
        if (chosen->slot) keep.insert(*chosen->slot);
        selected.push_back(*chosen);
    }

    std::vector<size_t> retained(keep.begin(), keep.end());
    if (!PrinterFilamentConfig::trim_unused_mixed_slots(*draft, retained, retained.size(), result.changes, error))
        return {};
    for (auto& mix : selected) {
        if (mix.slot) {
            int slot = int(*mix.slot + 1);
            for (const auto& change : result.changes) slot = PrinterFilamentSlotRemap::remap(slot, change);
            mix.slot = size_t(slot - 1);
        } else {
            std::vector<unsigned> ids;
            std::vector<double> ratios;
            for (const auto& component : mix.recipe.components) {
                ids.push_back(component.filament_index);
                ratios.push_back(component.ratio / 100.0);
            }
            mix.slot = append_recipe(*draft, ids, ratios, mix.hex, error);
            if (!mix.slot) return {};
            result.changes.push_back({{*mix.slot}, -1, -1});
        }
    }

    // Share a native slot between target groups only if it improves each group.
    for (size_t i = 0; i < targets.size(); ++i) {
        if (eligible_area[i] <= 0) continue;
        double best = pure_errors[i];
        for (const auto& mix : selected) {
            const double delta = distance(targets[i], mix.hex);
            if (delta + tolerance < best) {
                result.bindings[i] = mix.slot;
                best = delta;
            }
        }
    }
    if (!ProjectConfigRestore::validate(draft->project_config, draft->filament_presets, *draft, error)) return {};
    result.configuration = std::move(draft);
    return result;
}

} // namespace Slic3r::GUI::WorkbenchFilamentRecipes
