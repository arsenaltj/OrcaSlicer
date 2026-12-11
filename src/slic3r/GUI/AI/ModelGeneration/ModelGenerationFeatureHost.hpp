#pragma once

#include "slic3r/GUI/AIModelGenerationClient.hpp"
#include "ModelGenerationHost.hpp"
#include "GenerationActionFeedback.hpp"
#include "ModelGenerationSubmissionResult.hpp"
#include "PostGenerationWorkbenchState.hpp"
#include "WorkbenchImportSession.hpp"
#include "ModelHistoryOpen.hpp"
#include "ModelLibraryApplication.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include "slic3r/AI/Contracts/GeneratedModelArtifact.hpp"
#include "slic3r/AI/Contracts/IModelArtifactConsumer.hpp"

class wxWindow;

namespace Slic3r::GUI {

class ModelGenerationPanel;
class Plater;
class ModelWorkspaceFeatureHost;
struct WorkbenchOpenRequest;

class ModelGenerationFeatureHost final
{
public:
    using NavigateAfterImportFn = std::function<void()>;
    using RetryServiceFn = std::function<void()>;

    ModelGenerationFeatureHost(wxWindow* parent, Plater* plater, NavigateAfterImportFn navigate_after_import,
                               RetryServiceFn retry_service);
    bool request_open_workbench_artifact(WorkbenchOpenRequest request);
    bool workbench_returns_to_advanced() const;
    bool creation_editing_locked() const;
    bool commit_current_creation(const WorkbenchOpenRequest& request);
    void restore_creation_editing();
    void set_creation_workflow_listener(std::function<void()> listener);
    void set_import_navigation_guard(std::function<std::function<bool()>()> capture);
    bool can_replace_asset() const;
    bool settings_printer_switch_blocked() const;
    void settings_printer_switch_applied();
    ~ModelGenerationFeatureHost();

    ModelGenerationFeatureHost(const ModelGenerationFeatureHost&) = delete;
    ModelGenerationFeatureHost& operator=(const ModelGenerationFeatureHost&) = delete;

    wxWindow* panel() const;
    ModelWorkspaceFeatureHost& workspace_capabilities();
    void initialize_for_shell();
    void set_smart_creation_presentation(bool smart);
    void set_smart_creation_presented(bool presented);
    void note_smart_input_tab_changed();
    void mount_assets(wxWindow* parent);
    void unmount_assets();
    void set_history_navigation_handler(std::function<void(bool)> handler);
    void set_history_model_open_handler(ModelHistoryOpenHandler handler);
    void set_history_native_import_handler(std::function<void(const boost::filesystem::path&)> handler);
    void finish_history_model_open(bool accepted, std::function<void()> complete = {});
    ModelGenerationUIState snapshot() const;
    void set_state_listener(ModelGenerationUIStateListener listener);
    bool synchronize_input(const ModelGenerationUIInput& input, GenerationRejected rejected = {});
    bool synchronize_options(const ModelGenerationUIOptions& options, GenerationRejected rejected = {});
    void get_provider_catalog(const std::string& role, const std::string& provider,
                              AIModelGenerationClient::CatalogFn on_complete,
                              AIModelGenerationClient::ErrorFn on_error);
    ModelGenerationSubmissionResult request_generate_design();
    ModelGenerationSubmissionResult request_generate_model();
    bool request_generate_smart(GenerationRejected rejected = {});
    bool request_retry_model();
    bool request_stop();
    bool request_retry_service();
    bool request_restore_latest();
    std::optional<WorkbenchOpenRequest> snapshot_generated_artifact() const;
    bool request_restart();
    bool request_import();
    bool request_refresh_history();
    void publish_library_commit(ModelLibraryCommit event);
    bool request_open_history(const std::string& job_id);
    std::optional<ModelGenerationUIInput> snapshot_smart_history_input(uint64_t request) const;
    bool request_open_image_history(const std::string& job_id);
    PostGenerationWorkbenchState workbench_snapshot() const;
    void set_workbench_listener(PostGenerationWorkbenchListener listener);
    void set_workbench_return_to_design_handler(std::function<void()> handler);
    void mount_workbench(wxWindow* parent, wxWindow* beauty_overlay_root);
    wxWindow* workbench_import_viewport() const;
    wxWindow* workbench_import_history() const;
    void mount_workbench_import_history(wxWindow* parent);
    void restore_workbench_import_history();
    void mount_workbench_history_sidebar(wxWindow* parent);
    void restore_workbench_history_sidebar();
    void set_workbench_import_feedback(bool active);
    void unmount_workbench();
    void set_color_matching_handler(std::function<void(const AI::GeneratedModelArtifact&)> handler);
    void set_workbench_import_handler(WorkbenchImportHandler handler);
    AI::ModelImportResult import_workbench_model(const AI::ModelImportRequest& request);
    bool import_workbench_model_async(const AI::ModelImportRequest& request,
        std::shared_ptr<WorkbenchImportSession> session, WorkbenchImportProgress progress,
        WorkbenchImportCompletion completion);
    void request_external_model_import(const boost::filesystem::path& source);
    bool request_open_workbench();
    void present_existing_workbench();
    void set_workbench_presented(bool presented);
    void present_workbench_restore_frame();
    void prepare_workbench_presentation(std::function<void(bool)> complete);
    void cancel_workbench_presentation();
    void raise_workbench_modal();
    bool request_enter_beauty();
    bool request_return_overview(std::function<void()> after_return = {});
    bool request_workbench_color_matching();
    bool request_enable_portrait(bool enabled);
    bool request_semantic_mode(SemanticMode mode);
    bool request_portrait_optimization();
    void cancel_portrait_optimization();
    void set_service_availability(bool available, const std::string& message);
    void set_service_availability(bool available, bool generation_available, const std::string& message);
    void shutdown();

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace Slic3r::GUI
