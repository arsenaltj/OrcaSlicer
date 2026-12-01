#include "ModelLibraryFilter.hpp"
#include "ModelLibraryRepository.hpp"
#include "ModelLibraryLoaderFactory.hpp"
#include "slic3r/GUI/ModelGenerationPanel.hpp"
#include "slic3r/GUI/Redesign/RedesignMessageDialog.hpp"
#include "slic3r/GUI/I18N.hpp"
#include "slic3r/GUI/MsgDialog.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/AI/AIWindowAppearance.hpp"
#include "ModelLibraryThumbnail.hpp"
#include "WorkbenchHistorySnapshot.hpp"
#include "ModelGenerationPresentation.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include <algorithm>
#include <condition_variable>
#include <cstring>
#include <ctime>
#include <map>
#include <mutex>
#include <optional>
#include <wx/button.h>
#include <wx/choice.h>
#include <wx/textctrl.h>
#include <nlohmann/json.hpp>
#include <wx/clipbrd.h>
#include <wx/dataobj.h>
#include <wx/datetime.h>
#include <wx/dcbuffer.h>
#include <wx/image.h>
#include <wx/notebook.h>
#include <wx/log.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/statbmp.h>
#include <wx/stattext.h>
#include <wx/weakref.h>

namespace Slic3r::GUI {
using namespace ModelGenerationPresentation;

namespace {

// Keep thumbnail painting in one fixed, clipped surface, independently of the
// native title/button controls and the adjacent notebook's OpenGL preview.
class LibraryThumbnail final : public wxPanel
{
public:
    explicit LibraryThumbnail(wxWindow* parent) : wxPanel(parent)
    {
        SetMinSize(FromDIP(wxSize(96, 96)));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxAutoBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(GetBackgroundColour()));
            dc.Clear();
            const auto size = GetClientSize();
            if (m_bitmap.IsOk()) {
                dc.DrawBitmap(m_bitmap, (size.x - m_bitmap.GetLogicalWidth()) / 2,
                              (size.y - m_bitmap.GetLogicalHeight()) / 2, true);
            } else {
                dc.SetFont(GetFont());
                dc.SetTextForeground(GetForegroundColour());
                dc.DrawLabel(m_pending ? _L("加载缩略图…") : _L("无缩略图"), wxRect(size), wxALIGN_CENTER);
            }
        });
    }

    void set_image(const wxImage& image)
    {
        m_pending = false;
        m_bitmap = image.IsOk() ? wxBitmap(image) : wxBitmap();
        if (m_bitmap.IsOk()) m_bitmap.SetScaleFactor(GetContentScaleFactor());
        else SetToolTip(_L("缩略图不可用（文件缺失、损坏或过大），可尝试双击打开资产。"));
        Refresh(false);
    }

    void finish_pending()
    {
        if (m_pending) set_image(wxImage());
    }

private:
    wxBitmap m_bitmap;
    bool m_pending {true};
};

} // namespace

void ModelGenerationPanel::start_library_worker()
{
    if (!m_library_load_state) m_library_load_state = make_model_library_loader(m_role == Role::WorkbenchAssets);
}

void ModelGenerationPanel::cancel_library_loading()
{
    m_library_scan_pending = false;
    m_library_shell_thumbnails_running = false;
    ++m_library_revision;
    m_library_refresh_pending = true;
    m_library_timer.Stop();
    if (!m_library_load_state) return;
    m_library_load_state->cancel();
}

void ModelGenerationPanel::stop_library_loading()
{
    cancel_library_loading();
    if (!m_library_load_state) return;
    m_library_load_state->stop();
    m_library_load_state.reset();
}

void ModelGenerationPanel::load_library_entries(bool for_shell, bool preserve_list_feedback)
{
    if (m_shutdown) return;
    const bool legacy_visible = m_library_scroller != nullptr && m_library_scroller->IsShownOnScreen();
    if ((m_finishing_workbench || m_workbench_history_sidebar_mounted) && !legacy_visible) for_shell = true;
    if (!m_page_initialized || (!for_shell && !legacy_visible)) {
        cancel_library_loading();
        return;
    }
    if (m_library_scan_pending) { m_library_rescan_pending = true; return; }
    if (for_shell && m_library_requested_by_shell && m_library_load_state && m_library_load_state->loading()) { m_library_rescan_pending = true; return; }
    cancel_library_loading();
    m_library_scan_pending = true;
    m_library_requested_by_shell = for_shell;
    if (for_shell) {
        m_ui_history_loading = !preserve_list_feedback;
        m_ui_history_error.clear();
        publish_ui_state();
    }
    start_library_worker();
    auto request = std::make_shared<ModelLibraryLoader::Request>();
    request->revision = m_library_revision;
    request->scan = true;
    request->for_shell = for_shell;
    request->root = ModelGenerationPresentation::generated_models_root();
    m_library_scan_removal_revision = m_library_removals->revision();
    m_library_scan_commit_revision = m_library_application ? m_library_application->commit_revision() : 0;
    m_library_load_state->submit(std::move(request));
    if (legacy_visible) {
        m_library_empty->SetLabel(_L("正在读取历史资产…"));
        m_library_empty->Show();
        m_library_previous->Disable();
        m_library_next->Disable();
        m_library_scroller->GetParent()->Layout();
    }
    m_library_timer.Start(50);
}

void ModelGenerationPanel::on_library_timer(wxTimerEvent&)
{
    if (m_shutdown || !m_library_load_state) return;
    const bool legacy_visible = m_library_scroller != nullptr && m_library_scroller->IsShownOnScreen();
    if (!legacy_visible && !m_library_requested_by_shell) {
        cancel_library_loading();
        return;
    }
    std::optional<ModelLibraryLoader::Snapshot> snapshot;
    std::vector<ModelLibraryLoader::Thumbnail> thumbnails;
    m_library_load_state->take(snapshot, thumbnails, 2);
    bool history_updated = false, workbench_metadata_updated = false;
    if (snapshot && snapshot->revision == m_library_revision) {
        m_library_scan_pending = false;
        history_updated = true;
        if (snapshot->failed) {
            if (snapshot->for_shell || m_finishing_workbench || m_workbench_history_sidebar_mounted) {
                m_ui_history_loading = false;
                m_ui_history_error = "历史资产读取失败，已保留当前列表。";
                m_library_requested_by_shell = false;
                publish_ui_state();
            }
            if (legacy_visible) {
                m_library_empty->SetLabel(_L("历史资产读取失败，已保留当前列表。请点击刷新重试。"));
                m_library_empty->Show();
                m_library_previous->Enable(m_library_page > 0);
                m_library_next->Enable((m_library_page + 1) * m_library_page_size < m_library_entries.size());
                for (auto* thumbnail : m_library_thumbnails)
                    static_cast<LibraryThumbnail*>(thumbnail)->finish_pending();
            }
            m_library_refresh_pending = false;
        } else {
            workbench_metadata_updated = true;
            // The workbench owns the history shared by both creation modes.
            // Its generation restriction must not hide completed smart assets.
            const size_t anchor_index = m_library_page * m_library_page_size;
            const std::string anchor = anchor_index < m_library_entries.size() ? m_library_entries[anchor_index].job_id : std::string();
            const auto position = std::find_if(snapshot->entries.begin(), snapshot->entries.end(),
                [&](const GeneratedModelEntry& entry) { return entry.job_id == anchor; });
            if (!anchor.empty() && position != snapshot->entries.end())
                m_library_page = size_t(position - snapshot->entries.begin()) / m_library_page_size;
            m_library_removals->reconcile(snapshot->entries, m_library_scan_removal_revision);
            if (m_library_application) m_library_application->merge_commits(snapshot->entries, m_library_scan_commit_revision);
            m_library_snapshot_entries = std::move(snapshot->entries);
            m_library_entries = m_library_removals->project(m_library_snapshot_entries);
            if (snapshot->for_shell || m_finishing_workbench || m_workbench_history_sidebar_mounted) {
                const auto text_to_utf8 = [](const wxString& value) {
                    const wxScopedCharBuffer encoded = value.ToUTF8();
                    return encoded ? std::string(encoded.data(), encoded.length()) : std::string();
                };
                auto previous = std::move(m_ui_history_entries);
                m_ui_history_entries.clear();
                const size_t count = (m_finishing_workbench || m_workbench_history_sidebar_mounted) ? m_library_entries.size() :
                    std::min(m_library_page_size, m_library_entries.size());
                m_ui_history_entries.reserve(count);
                for (size_t index = 0; index < count; ++index) {
                    const auto& source = m_library_entries[index];
                    ModelGenerationUIHistoryEntry target;
                    target.asset_key = workbench_history_key(source);
                    target.thumbnail_source = workbench_thumbnail_source(
                        source, ModelGenerationPresentation::generated_models_root(), FromDIP(96));
                    target.job_id = source.job_id;
                    target.title = text_to_utf8(source.title);
                    target.details = text_to_utf8(source.details);
                    target.design_only = source.design_only;
                    const auto cached = std::find_if(previous.begin(), previous.end(),
                        [&](const auto& value) { return value.asset_key == target.asset_key; });
                    if (cached != previous.end()) retain_workbench_thumbnail(target, *cached);
                    m_ui_history_entries.emplace_back(std::move(target));
                }
                m_ui_history_error.clear();
                m_ui_history_thumbnails_pending = std::count_if(m_ui_history_entries.begin(), m_ui_history_entries.end(),
                    [](const auto& value) { return !value.thumbnail_ready; });
                if (m_ui_history_entries.empty()) {
                    m_ui_history_loading = false;
                    m_library_requested_by_shell = false;
                    m_library_refresh_pending = false;
                    publish_ui_state();
                } else {
                    if (legacy_visible) {
                        m_ui_history_loading = false;
                        m_ui_history_thumbnails_pending = 0;
                    }
                    if (!legacy_visible) request_library_thumbnails(true);
                }
            }
            if (legacy_visible) {
                m_library_refresh_pending = false;
                refresh_library();
            }
        }
    }
    // Applying decoded pixels creates wxImage/wxBitmap objects on the UI
    // thread. Keep each timer tick bounded so opening the history page stays
    // interactive while the worker continues decoding the rest of the page.
    for (const auto& thumbnail : thumbnails) {
        if (thumbnail.revision != m_library_revision) continue;
        const auto targets = thumbnail.for_shell ? m_ui_history_entries.size() : m_library_thumbnails.size();
        if (thumbnail.index >= targets) continue;
        if (thumbnail.for_shell) {
            if (thumbnail.index >= m_ui_history_entries.size())
                continue;
            auto& target = m_ui_history_entries[thumbnail.index];
            const bool changed = !target.thumbnail_ready || target.thumbnail_width != thumbnail.width ||
                target.thumbnail_height != thumbnail.height || target.thumbnail_rgb != thumbnail.rgb || target.thumbnail_alpha != thumbnail.alpha;
            target.thumbnail_width = thumbnail.width;
            target.thumbnail_height = thumbnail.height;
            target.thumbnail_rgb = thumbnail.rgb;
            target.thumbnail_alpha = thumbnail.alpha;
            target.thumbnail_ready = true;
            if (changed) target.thumbnail_revision = m_library_revision;
            history_updated = history_updated || changed;
            if (m_ui_history_thumbnails_pending > 0)
                --m_ui_history_thumbnails_pending;
            if (m_ui_history_thumbnails_pending == 0) {
                m_ui_history_loading = false;
                m_library_requested_by_shell = false;
                m_library_shell_thumbnails_running = false;
            }
            continue;
        }
        if (thumbnail.index >= m_library_thumbnails.size()) continue;
        wxImage image;
        if (!thumbnail.rgb.empty()) {
            if (image.Create(thumbnail.width, thumbnail.height)) {
                std::memcpy(image.GetData(), thumbnail.rgb.data(), thumbnail.rgb.size());
                if (!thumbnail.alpha.empty()) {
                    image.InitAlpha();
                    std::memcpy(image.GetAlpha(), thumbnail.alpha.data(), thumbnail.alpha.size());
                }
            }
        }
        static_cast<LibraryThumbnail*>(m_library_thumbnails[thumbnail.index])->set_image(image);
    }
    if (history_updated) publish_ui_state();
    if (history_updated && (m_finishing_workbench || m_workbench_history_sidebar_mounted)) {
        refresh_workbench_history();
        if (workbench_metadata_updated) refresh_post_generation_workbench();
    }
    // DPI changes invalidate only the visible page; the worker cache keys
    // include pixel size, and themes repaint via the normal AI appearance path.
    if (legacy_visible && !m_library_refresh_pending &&
        (m_library_thumbnail_edge != int(FromDIP(96) * GetContentScaleFactor()) ||
         m_library_layout_width != m_library_scroller->GetClientSize().x)) refresh_library();

    // The timer is only a bridge for worker results. Stop polling once the
    // worker has no queued or active work; it will be restarted by the next
    // refresh or page change.
    const bool loading = m_library_load_state->loading();
    if (!loading && m_library_rescan_pending) {
        m_library_rescan_pending = false;
        load_library_entries(true, true);
    } else if (!loading && !m_library_refresh_pending) m_library_timer.Stop();
}

void ModelGenerationPanel::request_library_thumbnails(bool for_shell)
{
    if (for_shell && m_library_scan_pending) return;
    if (for_shell && m_library_shell_thumbnails_running && m_library_shell_thumbnail_edge == FromDIP(96)) return;
    cancel_library_loading();
    start_library_worker();
    m_library_requested_by_shell = for_shell;
    m_library_refresh_pending = false;
    auto request = std::make_shared<ModelLibraryLoader::Request>();
    request->revision = m_library_revision;
    request->for_shell = for_shell;
    request->root = ModelGenerationPresentation::generated_models_root();
    request->edge = for_shell ? FromDIP(96) : m_library_thumbnail_edge;
    if (for_shell) {
        m_library_shell_thumbnail_edge = request->edge;
        const auto end = std::min(m_ui_history_entries.size(), m_library_entries.size());
        for (size_t i = 0; i < end; ++i) {
            auto& target = m_ui_history_entries[i];
            const auto signature = workbench_thumbnail_source(
                m_library_entries[i], request->root, request->edge);
            if (target.thumbnail_source != signature) { target.thumbnail_source = signature; target.thumbnail_ready = false; }
            if (!target.thumbnail_ready) { request->entries.push_back(m_library_entries[i]); request->indices.push_back(i); }
        }
        m_ui_history_thumbnails_pending = request->entries.size();
        m_ui_history_loading = false; // Metadata/cards are usable while thumbnails arrive.
        if (request->entries.empty()) { m_library_requested_by_shell = false; return; }
        m_library_shell_thumbnails_running = true;
    } else {
        const auto begin = std::min(m_library_page * m_library_page_size, m_library_filtered_indices.size());
        const auto end = std::min(begin + m_library_page_size, m_library_filtered_indices.size());
        for (size_t index = begin; index < end; ++index)
            request->entries.push_back(m_library_entries[m_library_filtered_indices[index]]);
    }
    m_library_load_state->submit(std::move(request));
    m_library_timer.Start(50);
}

void ModelGenerationPanel::persist_generation_options()
{
    if (m_local_image_history) {
        // These options belong to the new draft, never to the old model job.
        m_job_generation_options = current_generation_options();
        refresh_controls();
        return;
    }
    if (m_shutdown || m_busy || m_restoring_input || !m_awaiting_confirmation || m_job_id.empty() ||
        !job_inputs_match() || use_printable_colors() != m_job_use_printable_colors ||
        (use_printable_colors() && current_palette() != m_job_palette)) {
        refresh_controls();
        return;
    }
    if (!generation_options_valid()) {
        refresh_controls();
        show_input_hint(_L("当前设置尚未保存：200 万面需要选择精细几何。"));
        return;
    }
    const auto previous = m_job_generation_options;
    const auto requested = current_generation_options();
    const uint64_t sequence = m_sequence;
    const std::string job_id = m_job_id;
    m_saving_generation_options = true;
    m_busy = true;
    refresh_controls();
    m_status->SetLabel(_L("正在保存 3D 生成设置..."));
    wxWeakRef<ModelGenerationPanel> weak(this);
    const auto finish = [weak, sequence, job_id](AIModelGenerationClient::GenerationOptions options, wxString error) {
        if (!weak) return;
        wxGetApp().CallAfter([weak, sequence, job_id, options = std::move(options), error = std::move(error)] {
            if (!weak || weak->m_shutdown || sequence != weak->m_sequence || weak->m_job_id != job_id) return;
            weak->m_job_generation_options = options;
            weak->m_job_face_limit = options.face_limit;
            weak->m_job_generation_profile = options.face_limit != 0 && options.face_limit <= 300000 ? "performance" : "quality";
            weak->m_provider->SetSelection(options.provider == "yoyoclaw" ? 1 : 0);
            weak->refresh_provider_options();
            weak->m_quality->SetSelection(options.face_limit <= 300000 ? 0 : options.face_limit == 2000000 && weak->m_quality->GetCount() == 3 ? 2 : 1);
            weak->m_geometry_quality->SetSelection(weak->m_geometry_quality->GetCount() > 1 && options.geometry_quality == "detailed" ? 1 : 0);
            weak->m_texture_quality->SetSelection(weak->m_texture_quality->GetCount() == 1 ? 0 : options.texture_quality == "extreme" ? 2 : options.texture_quality == "detailed" ? 1 : 0);
            weak->m_output_format->SetSelection(options.output_format == "obj" ? 1 : 0);
            weak->m_saving_generation_options = false;
            weak->m_busy = false;
            weak->refresh_controls();
            weak->show_input_hint(error.empty() ? _L("3D 生成设置已保存。")
                : _L("保存未确认，界面已恢复先前设置；请重新打开设计记录核对：") + error);
        });
    };
    m_client.update_generation_options(job_id, requested,
        [finish, previous, job_id](AIModelGenerationClient::JobStatus status) {
            if (status.id != job_id || status.state != "awaiting_confirmation") {
                finish(previous, _L("任务状态已变化，请重新打开设计记录。"));
                return;
            }
            finish(std::move(status.generation_options), wxString());
        },
        [finish, previous](std::string error) {
            finish(previous, wxString::FromUTF8(error));
        });
}

bool ModelGenerationPanel::request_open_image_history(const std::string& job_id)
{
    if (!m_page_initialized || !can_replace_model_asset() || m_busy || m_shutdown) return false;
    const auto root = generated_models_root();
    const auto entry = read_image_history_entry(root, job_id);
    if (!entry || !is_supported_style(entry->style) || wxString::FromUTF8(entry->custom_style).length() > 240)
        return false;
    // Validate everything before replacing the current context. Viewing uses no
    // sidecar request and cannot resume a completed/failed paid model task.
    wxImage preview(entry->preview_path.wstring());
    wxImage original;
    if (!entry->input_path.empty()) original.LoadFile(entry->input_path.wstring());
    if (!preview.IsOk()) return false;
    m_selected_image_path.clear();
    reset(false);
    m_restore_checked = true;
    m_local_image_history = true;
    m_journey_model_submitted = false;
    m_ui_model_generation_context = false;
    ++m_style_recommendation_sequence;
    m_style_recommendation_loading = false;
    m_style_recommendation_available = false;
    m_style_recommendation = {};
    m_history_display_image = wxImage();
    m_history_display_source.clear();
    set_finishing_workbench(false);
    m_prompt->ChangeValue(wxString::FromUTF8(entry->prompt));
    m_style->SetSelection(style_selection(entry->style));
    m_stylized_style->SetSelection(stylized_style_selection(entry->style));
    m_style_user_selected = true;
    m_custom_style->ChangeValue(wxString::FromUTF8(entry->custom_style));
    m_selected_image_path = original.IsOk() ? entry->input_path : boost::filesystem::path();
    m_job_image_path = m_selected_image_path;
    m_reference_image_path = m_selected_image_path;
    m_reference_image = original;
    m_clean_preview_image = preview;
    m_model_reference_image = preview.Copy();
    if (m_preview_stage) m_preview_stage->SetSelection(0);
    m_preview_path = entry->preview_path;
    m_raw_preview_path = entry->raw_preview_path;
    m_job_id = job_id;
    // An explicit local history selection also replaces the routed session,
    // so the Shell must not mistake this design for a stale model update.
    ++m_model_generation_session;
    // This is a local design draft, independent of the original job's state.
    // Explicit 3D confirmation forks it on the sidecar before submitting.
    m_job_state = "awaiting_confirmation";
    m_job_phase = "awaiting_confirmation";
    m_awaiting_confirmation = true;
    m_style_preview_ready = true;
    m_preview_output_available = true;
    m_job_preview_expected = true;
    m_preview_zoom_factor = 1.0;
    m_job_prompt = m_prompt->GetValue();
    m_job_style = current_style();
    m_job_custom_style = current_custom_style();
    m_job_use_printable_colors = use_printable_colors();
    m_job_palette = current_palette();
    m_job_palette_roles = current_palette_roles();
    m_job_print_settings = current_print_settings();
    m_job_generation_options = current_generation_options();
    m_job_face_limit = current_face_limit();
    m_style_preview_placeholder.clear();
    m_status->SetLabel(_L("已打开历史设计图。"));
    m_result_summary->SetLabel(_L("原图、描述与风格已恢复；生成新模型时会保留原历史资产。"));
    m_preview_kind->SetLabel(_L("结果对照"));
    if (m_preview_book) m_preview_book->SetSelection(0);
    apply_preview_stage();
    update_preview_view();
    refresh_controls();
    return true;
}

void ModelGenerationPanel::load_design_library_entry(const std::string& job_id)
{
    if (m_history_navigation && can_replace_model_asset()) m_history_navigation(true);
    if (m_busy || m_design_history_loading || m_finishing_running || m_shutdown) return;
    if (!m_service_available || !ModelGenerationPresentation::read_design_history_entry(
            ModelGenerationPresentation::generated_models_root(), job_id)) {
        m_status->SetLabel(_L("设计记录或本地 AI 服务不可用，当前内容已保留。"));
        return;
    }
    const uint64_t sequence = m_sequence;
    const uint64_t history_sequence = ++m_design_history_sequence;
    m_design_history_loading = true;
    m_busy = true;
    refresh_controls();
    m_status->SetLabel(_L("正在恢复历史设计图..."));
    wxWeakRef<ModelGenerationPanel> weak(this);
    m_client.get_status(job_id,
        [weak, sequence, history_sequence, job_id](AIModelGenerationClient::JobStatus status) mutable {
            if (!weak) return;
            wxGetApp().CallAfter([weak, sequence, history_sequence, job_id, status = std::move(status)]() mutable {
                if (!weak || weak->m_shutdown || sequence != weak->m_sequence ||
                    history_sequence != weak->m_design_history_sequence) return;
                weak->m_design_history_loading = false;
                weak->m_busy = false;
                if (status.id != job_id ||
                    (status.state != "awaiting_confirmation" && status.state != "stopped" && status.state != "failed") ||
                    (!status.preview_ready && !status.raw_preview_ready && !status.model_reference_ready) ||
                    (status.state == "awaiting_confirmation" && status.source == "image" && !status.input_ready)) {
                    weak->refresh_controls();
                    weak->m_status->SetLabel(_L("设计记录不完整或状态已变化，当前内容已保留。"));
                    return;
                }
                // Reopening the current pending design after reconnect is a
                // read refresh: keep local input and unsubmitted quality choices.
                if (status.id == weak->m_job_id && weak->m_awaiting_confirmation &&
                    status.state == "awaiting_confirmation" && !weak->m_model_preview_ready && weak->m_style_preview_ready) {
                    weak->handle_status(std::move(status), sequence);
                    if (weak->m_preview_book) weak->m_preview_book->SetSelection(0);
                    return;
                }
                // Commit navigation only after the persisted job was read successfully.
                // GET and restore keep stopped/failed states and never submit generation.
                if (!weak->m_finishing_candidate.empty()) {
                    boost::system::error_code ignored;
                    boost::filesystem::remove(weak->m_finishing_candidate, ignored);
                    weak->m_finishing_candidate.clear();
                    weak->m_finishing_candidate_original_appearance = {};
                    weak->m_finishing_candidate_original_appearance_error.clear();
                }
                weak->m_finishing_options.selected_faces.clear();
                weak->m_finishing_before = false;
                weak->m_selected_image_path.clear();
                weak->reset(false);
                ++weak->m_style_recommendation_sequence;
                weak->m_style_recommendation_loading = false;
                weak->m_style_recommendation_available = false;
                weak->m_style_recommendation = {};
                weak->m_history_display_image = wxImage();
                weak->m_history_display_source.clear();
                weak->m_ui_model_generation_context = false;
                weak->set_finishing_workbench(false);
                weak->restore_job(std::move(status), weak->m_sequence);
                if (weak->m_preview_book) weak->m_preview_book->SetSelection(0);
                weak->refresh_controls();
            });
        },
        [weak, sequence, history_sequence](std::string error) {
            if (!weak) return;
            wxGetApp().CallAfter([weak, sequence, history_sequence, error = std::move(error)] {
                if (!weak || weak->m_shutdown || sequence != weak->m_sequence ||
                    history_sequence != weak->m_design_history_sequence) return;
                weak->m_design_history_loading = false;
                weak->m_busy = false;
                if (ModelGenerationPresentation::is_transient_sidecar_poll_error(error)) {
                    // A restarted sidecar has a new nonce. Discovery performs a
                    // fresh authenticated challenge; never replay a paid POST.
                    weak->set_service_availability(false, false, error);
                    weak->m_status->SetLabel(_L("服务连接已失效，当前内容已保留。\n正在重新检测，就绪后请重新打开设计。"));
                    if (weak->m_service_retry_handler) weak->m_service_retry_handler();
                    return;
                }
                weak->refresh_controls();
                weak->m_status->SetLabel(_L("历史设计加载失败，当前模型与输入已保留。"));
            });
        });
}

void ModelGenerationPanel::refresh_library()
{
    if (m_shutdown) return;
    if (m_library_sizer == nullptr || m_library_scroller == nullptr || !m_library_scroller->IsShownOnScreen()) {
        m_library_refresh_pending = true;
        return;
    }
    const int scroll_y = m_library_scroller->GetViewStart().y;
    m_library_thumbnail_edge = int(FromDIP(96) * GetContentScaleFactor());
    m_library_layout_width = m_library_scroller->GetClientSize().x;
    m_library_thumbnails.clear();
    m_library_sizer->Clear(true);
    const auto category = m_assets_category
        ? static_cast<ModelLibraryCategory>(std::clamp(m_assets_category->GetSelection(), 0, 3))
        : ModelLibraryCategory::All;
    m_library_filtered_indices = filter_model_library(m_library_entries, category,
        m_assets_search ? m_assets_search->GetValue() : wxString());
    m_library_page = std::min(m_library_page, m_library_filtered_indices.empty() ? size_t(0) : (m_library_filtered_indices.size() - 1) / m_library_page_size);
    m_library_empty->SetLabel(_L("还没有保存的设计图或模型。"));
    m_library_empty->Show(m_library_filtered_indices.empty());
    const size_t begin = m_library_page * m_library_page_size;
    const size_t end = std::min(begin + m_library_page_size, m_library_filtered_indices.size());
    for (size_t index = begin; index < end; ++index) {
        auto* card = create_library_card(m_library_entries[m_library_filtered_indices[index]]);
        refresh_ai_appearance(card);
        if (m_library_appearance_handler) m_library_appearance_handler(card);
        m_library_sizer->Add(card, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(8));
    }
    m_library_page_label->SetLabel(wxString::Format(_L("第 %llu / %llu 页 · 共 %llu 条"),
        static_cast<unsigned long long>(m_library_page + 1),
        static_cast<unsigned long long>(std::max(size_t(1), (m_library_filtered_indices.size() + m_library_page_size - 1) / m_library_page_size)),
        static_cast<unsigned long long>(m_library_filtered_indices.size())));
    m_library_previous->Enable(m_library_page > 0);
    m_library_next->Enable(end < m_library_filtered_indices.size());
    m_library_scroller->Layout();
    m_library_scroller->FitInside();
    m_library_scroller->Scroll(0, scroll_y);
    m_library_scroller->GetParent()->Layout();
    m_library_scroller->Refresh();
    request_library_thumbnails();
}

wxWindow* ModelGenerationPanel::create_library_card(const GeneratedModelEntry& entry)
{
        auto* card = new wxPanel(m_library_scroller, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
        auto* row = new wxBoxSizer(wxHORIZONTAL);
        wxWindow* format = new LibraryThumbnail(card);
        m_library_thumbnails.push_back(format);
        row->Add(format, 0, wxALIGN_CENTER_VERTICAL | wxALL, FromDIP(12));
        auto* text = new wxBoxSizer(wxVERTICAL);
        const int text_width = std::max(FromDIP(140), m_library_layout_width - FromDIP(264));
        auto* title = new wxStaticText(card, wxID_ANY, entry.title);
        wxFont title_font = title->GetFont();
        title_font.SetWeight(wxFONTWEIGHT_BOLD);
        title->SetFont(title_font);
        title->Wrap(text_width);
        text->Add(title, 0, wxBOTTOM, FromDIP(3));
        auto* details = new wxStaticText(card, wxID_ANY, entry.details);
        details->SetForegroundColour(wxColour(91, 104, 107));
        details->Wrap(text_width);
        text->Add(details, 0);
        if (!entry.provider_task_id.empty()) {
            // Use a normal button: the collapsible pane's custom header can
            // lose its caption when repainted inside the Windows model list.
            auto* diagnostics = new wxPanel(card);
            auto* diagnostics_sizer = new wxBoxSizer(wxVERTICAL);
            const bool expanded = m_library_expanded_details.count(entry.job_id) > 0;
            auto* toggle_details = new wxButton(diagnostics, wxID_ANY, expanded ? _L("收起任务详情") : _L("展开任务详情"));
            diagnostics_sizer->Add(toggle_details, 0, wxALIGN_LEFT);
            auto* task_parent = new wxPanel(diagnostics);
            auto* task_row = new wxBoxSizer(wxVERTICAL);
            auto* task_id = new wxStaticText(
                task_parent, wxID_ANY, _L("任务编号：") + wxString::FromUTF8(entry.provider_task_id));
            task_id->Wrap(text_width);
            task_id->SetForegroundColour(wxColour(31, 122, 116));
            task_id->SetToolTip(wxString::FromUTF8(entry.provider_task_id));
            auto* copy_task_id = new wxButton(
                task_parent, wxID_ANY, _L("复制"), wxDefaultPosition, wxSize(FromDIP(58), FromDIP(26)));
            copy_task_id->SetToolTip(_L("复制完整的 3D 生成任务编号"));
            copy_task_id->Bind(wxEVT_BUTTON, [this, provider_task_id = entry.provider_task_id](wxCommandEvent&) {
                bool copied = false;
                if (wxTheClipboard->Open()) {
                    copied = wxTheClipboard->SetData(
                        new wxTextDataObject(wxString::FromUTF8(provider_task_id)));
                    wxTheClipboard->Close();
                }
                m_status->SetLabel(copied ? _L("3D Task ID 已复制到剪贴板。")
                                          : _L("无法访问剪贴板，请稍后重试。"));
            });
            task_row->Add(task_id, 0, wxEXPAND | wxBOTTOM, FromDIP(8));
            task_row->Add(copy_task_id, 0, wxALIGN_LEFT);
            task_parent->SetSizer(task_row);
            diagnostics_sizer->Add(task_parent, 0, wxEXPAND | wxTOP, FromDIP(8));
            task_parent->Show(expanded);
            diagnostics->SetSizer(diagnostics_sizer);
            text->Add(diagnostics, 0, wxEXPAND | wxTOP, FromDIP(4));
            toggle_details->Bind(wxEVT_BUTTON, [this, card, diagnostics, task_parent, toggle_details, job_id = entry.job_id](wxCommandEvent&) {
                const bool expanded = !task_parent->IsShown();
                if (expanded) m_library_expanded_details.insert(job_id);
                else m_library_expanded_details.erase(job_id);
                task_parent->Show(expanded);
                toggle_details->SetLabel(expanded ? _L("收起任务详情") : _L("展开任务详情"));
                diagnostics->InvalidateBestSize(); diagnostics->Layout();
                card->InvalidateBestSize();
                card->Layout(); m_library_scroller->Layout(); m_library_scroller->FitInside();
            });
        }
        row->Add(text, 1, wxALIGN_CENTER_VERTICAL | wxTOP | wxRIGHT | wxBOTTOM, FromDIP(8));
        auto* actions = new wxBoxSizer(wxVERTICAL);
        auto* load = new wxButton(card, wxID_ANY, entry.design_only ? _L("打开设计") : _L("加载"),
                                  wxDefaultPosition, wxSize(FromDIP(104), -1));
        load->Bind(wxEVT_BUTTON,
            [this, model_path = entry.model_path, palette = entry.palette,
              palette_roles = entry.palette_roles, use_printable_colors = entry.use_printable_colors,
              reference_image_path = entry.reference_image_path, ai_image_path = entry.ai_image_path,
              color_intent_path = entry.color_intent_path, color_intent_schema = entry.color_intent_schema,
              color_intent_sha256 = entry.color_intent_sha256,
              job_id = entry.job_id, title_text = entry.title](wxCommandEvent&) {
                load_library_entry(model_path, reference_image_path, ai_image_path, palette, palette_roles,
                                   use_printable_colors, color_intent_path, color_intent_schema,
                                   color_intent_sha256, job_id, title_text);
            });
        actions->Add(load, 0, wxEXPAND | wxBOTTOM, FromDIP(4));
        auto* reuse_geometry = new wxButton(
            card, wxID_ANY, _L("复用造型"), wxDefaultPosition, wxSize(FromDIP(104), -1));
        reuse_geometry->SetToolTip(
            _L("保留这个历史模型的网格与脸部造型，使用当前确认图片重新生成颜色"));
        reuse_geometry->Enable(
            m_generation_available && !m_busy && !m_job_id.empty() && m_job_preview_expected &&
            (m_ready || m_awaiting_confirmation) && entry.job_id != m_job_id);
        reuse_geometry->Bind(wxEVT_BUTTON, [this, job_id = entry.job_id, title_text = entry.title](wxCommandEvent&) {
            on_retexture_from_library(job_id, title_text);
        });
        actions->Add(reuse_geometry, 0, wxEXPAND | wxBOTTOM, FromDIP(4));
        reuse_geometry->Show(!entry.design_only);
        auto* export_copy = new wxButton(card, wxID_ANY, entry.design_only ? _L("导出图片") : _L("导出模型"),
            wxDefaultPosition, wxSize(FromDIP(104), -1));
        export_copy->SetToolTip(_L("导出已保存资产的独立副本。GLB 保留材质和贴图；打印参数请在切片工作区保存 3MF。"));
        export_copy->Bind(wxEVT_BUTTON, [this, entry](wxCommandEvent&) { export_library_entry(entry); });
        actions->Add(export_copy, 0, wxEXPAND | wxBOTTOM, FromDIP(4));
        auto* remove = new wxButton(card, wxID_ANY, _L("删除本地"), wxDefaultPosition, wxSize(FromDIP(104), -1));
        remove->Enable(can_replace_model_asset());
        remove->Bind(wxEVT_BUTTON, [this, entry](wxCommandEvent&) {
            delete_library_entry(entry);
        });
        actions->Add(remove, 0, wxEXPAND | wxBOTTOM, FromDIP(4));
        if (entry.imported_at > 0) {
            const wxString feedback_label = entry.print_feedback == "success"
                ? _L("打印成功 ✓")
                : entry.print_feedback == "issue" ? _L("打印有问题") : _L("记录打印结果");
            auto* feedback = new wxButton(
                card, wxID_ANY, feedback_label, wxDefaultPosition, wxSize(FromDIP(104), -1));
            feedback->SetToolTip(_L("由测试人员记录实际打印结果；不会从打印机自动推断"));
            feedback->Bind(wxEVT_BUTTON, [this, job_id = entry.job_id](wxCommandEvent&) {
                const int result = show_redesign_confirmation(this,
                    _L("请根据已经完成的真实打印记录结果。\n\n“打印成功”表示成品达到本次测试预期；“有问题”表示需要后续复盘。"),
                    _L("记录实际打印结果"), {wxYES_NO | wxCANCEL, 105,
                        {{wxID_YES, _L("打印成功"), true}, {wxID_NO, _L("有问题")}, {wxID_CANCEL, _L("Cancel")}}});
                if (result == wxID_YES)
                    record_library_print_feedback(job_id, "success");
                else if (result == wxID_NO)
                    record_library_print_feedback(job_id, "issue");
            });
            actions->Add(feedback, 0, wxEXPAND);
        }
        row->Add(actions, 0, wxALIGN_CENTER_VERTICAL | wxTOP | wxRIGHT | wxBOTTOM, FromDIP(8));
        card->SetSizer(row);
        const auto bind_load = [this, model_path = entry.model_path, palette = entry.palette,
                                 palette_roles = entry.palette_roles,
                                 use_printable_colors = entry.use_printable_colors,
                                 reference_image_path = entry.reference_image_path,
                                 ai_image_path = entry.ai_image_path,
                                 color_intent_path = entry.color_intent_path,
                                 color_intent_schema = entry.color_intent_schema,
                                 color_intent_sha256 = entry.color_intent_sha256,
                                 job_id = entry.job_id,
                                title_text = entry.title](wxWindow* window) {
            window->SetCursor(wxCursor(wxCURSOR_HAND));
            window->SetToolTip(model_path.empty() ? _L("双击打开设计图") : _L("也可双击加载到 3D 模型预览"));
            window->Bind(wxEVT_LEFT_DCLICK, [this, model_path, reference_image_path, ai_image_path,
                                             palette, palette_roles, use_printable_colors, job_id,
                                             color_intent_path, color_intent_schema, color_intent_sha256,
                                             title_text](wxMouseEvent&) {
                load_library_entry(model_path, reference_image_path, ai_image_path, palette, palette_roles,
                                   use_printable_colors, color_intent_path, color_intent_schema,
                                   color_intent_sha256, job_id, title_text);
            });
        };
        bind_load(card);
        bind_load(format);
        format->SetToolTip(entry.design_only ? _L("双击恢复设计图及其输入，不会自动生成 3D。")
                                            : _L("关联设计图缩略图；双击加载实际 3D 模型。"));
        bind_load(title);
        bind_load(details);
        return card;
}

std::string ModelGenerationPanel::generation_provider_rejection(const std::string& role) const
{
    if (generation_provider_available(role)) return {};
    if (!m_service_available) return "service_unavailable";
    const auto options = current_generation_options();
    const auto& provider = role == "image" ? options.design_provider : options.provider;
    const auto found = m_provider_catalogs.find(role + ":" + provider);
    if (found == m_provider_catalogs.end()) return "provider_checking";
    return generation_catalog_rejection(found->second, role == "image" ? options.design_model : options.geometry_model);
}

bool ModelGenerationPanel::generation_provider_available(const std::string& role,
    const AIModelGenerationClient::GenerationOptions* retained_options) const
{
    if (!m_service_available) return false;
    const auto options = retained_options ? *retained_options : current_generation_options();
    const std::string provider = role == "image" ? options.design_provider : options.provider;
    const auto found = m_provider_catalogs.find(role + ":" + provider);
    // Preserve the legacy panel until its provider has been probed. YoYoClaw
    // always needs a successful role catalog and an explicitly selected model.
    if (found == m_provider_catalogs.end()) return provider != "yoyoclaw" && m_generation_available;
    return found->second.supports_model(role == "image" ? options.design_model : options.geometry_model);
}

void ModelGenerationPanel::get_provider_catalog(const std::string& role, const std::string& provider,
    AIModelGenerationClient::CatalogFn on_complete, AIModelGenerationClient::ErrorFn on_error)
{
    const std::string key = role + ":" + provider;
    const auto sequence = ++m_provider_catalog_sequences[key];
    m_provider_catalogs[key] = {role, provider, "checking", "", {}, "", "", false};
    wxWeakRef<ModelGenerationPanel> weak(this);
    m_client.get_provider_catalog(role, provider,
        [weak, key, sequence, on_complete = std::move(on_complete)](AIModelGenerationClient::ProviderCatalog catalog) mutable {
            if (!weak) return;
            wxGetApp().CallAfter([weak, key, sequence, catalog = std::move(catalog), on_complete = std::move(on_complete)]() mutable {
                if (!weak || weak->m_shutdown || weak->m_provider_catalog_sequences[key] != sequence) return;
                weak->m_provider_catalogs[key] = catalog;
                // Let the Shell synchronize its new provider/model before
                // publishing host state, so an old snapshot cannot undo it.
                if (on_complete) on_complete(std::move(catalog));
                weak->refresh_controls();
            });
        },
        [weak, key, sequence, role, provider, on_error = std::move(on_error)](std::string error) mutable {
            if (!weak) return;
            wxGetApp().CallAfter([weak, key, sequence, role, provider, error = std::move(error), on_error = std::move(on_error)]() mutable {
                if (!weak || weak->m_shutdown || weak->m_provider_catalog_sequences[key] != sequence) return;
                weak->m_provider_catalogs[key] = {role, provider, "error", "", {}, "", error, false};
                if (on_error) on_error(std::move(error));
                weak->refresh_controls();
            });
        });
}

} // namespace Slic3r::GUI
