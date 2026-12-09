#include "RedesignShell.hpp"
#include "GenerationCompletionToast.hpp"
#include "AdvancedCreationWorkspace.hpp"
#include "RedesignTheme.hpp"
#include "../AI/ModelGeneration/WorkbenchStyle.hpp"
#include "../AI/ModelGeneration/WorkbenchImportPresentation.hpp"
#include "../AI/ModelGeneration/ModelGenerationFeatureHost.hpp"
#include "../AI/MainFrameWorkspaceSupport.hpp"
#include "../I18N.hpp"
#include "../BBLTopbar.hpp"
#include "../GeometryImportDialog.hpp"
#include <wx/dcclient.h>
#include <wx/dcbuffer.h>
#include <wx/dcmemory.h>
#include <wx/dcscreen.h>
#include <wx/frame.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/toplevel.h>
#include <wx/activityindicator.h>
#include <boost/log/trivial.hpp>
#include <utility>
#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

namespace Slic3r::GUI {

namespace {
class RetainedWorkbenchPageFrame final : public wxFrame {
public:
    explicit RetainedWorkbenchPageFrame(wxWindow* owner)
        : wxFrame(owner, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
            wxBORDER_NONE | wxFRAME_NO_TASKBAR | wxFRAME_FLOAT_ON_PARENT | wxCLIP_CHILDREN)
    {
        SetBackgroundColour(RedesignTheme::background_colour());
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxAutoBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(GetBackgroundColour()));
            dc.Clear();
            if (!m_snapshot.IsOk()) return;
            const auto size = GetClientSize();
            const double scale = std::min(double(size.x) / m_snapshot.GetWidth(),
                double(size.y) / m_snapshot.GetHeight());
            dc.SetUserScale(scale, scale);
            dc.DrawBitmap(m_snapshot, 0, 0, false);
        });
    }
    bool retain(const wxRect& bounds) {
        if (bounds.IsEmpty()) return false;
#ifdef __WXMSW__
        // The screen DC reads the composed frame. Present the repainted
        // controls before retaining it for the model switch.
        ::GdiFlush();
        if (const auto module = ::LoadLibraryExW(L"dwmapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
            using Flush = HRESULT (WINAPI*)();
            const auto flush = reinterpret_cast<Flush>(::GetProcAddress(module, "DwmFlush"));
            if (flush) flush();
            ::FreeLibrary(module);
        }
#endif
        wxBitmap snapshot(bounds.width, bounds.height);
        wxMemoryDC memory(snapshot);
        wxScreenDC screen;
        const bool captured = memory.Blit(0, 0, bounds.width, bounds.height, &screen, bounds.x, bounds.y);
        memory.SelectObject(wxNullBitmap);
        if (!captured) return false;
        m_snapshot = snapshot;
        return true;
    }
    void release() { m_snapshot = wxNullBitmap; }
private:
    wxBitmap m_snapshot;
};

// Keep the retained source's colors intact while consuming its input. Disabling
// the native subtree would repaint it in disabled colors during preparation.
class RetainedPageInputFilter final : public wxEventFilter {
public:
    RetainedPageInputFilter(wxWindow* root, wxWindow* retained, wxWindow* feedback)
        : m_root(root), m_retained(retained), m_feedback(feedback) { wxEvtHandler::AddFilter(this); }
    ~RetainedPageInputFilter() override { wxEvtHandler::RemoveFilter(this); }
    int FilterEvent(wxEvent& event) override {
        auto* window = dynamic_cast<wxWindow*>(event.GetEventObject());
        if (window && m_feedback && (window == m_feedback || m_feedback->IsDescendant(window)))
            return Event_Skip;
        if (window && (window == m_root || m_root->IsDescendant(window) ||
            window == m_retained || m_retained->IsDescendant(window)) &&
            (dynamic_cast<wxMouseEvent*>(&event) || dynamic_cast<wxKeyEvent*>(&event)))
            return Event_Processed;
        return Event_Skip;
    }
private:
    wxWindow* m_root;
    wxWindow* m_retained;
    wxWindow* m_feedback;
};
}

void RedesignShell::queue_navigation(Page page, ModelView view)
{
    const bool queued = m_queued_navigation.has_value();
    m_queued_navigation = RedesignWorkbenchRoute {page, view};
    if (queued) return;
    wxWeakRef<RedesignShell> weak(this);
    CallAfter([weak] {
        if (!weak || weak->m_presentation_stopping || !weak->m_queued_navigation) return;
        const auto route = *weak->m_queued_navigation;
        weak->m_queued_navigation.reset();
        if (route.page == Page::Model || route.page == Page::Slice) weak->show_model_view(route.view);
        else weak->navigate_to(route.page);
    });
}

void RedesignShell::release_navigation_waits()
{
    // Release presentation ownership only. Accepted history/import work keeps
    // its request and write gate until its own completion drains.
    if (m_workbench_transition && !m_workbench_presentation_detached) {
        m_workbench_presentation_detached = true;
        m_page_coordinator.transition().rollback(*m_workbench_transition);
        restore_workbench_source_page();
        if (m_workbench_transition_cover) m_workbench_transition_cover->Hide();
        if (m_history_loading) m_history_loading->Hide();
        if (m_model_generation_host) m_model_generation_host->cancel_workbench_presentation();
        BOOST_LOG_TRIVIAL(info) << "[WorkbenchPresentation] navigation detached token=" << *m_workbench_transition;
        if (!m_workbench_history_loading && !m_history_rollback_pending)
            finish_workbench_presentation(WorkbenchCompletion::Ready);
    }
    if (m_preview_transition) {
        m_preview_transition_timer.Stop();
        m_preview_frame_gate.finish();
        m_page_coordinator.transition().rollback(*m_preview_transition);
        m_preview_transition.reset();
        if (m_preview_transition_cover) m_preview_transition_cover->Hide();
    }
    if (m_import_in_progress && !m_import_navigation_detached) {
        m_import_navigation_detached = true;
        if (m_import_session) m_import_session->cancel();
        rollback_import_target_view();
        if (m_import_transition) m_page_coordinator.transition().rollback(*m_import_transition);
        if (m_import_loading) m_import_loading->Hide();
        release_import_source_page();
        if (m_import_project_committed) finish_import_loading();
    }
}

void RedesignShell::retain_import_source_page()
{
    auto* owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
    if (!m_import_transition_cover) {
        m_import_transition_cover = new RetainedWorkbenchPageFrame(owner);
        m_import_transition_cover->SetName("workbench-import-transition");
        m_import_transition_cover->Bind(wxEVT_CLOSE_WINDOW, [](wxCloseEvent& event) { event.Veto(); });
    }
    auto* cover = static_cast<RetainedWorkbenchPageFrame*>(m_import_transition_cover);
    m_import_source_retained = owner && owner->IsActive() && m_workbench_page->IsShownOnScreen() &&
        cover->retain(workbench_transition_bounds());
    m_import_input_filter = std::make_unique<RetainedPageInputFilter>(m_content_host, m_workbench_page, m_import_loading);
    layout_import_transition_cover();
}

void RedesignShell::release_import_source_page()
{
    if (m_import_transition_cover) {
        m_import_transition_cover->Hide();
        static_cast<RetainedWorkbenchPageFrame*>(m_import_transition_cover)->release();
    }
    m_import_source_retained = false;
    m_import_input_filter.reset();
}

bool RedesignShell::handle_history_model_open(const ModelHistoryOpenEvent& event)
{
    if (m_presentation_stopping || !m_model_generation_host) return false;
    if (event.phase != ModelHistoryOpenEvent::Phase::Begin) {
        if (m_history_rollback_pending || m_pending_workbench_outcome) return false;
        return defer_model_history_open_event(m_pending_history_open_event, event,
            m_history_open_request, m_history_open_asset);
    }
    if (!event.request || m_history_open_request || m_page_coordinator.transition().active()) return false;
    // Accept the model request before mounting windows. The file chooser can
    // dispatch the parser's events while its owner is still disabled.
    if (!m_workbench_transition_timer.Start(50)) return false;
    m_history_open_request = event.request;
    m_history_open_asset = event.asset;
    m_history_open_page_epoch = m_page_coordinator.epoch();
    m_history_open_local_import = event.local_import;
    m_history_started = std::chrono::steady_clock::now();
    auto* owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
    // External file import explicitly enters the workbench. Mount its loading
    // card before the parser starts if the window can accept input.
    if (m_history_open_local_import && !workbench_owner_blocked() && owner &&
        !owner->IsIconized() && IsShownOnScreen() && !begin_workbench_presentation()) {
        m_workbench_transition_timer.Stop();
        m_history_open_request = 0;
        m_history_open_asset.clear();
        m_history_open_local_import = false;
        return false;
    }
    return true;
}

bool RedesignShell::workbench_owner_blocked()
{
    const auto* owner = wxGetTopLevelParent(this);
    if (m_reference_image_picker_open || !owner || !owner->IsEnabled()) return true;
#ifdef __WXMSW__
    return !::IsWindowEnabled(reinterpret_cast<HWND>(owner->GetHandle()));
#else
    return false;
#endif
}

void RedesignShell::update_workbench_presentation(wxTimerEvent&)
{
    if (m_presentation_stopping || !m_history_open_request) return;
    const auto now = RedesignWorkbenchFrameWait::Clock::now();
    const bool waiting_for_frame = m_workbench_transition && !m_workbench_history_loading &&
        !m_history_rollback_pending && !m_workbench_presentation_detached;
    if (workbench_owner_blocked()) {
        if (waiting_for_frame) {
            m_workbench_frame_wait.show_slow_notice(now, true);
            m_workbench_frame_refresh_needed = true;
        }
        return;
    }

    if (m_pending_workbench_outcome) {
        auto outcome = std::move(*m_pending_workbench_outcome);
        m_pending_workbench_outcome.reset();
        if (m_history_rollback_pending)
            complete_workbench_presentation(std::move(outcome));
        else
            finish_workbench_presentation(outcome.completion, std::move(outcome.error));
        return;
    }
    if (m_history_rollback_pending) {
        layout_workbench_transition_cover();
        return;
    }

    if (!m_history_open_local_import && m_pending_history_open_event &&
        m_pending_history_open_event->phase == ModelHistoryOpenEvent::Phase::Failed) {
        auto failure = std::exchange(m_pending_history_open_event, std::nullopt);
        finish_workbench_presentation(WorkbenchCompletion::LoadFailed, std::move(failure->error));
        return;
    }
    auto* owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
    const bool visible = owner && !owner->IsIconized() && IsShownOnScreen();
    if (!m_workbench_transition) {
        if (m_history_open_page_epoch != m_page_coordinator.epoch()) {
            finish_workbench_presentation(WorkbenchCompletion::Cancelled);
            return;
        }
        if (!visible) return;
        if (!begin_workbench_presentation()) {
            finish_workbench_presentation(WorkbenchCompletion::FrameFailed, "unable to mount workbench presentation");
            return;
        }
    }
    if (m_pending_history_open_event && m_pending_history_open_event->phase == ModelHistoryOpenEvent::Phase::Failed) {
        auto failure = std::exchange(m_pending_history_open_event, std::nullopt);
        finish_workbench_presentation(WorkbenchCompletion::LoadFailed, std::move(failure->error));
        return;
    }

    if (visible || m_workbench_presentation_detached) {
        if (auto event = std::exchange(m_pending_history_open_event, std::nullopt); event && m_workbench_history_loading) {
            if (event->phase == ModelHistoryOpenEvent::Phase::Progress)
                update_history_loading(event->stage);
            if (event->phase == ModelHistoryOpenEvent::Phase::Loaded) {
                const auto state = m_model_generation_host->workbench_snapshot();
                if (state.asset_id != event->resolved_asset || state.model_path.empty()) {
                    finish_workbench_presentation(WorkbenchCompletion::LoadFailed, "workbench model identity changed");
                    return;
                }
                m_history_open_external_3mf_notice = event->external_3mf_import;
                continue_workbench_presentation();
                return;
            }
        }
    }

    layout_workbench_transition_cover();
    if (!waiting_for_frame) return;
    const auto* viewport = m_model_generation_host->workbench_import_viewport();
    const auto size = viewport ? viewport->GetClientSize() : wxSize();
    const bool drawable = visible && viewport && viewport->IsShownOnScreen() && size.x > 0 && size.y > 0;
    if (m_workbench_frame_wait.show_slow_notice(now, !drawable)) {
        m_history_stage->SetLabel(_L("模型已读取，正在准备工作台…"));
        m_history_loading->Layout();
        m_history_loading->Refresh(false);
        BOOST_LOG_TRIVIAL(info) << "[WorkbenchPresentation] still waiting for first frame request=" << m_history_open_request;
    }
    if (drawable && std::exchange(m_workbench_frame_refresh_needed, false))
        m_model_generation_host->present_workbench_restore_frame();
}

bool RedesignShell::begin_workbench_presentation()
{
    if (m_history_open_local_import) {
        if (m_smart_creation && !m_page_coordinator.advanced() && m_page_coordinator.page() == Page::Image)
            cancel_prompt_polish(true);
        if (!show_model_view(ModelView::Workbench)) return false;
        m_history_open_page_epoch = m_page_coordinator.epoch();
    }
    auto* source = active_page_focus_root();
    auto* content = m_content_host ? m_content_host->GetSizer() : nullptr;
    if (!source || !content || !content->GetItem(source)) return false;
    if (m_smart_creation && !m_page_coordinator.advanced() && m_page_coordinator.page() == Page::Image)
        cancel_prompt_polish(true);
    if (m_generation_toast) m_generation_toast->dismiss();
    remember_active_page_focus();
    const auto token = m_page_coordinator.transition().begin(
        {int(m_page_coordinator.page()), int(m_page_coordinator.view())}, {int(Page::Model), int(ModelView::Workbench)});
    if (!token) return false;
    m_workbench_transition = *token;
    m_workbench_presentation_detached = false;
    const auto source_bounds = workbench_transition_bounds();
    const auto* owner = wxGetTopLevelParent(this);
    const wxRect owner_bounds(owner->ClientToScreen(wxPoint()), owner->GetClientSize());
    auto* viewport = source == m_workbench_page ? m_model_generation_host->workbench_import_viewport() : nullptr;
    const auto viewport_bounds = viewport && viewport->IsShownOnScreen() ? viewport->GetScreenRect() : wxRect{};
    m_history_loading_anchor = WorkbenchLoadingCardAnchor(viewport_bounds, source_bounds, owner_bounds);
    if (!m_history_open_local_import) {
        if (!m_workbench_transition_cover) {
            m_workbench_transition_cover = new RetainedWorkbenchPageFrame(wxGetTopLevelParent(this));
            m_workbench_transition_cover->SetName("workbench-open-transition");
            m_workbench_transition_cover->SetBackgroundColour(RedesignTheme::background_colour());
            m_workbench_transition_cover->SetSizer(new wxBoxSizer(wxVERTICAL));
            m_workbench_transition_cover->Bind(wxEVT_CLOSE_WINDOW, [](wxCloseEvent& event) { event.Veto(); });
        }
        auto* retained = static_cast<RetainedWorkbenchPageFrame*>(m_workbench_transition_cover);
        if (!retained->retain(source_bounds)) {
            m_page_coordinator.transition().rollback(*token);
            m_workbench_transition.reset();
            return false;
        }
        // Present the completed source pixels before native reparenting can
        // expose an empty backing surface. Retain the real page for rollback.
        m_workbench_transition_cover->SetSize(source_bounds);
        m_workbench_transition_cover->ShowWithoutActivating();
        m_workbench_transition_cover->Refresh(false);
        m_workbench_transition_cover->Update();
        m_workbench_source_reparented = source != m_workbench_page;
        if (m_workbench_source_reparented) source->Hide();
        if (m_workbench_source_reparented &&
            !m_workbench_source_mount.mount(source, m_workbench_transition_cover)) {
            m_page_coordinator.transition().rollback(*token);
            m_workbench_transition.reset();
            m_workbench_transition_cover->Hide();
            retained->release();
            source->Show();
            return false;
        }
    }
    m_workbench_transition_source = source;
    m_workbench_transition_input_filter = std::make_unique<RetainedPageInputFilter>(m_content_host, source,
        m_history_loading);
    m_workbench_prepared_size = wxSize();
    m_workbench_history_loading = true;
    m_history_cancel->Enable();
    update_history_loading(ModelHistoryOpenEvent::Stage::Reading);
    m_history_activity->Start();
    // The retained pixels include the AI settings sibling. Hide it underneath
    // before measuring the target, rather than waiting until the route commits.
    sync_page_settings_visibility(Page::Model);
    Layout();
    layout_workbench_transition_cover();
    m_history_loading->Update();
    if (m_history_open_local_import)
        BOOST_LOG_TRIVIAL(info) << "[WorkbenchPresentation] external import displaying workbench request=" << m_history_open_request;
    return true;
}

bool RedesignShell::continue_workbench_presentation()
{
    if (!m_workbench_transition || m_history_rollback_pending) return false;
    const auto token = *m_workbench_transition;
    m_workbench_history_loading = false;
    m_workbench_frame_wait.begin(RedesignWorkbenchFrameWait::Clock::now());
    update_history_loading(ModelHistoryOpenEvent::Stage::Displaying);
    const auto request = m_history_open_request;
    wxWeakRef<RedesignShell> weak(this);
    m_model_generation_host->prepare_workbench_presentation([weak, token, request](bool rendered) {
        if (weak && weak->m_workbench_transition == token && weak->m_history_open_request == request)
            weak->finish_workbench_presentation(rendered ? WorkbenchCompletion::Ready : WorkbenchCompletion::FrameFailed);
    });
    restore_smart_model_history();
    if (!m_model_generation_host->request_open_workbench()) {
        finish_workbench_presentation(WorkbenchCompletion::FrameFailed, "workbench layout unavailable");
        return false;
    }
    if (m_workbench_presentation_detached) {
        finish_workbench_presentation(WorkbenchCompletion::Ready);
        return true;
    }
    m_workbench_page->Show();
    m_content_host->Layout();
    m_workbench_page->Layout();
    layout_workbench_transition_cover();
    BOOST_LOG_TRIVIAL(info) << "[WorkbenchPresentation] preparing token=" << token;
    return true;
}

void RedesignShell::layout_workbench_transition_cover()
{
    if (!m_workbench_transition || workbench_owner_blocked()) return;
    auto* retained = m_history_open_local_import ? nullptr : m_workbench_transition_cover;
    if (m_workbench_presentation_detached) {
        if (retained) retained->Hide();
        if (m_history_loading) m_history_loading->Hide();
        return;
    }
    auto* owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
    if (!owner || owner->IsIconized() || !m_content_host->IsShownOnScreen()) {
        if (retained) retained->Hide();
        if (m_history_loading) m_history_loading->Hide();
        return;
    }
    const auto size = m_content_host->GetClientSize();
    if (size.x <= 0 || size.y <= 0) return;
    const auto bounds = workbench_transition_bounds();
    const bool revealing = retained ? !retained->IsShown() : m_history_loading && !m_history_loading->IsShown();
    if (retained) {
        if (retained->GetRect() != bounds) {
            retained->SetSize(bounds);
            retained->Layout();
        }
        if (revealing) retained->ShowWithoutActivating();
    }
    if (!m_workbench_history_loading && !m_history_rollback_pending &&
        (m_workbench_prepared_size != size || revealing)) {
        m_workbench_prepared_size = size;
        m_workbench_page->SetSize(wxRect(wxPoint(), size));
        m_workbench_page->Layout();
        if (m_model_generation_host) m_model_generation_host->set_workbench_presented(true);
    }
    layout_history_loading();
}

void RedesignShell::sync_page_settings_visibility(Page page)
{
    if (!m_image_settings_panel) return;
    const bool visible = page == Page::Image && !m_page_coordinator.advanced();
    if (m_image_settings_panel->IsShown() == visible) return;
    m_image_settings_panel->Show(visible);
    // Preserve its controls/draft/scroll position; only the shared outer layout
    // changes. Every navigation path measures the same final content viewport.
    Layout();
}

wxRect RedesignShell::workbench_transition_bounds() const
{
    if (!m_content_host) return {};
    wxRect bounds(m_content_host->ClientToScreen(wxPoint()), m_content_host->GetClientSize());
    return workbench_retained_page_bounds(bounds, m_image_settings_panel && m_image_settings_panel->IsShown()
        ? m_image_settings_panel->GetScreenRect() : wxRect{});
}

void RedesignShell::update_history_loading(ModelHistoryOpenEvent::Stage stage)
{
    if (!m_history_loading || !m_history_open_request || m_history_rollback_pending) return;
    wxString label;
    switch (stage) {
    case ModelHistoryOpenEvent::Stage::Reading: label = _L("正在读取模型与恢复外观…"); break;
    case ModelHistoryOpenEvent::Stage::Validating: label = _L("正在验证修复成果…"); break;
    case ModelHistoryOpenEvent::Stage::Preview: label = _L("正在准备模型预览…"); break;
    case ModelHistoryOpenEvent::Stage::Displaying: label = _L("正在等待工作台显示…"); break;
    }
    if (m_history_stage->GetLabel() != label) {
        m_history_stage->SetLabel(label);
        m_history_loading->Layout();
        m_history_loading->Refresh(false);
    }
}

void RedesignShell::layout_history_loading()
{
    if (!m_history_loading || !m_history_open_request || !m_workbench_transition) return;
    if (m_workbench_presentation_detached) { m_history_loading->Hide(); return; }
    auto* owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
    if (!owner || owner->IsIconized() || !IsShownOnScreen()) { m_history_loading->Hide(); return; }
    const auto elapsed = wxString::Format(_L("已用时 %.1f 秒"),
        std::chrono::duration<double>(std::chrono::steady_clock::now() - m_history_started).count());
    if (m_history_elapsed->GetLabel() != elapsed) m_history_elapsed->SetLabel(elapsed);
    const wxRect owner_bounds(owner->ClientToScreen(wxPoint()), owner->GetClientSize());
    const auto bounds = m_history_loading_anchor.bounds(owner_bounds, m_history_loading->GetBestSize());
    if (bounds.IsEmpty()) { m_history_loading->Hide(); return; }
    if (m_history_loading->GetRect() != bounds) {
        m_history_loading->SetSize(bounds);
        m_history_loading->Layout();
        apply_workbench_floating_card_shape(m_history_loading, 8, wxColour(72, 72, 78));
    }
    if (!m_history_loading->IsShown()) m_history_loading->ShowWithoutActivating();
    if (m_history_loading->IsEnabled()) m_history_loading->Raise();
}

void RedesignShell::finish_history_loading()
{
    if (m_history_activity) m_history_activity->Stop();
    if (m_history_loading) m_history_loading->Hide();
    m_history_open_asset.clear();
}

void RedesignShell::restore_workbench_source_page()
{
    m_workbench_transition_input_filter.reset();
    auto* source = m_workbench_transition_source;
    m_workbench_transition_source = nullptr;
    if (!source || !m_workbench_transition_cover || !m_workbench_source_reparented) return;
    m_workbench_source_reparented = false;
    source->Hide();
    m_workbench_source_mount.restore();
    source->Hide();
}

void RedesignShell::finish_workbench_presentation(WorkbenchCompletion completion, std::string error)
{
    if (m_presentation_stopping || !m_history_open_request || m_history_rollback_pending ||
        m_pending_workbench_outcome) return;
    if (workbench_owner_blocked()) {
        if (completion == WorkbenchCompletion::Ready)
            m_workbench_frame_refresh_needed = true;
        else
            m_pending_workbench_outcome = WorkbenchOutcome {completion, std::move(error)};
        return;
    }

    if (completion == WorkbenchCompletion::Ready) {
        if (!m_workbench_transition) return;
        if (m_pending_history_open_event && m_pending_history_open_event->phase == ModelHistoryOpenEvent::Phase::Failed)
            return;
        auto* owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
        if (!m_workbench_presentation_detached) {
            if (!owner || owner->IsIconized() || !IsShownOnScreen() ||
                m_workbench_prepared_size != m_content_host->GetClientSize()) {
                m_workbench_frame_refresh_needed = true;
                return;
            }
            const auto token = *m_workbench_transition;
            if (!m_page_coordinator.transition().mark_ready(token) || !m_page_coordinator.transition().commit(token)) {
                finish_workbench_presentation(WorkbenchCompletion::FrameFailed, "workbench transition no longer current");
                return;
            }
        }
        complete_workbench_presentation({completion, {}});
        return;
    }

    m_history_rollback_pending = true;
    m_model_generation_host->cancel_workbench_presentation();
    if (m_workbench_transition && m_history_loading) {
        m_history_stage->SetLabel(_L("正在取消加载…"));
        m_history_cancel->Disable();
        m_history_loading->Layout();
        m_history_loading->Refresh(false);
    }
    const auto request = m_history_open_request;
    wxWeakRef<RedesignShell> weak(this);
    m_model_generation_host->finish_history_model_open(false,
        [weak, request, completion, error = std::move(error)]() mutable {
            if (!weak || weak->m_presentation_stopping || weak->m_history_open_request != request) return;
            weak->m_pending_workbench_outcome = WorkbenchOutcome {completion, std::move(error)};
        });
}

void RedesignShell::complete_workbench_presentation(WorkbenchOutcome outcome)
{
    const bool ready = outcome.completion == WorkbenchCompletion::Ready;
    const auto token = m_workbench_transition;
    const bool detached = m_workbench_presentation_detached;
    const bool local_import = m_history_open_local_import;
    const bool show_external_3mf = std::exchange(m_history_open_external_3mf_notice, false);
    const auto history_request = m_history_open_request;
    m_workbench_transition_timer.Stop();
    const auto source = m_page_coordinator.transition().source();
    m_model_generation_host->cancel_workbench_presentation();
    if (!ready && token) m_page_coordinator.transition().rollback(*token);
    m_workbench_transition.reset();
    m_workbench_presentation_detached = false;
    m_history_open_local_import = false;
    m_workbench_history_loading = false;
    m_workbench_frame_refresh_needed = false;
    m_history_rollback_pending = false;
    m_pending_history_open_event.reset();
    m_pending_workbench_outcome.reset();
    if (ready && history_request) {
        m_smart_history_input.reset();
        if (!detached && m_smart_creation && source.page == int(Page::Image) && !m_page_coordinator.advanced())
            m_smart_history_input = m_model_generation_host->snapshot_smart_history_input(history_request);
    }
    if (ready) m_model_generation_host->finish_history_model_open(true);
    if (ready && !detached) {
        m_image_page_view_only = false;
        if (m_advanced_workspace && m_advanced_workspace != m_workbench_transition_source)
            m_advanced_workspace->Hide();
        m_page_coordinator.select_route(Page::Model);
        m_active_tab_id = TAB_ID_GENERATE_3D;
        for (auto* page : m_pages) if (page && page != m_workbench_transition_source) page->Hide();
    } else if (token && !detached) {
        m_workbench_page->Hide();
        m_page_coordinator.select_route(static_cast<Page>(source.page), static_cast<ModelView>(source.view));
    }
    restore_workbench_source_page();
    if (!ready && token && !detached) {
        // The model rollback restores its former display mode as well. A local
        // import has entered the workbench even if that former mode was hidden.
        if (local_import) m_model_generation_host->present_existing_workbench();
        if (auto* restored = active_page_focus_root()) restored->Show();
    }
    m_history_open_request = 0;
    if (m_advanced_workspace) m_advanced_workspace->Show(m_page_coordinator.page() == Page::Image && m_page_coordinator.advanced());
    if (m_page_coordinator.advanced()) m_image_page->Hide();
    sync_page_settings_visibility(m_page_coordinator.page());
    refresh_navigation();
    refresh_workflow_layout();
    m_model_generation_host->set_workbench_presented(
        m_page_coordinator.page() == Page::Model && m_page_coordinator.view() == ModelView::Workbench);
    sync_smart_model_history();
    queue_creation_history_refresh();
    restore_active_page_focus();
    present_active_page(!ready);
    if (m_workbench_transition_cover) {
        m_workbench_transition_cover->Hide();
        static_cast<RetainedWorkbenchPageFrame*>(m_workbench_transition_cover)->release();
    }
    if (ready && !detached && history_request)
        BOOST_LOG_TRIVIAL(info) << "[ModelHistoryOpen] visible request=" << history_request << " elapsed_ms="
            << std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - m_history_started).count();
    finish_history_loading();
    refresh_creation_workflow();
    if (ready && !detached && local_import && show_external_3mf)
        show_external_3mf_import_notice(wxGetTopLevelParent(this));
    BOOST_LOG_TRIVIAL(info) << "[WorkbenchPresentation] " << (ready ? "committed" : "rolled back")
        << " request=" << history_request << " token=" << token.value_or(0);
    if (outcome.completion == WorkbenchCompletion::LoadFailed || outcome.completion == WorkbenchCompletion::FrameFailed) {
        const bool load_failed = outcome.completion == WorkbenchCompletion::LoadFailed;
        BOOST_LOG_TRIVIAL(error) << "[WorkbenchPresentation] failure request=" << history_request
            << " stage=" << (load_failed ? "model_load" : "presentation") << " reason=" << outcome.error;
        wxMessageBox(load_failed ? _L("模型读取、校验或安装失败，原页面和模型已保留。详细原因已记录到日志。") :
            _L("工作台预览绘制失败。请从历史模型重新打开。"),
            _L("工作台"), wxOK | wxICON_WARNING, this);
    }
}

} // namespace Slic3r::GUI
