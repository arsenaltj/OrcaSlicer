#pragma once

#include "AIModelGenerationClient.hpp"
#include "AI/ModelGeneration/SmartGenerationFlow.hpp"
#include "AI/ModelGeneration/ModelGenerationSubmissionResult.hpp"
#include "AI/ModelGeneration/BeautyCandidateSnapshot.hpp"
#include "AI/ModelGeneration/PortraitWorkbenchEntry.hpp"
#include "AI/ModelGeneration/BeautyWorkbenchSession.hpp"
#include "AI/ModelGeneration/BeautyWorkbenchColorGate.hpp"
#include "AI/ModelGeneration/ModelLibraryEntry.hpp"
#include "AI/ModelGeneration/ModelLibraryRemovalState.hpp"
#include "AI/ModelGeneration/ModelHistoryOpen.hpp"
#include "AI/ModelGeneration/ModelLibraryApplication.hpp"
#include "AI/ModelGeneration/ModelLibraryLoader.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelGenerationHost.hpp"
#include "slic3r/GUI/AI/ModelGeneration/GenerationActionFeedback.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelGenerationPresentation.hpp"
#include "slic3r/AI/Contracts/IModelArtifactConsumer.hpp"
#include "slic3r/AI/Contracts/IPrintablePaletteProvider.hpp"
#include "slic3r/GUI/AI/Model/ModelFinishing.hpp"
#include "slic3r/GUI/AI/Model/SurfaceSelectionState.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelGenerationSubmissionState.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelGenerationLegacyState.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelLibraryMetadata.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelHistoryMetadata.hpp"
#include "slic3r/GUI/AI/ModelGeneration/BeautyWorkbenchTransactionController.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelPreviewColorControls.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PortraitShapeDetails.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PostGenerationUiState.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PostGenerationWorkbenchState.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchHistorySidebar.hpp"
#include "AI/ModelGeneration/WorkbenchOpenRequest.hpp"
#include "Presentation/UiRuntime.hpp"
#include "DiagnosticStageTimer.hpp"
#include "Widgets/Label.hpp"
#include "Presentation/WindowMountLease.hpp"
#include "AI/ModelGeneration/WorkbenchImportSession.hpp"

#include <boost/filesystem/path.hpp>
#include <wx/image.h>
#include <wx/button.h>
#include <wx/panel.h>
#include <wx/timer.h>
#include <wx/weakref.h>

#include <cstdint>
#include <chrono>
#include <ctime>
#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <tuple>
#include <unordered_set>
#include <vector>

class wxSizer;
class wxStaticBitmap;
class wxBoxSizer;
class Button;
class ComboBox;
class wxButton;
class wxCheckBox;
class wxChoice;
class wxCollapsiblePane;
class wxColourPickerCtrl;
class wxGauge;
class wxGridSizer;
class wxDialog;
class wxEventFilter;
class wxActivateEvent;
class wxMoveEvent;
class wxSizeEvent;
class wxNotebook;
class wxScrolledWindow;
class wxSpinCtrlDouble;
class wxSlider;
class wxStaticText;
class wxTextCtrl;
class wxToggleButton;

namespace Slic3r::GUI {

class ModelPreview3D;
struct BeautyPaintCandidate;
class BeautyWorkbenchControls;
class WorkbenchPaintedPanel;
class WorkbenchButton;
struct WorkbenchPopupOrigin;
class WorkbenchIndeterminateProgress;
class WorkbenchLabel;
struct BeautyColorItem;
struct BeautyPartitionSnapshot;
struct SemanticRegionEvidence;
struct SecondaryRegionEvidence;
class Plater;
class WorkbenchImportSession;
struct External3mfFilamentDraft;
struct BeautyRestorePreparation;

class ModelGenerationPanel : public wxPanel
{
public:
    ~ModelGenerationPanel() override;

    void set_asset_replace_guard(std::function<bool()> guard) { m_asset_replace_guard = std::move(guard); }
    void set_asset_open_handler(std::function<bool(WorkbenchOpenRequest)> handler)
    { m_asset_open = std::move(handler); }
    WorkbenchOpenRequest generated_workbench_request(WorkbenchOpenRequest::Origin origin) const;
    bool open_workbench_asset(WorkbenchOpenRequest request);

    void shutdown();
    void begin_background_shutdown();
    void initialize_for_shell_host();
    void mount_assets(wxWindow* parent);
    bool request_library_action(ModelLibraryCommand command, const ModelLibraryEntry& entry);
    bool library_asset_switch_allowed() const { return can_replace_model_asset(); }
    void request_library_local_import(const boost::filesystem::path& source = {});
    void set_smart_creation_presentation(bool smart);
    void set_smart_creation_presented(bool presented);
    void note_smart_input_tab_changed();
    void unmount_assets();
    void set_history_navigation_handler(std::function<void(bool)> handler) { m_history_navigation = std::move(handler); }
    void set_history_model_open_handler(ModelHistoryOpenHandler handler) { m_history_model_open = std::move(handler); }
    void finish_history_model_open(bool accepted, std::function<void()> complete = {});
    void set_ui_state_listener(ModelGenerationUIStateListener listener);
    ModelGenerationUIState ui_state_snapshot() const { return m_ui_state; }
    bool synchronize_ui_input(const ModelGenerationUIInput& input, GenerationRejected rejected = {});
    bool synchronize_ui_options(const ModelGenerationUIOptions& options, GenerationRejected rejected = {});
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
    bool request_restart();
    bool request_import();
    bool request_refresh_history();
    bool request_open_history(const std::string& job_id);
    bool request_open_image_history(const std::string& job_id);
    void set_service_availability(bool available, const std::string& message = {});
    void set_service_availability(bool available, bool generation_available, const std::string& message);
    void set_service_retry_handler(std::function<void()> handler);
    void set_prepare_navigation_handler(std::function<void()> handler) { m_prepare_navigation = std::move(handler); }
    void set_color_matching_handler(std::function<void(const AI::GeneratedModelArtifact&)> handler) { m_color_matching = std::move(handler); }
    void set_workbench_import_handler(WorkbenchImportHandler handler) { m_workbench_import = std::move(handler); }
    using LocalImportExecutor = std::function<bool(const AI::ModelImportRequest&,
        std::shared_ptr<WorkbenchImportSession>, WorkbenchImportProgress, WorkbenchImportCompletion, std::function<bool()>)>;
    void set_local_import_executor(LocalImportExecutor executor) { m_local_import_executor = std::move(executor); }
    void set_workbench_import_running(bool running);
    bool request_open_workbench();
    void set_workbench_presented(bool presented);
    void present_workbench_restore_frame();
    void request_workbench_viewport_refresh();
    void prepare_workbench_presentation(std::function<void(bool)> complete);
    void cancel_workbench_presentation();
    void raise_workbench_modal();
    bool request_enter_beauty(const WorkbenchPopupOrigin* origin = nullptr);
    bool request_return_overview(std::function<void()> after_return = {});
    bool request_workbench_color_matching();
    bool request_enable_portrait(bool enabled);
    bool request_semantic_mode(SemanticMode mode);
    bool request_portrait_optimization(wxString& reason);
    void cancel_portrait_optimization();
    wxWindow* build_portrait_optimization(wxWindow* parent);
    void finish_portrait_optimization(PortraitOutcome outcome, const wxString& reason = wxString());
    void portrait_preview_ready();
    void reset_portrait_session();
    void preserve_portrait_draft(bool finalizing = false);
    void restore_portrait_draft();
    void clear_portrait_draft();
    void restore_portrait_preview_draft_async(const wxString& reason);
    bool prepare_workbench_import_request_async(AI::ModelImportRequest request,
        std::shared_ptr<WorkbenchImportSession> session,
        std::function<void(AI::ModelImportRequest, std::string)> completion);
    std::function<void(AI::ModelImportRequest&)> capture_portrait_import_preparation(
        const AI::ModelImportRequest& request) const;
    bool request_check_workbench(bool automatic = false);
    bool request_save_and_return();
    void set_workbench_return_to_design_handler(std::function<void()> handler)
    {
        m_workbench_return_to_design = std::move(handler);
    }
    PostGenerationWorkbenchState workbench_snapshot() const;
    std::vector<FilamentColorPack> project_filament_color_sources() const;
    void set_workbench_listener(PostGenerationWorkbenchListener listener);
    void set_project_color_handler(std::function<void(size_t)> handler,
        std::function<std::vector<AI::PhysicalFilamentChannel>()> slots = {})
    {
        m_project_color_edit = std::move(handler);
        m_project_channels_provider = std::move(slots);
    }
    void set_project_filament_edit_handler(std::function<void(size_t)> handler);
    void set_project_filament_delete_handler(std::function<void(size_t)> handler)
    { m_project_filament_delete = std::move(handler); }
    void set_project_color_sync_suspended(bool suspended);
    void synchronize_workbench_project_palette(bool activate_preview = false, bool printer_switched = false);
    bool settings_printer_switch_blocked() const;

private:
    friend class ModelGenerationFeatureHost;
    enum class Role { SmartCreation, AdvancedCreation, WorkbenchAssets };
    ModelGenerationPanel(wxWindow* parent, AI::IModelArtifactConsumer& artifact_consumer,
                         AI::IPrintablePaletteProvider& palette_provider, Role role);
    void initialize_workbench_assets();
    void restore_generation_input_projection(const AIModelGenerationClient::JobStatus& status);
    const Role m_role;
    std::unique_ptr<WorkbenchInstanceLease> m_workbench_instance;
    std::function<bool(WorkbenchOpenRequest)> m_asset_open;
    std::function<void(const boost::filesystem::path&)> m_history_native_import;
    std::function<bool()> m_asset_replace_guard;
    using NativeWorkbenchPartitionConsumer = WorkbenchArtifacts::NativeWorkbenchPartitionConsumer;
    using NativeWorkbenchPartitionConsumers = WorkbenchArtifacts::NativeWorkbenchPartitionConsumers;
    struct NativeWorkbenchPartitionContext {
        boost::filesystem::path model_path;
        std::string source_sha256;
        std::string geometry_id;
        std::string appearance_id;
        std::uint64_t generation {0};

        bool valid() const {
            return !model_path.empty() && source_sha256.size() == 64 &&
                !geometry_id.empty() && !appearance_id.empty();
        }
        bool operator==(const NativeWorkbenchPartitionContext& other) const {
            return model_path == other.model_path && source_sha256 == other.source_sha256 &&
                geometry_id == other.geometry_id && appearance_id == other.appearance_id &&
                generation == other.generation;
        }
        bool operator!=(const NativeWorkbenchPartitionContext& other) const {
            return !(*this == other);
        }
    };

    ModelGenerationSubmissionResult m_last_submission {ModelGenerationSubmissionResult::Rejected};
    std::thread m_native_workbench_partition_worker;
    std::shared_ptr<std::atomic<bool>> m_native_workbench_partition_cancel;
    bool m_native_workbench_partition_running {false};
    bool m_native_workbench_partition_draining {false};
    std::uint8_t m_native_workbench_partition_consumers {0};
    bool m_honor_suite_partition_pending {false};
    bool m_honor_suite_partition_resume_queued {false};
    Presentation::TaskScope m_honor_suite_partition_resume_scope;
    NativeWorkbenchPartitionContext m_native_workbench_context;
    NativeWorkbenchPartitionContext m_native_workbench_partition_context;
    struct NativeWorkbenchPartitionRetry;
    std::shared_ptr<NativeWorkbenchPartitionRetry> m_native_workbench_partition_retry;
    nlohmann::json m_native_workbench_partition_reference;
    nlohmann::json m_native_workbench_partition_report;
    nlohmann::json m_native_workbench_partition_certificate;
    nlohmann::json m_native_workbench_partition_commit;
    bool restore_workbench_check_certificate();
    void publish_native_workbench_context();
    bool native_workbench_context_matches(const NativeWorkbenchPartitionContext&) const;
    bool restore_native_workbench_partition_checkpoint();
    bool ensure_native_workbench_partition(NativeWorkbenchPartitionConsumers consumers);
    void queue_honor_suite_after_native_partition();
    const char* workbench_honor_optimization_status() const {
        return WorkbenchArtifacts::honor_people_optimization_status(m_native_workbench_partition_consumers,
            m_honor_suite_partition_resume_queued, m_workbench_honor_semantic_active);
    }
    void cancel_native_workbench_partition();
    void apply_smart_ui_state(ModelGenerationUIState& state);
    bool m_smart_mode {false};
    bool m_shell_smart_creation {false};
    ModelGenerationPresentation::SmartTaskRestoreGuard m_smart_restore_guard;
    bool m_smart_restore_pending {false};
    const bool m_advanced_only;
    SmartGenerationFlow m_smart_flow;
    ModelGenerationVisualReference m_generation_visual_reference;
    bool m_smart_dispatch_pending {false};
    // Same-operation transport replay; cleared once a real job is known.
    std::function<void()> m_preparation_submission;
    using GeneratedModelEntry = ModelLibraryEntry;
    PostGenerationWorkbenchListener m_workbench_listener;
    wxWindow* m_assets_home_parent {nullptr};
    std::function<void(bool)> m_history_navigation;
    ModelHistoryOpenHandler m_history_model_open;
    uint64_t m_history_open_generation {0};
    std::shared_ptr<ModelHistoryOpenRequest> m_history_open;
    wxButton* m_library_cancel {nullptr};
    wxTextCtrl* m_assets_search {nullptr};
    wxChoice* m_assets_category {nullptr};
    std::vector<size_t> m_library_filtered_indices;
    wxStaticText* m_library_operation_status {nullptr};
    bool m_portrait_mode {false}; // Optional R6 protection; independent of the editing mode.
    SemanticMode m_semantic_mode {SemanticMode::General};
    std::shared_ptr<PortraitOptimizationTask> m_portrait_task;
    WorkbenchCheckResult m_workbench_check_result;
    std::string m_workbench_check_path;
    std::uint64_t m_workbench_check_revision {0};
    std::thread m_workbench_check_worker;
    std::shared_ptr<std::atomic<bool>> m_workbench_check_cancel;
    std::unordered_set<std::string> m_workbench_repair_attempts;
    bool m_workbench_check_running {false};
    bool m_external_check_details_open {false};
    bool m_workbench_check_queued {false};
    // Diagnostics only: no permission or business state is derived from this clock.
    std::shared_ptr<DiagnosticStageTimer> m_workbench_check_timing;
    bool m_workbench_check_timing_armed {false};
    void begin_workbench_check_timing();
    void finish_workbench_check_timing(const char* stage);
    void observe_workbench_check_usable();
    bool m_workbench_import_running {false};
    bool m_workbench_auto_repair {false};
    bool m_workbench_auto_palette_pending {false};
    std::uint64_t m_workbench_auto_palette_revision {0};
    boost::filesystem::path m_workbench_auto_palette_path;
    WorkbenchCheckSource m_workbench_check_source {WorkbenchCheckSource::Automatic};
    wxDialog* m_workbench_check_card {nullptr};
    wxPanel* m_workbench_check_modal {nullptr};
    WorkbenchLabel* m_workbench_check_phase {nullptr};
    WorkbenchLabel* m_workbench_check_message {nullptr};
    WorkbenchIndeterminateProgress* m_workbench_check_progress {nullptr};
    WorkbenchButton* m_workbench_check_cancel_button {nullptr};
    WorkbenchButton* m_workbench_check_continue_button {nullptr};
    WorkbenchButton* m_workbench_check_return_button {nullptr};
    WorkbenchButton* m_workbench_check_close_button {nullptr};
    WorkbenchButton* m_workbench_check_details_button {nullptr};
    bool m_workbench_check_card_visible {false};
    bool m_workbench_presented {false};
    bool m_workbench_preparing {false};
    std::function<void(bool)> m_workbench_preparation_complete;
    std::uint64_t m_workbench_surface_revision {0};
    std::uint64_t m_workbench_presentation_sequence {0};
    WorkbenchFloatingCardMode m_workbench_floating_card_mode {WorkbenchFloatingCardMode::None};
    bool m_workbench_honor_semantic_active {false};
    int m_workbench_honor_semantic_progress {0};
    std::string m_workbench_honor_semantic_context;
    std::string m_workbench_honor_semantic_geometry;
    wxString m_workbench_honor_semantic_message;
    wxWeakRef<wxWindow> m_workbench_card_owner;
    wxWeakRef<wxWindow> m_workbench_card_overlay_host;
    wxEventFilter* m_workbench_card_event_filter {nullptr};
    bool m_workbench_card_raise_pending {false};
    void update_workbench_check_card();
    void hide_workbench_check_card();
    bool position_workbench_check_card(bool preparing = false);
    void queue_workbench_surface_refresh(bool barrier = false, Presentation::Dirty flags =
        Presentation::Dirty::Layout | Presentation::Dirty::Overlay | Presentation::Dirty::Viewport | Presentation::Dirty::Paint);
    void apply_workbench_snapshot();
    void refresh_workbench_filament_rows(const PostGenerationWorkbenchState& snapshot);
    void commit_workbench_surface(Presentation::Dirty flags);
    Presentation::RefreshScheduler m_workbench_surface_refresh;
    Presentation::TaskScope m_workbench_evidence_scope;
    boost::filesystem::path m_workbench_evidence_path;
    std::uint64_t m_workbench_evidence_revision {0};
    bool m_workbench_evidence_running {false};
    Presentation::WindowMountLease m_workbench_mount_lease;
    Presentation::WindowMountLease m_history_mount_lease;
    void raise_workbench_check_card();
    void install_workbench_card_layer_guard();
    void remove_workbench_card_layer_guard();
    void detach_workbench_floating_card();
    void on_workbench_card_owner_move(wxMoveEvent& event);
    void on_workbench_card_owner_activate(wxActivateEvent& event);
    void on_workbench_card_overlay_size(wxSizeEvent& event);
    void show_workbench_check_details();
    void cancel_workbench_check();
    WorkbenchCheckCancelTarget current_workbench_check_cancel_target() const;
    void ensure_workbench_check();
    bool can_start_workbench_check() const;
    void queue_workbench_check();
    void fail_workbench_check(const std::string& message, WorkbenchCheckIssue issue = WorkbenchCheckIssue::None);
    bool apply_pending_workbench_ai_palette(const boost::filesystem::path& source, std::uint64_t revision);
    void clear_pending_workbench_ai_palette();
    std::function<void(size_t)> m_project_color_edit;
    std::function<void(size_t)> m_project_filament_delete;
    std::function<std::vector<AI::PhysicalFilamentChannel>()> m_project_channels_provider;
    AI::PrintablePaletteSnapshot m_workbench_project_palette;
    std::vector<AI::PhysicalFilamentChannel> m_workbench_project_channels;
    std::string m_workbench_filament_signature;
    std::string m_workbench_filament_display_signature;
    std::optional<std::tuple<std::uint64_t, std::uint64_t, std::uint64_t, std::string, std::string, bool, bool>>
        m_workbench_round_base_color_key;
    std::string m_workbench_filament_layout;
    struct WorkbenchFilamentRowView {
        size_t slot {0};
        bool mixed {false};
        wxPanel* panel {nullptr};
        WorkbenchButton* swatch {nullptr};
        WorkbenchButton* preset {nullptr};
        WorkbenchButton* actions {nullptr};
        wxPanel* components {nullptr};
        std::vector<size_t> component_slots;
        std::vector<WorkbenchButton*> component_swatches;
        std::vector<wxStaticText*> component_ratios;
        std::string color;
        wxString label;
        wxString tooltip;
        std::vector<std::string> component_colors;
        std::vector<wxString> component_tooltips;
        std::vector<int> component_percentages;
        bool enabled {false};
    };
    std::vector<WorkbenchFilamentRowView> m_workbench_filament_rows;
    wxPanel* m_workbench_project_colors {nullptr};
    wxStaticText* m_workbench_project_summary {nullptr};
    WorkbenchButton* m_workbench_apply_project_filaments {nullptr};
    WorkbenchButton* m_workbench_printer_filament_trial {nullptr};
    WorkbenchButton* m_workbench_configure_filaments {nullptr};
    WorkbenchButton* m_workbench_add_filament {nullptr};
    WorkbenchButton* m_workbench_sync_filaments {nullptr};
    void apply_workbench_printer_filaments(bool physical_only = false, bool continue_to_slice = false);
    bool request_beauty_color_gate(bool enter_after_success);
    bool request_workbench_filament_match(std::function<void(BeautyColorGateResult)> complete,
        std::function<void()> discard = {}, std::shared_ptr<WorkbenchImportSession> import = {});
    bool finish_workbench_color_matching(const BeautyColorGateResult* match, WorkbenchImportPrepared prepared, bool staged_honor_mix = false);
    void finish_beauty_color_gate(std::uint64_t request_id, std::uint64_t model_sequence,
                                  boost::filesystem::path source, BeautyColorGateIdentity identity,
                                  BeautyColorGateResult result);
    void show_beauty_color_gate_guide(const BeautyColorGateResult& result, const BeautyColorGateIdentity& identity);
    void cancel_beauty_color_gate();
    bool beauty_color_match_current() const;
    void update_workbench_round_base_color(const WorkbenchPrinterFilaments& configuration);
    bool beauty_session_has_changes() const;
    void complete_return_overview();
    void toggle_printer_filament_trial();
    bool warn_about_referenced_filaments(const std::set<size_t>& affected);
    bool warn_about_filament_edit(size_t slot);
    void apply_model_palette_to_filaments(std::function<void(bool)> complete = {},
        std::shared_ptr<BeautyCandidateSnapshot> before_suite = {});
    bool apply_model_palette_to_filaments_prepared(const BeautyCandidateSnapshot& entry,
        const std::shared_ptr<BeautyRestorePreparation>& prepared, std::shared_ptr<BeautyCandidateSnapshot> before_suite);
    void apply_workbench_printer_filaments_prepared(bool physical_only, bool continue_to_slice,
        const std::shared_ptr<BeautyCandidateSnapshot>& before, const std::shared_ptr<BeautyRestorePreparation>& prepared);
    std::shared_ptr<BeautyCandidateSnapshot> m_honor_suite_before;
    std::string m_honor_suite_source_signature;
    uint64_t m_honor_suite_edit_revision {0};
    void exit_printer_filament_trial(const wxString& reason = wxString());
    // Invalidate the in-memory trial before replacing or clearing preview data.
    // This deliberately avoids publishing a transient UI state mid-operation.
    void invalidate_printer_filament_trial_for_model_change();
    wxTimer m_workbench_sync_timer;
    bool m_save_and_return {false};
    std::function<void()> m_after_beauty_save;
    std::string m_workbench_operation_notice;
    bool m_apply_filaments_saving {false};
    bool m_apply_filaments_continue_to_slice {false};
    std::shared_ptr<BeautyCandidateSnapshot> m_apply_filaments_before;
    std::shared_ptr<PresetBundle> m_apply_filaments_staged;
    std::vector<PrinterFilamentSlotRemap::Change> m_apply_filaments_changes;
    std::string m_apply_filaments_source_identity;
    std::optional<AI::ModelMatchedColors> m_apply_filaments_match;
    std::optional<AI::ModelMatchedColors> m_beauty_matched_colors;
    BeautyColorGateState m_beauty_color_gate_state {BeautyColorGateState::Unchecked};
    std::string m_beauty_color_gate_message;
    bool m_beauty_entry_pending {false};
    std::uint64_t m_beauty_color_gate_request {0};
    Presentation::TaskScope m_beauty_color_gate_scope;
    std::shared_ptr<std::atomic<bool>> m_beauty_color_gate_cancel;
    std::string m_beauty_color_gate_expected_key;
    std::string m_beauty_color_gate_cache_key;
    std::string m_beauty_color_gate_configuration_signature;
    std::optional<BeautyColorGateResult> m_beauty_color_gate_cache;
    std::shared_ptr<BeautyCandidateSnapshot> m_beauty_compare_draft;
    bool m_apply_filaments_before_trial_active {false};
    boost::filesystem::path m_applied_filaments_saved_model;
    std::string m_applied_filaments_saved_signature;
    bool m_printer_filament_trial_active {false};
    std::string m_printer_filament_trial_geometry;
    std::string m_printer_filament_trial_signature;
    std::string m_workbench_printer_filament_error;
    void finish_printer_filament_application(bool success);
    bool commit_printer_filament_application(std::string& error);
    std::function<void()> m_workbench_return_to_design;
    void finish_workbench_save();
    void publish_workbench_state();
    std::function<void()> m_prepare_navigation;
    std::function<void(const AI::GeneratedModelArtifact&)> m_color_matching;
    WorkbenchImportHandler m_workbench_import;
    bool input_editable() const;
    void show_input_hint(const wxString& message, wxWindow* focus = nullptr);
    bool set_selected_image(const boost::filesystem::path& path, bool request_recommendation);
    void clear_selected_image();
    void publish_ui_state();
    bool can_generate_design_from_shell() const;
    bool design_generation_busy() const;
    std::string smart_generation_rejection() const;
    std::string generation_provider_rejection(const std::string& role) const;
    void initialize_page(bool require_visible);
    void on_first_visible_idle(wxIdleEvent& event);
    void build_page();
    wxWindow* build_workflow_panel(wxWindow* parent);
    wxWindow* build_import_settings(wxWindow* parent);
    wxWindow* build_preview_panel(wxWindow* parent);
    wxWindow* build_model_library(wxWindow* parent);
    void choose_local_model();
    void import_local_model(const boost::filesystem::path& source);
    bool can_replace_model_asset() const;

    void on_choose_image(wxCommandEvent& event);
    void on_clear_image(wxCommandEvent& event);
    void on_printable_colors_toggled(wxCommandEvent& event);
    void on_palette_source_changed(wxCommandEvent& event);
    void on_add_custom_color(wxCommandEvent& event);
    void on_recommend_palette(wxCommandEvent& event);
    void on_confirm_recommended_palette(wxCommandEvent& event);
    void on_palette_role_changed(size_t role_index);
    void on_preprocess(wxCommandEvent& event);
    void on_generate(wxCommandEvent& event);
    void submit_confirmed_model();
    void on_retexture_from_library(const std::string& geometry_job_id, const wxString& title);
    void on_stop(wxCommandEvent& event);
    void on_import(wxCommandEvent& event);
    void on_recheck_model(wxCommandEvent& event);
    void on_visual_review_model(wxCommandEvent& event);
    void on_retry_service(wxCommandEvent& event);
    void on_apply_model_refinement(wxCommandEvent& event);
    void on_discard(wxCommandEvent& event);
    void on_poll(wxTimerEvent& event);

    void handle_status(AIModelGenerationClient::JobStatus status, uint64_t sequence);
    void handle_error(const std::string& error, uint64_t sequence);
    void handle_poll_error(const std::string& error, uint64_t sequence);
    void schedule_poll();
    void restore_latest_job(bool require_visible = true, bool unfinished_smart_only = false);
    void restore_job(AIModelGenerationClient::JobStatus status, uint64_t sequence);
    void download_restored_input(uint64_t sequence);
    void update_adaptive_text_height(wxTextCtrl* control, int minimum_lines, int maximum_lines);
    void refresh_controls();
    void refresh_palette();
    std::vector<size_t> valid_project_slots() const;
    std::vector<size_t> compatible_project_slots() const;
    std::vector<std::string> project_palette() const;
    std::vector<std::string> current_palette() const;
    size_t current_palette_color_count() const;
    AIModelGenerationClient::PaletteRoles current_palette_roles() const;
    void refresh_palette_roles(const std::vector<std::string>& palette);
    void refresh_palette_recommendation();
    void replace_recommended_color(size_t index);
    void request_style_recommendation();
    void select_style(const std::string& style, bool user_selected);
    void refresh_style_recommendation();
    bool use_printable_colors() const;
    std::string current_style() const;
    std::string current_custom_style() const;
    std::string current_generation_profile() const;
    AIModelGenerationClient::GenerationOptions current_generation_options() const;
    // A ready historical model has no active polling job after it is loaded,
    // but its persisted model job id can still be used to fork a new model
    // task from the retained design.
    std::string model_generation_source_job_id() const;
    bool model_options_match_job() const;
    bool can_reuse_ready_model_design() const;
    void refresh_provider_options();
    void persist_generation_options();
    bool generation_options_valid() const;
    bool generation_provider_available(const std::string& role,
        const AIModelGenerationClient::GenerationOptions* retained_options = nullptr) const;
    wxString generation_options_summary(bool image_mode) const;
    int current_face_limit() const;
    AIModelGenerationClient::ImagePrintSettings current_print_settings() const;
    bool has_image_input() const;
    bool job_uses_image() const;
    bool job_inputs_match() const;
    bool job_base_inputs_match() const;
    void remove_custom_color(const std::string& color);
    void reset(bool remove_remote);
    void download_preview(uint64_t sequence);
    void download_model_preview(uint64_t sequence);
    void finish_model_preview_download(const boost::filesystem::path& path, uint64_t sequence, bool manifest_checked = false);
    void load_model_preview_async(boost::filesystem::path path, std::vector<std::string> palette,
        std::function<void(size_t, Vec3d, size_t, double)> loaded,
        std::function<void(std::string)> failed, const boost::filesystem::path& metadata_path = {},
        std::shared_ptr<ModelHistoryMetadata> history_metadata = {}, std::function<bool()> may_install = {},
        std::shared_ptr<ModelHistoryOpenRequest> history_open = {});
    void download_and_import();
    void import_local_artifact(const boost::filesystem::path& path, uint64_t sequence);
    void complete_local_artifact_import(const boost::filesystem::path& path, uint64_t sequence, const AI::ModelImportResult& result);
    LocalImportExecutor m_local_import_executor;
    std::shared_ptr<WorkbenchImportSession> m_local_import_session;
    void cleanup_files();
    void set_preview_empty(const wxString& message);
    void show_preview_failure(const wxString& message);
    void show_selected_image_preview();
    void update_preview_view(bool center = false);
    void apply_preview_stage(bool center = false);
    void download_auxiliary_previews(uint64_t sequence, int stage = 0);
    void set_preview_zoom(double zoom);
    void show_model_comparison();
    void refresh_comparison_layout(bool reset_scroll = false);
    void update_progress(int value, int step, const wxString& phase);
    void update_workflow(const AIModelGenerationClient::JobStatus* status = nullptr);
    void apply_model_quality(const AIModelGenerationClient::ModelQuality& quality);
    void apply_visual_quality(const AIModelGenerationClient::VisualQuality& quality);
    void apply_model_refinement(const AIModelGenerationClient::ModelRefinementAdvice& refinement);
    void clear_model_quality();
    void refresh_model_quality_card();
    void refresh_local_recolor_controls();
    wxWindow* build_model_finishing(wxWindow* parent);
    void refresh_model_finishing();
    bool finishing_workbench_layout_ready(bool enabled) const;
    void set_finishing_workbench(bool enabled);
public:
    void mount_workbench(wxWindow* parent, wxWindow* beauty_overlay_root);
    wxWindow* workbench_import_viewport() const;
    wxWindow* workbench_import_history() const;
    void mount_workbench_import_history(wxWindow* parent);
    void restore_workbench_import_history();
    void set_creation_history_sidebar(wxWindow* parent);
    void set_workbench_import_feedback(bool active);
    void unmount_workbench();
private:
    PostGenerationUiState post_generation_ui_state() const;
    void update_finishing_selection();
    void redo_model_finishing();
    void undo_model_finishing();
    void export_semantic_candidate();
    void export_beauty_paint_candidate();
    void clear_beauty_paint_candidate();
    std::shared_ptr<BeautyPaintCandidate> m_beauty_paint_candidate;
    std::vector<BeautyColorItem> local_recolor_palette() const;
    void update_region_mode();
    struct WorkbenchHistoryView {
        wxPanel* panel {nullptr};
        wxStaticText* title {nullptr};
        wxTextCtrl* search {nullptr};
        wxScrolledWindow* scroller {nullptr};
        wxGridSizer* grid {nullptr};
        wxStaticText* status {nullptr};
        wxStaticText* page_label {nullptr};
        Button* upload {nullptr};
        Button* first {nullptr};
        Button* previous {nullptr};
        Button* next {nullptr};
        Button* last {nullptr};
        std::array<Button*, 4> filters {};
        std::map<std::string, wxWindow*> cards;
        std::vector<std::string> visible_keys;
    };
    wxWindow* build_workbench_history(wxWindow* parent, WorkbenchHistoryView& view);
    void refresh_workbench_history();
    void layout_creation_history_sidebar();
    void set_workbench_history_status(const wxString& status);
    void update_workbench_history_actions();
    void open_workbench_history_entry(const std::string& key);
    void export_workbench_history_entry(const std::string& key);
    void delete_workbench_history_entry(const std::string& key);
    void rescale_post_generation_workbench();
    void preview_model_finishing();
    void paint_beauty_color(const std::vector<size_t>& faces, bool erase = false);
    void restore_beauty_entry_color();
    void build_beauty_overlay(wxWindow* viewport);
    bool mount_beauty_overlay_host();
    void prepare_beauty_backdrop();
    void remember_beauty_popup(const WorkbenchPopupOrigin& origin);
    void present_beauty_popup();
    void complete_beauty_popup();
    void cancel_beauty_popup();
    void watch_beauty_canvas_frame();
    void restore_beauty_overlay_host();
    void refresh_beauty_overlay();
    void layout_beauty_overlay();
    void show_beauty_save_error(const wxString& message);
    void select_beauty_overlay_tool(size_t tool);
    void open_beauty_overlay_palette();
    void move_beauty_overlay_history(bool redo);
    void show_finishing_version_async(const boost::filesystem::path& path, std::function<void(bool)> complete,
        std::function<bool()> may_install = {});
    void discard_model_finishing_async(std::function<void(bool)> complete = {});
    bool show_finishing_version_prepared(const boost::filesystem::path& path,
        const std::shared_ptr<BeautyRestorePreparation>& prepared);
    wxButton* m_finishing_color_match { nullptr };
    void accept_model_finishing(std::optional<AI::ModelMatchedColors> prepared_match = {});
    void stop_model_finishing();
    void select_local_finishing_version(const boost::filesystem::path& path, const std::string& id,
                                        bool continues_history = false);
    void load_library_entries(bool for_shell = false, bool preserve_list_feedback = false);
    void queue_library_commit(std::string job, ModelLibraryCommitReason reason, bool foreground = false);
    void apply_library_commit(const ModelLibraryCommit& event);
    void start_library_worker();
    void cancel_library_loading();
    void stop_library_loading();
    void on_library_timer(wxTimerEvent& event);
    void request_library_thumbnails(bool for_shell = false);
    wxWindow* create_library_card(const GeneratedModelEntry& entry);
    void load_design_library_entry(const std::string& job_id);
    void save_library_entry(size_t artifact_size, size_t triangle_count, double width, double depth,
                            double height, size_t color_count, double load_seconds);
    bool load_library_entry(const boost::filesystem::path& model_path,
                             const boost::filesystem::path& reference_image_path,
                             const boost::filesystem::path& ai_image_path,
                             const std::vector<std::string>& palette,
                             const AIModelGenerationClient::PaletteRoles& palette_roles,
                             bool use_printable_colors,
                             const boost::filesystem::path& color_intent_path,
                             const std::string& color_intent_schema,
                             const std::string& color_intent_sha256,
                             const std::string& job_id, const wxString& title, bool new_asset = false,
                             std::shared_ptr<const ModelHistoryRepairIndex> repairs = {},
                             std::shared_ptr<ModelHistoryOpenRequest> restoration = {},
                             const std::string& expected_model_sha256 = {}, bool generated = false);
    bool delete_library_entry(const GeneratedModelEntry& entry);
    void apply_library_removal_projection(bool retain_scan = false);
    void notify_library_removal(const ModelLibraryRemovalState::Event& event);
    bool library_removal_affects_current(const ModelLibraryEntry& entry) const;
    void unload_removed_workbench_model();
    bool report_library_deletion_error(const wxString& message);
    void export_library_entry(const GeneratedModelEntry& entry);
    void update_library_provider_tasks(const std::string& job_id,
                                       const AIModelGenerationClient::JobStatus& status);
    void update_library_import_status(const std::string& job_id);
    void record_library_print_feedback(const std::string& job_id, const std::string& feedback);
    void refresh_library();


    AI::IModelArtifactConsumer&    m_artifact_consumer;
    AI::IPrintablePaletteProvider& m_palette_provider;
    AIModelGenerationClient m_client;
    ModelGenerationUIStateListener m_ui_state_listener;
    ModelGenerationUIState m_ui_state;

    wxPanel* m_finishing_panel {nullptr};
    wxScrolledWindow* m_finishing_scroll {nullptr};
    wxWindow* m_finishing_selection_section {nullptr};
    bool m_finishing_selection_open {false};
    wxWindow* build_post_generation_workbench(wxWindow* parent);
    void build_workbench_overview(wxWindow* viewport);
    void layout_workbench_overview();
    void refresh_workbench_view_tools(bool can_edit, bool original_available, const wxString& original_reason);
    bool can_download_workbench_model() const;
    void download_workbench_model();
    void refresh_post_generation_workbench();
    wxWindow* m_generation_header {nullptr};
    wxWindow* m_result_panel {nullptr};
    wxSizer* m_generation_content {nullptr};
    wxPanel* m_workbench_view_host {nullptr};
    wxPanel* m_workbench_shell {nullptr};
    wxStaticBitmap* m_workbench_logo {nullptr};
    wxPanel* m_workbench_settings {nullptr};
    WorkbenchPaintedPanel* m_workbench_stage {nullptr};
    WorkbenchPaintedPanel* m_workbench_check_host {nullptr};
    wxScrolledWindow* m_workbench_settings_scroll {nullptr};
    wxBoxSizer* m_workbench_settings_sections {nullptr};
    std::array<wxBoxSizer*, 2> m_workbench_settings_groups {};
    bool m_workbench_settings_editing {false};
    wxStaticText* m_workbench_palette_heading {nullptr};
    WorkbenchPaintedPanel* m_workbench_model_info {nullptr};
    std::array<WorkbenchLabel*, 4> m_workbench_model_info_values {};
    wxPanel* m_workbench_footer {nullptr};
    void layout_workbench_history_toggle(bool force = false);
    bool update_workbench_history_visibility();
    void toggle_workbench_history();
    void reveal_workbench_history();
    wxStaticText* m_workbench_state_status {nullptr};
    std::unique_ptr<wxBoxSizer> m_workbench_view_tools;
    enum class ViewTool { White, Material, Normals, Wireframe, Grid, AutoRotate, Environment, Base, Original, Count };
    std::array<WorkbenchButton*, static_cast<size_t>(ViewTool::Count)> m_workbench_view_buttons {};
    WorkbenchPaintedPanel* m_workbench_overview_actions {nullptr};
    WorkbenchButton* m_workbench_download {nullptr};
    WorkbenchButton* m_beauty_entry_button {nullptr};
    WorkbenchPaintedPanel* m_beauty_overlay_bar {nullptr};
    WorkbenchPaintedPanel* m_beauty_overlay_history {nullptr};
    WorkbenchButton* m_beauty_overlay_back {nullptr};
    wxWindow* m_beauty_overlay_title {nullptr};
    WorkbenchButton* m_beauty_overlay_apply {nullptr};
    WorkbenchButton* m_beauty_overlay_undo {nullptr};
    WorkbenchButton* m_beauty_overlay_redo {nullptr};
    WorkbenchButton* m_beauty_overlay_reset_view {nullptr};
    std::function<void()> m_beauty_reset_view;
    std::array<WorkbenchButton*, 5> m_beauty_overlay_tools {};
    WorkbenchButton* m_beauty_overlay_color {nullptr};
    wxSlider* m_beauty_overlay_size {nullptr};
    WorkbenchLabel* m_beauty_overlay_size_value {nullptr};
    double m_beauty_overlay_swatch_scale {0.0};
    wxWeakRef<wxWindow> m_beauty_overlay_root;
    wxWeakRef<wxWindow> m_beauty_backdrop;
    Presentation::WindowMountLease m_beauty_overlay_mount;
    size_t m_beauty_overlay_tool {0};
    size_t m_beauty_overlay_paint_tool {0};
    std::optional<size_t> m_beauty_overlay_slot;
    bool m_beauty_overlay_original {false};
    bool m_beauty_overlay_grid {true};
    wxStaticText* m_workbench_palette_status {nullptr};
    WorkbenchButton* m_workbench_check {nullptr};
    wxStaticText* m_workbench_check_heading {nullptr};
    wxWindow* m_workbench_palette_details {nullptr};
    wxWindow* m_workbench_slicing {nullptr};
    bool m_open_smart_slicing_after_import {false};
    wxWindow* m_workbench_history_toggle {nullptr};
    bool m_workbench_editing {false};
    bool m_refreshing_workbench_layout {false};
    bool m_updating_comparison_layout {false};
    WorkbenchHistorySidebarState m_workbench_history_state;
    bool m_workbench_load_error {false};
    size_t m_workbench_history_page {0};
    size_t m_workbench_history_pages {1};
    int m_workbench_history_filter {0};
    std::vector<wxWindow*> m_workbench_thumbnails;
    std::vector<size_t> m_workbench_thumbnail_entries;
    std::vector<wxWindow*> m_library_thumbnail_targets;
    bool m_library_scan_pending {false};
    bool m_library_shell_thumbnails_running {false};
    int m_library_shell_thumbnail_edge {0};
    BeautyWorkbenchControls* m_beauty_controls {nullptr};
    std::unique_ptr<BeautyWorkbenchSession<BeautyCandidateSnapshot>> m_beauty_session;
    BeautyWorkbenchTransactionController* m_beauty_transactions {nullptr};
    wxWindow* m_workflow_panel {nullptr};
    wxPanel* m_comparison_panel {nullptr};
    wxScrolledWindow* m_model_page {nullptr};
    WorkbenchHistoryView m_workbench_history, m_creation_history;
    wxWindow* m_workbench_history_home {nullptr};
    wxWeakRef<wxWindow> m_creation_history_host;
    wxWeakRef<Button> m_creation_history_toggle;
    bool m_workbench_import_feedback {false};
    bool m_workbench_import_history_was_shown {false};
    wxButton* m_finishing_shortcut {nullptr};
    wxChoice* m_finishing_tool {nullptr};
    wxPanel* m_finishing_selection_controls {nullptr};
    wxStaticText* m_finishing_selection_status {nullptr};
    wxStaticText* m_finishing_cleanup_hint {nullptr};
    ComboBox* m_finishing_selection_operation {nullptr};
    wxSlider* m_finishing_radius {nullptr};
    wxCheckBox* m_finishing_gray {nullptr};
    wxPanel* m_finishing_overlay_row {nullptr};
    wxToggleButton* m_finishing_overlay {nullptr};
    wxStaticText* m_finishing_strength_value {nullptr};
    wxButton* m_finishing_redo {nullptr};
    bool m_finishing_workbench {false};
    bool m_finishing_compare_held {false};
    boost::filesystem::path m_finishing_redo_path, m_finishing_redo_source;
    std::string m_finishing_redo_id;
    wxCheckBox* m_finishing_smooth {nullptr};
    wxCheckBox* m_finishing_repair {nullptr};
    wxSlider* m_finishing_strength {nullptr};
    wxChoice* m_finishing_preset {nullptr};
    wxButton* m_finishing_preview {nullptr};
    wxButton* m_finishing_compare {nullptr};
    Button* m_finishing_compare_model {nullptr};
    wxButton* m_finishing_accept {nullptr};
    wxButton* m_finishing_discard {nullptr};
    wxButton* m_finishing_undo {nullptr};
    wxButton* m_finishing_cancel {nullptr};
    wxStaticText* m_finishing_status {nullptr};
    std::thread m_finishing_worker;
    Presentation::TaskScope m_preview_task_scope;
    Presentation::TaskScope m_artifact_validation_scope;
    Presentation::TaskScope m_import_preparation_scope;
    bool m_preview_loading {false};
    std::shared_ptr<std::atomic<bool>> m_preview_canceled;
    std::shared_ptr<std::atomic<bool>> m_finishing_canceled;
    std::shared_ptr<std::atomic<bool>> m_beauty_publication_committed;
    boost::filesystem::path m_finishing_source, m_finishing_candidate, m_finishing_undo_path, m_finishing_accepted_path;
    std::string m_finishing_id;
    AI::ModelFinishingResult m_finishing_result;
    AI::ModelFinishingOptions m_finishing_options;
    bool m_finishing_running {false};
    bool m_finishing_before {false};
    std::function<void()> m_finishing_restore_context;
    std::function<void()> m_finishing_source_context;
    std::function<void()> m_finishing_restore_selection;
    AI::SurfaceSelectionPersistence::SelectionState m_finishing_selection_state;
    std::vector<std::pair<size_t, std::array<float, 3>>> m_finishing_candidate_face_overrides;
    AI::SemanticColoring::FaceColors m_finishing_candidate_semantic_faces;
    AI::SemanticColoring::SubfaceColors m_finishing_candidate_semantic_subfaces;
    nlohmann::json m_finishing_candidate_semantic_provenance;
    nlohmann::json m_finishing_candidate_baked_appearance;
    std::shared_ptr<const SemanticRegionEvidence> m_finishing_candidate_region_evidence;
    std::string m_finishing_candidate_region_error;
    std::shared_ptr<const SecondaryRegionEvidence> m_finishing_candidate_secondary_evidence;
    std::string m_finishing_candidate_secondary_error;
    OriginalAppearanceReference m_finishing_candidate_original_appearance;
    std::string m_finishing_candidate_original_appearance_error;
    std::vector<std::string> m_finishing_color_palette;
    std::function<void()> m_finishing_redo_preview;
    BeautyCandidateSnapshot capture_beauty_candidate() const;
    std::function<void()> capture_model_context();
    void reset_beauty_asset();
    void restore_beauty_candidate_async(BeautyCandidateSnapshot snapshot, std::function<void(bool)> complete = {});
    void prepare_beauty_restoration(BeautyCandidateSnapshot snapshot,
        std::function<void(std::shared_ptr<BeautyRestorePreparation>)> complete);
    bool restore_beauty_candidate_prepared(const BeautyCandidateSnapshot& snapshot,
        const std::shared_ptr<BeautyRestorePreparation>& prepared);
    Presentation::TaskScope m_beauty_restore_scope;
    std::map<std::string, std::shared_ptr<Presentation::TaskScope>> m_portrait_draft_tasks;
    bool m_beauty_restore_running {false};
    void record_beauty_candidate(BeautyWorkbenchTransactionController::OperationKind kind,
                                 std::shared_ptr<BeautyCandidateSnapshot> before);
    BeautyWorkbenchSession<BeautyCandidateSnapshot>::Ports beauty_session_ports();
    void clear_unaccepted_beauty_candidates(size_t start = 0);
    // Remaining portrait/editor state is migrated separately. Candidate files,
    // baselines and history checkpoints are private to the session.
    std::shared_ptr<BeautyCandidateSnapshot> m_beauty_reoptimization_before;
    std::shared_ptr<BeautyCandidateSnapshot> m_portrait_draft_before;
    std::shared_ptr<BeautyCandidateSnapshot> m_portrait_preview_draft;
    bool m_beauty_manual_color_dirty {false};

    wxStaticText*   m_prompt_label { nullptr };
    wxTextCtrl*     m_prompt { nullptr };
    wxChoice*       m_style { nullptr };
    wxChoice*       m_stylized_style { nullptr };
    wxPanel*        m_style_recommendation_panel { nullptr };
    wxStaticText*   m_style_recommendation_title { nullptr };
    wxStaticText*   m_style_recommendation_reason { nullptr };
    wxStaticText*   m_style_recommendation_alternative_label { nullptr };
    std::array<wxButton*, 2> m_style_recommendation_alternatives { nullptr, nullptr };
    wxPanel*        m_custom_style_panel { nullptr };
    wxTextCtrl*     m_custom_style { nullptr };
    wxChoice*       m_quality { nullptr };
    wxChoice*       m_provider { nullptr };
    wxChoice*       m_geometry_quality { nullptr };
    wxChoice*       m_texture_quality { nullptr };
    wxChoice*       m_output_format { nullptr };
    wxStaticText*   m_generation_cost { nullptr };
    wxButton*       m_choose_image { nullptr };
    wxButton*       m_clear_image { nullptr };
    wxStaticText*   m_selected_image { nullptr };
    wxStaticText*   m_upload_notice { nullptr };
    wxPanel*        m_palette_panel { nullptr };
    wxPanel*        m_custom_color_panel { nullptr };
    wxGridSizer*    m_palette_sizer { nullptr };
    wxCheckBox*     m_use_printable_colors { nullptr };
    wxChoice*       m_palette_source { nullptr };
    wxChoice*       m_import_color_mode { nullptr };
    wxChoice*       m_import_color_source { nullptr };
    wxColourPickerCtrl* m_custom_color { nullptr };
    wxButton*       m_add_custom_color { nullptr };
    wxStaticText*   m_palette_summary { nullptr };
    wxPanel*        m_palette_recommendation_panel { nullptr };
    wxChoice*       m_palette_color_count { nullptr };
    wxButton*       m_recommend_palette { nullptr };
    wxButton*       m_confirm_recommended_palette { nullptr };
    wxStaticText*   m_palette_recommendation_summary { nullptr };
    std::vector<wxPanel*> m_palette_recommendation_cards;
    std::vector<wxPanel*> m_palette_recommendation_swatches;
    std::vector<wxStaticText*> m_palette_recommendation_details;
    std::vector<wxButton*> m_palette_recommendation_replace;
    std::vector<wxButton*> m_palette_recommendation_remove;
    wxPanel*        m_palette_roles_panel { nullptr };
    std::vector<wxChoice*> m_palette_role_choices;
    wxPanel*        m_model_settings_panel { nullptr };
    wxPanel*        m_import_settings_panel { nullptr };
    wxButton*       m_advanced_toggle { nullptr };
    wxPanel*        m_advanced_options { nullptr };
    wxSpinCtrlDouble* m_print_width { nullptr };
    wxSpinCtrlDouble* m_nozzle_size { nullptr };
    wxSpinCtrlDouble* m_line_width { nullptr };
    wxSpinCtrlDouble* m_minimum_feature { nullptr };
    wxChoice*       m_shadow_color { nullptr };
    wxStaticText*   m_preprocess_section { nullptr };
    wxButton*       m_preprocess { nullptr };
    wxStaticText*   m_prepared_prompt_label { nullptr };
    wxTextCtrl*     m_prepared_prompt { nullptr };
    wxStaticText*   m_workflow_steps { nullptr };
    std::array<wxStaticText*, 4> m_step_labels { nullptr, nullptr, nullptr, nullptr };
    wxStaticText*   m_workflow_phase { nullptr };
    wxStaticText*   m_preview_kind { nullptr };
    wxChoice*       m_preview_stage { nullptr };
    wxStaticText*   m_preview_stage_hint { nullptr };
    wxCollapsiblePane* m_preview_details_pane { nullptr };
    wxStaticText*   m_preview_technical_details { nullptr };
    wxNotebook*     m_preview_book { nullptr };
    wxButton*       m_zoom_out { nullptr };
    wxToggleButton* m_expand_images { nullptr };
    wxButton*       m_zoom_fit { nullptr };
    wxButton*       m_zoom_in { nullptr };
    wxStaticText*   m_preview_zoom { nullptr };
    wxStaticText*   m_preview_message { nullptr };
    wxStaticText*   m_result_summary { nullptr };
    ModelPreview3D* m_model_preview { nullptr };
    wxStaticText*   m_model_preview_message { nullptr };
    wxStaticText*   m_model_stats { nullptr };
    wxButton*       m_front_model_view { nullptr };
    wxButton*       m_reset_model_view { nullptr };
    wxPanel*        m_local_recolor_panel { nullptr };
    wxToggleButton* m_local_recolor_toggle { nullptr };
    wxPanel*        m_local_recolor_controls { nullptr };
    std::array<wxToggleButton*, Slic3r::AI::kMaxPhysicalColorChannels> m_region_color_buttons {};
    wxButton*       m_apply_region_color { nullptr };
    int             m_region_color_index { 0 };
    std::vector<std::string> m_region_palette;
    wxPanel*        m_model_decision_panel { nullptr };
    wxStaticText*   m_model_decision_status { nullptr };
    wxStaticText*   m_model_decision_summary { nullptr };
    wxPanel*        m_model_quality_panel { nullptr };
    wxStaticText*   m_model_quality_status { nullptr };
    wxStaticText*   m_model_quality_summary { nullptr };
    wxCollapsiblePane* m_model_quality_details_pane { nullptr };
    wxStaticText*   m_model_quality_details { nullptr };
    wxButton*       m_recheck_model { nullptr };
    wxButton*       m_locate_thin_regions { nullptr };
    wxButton*       m_locate_overhang_regions { nullptr };
    bool            m_thin_region_navigation_active { false };
    size_t          m_thin_region_navigation_index { 0 };
    wxStaticText*   m_visual_quality_status { nullptr };
    wxStaticText*   m_visual_quality_summary { nullptr };
    wxButton*       m_visual_review_model { nullptr };
    wxPanel*        m_model_refinement_panel { nullptr };
    wxStaticText*   m_model_refinement_status { nullptr };
    wxStaticText*   m_model_refinement_summary { nullptr };
    wxButton*       m_apply_model_refinement { nullptr };
    wxButton*       m_generate { nullptr };
    wxButton*       m_stop { nullptr };
    wxButton*       m_retry_service { nullptr };
    wxStaticText*   m_progress_percent { nullptr };
    wxGauge*        m_generation_progress { nullptr };
    Label*          m_status { nullptr };
    wxButton*       m_import { nullptr };
    wxButton*       m_discard { nullptr };
    wxScrolledWindow* m_preview_area { nullptr };
    wxScrolledWindow* m_library_scroller { nullptr };
    wxBoxSizer*     m_library_sizer { nullptr };
    wxStaticText*   m_library_empty { nullptr };
    wxButton*      m_library_import { nullptr };
    wxStaticText*   m_library_page_label { nullptr };
    wxButton*       m_library_previous { nullptr };
    wxButton*       m_library_next { nullptr };
    wxTimer         m_library_timer;
    std::unique_ptr<ModelLibraryLoader> m_library_load_state;
    Presentation::TaskScope m_library_deletion_scope;
    std::shared_ptr<ModelLibraryRemovalState> m_library_removals {
        std::make_shared<ModelLibraryRemovalState>(ModelGenerationPresentation::generated_models_root())};
    std::function<void(const ModelLibraryRemovalState::Event&)> m_library_removal_listener;
    Presentation::RefreshScheduler m_library_removal_refresh;
    std::vector<GeneratedModelEntry> m_library_snapshot_entries;
    std::map<std::string, ModelGenerationUIHistoryEntry> m_library_removed_thumbnails;
    uint64_t m_library_scan_removal_revision {0};
    uint64_t m_library_scan_commit_revision {0};
    bool m_library_rescan_pending {false};
    std::shared_ptr<ModelLibraryApplication> m_library_application;
    std::function<void(ModelLibraryCommit)> m_library_commit_listener;
    std::string m_workbench_history_highlight;
    std::string m_library_foreground_job;
    bool m_workbench_history_reveal {false};
    WorkbenchLibraryBinding m_workbench_library_binding;
    size_t         m_library_page { 0 };
    size_t         m_library_page_size { 12 };
    uint64_t       m_library_revision { 0 };
    int            m_library_thumbnail_edge { 0 };
    int            m_library_layout_width { 0 };
    std::vector<wxWindow*> m_library_thumbnails;
    std::function<void(wxWindow*)> m_library_appearance_handler;
    std::set<std::string> m_library_expanded_details;
    wxTimer         m_poll_timer;

    boost::filesystem::path m_selected_image_path;
    boost::filesystem::path m_job_image_path;
    boost::filesystem::path m_preview_path;
    std::string m_preview_output { "preview" };
    boost::filesystem::path m_reference_image_path;
    boost::filesystem::path m_raw_preview_path;
    boost::filesystem::path m_artifact_path;
    boost::filesystem::path m_color_intent_path;
    nlohmann::json m_external_workbench_model;
    size_t m_external_workbench_plate {0};
    Presentation::TaskScope m_external_filament_scope;
    std::shared_ptr<const External3mfFilamentDraft> m_external_filaments;
    std::string m_external_filament_key;
    std::string m_external_material_source;
    std::map<std::string, std::string> m_external_material_choices;
    uint64_t m_external_filament_preview_sequence {0};
    bool m_external_filaments_busy {false};
    bool m_external_filaments_applying {false};
    bool uses_external_3mf_filaments() const;
    void refresh_external_3mf_filaments();
    bool external_3mf_filaments_current(const External3mfFilamentDraft& draft) const;
    bool confirm_external_3mf_filaments(const std::shared_ptr<const External3mfFilamentDraft>& draft);
    bool apply_external_3mf_filaments();
    wxString external_3mf_filament_status() const;
    WorkbenchChoice* m_workbench_plate_selector {nullptr};
    void refresh_workbench_plate_selector(bool compact);
    bool has_external_workbench_model() const;
    bool external_workbench_color_texture() const;
    void show_external_model_check_details();
    void select_external_workbench_plate(size_t plate);
    boost::filesystem::path m_displayed_model_path;
    boost::filesystem::path m_last_imported_model_path;
    wxImage m_reference_image;
    wxImage m_raw_preview_image;
    wxImage m_history_display_image;
    boost::filesystem::path m_history_display_source;
    wxImage m_model_reference_image;
    wxImage m_strict_preview_image;
    wxImage m_model_views_image;
    wxImage m_clean_preview_image;
    wxImage m_heatmap_image;
    wxImage m_style_preview_image;
    wxBitmap m_reference_bitmap;
    wxBitmap m_style_preview_bitmap;
    wxRect m_reference_preview_pane;
    wxRect m_style_preview_pane;
    wxString m_style_preview_placeholder;
    std::vector<GeneratedModelEntry> m_library_entries;
    ModelLibraryMetadata m_library_metadata;
    ModelGenerationLegacyState m_legacy_generation_state;
    std::vector<ModelGenerationUIHistoryEntry> m_ui_history_entries;
    std::vector<std::string> m_palette;
    std::vector<std::string> m_custom_palette;
    std::vector<std::string> m_job_palette;
    AIModelGenerationClient::PaletteRoles m_palette_roles;
    AIModelGenerationClient::PaletteRoles m_job_palette_roles;
    std::vector<std::string> m_palette_roles_source;
    std::vector<std::string> m_displayed_model_palette;
    AIModelGenerationClient::PaletteRoles m_displayed_model_palette_roles;
    AIModelGenerationClient::PaletteRecommendation m_palette_recommendation;
    AIModelGenerationClient::StyleRecommendation m_style_recommendation;
    std::vector<std::string> m_user_adjusted_palette_colors;
    std::string m_palette_recommendation_job_id;
    wxString m_job_prompt;
    std::string m_job_style;
    std::string m_job_custom_style;
    AIModelGenerationClient::ImagePrintSettings m_job_print_settings;
    size_t m_job_palette_color_count { Slic3r::AI::kLegacyDefaultTargetPaletteColors };
    int m_job_face_limit { 1000000 };
    std::string m_job_generation_profile { "quality" };
    AIModelGenerationClient::GenerationOptions m_job_generation_options;
    std::string m_selected_design_provider { "gpt" };
    std::string m_selected_design_model;
    std::string m_selected_geometry_model;
    bool           m_legacy_generation_defaults { false };
    std::string m_job_id;
    std::string m_job_state;
    std::string m_job_phase;
    std::string m_job_smart_phase;
    ModelGenerationPresentation::ModelGenerationProgress m_model_progress;
    std::string m_design_timing_job_id;
    double m_design_elapsed_seconds { -1.0 };
    double m_design_estimated_seconds { 0.0 };
    std::string m_job_provider_name;
    std::string m_job_provider_task_id;
    std::string m_job_provider_conversion_task_id;
    std::string m_provider_error_code;
    std::string m_provider_detail_code, m_provider_detail_message;
    std::string m_provider_error_category;
    bool m_provider_error_retryable { false };
    bool m_provider_error_ambiguous { false };
    std::string m_displayed_model_job_id;
    std::string m_artifact_format;
    std::string m_artifact_color_encoding;
    std::string m_color_intent_schema;
    std::string m_color_intent_sha256;
    uint64_t m_sequence { 0 };
    ModelGenerationPresentation::SubmissionState m_submission_state;
    uint64_t m_design_history_sequence { 0 };
    bool m_design_history_loading { false };
    uint64_t m_style_recommendation_sequence { 0 };
    bool m_busy { false };
    bool m_saving_generation_options { false };
    bool m_awaiting_confirmation { false };
    bool m_awaiting_palette_confirmation { false };
    bool m_palette_recommendation_confirmed { false };
    bool m_ready { false };
    bool m_artifact_download_started { false };
    bool m_model_preview_ready { false };
    bool m_library_model_loaded { false };
    bool m_history_model_design_reusable { false };
    bool m_service_available { false };
    bool m_generation_available { false };
    std::map<std::string, AIModelGenerationClient::ProviderCatalog> m_provider_catalogs;
    std::map<std::string, std::uint64_t> m_provider_catalog_sequences;
    bool m_service_availability_known { false };
    bool m_page_initialized { false };
    bool m_library_refresh_pending { true };
    bool m_library_requested_by_shell { false };
    bool m_local_image_history { false };
    bool m_ui_history_loading { false };
    bool m_ui_model_generation_context { false };
    std::uint64_t m_model_generation_session { 0 };
    bool m_ui_stopping { false };
    std::string m_ui_history_error;
    size_t m_ui_history_thumbnails_pending { 0 };
    bool m_restore_checked { false };
    bool m_restoring_input { false };
    bool m_shutdown { false };
    bool m_shutdown_draining {false};
    bool m_updating_preview { false };
    bool m_preview_download_in_flight { false };
    bool m_preview_download_cancelled { false };
    bool m_style_preview_ready { false };
    bool m_preview_output_available { false };
    bool m_style_recommendation_loading { false };
    bool m_style_recommendation_available { false };
    bool m_style_user_selected { false };
    bool m_job_preview_expected { false };
    bool m_palette_is_custom { false };
    bool m_advanced_options_expanded { false };
    bool m_job_use_printable_colors { false };
    bool m_raw_preview_available { false };
    bool m_model_reference_available { false };
    bool m_strict_preview_available { false };
    bool m_model_views_available { false };
    bool m_heatmap_available { false };
    bool m_palette_quality_ok { true };
    bool m_material_fragmentation_ok { true };
    bool m_model_input_eligible { true };
    std::string m_model_input_primary_blocker;
    bool m_preview_metrics_available { false };
    bool m_quality_check_busy { false };
    bool m_visual_check_busy { false };
    bool m_journey_model_submitted { false };
    int m_poll_connection_failures { 0 };
    int m_meaningful_palette_count { 0 };
    int m_meaningful_subject_color_count { 0 };
    double m_preview_zoom_factor { 1.0 };
    double m_preview_changed_pixel_ratio { 0.0 };
    int m_preview_minimum_feature_px { 0 };
    AIModelGenerationClient::ModelQuality m_model_quality;
    AIModelGenerationClient::VisualQuality m_visual_quality;
    AIModelGenerationClient::ModelRefinementAdvice m_model_refinement;
    std::function<void()> m_service_retry_handler;
};

} // namespace Slic3r::GUI
