#pragma once

#include "slic3r/AI/Contracts/IModelArtifactConsumer.hpp"
#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>

namespace Slic3r::GUI {

struct HonorSuiteMix;
struct External3mfFilamentDraft;

enum class WorkbenchImportPhase { CheckingFilaments, Reading, Colors, Placement, Committing, UpdatingView, Completed, Cancelled, Failed };
enum class WorkbenchProjectImportResolution { Accept, Rollback };

// The cancellation boundary is the project commit, shared by UI and worker.
class WorkbenchImportSession
{
public:
    explicit WorkbenchImportSession(WorkbenchImportPhase phase = WorkbenchImportPhase::Reading) : m_phase(phase) {}

    WorkbenchImportPhase phase() const { return m_phase.load(); }
    bool valid() const { return m_valid.load(); }
    bool cancelled() const { return !valid() || phase() == WorkbenchImportPhase::Cancelled; }
    bool can_cancel() const { return valid() && phase() < WorkbenchImportPhase::Committing; }
    bool cancel()
    {
        auto previous = phase();
        while (previous < WorkbenchImportPhase::Committing)
            if (m_phase.compare_exchange_weak(previous, WorkbenchImportPhase::Cancelled)) return true;
        return false;
    }
    bool advance(WorkbenchImportPhase next)
    {
        auto previous = phase();
        while (valid() && previous < WorkbenchImportPhase::Completed && next >= previous) {
            if (next == WorkbenchImportPhase::Committing && previous == next) return false;
            if (m_phase.compare_exchange_weak(previous, next)) return true;
        }
        return false;
    }
    void invalidate() { m_valid = false; cancel(); }

    // Main-thread only. The confirmed preview remains detached until native commit.
    void set_honor_mix(std::shared_ptr<const HonorSuiteMix> mix,
        std::function<bool()> current, std::function<void(bool)> resolved)
    {
        m_honor_mix = std::move(mix);
        m_filaments_current = std::move(current);
        m_filaments_resolved = std::move(resolved);
    }
    const std::shared_ptr<const HonorSuiteMix>& honor_mix() const { return m_honor_mix; }
    void set_external_filaments(std::shared_ptr<const External3mfFilamentDraft> draft,
        std::function<bool()> current, std::function<void(bool)> resolved)
    {
        m_external_filaments = std::move(draft);
        m_filaments_current = std::move(current);
        m_filaments_resolved = std::move(resolved);
    }
    const std::shared_ptr<const External3mfFilamentDraft>& external_filaments() const { return m_external_filaments; }
    bool filaments_current() const { return !m_filaments_current || m_filaments_current(); }

    // Main-thread only. The native import owns the project snapshot until the view is ready.
    using ProjectCompletion = std::function<bool(WorkbenchProjectImportResolution, std::string&)>;
    void set_project_completion(ProjectCompletion completion) { m_project_completion = std::move(completion); }
    void set_accepted_objects(std::set<std::size_t> objects) { m_accepted_objects = std::move(objects); }
    const std::set<std::size_t>& accepted_objects() const { return m_accepted_objects; }
    bool complete_project(WorkbenchProjectImportResolution resolution, std::string& error)
    {
        if (resolution == WorkbenchProjectImportResolution::Rollback) {
            m_accepted_objects.clear();
            auto completion = std::exchange(m_project_completion, {});
            const bool restored = !completion || completion(resolution, error);
            if (auto resolved = std::exchange(m_filaments_resolved, {})) resolved(false);
            return restored;
        }
        if (m_project_completion && !m_project_completion(resolution, error)) return false;
        if (auto resolved = std::exchange(m_filaments_resolved, {})) resolved(true);
        m_project_completion = {};
        return true;
    }

private:
    std::atomic<WorkbenchImportPhase> m_phase;
    std::atomic<bool> m_valid {true};
    ProjectCompletion m_project_completion;
    std::set<std::size_t> m_accepted_objects;
    std::shared_ptr<const HonorSuiteMix> m_honor_mix;
    std::shared_ptr<const External3mfFilamentDraft> m_external_filaments;
    std::function<bool()> m_filaments_current;
    std::function<void(bool)> m_filaments_resolved;
};

using WorkbenchImportProgress = std::function<void(WorkbenchImportPhase, const std::string&)>;
using WorkbenchImportCompletion = std::function<void(const AI::ModelImportResult&)>;
using WorkbenchImportPrepared = std::function<void(std::optional<AI::ModelImportRequest>)>;
using WorkbenchImportPreparation = std::function<bool(std::shared_ptr<WorkbenchImportSession>, WorkbenchImportPrepared)>;
using WorkbenchImportHandler = std::function<bool(WorkbenchImportPreparation)>;

}
