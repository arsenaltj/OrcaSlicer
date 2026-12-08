#pragma once
#include "ModelLibraryEntry.hpp"
#include "PostGenerationWorkbenchState.hpp"
#include "VerifiedModelFiles.hpp"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>

namespace Slic3r::GUI {

struct ModelHistoryOpenEvent {
    enum class Phase { Begin, Progress, Loaded, Failed };
    enum class Stage { Reading, Validating, Preview, Displaying };
    uint64_t request {0};
    std::string asset;
    Phase phase {Phase::Begin};
    Stage stage {Stage::Reading};
    std::string resolved_asset;
    std::string error; // Internal diagnostic; the existing failure dialog owns presentation.
    bool local_import {false}; // Begin opens the workbench before reading an external file.
    bool external_3mf_import {false}; // A newly archived geometry-only 3MF, reported in Loaded.

    bool matches(uint64_t generation, const std::string& selected_asset) const {
        return request != 0 && request == generation && asset == selected_asset;
    }
};
using ModelHistoryOpenHandler = std::function<bool(const ModelHistoryOpenEvent&)>;

// The parser can report several stages while the native dialog owns the main window.
inline bool defer_model_history_open_event(std::optional<ModelHistoryOpenEvent>& pending,
                                           const ModelHistoryOpenEvent& event, uint64_t request,
                                           const std::string& asset)
{
    if (!event.matches(request, asset)) return false;
    using Phase = ModelHistoryOpenEvent::Phase;
    if (!pending || (pending->phase != Phase::Failed &&
        (pending->phase != Phase::Loaded || event.phase == Phase::Failed)))
        pending = event;
    return true;
}

struct ModelHistoryScene {
    boost::filesystem::path model, record;
    std::string model_hash, record_hash, geometry, appearance;
    std::vector<VerifiedModelFiles::Identity> dependencies;
    bool generated {false};
};

// Owned by the existing preview-load request, never persisted. A worker writes
// the resolved entry; only its generation-checked GUI callback can install it.
struct ModelHistoryOpenRequest {
    uint64_t generation {0};
    std::string selected_asset; // Immutable while the worker resolves a repaired version.
    ModelLibraryEntry entry, previous, selection;
    uint64_t removal_revision {0};
    boost::filesystem::path root;
    std::string model_hash, record_hash;
    std::shared_ptr<const VerifiedModelFiles> verified_files;
    std::string expected_model_sha256; // Optional immutable creator-preview identity.
    std::vector<std::shared_ptr<const ModelHistoryScene>> cached_scenes;
    std::shared_ptr<const ModelHistoryRepairIndex> repairs;
    std::optional<WorkbenchCheckResult> check, previous_check;
    std::atomic<bool> canceled {false};
    bool installed {false}, restoring {false}, generated {false}, reuse_failed {false};
    bool worker_pending {false}; // GUI-owned, includes the deferred worker start.
    std::chrono::steady_clock::time_point started {};
    std::function<void(const std::function<bool()>&)> before_parse;
    nlohmann::json external_model, previous_external_model;
    std::function<void(ModelHistoryOpenEvent::Stage)> progress;
    std::function<void()> drained;
    std::function<void()> restored, restore_presentation;

    bool matches_installed_asset(uint64_t expected_request, const std::string& displayed_asset) const {
        return expected_request != 0 && generation == expected_request && installed && !canceled &&
            !entry.job_id.empty() && entry.job_id == displayed_asset;
    }

    const ModelLibraryEntry* original_selection_for_installed_asset(
        uint64_t expected_request, const std::string& displayed_asset) const
    {
        // The resolved entry can be a certified repair of the selected model.
        if (!matches_installed_asset(expected_request, displayed_asset) ||
            selected_asset.empty() || selection.job_id != selected_asset)
            return nullptr;
        return &selection;
    }

    // Cancellation keeps the request/busy gate until its parser has returned.
    // Both methods run on the GUI thread; canceled is the worker's stop token.
    bool cancel_after_drain(std::function<void()> resume) {
        canceled = true;
        if (!worker_pending) return false;
        if (!drained) drained = std::move(resume);
        return true;
    }
    bool worker_finished(std::function<void()> settle = {}) {
        if (!worker_pending) return false;
        worker_pending = false;
        // Settlement belongs to the completed request and precedes callbacks
        // which may synchronously acquire the busy gate for a restoration.
        if (settle) settle();
        auto resume = std::move(drained);
        drained = {};
        if (resume) { resume(); return true; }
        return false;
    }
};

} // namespace Slic3r::GUI
