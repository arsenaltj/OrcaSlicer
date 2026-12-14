#pragma once

#include "slic3r/AI/Color/ConservativeColorRegions.hpp"
#include "slic3r/GUI/AI/Model/ColorTrialState.hpp"

namespace Slic3r::GUI {

// The prepared model and its preview cache own this transient result. A
// printer binding may change display RGB but must preserve the source slots.
struct WorkbenchRegionColors {
    using Trial = AI::ColorTrialPersistence::State;
    std::string partition_digest;
    PreviewPalette::ColorRegions::Corrections corrections;

    bool matches(const Trial& trial, const Trial* before_printer) const
    {
        const auto automatic = [this](const Trial& state) {
            return state.enabled && state.source == 0 && state.suite_id.empty() &&
                state.colors == state.mapping_colors &&
                corrections.matches(state.mapping_colors, state.colors, state.locks);
        };
        if (automatic(trial)) return true;
        // The bound trial copied locks at bind time. The details panel reads
        // and edits the original card, including unlocks after binding.
        return trial.enabled && trial.source == 1 && trial.suite_id.empty() && before_printer &&
            automatic(*before_printer) && trial.project_color_slots.size() == trial.colors.size() &&
            corrections.matches(trial.mapping_colors, trial.colors, before_printer->locks);
    }

    // Use the same slots for the preview, the color gate and printer export.
    template<class Emit>
    void for_each(const Trial& trial, Emit emit) const
    {
        for (const auto& change : corrections.changes) {
            const auto slot = trial.source == 1
                ? std::optional<size_t>(trial.project_color_slots.at(change.slot)) : std::nullopt;
            emit(change.face, trial.colors.at(change.slot), slot);
        }
    }
};

} // namespace Slic3r::GUI
