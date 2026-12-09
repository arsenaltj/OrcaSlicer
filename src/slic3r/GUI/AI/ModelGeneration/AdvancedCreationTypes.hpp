#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Slic3r::GUI::AdvancedCreation {

enum class ViewId : std::size_t { Front, Left, Back, Right };
enum class InputMode { Image, Text, ImageText };
inline const char* input_mode_name(InputMode mode)
{
    switch (mode) {
    case InputMode::Image: return "image";
    case InputMode::Text: return "text";
    case InputMode::ImageText: return "image_text";
    }
    return "image";
}

enum class SelectionContext { Design, Model, DesignForNextModel };
inline constexpr std::array<ViewId, 4> AllViews {ViewId::Front, ViewId::Left, ViewId::Back, ViewId::Right};
inline constexpr std::size_t index(ViewId view) { return static_cast<std::size_t>(view); }
const char* view_name(ViewId view);
std::optional<ViewId> parse_view(const std::string& name);

// Match the edge whitespace accepted by the Sidecar description contract.
std::string normalize_description(std::string_view text);

struct DesignDraft {
    std::string prompt;
    std::string style {"realistic"};
    std::string custom_style;
    std::string provider {"gpt"};
    std::string model;
    bool operator==(const DesignDraft& other) const;
    bool operator!=(const DesignDraft& other) const { return !(*this == other); }
};

struct ModelOptions {
    std::string provider {"tripo"};
    std::string model;
    int face_limit {1000000};
    std::string geometry_quality {"standard"};
    std::string texture_quality {"standard"};
    std::string output_format {"glb"};
};

struct InputDraft {
    std::array<std::string, 4> uploads;
    std::array<bool, 4> replaced_uploads {};
    std::array<std::uint64_t, 4> upload_revisions {};
    DesignDraft design;
    ModelOptions geometry;
};

struct LocalDraft {
    InputDraft input;
    std::array<bool, 4> invalidated_uploads {}, model_selected {}, model_seen {};
    std::array<std::string, 4> invalidated_versions;
    bool dirty {false};
    std::array<std::string, 4> deferred_text_operations;
};

struct DesignView {
    std::string version_id;
    // Canonical service pointer; version_id identifies the validated visible base.
    std::string canonical_version_id;
    std::string sha256;
    std::string image_path;
    bool usable {false};
    bool asset_pending {false};
    bool display_error {false};
    std::string version_operation_id;
    // Provenance of the canonical version, independent of the latest attempt.
    bool pure_text_version {false};
    std::string operation_id;
    std::string attempt_state;
    std::string error_code;
    std::string error_message;
    std::string provider_request_id;
    int error_http_status {0};
};

struct GroupSnapshot {
    std::string id;
    std::string display_name;
    std::string input_epoch;
    std::uint64_t revision {0};
    std::array<std::string, 4> uploads;
    std::array<bool, 4> pending_views {};
    std::array<bool, 4> design_targets {true, true, true, true};
    DesignDraft initial_input;
    DesignDraft saved_draft;
    std::optional<DesignDraft> latest_submitted_draft;
    std::string latest_submitted_input_mode;
    std::array<DesignView, 4> views;
    std::string active_operation_id;
    std::string execution_state;
    bool stop_intent {false};
    bool published {false};
    bool model_busy {false};
    std::string model_job_id;
    std::string model_state;
    std::string model_phase;
    double model_updated_at {0.0};
    std::string model_message;
    std::string model_error_code;
    bool model_error_ambiguous {false};
    bool model_resumable {false};
};

struct Capabilities {
    bool service_available {false};
    bool initial_text {false};
    bool initial_references {false};
    bool edit_current {false};
    bool four_view_model {false};
    std::array<bool, 4> model_image_counts {};
    bool model_image_counts_known {false};
};

struct HostGuards {
    // Supplied by the original workbench/application seam, never inferred from four images.
    bool can_start {true};
    bool model_options_valid {true};
    bool model_service_available {false};
};

struct Eligibility {
    bool click_generate_design {false};
    bool click_generate_model {false};
    bool generate_design {false};
    bool generate_model {false};
    bool stop {false};
    bool retry {false};
    bool recover {false};
    std::string design_reason;
    std::string model_reason;
};

struct CallbackContext {
    std::uint64_t epoch {0};
    std::string group_id;
};

struct ModelJobProjection {
    std::string id, state, phase, message, error_code;
    double updated_at {0.0};
    bool error_ambiguous {false};
    bool resumable {false};
};

// Internal GUI-thread notification. Request identity is independent of the
// session epoch so resuming the same job cannot reuse an old foreground intent.
struct ModelJobEvent {
    enum class Phase { Requested, Accepted };
    CallbackContext context;
    std::string job_id;
    std::uint64_t request {0};
    Phase phase {Phase::Requested};

    bool same_request(const ModelJobEvent& other) const {
        return request == other.request && job_id == other.job_id &&
            context.epoch == other.context.epoch && context.group_id == other.context.group_id;
    }
};

struct CommandContext {
    CallbackContext callback;
    std::uint64_t draft_revision {0};
    std::uint64_t selection_revision {0};
    std::uint64_t group_revision {0};
    std::uint64_t model_selection_revision {0};
    std::uint64_t model_options_revision {0};
};

struct ModelSelectionCandidate {
    std::uint64_t id {0}, revision {0};
    CommandContext command;
    std::array<bool, 4> selected {};
};

struct LayoutRect { int x {0}, y {0}, width {0}, height {0}; };
struct GridLayout { std::array<LayoutRect, 4> cards; std::array<LayoutRect, 4> images; };

GridLayout grid_layout(int width, int height, int margin, int gap, int caption_height);
LayoutRect contain_image(LayoutRect available, int image_width, int image_height);
bool design_attempt_generating(const std::string& state);
bool design_attempt_failed(const std::string& state);
bool design_attempt_recoverable(const std::string& state);

} // namespace Slic3r::GUI::AdvancedCreation
