#pragma once

#include "../ModelGeneration/ExternalWorkbenchModel.hpp"
#include "slic3r/GUI/PrinterFilamentSlotRemap.hpp"
#include <memory>

namespace Slic3r { class PresetBundle; }

namespace Slic3r::GUI {

struct External3mfFilamentDraft {
    std::shared_ptr<const PresetBundle> configuration;
    std::vector<PrinterFilamentSlotRemap::Change> changes;
    std::map<int, int> source_slots; // Zero-based source slot to native project slot.
    std::set<size_t> project_references;
    std::set<size_t> affected_slots;
    std::vector<External3mfSourceFilament> source_filaments;
    std::string source_hash;
    std::string configuration_signature;
    std::string error;
    std::string unmatched_material;
    size_t physical_colors = 0;
};

bool supports_external_3mf_filament_draft(const PresetBundle& bundle);
External3mfFilamentDraft stage_external_3mf_filaments(const PresetBundle& live,
    std::vector<External3mfSourceFilament> source, std::set<size_t> references,
    const std::function<bool()>& canceled = {});

} // namespace Slic3r::GUI
