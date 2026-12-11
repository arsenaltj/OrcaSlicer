#pragma once

#include "ModelPreviewPalette.hpp"
#include "slic3r/GUI/PrinterFilamentSlotRemap.hpp"
#include <set>
#include <cstdint>

namespace Slic3r { class PresetBundle; }
namespace Slic3r::GUI {

struct HonorSuiteMix {
    struct Face {
        uint32_t index;
        uint8_t slot;
    };
    std::string geometry, suite_id, suite_revision, configuration_signature;
    std::set<size_t> project_references;
    std::set<size_t> affected_slots;
    bool blocked_by_project() const
    {
        return std::any_of(affected_slots.begin(), affected_slots.end(),
            [&](size_t slot) { return project_references.count(slot) != 0; });
    }
    std::vector<PrinterFilamentSlotRemap::Change> changes;
    uint64_t leaf_revision = 0;
    int requested_count = 5;
    size_t used_colors = 0;
    std::vector<Face> faces;
    std::vector<PreviewPalette::Color> palette;
    std::shared_ptr<const PresetBundle> configuration;
};

} // namespace Slic3r::GUI
