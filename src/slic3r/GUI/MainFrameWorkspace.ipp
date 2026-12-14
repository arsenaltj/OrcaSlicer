namespace {

#ifdef __WXMSW__
RECT main_frame_sizing_border(HWND hwnd, int dpi = 0)
{
    RECT border {};
    const DWORD style = static_cast<DWORD>(::GetWindowLongPtr(hwnd, GWL_STYLE)) & ~WS_CAPTION;
    using AdjustForDpi = BOOL (WINAPI*)(LPRECT, DWORD, BOOL, DWORD, UINT);
    static const auto adjust_for_dpi = reinterpret_cast<AdjustForDpi>(
        ::GetProcAddress(::GetModuleHandleW(L"user32.dll"), "AdjustWindowRectExForDpi"));
    if (dpi > 0 && adjust_for_dpi && adjust_for_dpi(&border, style, FALSE, 0, static_cast<UINT>(dpi)))
        return border;
    border = {};
    ::AdjustWindowRectEx(&border, style, FALSE, 0);
    return border;
}

void paint_redesign_frame_border(HWND hwnd, HWND titlebar, HDC target = nullptr)
{
    WINDOWINFO info {};
    info.cbSize = sizeof(info);
    if (!hwnd || ::IsIconic(hwnd) || !::GetWindowInfo(hwnd, &info)) return;

    const auto& bounds = info.rcWindow;
    const RECT frame {0, 0, bounds.right - bounds.left, bounds.bottom - bounds.top};
    RECT client = info.rcClient;
    ::OffsetRect(&client, -bounds.left, -bounds.top);
    if (!::IntersectRect(&client, &client, &frame)) return;

    RECT caption {};
    const LONG caption_bottom = titlebar && ::GetWindowRect(titlebar, &caption)
        ? std::clamp(caption.bottom - bounds.top, client.top, client.bottom) : client.top;
    const HDC dc = target ? target : ::GetWindowDC(hwnd);
    if (!dc) return;

    const HBRUSH brush = static_cast<HBRUSH>(::GetStockObject(DC_BRUSH));
    const auto fill = [dc, brush](const RECT& strip) {
        if (!::IsRectEmpty(&strip)) ::FillRect(dc, &strip, brush);
    };
    const auto title = RedesignTheme::panel_colour();
    const auto background = RedesignTheme::background_colour();
    const auto previous = ::SetDCBrushColor(dc, RGB(title.Red(), title.Green(), title.Blue()));
    fill({0, 0, frame.right, client.top});
    fill({0, client.top, client.left, caption_bottom});
    fill({client.right, client.top, frame.right, caption_bottom});
    ::SetDCBrushColor(dc, RGB(background.Red(), background.Green(), background.Blue()));
    fill({0, caption_bottom, client.left, client.bottom});
    fill({client.right, caption_bottom, frame.right, client.bottom});
    fill({0, client.bottom, frame.right, frame.bottom});
    if (previous != CLR_INVALID) ::SetDCBrushColor(dc, previous);
    if (!target) ::ReleaseDC(hwnd, dc);
}

bool set_redesign_dwm_attribute(HWND hwnd, DWORD attribute, DWORD value)
{
    using SetAttribute = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
    static const auto set_attribute = [] {
        const auto library = ::LoadLibraryW(L"dwmapi.dll");
        return library ? reinterpret_cast<SetAttribute>(::GetProcAddress(library, "DwmSetWindowAttribute")) : nullptr;
    }();
    return set_attribute && SUCCEEDED(set_attribute(hwnd, attribute, &value, sizeof(value)));
}

bool set_redesign_window_cloaked(HWND hwnd, bool cloak)
{
    constexpr DWORD cloak_attribute = 13; // DWMWA_CLOAK, Windows 8 and later.
    return set_redesign_dwm_attribute(hwnd, cloak_attribute, cloak ? TRUE : FALSE);
}

bool flush_redesign_composition()
{
    using FlushComposition = HRESULT (WINAPI*)();
    static const auto flush = reinterpret_cast<FlushComposition>(
        ::GetProcAddress(::GetModuleHandleW(L"dwmapi.dll"), "DwmFlush"));
    if (!flush) return false;
    flush();
    return true;
}


#endif

void present_redesign_workspace(wxWindow* root, RedesignShell* shell, bool geometry_changed, double queue_ms)
{
    auto* frame = dynamic_cast<wxTopLevelWindow*>(root);
    if (!frame || frame->IsIconized() || !shell) return;
#ifdef __WXMSW__
    if (::IsIconic(root->GetHandle())) return;
#endif
    const auto size = root->GetClientSize();
    if (size.x <= 0 || size.y <= 0) return;
    const auto started = std::chrono::steady_clock::now();
    if (geometry_changed) root->Layout();
    shell->present_restore_frame(geometry_changed);
    wxString trace;
    if (wxGetEnv("ORCASLICER_UI_LATENCY_TRACE", &trace) && trace == "1")
        BOOST_LOG_TRIVIAL(info) << "[UiRedesignRestore] phase=host_scheduled queue_ms=" << queue_ms
            << " geometry_changed=" << geometry_changed << " elapsed_ms="
            << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
}

}

void MainFrame::show_startup_loading(wxWindow& loading, const std::function<void()>& paint_loading)
{
    const auto prepare_loading = [&] {
        const auto bounds = GetClientRect();
        if (loading.GetRect() != bounds) loading.SetSize(bounds);
        loading.Layout();
        loading.Raise();
    };
    prepare_loading();

#ifdef __WXMSW__
    const auto hwnd = GetHandle();
    const bool cloaked = m_redesign_shell_active && hwnd && set_redesign_window_cloaked(hwnd, true);
    const bool hide_workspace = m_redesign_shell_active && !cloaked && m_redesign_shell->IsShown();
    // The uncloaked fallback keeps the workspace out of the initial native paint.
    if (hide_workspace) m_redesign_shell->Hide();
    ScopeGuard uncloak([hwnd, cloaked] {
        if (cloaked && ::IsWindow(hwnd)) set_redesign_window_cloaked(hwnd, false);
    });
#endif

    Show(true);
    // The native first show can apply the remembered maximized size or DPI.
    prepare_loading();
    loading.SetFocus();
#ifndef __WXMSW__
    Update();
#else
    if (!m_redesign_shell_active) Update();
#endif
    paint_loading();

#ifdef __WXMSW__
    if (m_redesign_shell_active) {
        ::GdiFlush();
        if (cloaked) flush_redesign_composition();
        if (hide_workspace) {
            m_redesign_shell->Show();
            Layout();
            prepare_loading();
        }
        BOOST_LOG_TRIVIAL(info) << "Startup loading presentation: cloaked=" << cloaked
            << " client=" << GetClientSize().x << "x" << GetClientSize().y;
    }
#endif
}

void MainFrame::bind_workspace_window_events()
{
    if (m_redesign_shell_requested && wxGetApp().is_editor()) {
        // Own the uncovered client surface before the first editor layout.
        // GL children keep their own swap chains; do not enable compositing.
        long style = GetWindowStyleFlag() | wxCLIP_CHILDREN;
#ifdef __WXMSW__
        style |= wxCAPTION | wxSYSTEM_MENU;
#endif
        SetWindowStyleFlag(style);
        SetBackgroundStyle(wxBG_STYLE_ERASE);
        SetBackgroundColour(RedesignTheme::background_colour());
        m_tabpanel->SetBackgroundColour(RedesignTheme::background_colour());
        m_plater->SetBackgroundColour(RedesignTheme::background_colour());
        prepare_redesign_restore_background(m_tabpanel, true);
        prepare_redesign_restore_background(m_plater, true);
#ifndef __APPLE__
        prepare_redesign_restore_background(m_topbar);
#endif
    }
#ifdef __WXMSW__
    if (m_redesign_shell_requested && wxGetApp().is_editor())
        RedesignWindowRestore::attach(*this, _L("正在恢复界面…"), flush_redesign_composition);
    if (GetTitle().empty()) SetTitle(wxString::FromUTF8(SLIC3R_APP_NAME));
    if (HWND hwnd = GetHandle()) {
        // Apply the taskbar style after wx has applied the workspace styles above.
        const LONG_PTR extended_style = ::GetWindowLongPtr(hwnd, GWL_EXSTYLE);
        ::SetWindowLongPtr(hwnd, GWL_EXSTYLE, extended_style | WS_EX_APPWINDOW);
        if (m_redesign_shell_requested) {
            // Keep the styles that admit native window transitions. Both NC
            // size messages expose the client-drawn caption at the same inset.
            const auto style = ::GetWindowLongPtr(hwnd, GWL_STYLE);
            const auto frame_style = style | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME |
                WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
            if (style != frame_style) ::SetWindowLongPtr(hwnd, GWL_STYLE, frame_style);
            // Window transitions still use the compositor. Suppress its
            // non-client frame independently of those transitions.
            constexpr DWORD nc_rendering_policy = 2; // DWMWA_NCRENDERING_POLICY
            constexpr DWORD nc_rendering_disabled = 1; // DWMNCRP_DISABLED
            set_redesign_dwm_attribute(hwnd, nc_rendering_policy, nc_rendering_disabled);
            constexpr DWORD immersive_dark_mode = 20; // DWMWA_USE_IMMERSIVE_DARK_MODE
            constexpr DWORD border_color = 34; // DWMWA_BORDER_COLOR
            constexpr DWORD no_border = 0xfffffffe; // DWMWA_COLOR_NONE
            set_redesign_dwm_attribute(hwnd, immersive_dark_mode, TRUE);
            set_redesign_dwm_attribute(hwnd, border_color, no_border);
            ::SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        }
    }
    if (!m_redesign_shell_requested) {
        // The legacy borderless frame still needs the work-area adjustment.
        this->Bind(wxEVT_MAXIMIZE, [this](auto &e) {
            wxDisplay display(this);
            auto      size = display.GetClientArea().GetSize();
            auto      pos  = display.GetClientArea().GetPosition();
            HWND      hWnd = GetHandle();
            RECT      borderThickness;
            SetRectEmpty(&borderThickness);
            AdjustWindowRectEx(&borderThickness, GetWindowLongPtr(hWnd, GWL_STYLE), FALSE, 0);
            const auto max_size = size + wxSize{-borderThickness.left + borderThickness.right, -borderThickness.top + borderThickness.bottom};
            const auto current_size = GetSize();
            SetSize({std::min(max_size.x, current_size.x), std::min(max_size.y, current_size.y)});
            Move(pos + wxPoint{borderThickness.left, borderThickness.top});
            e.Skip();
        });
    }
    // OrcaSlicer.rc embeds icon group 2 in the executable at several sizes.
    SetIcons(wxIconBundle(wxS("#2"), ::GetModuleHandleW(nullptr)));
#else
    SetIcon(wxIcon(Slic3r::var("OrcaSlicer_128px.png"), wxBITMAP_TYPE_PNG));
#endif
    const auto pending = std::make_shared<bool>(false);
    const auto restore_requested = std::make_shared<bool>(false);
    const auto last_geometry = std::make_shared<std::pair<wxSize, wxSize>>();
    const auto present_workspace = [this, pending, restore_requested, last_geometry](bool restored) {
        if (!m_redesign_shell || IsIconized()) return;
        *restore_requested |= restored;
        if (std::exchange(*pending, true)) return;
        // wx commits deferred child positions after the size event returns.
        // Coalesce nested size/iconize events and paint at the final viewport.
        const auto queued = std::chrono::steady_clock::now();
        CallAfter([this, pending, restore_requested, last_geometry, queued] {
            *pending = false;
            const bool restored = std::exchange(*restore_requested, false);
            const auto geometry = std::make_pair(GetClientSize(), GetDPI());
            if (!m_redesign_shell || IsIconized() || geometry.first.x <= 0 || geometry.first.y <= 0) return;
            const bool geometry_changed = geometry != *last_geometry;
            bool restore_waits_for_layout = false;
#ifdef __WXMSW__
            if (const auto* restore = RedesignWindowRestore::find(*this))
                restore_waits_for_layout = restore->awaiting_layout();
#endif
            if (!geometry_changed && !restored && !restore_waits_for_layout) return;
            *last_geometry = geometry;
            if (geometry_changed) {
#ifndef __APPLE__
                if (IsMaximized()) m_topbar->SetWindowSize();
                else m_topbar->SetMaximizedSize();
#endif
                fit_tab_labels();
#ifdef __WXGTK__
                update_edge_panels();
#endif
                if (m_prebuild_started) m_idle.start();
            }
            present_redesign_workspace(this, m_redesign_shell, geometry_changed,
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - queued).count());
            if (geometry_changed && is_prepare_or_preview_tab() && wxGetApp().plater())
                wxQueueEvent(wxGetApp().plater(), new SimpleEvent(EVT_NOTICE_CHILDE_SIZE_CHANGED));
#ifdef __WXMSW__
            if (auto* restore = RedesignWindowRestore::find(*this)) restore->layout_finished(restored);
#endif
        });
    };
#ifdef __WXMSW__
    defer_dpi_layout([this, present_workspace] {
        if (m_redesign_shell_active) present_workspace(false);
        else {
            Refresh(false);
            if (m_redesign_shell) m_redesign_shell->request_viewport_frame();
        }
        wxWakeUpIdle();
    });
#endif
    Bind(wxEVT_SIZE, [this, present_workspace](wxSizeEvent&) {
        if (m_redesign_shell_active && m_redesign_shell) {
            m_redesign_shell->cancel_page_fade();
            present_workspace(false);
            return;
        }
            BOOST_LOG_TRIVIAL(trace) << "mainframe: size changed, is maximized = " << this->IsMaximized();
#ifndef __APPLE__
            if (this->IsMaximized()) {
                m_topbar->SetWindowSize();
            } else {
                m_topbar->SetMaximizedSize();
            }
#endif
        Layout();
        Refresh();
#ifdef __WXGTK__
        update_edge_panels();
#endif
        if (wxGetApp().plater() != nullptr) wxQueueEvent(wxGetApp().plater(), new SimpleEvent(EVT_NOTICE_CHILDE_SIZE_CHANGED));

        fit_tab_labels(); // ORCA on resize
        // Restarts the idle build so a hidden Prepare page is laid out at the new size.
        if (m_prebuild_started)
            m_idle.start();
    });
    Bind(wxEVT_ICONIZE, [this, present_workspace](wxIconizeEvent& event) {
        event.Skip();
        if (!m_redesign_shell_active || !m_redesign_shell) return;
        m_redesign_shell->cancel_page_fade();
        if (!event.IsIconized()) present_workspace(true);
    });
    Bind(wxEVT_ACTIVATE, [this](wxActivateEvent& event) {
        event.Skip();
        if (!event.GetActive() && m_redesign_shell) m_redesign_shell->cancel_page_fade();
    });
}

void MainFrame::mount_native_workspace_tools(wxWindow* host)
{
    if (!m_native_side_tools || !m_slice_btn || !m_print_btn) return;
    auto* current = m_slice_btn->GetParent()->GetParent();
    if (host == current) return;
    if (host) m_native_side_tools_parent = current;
    else host = m_native_side_tools_parent;
    if (!host || !current->GetSizer() || !host->GetSizer()) return;
    current->GetSizer()->Detach(m_native_side_tools);
    m_slice_btn->GetParent()->Reparent(host);
    m_print_btn->GetParent()->Reparent(host);
    host->GetSizer()->Add(m_native_side_tools, 0, wxALIGN_CENTER_VERTICAL);
    host->Layout();
    current->Layout();
}

void MainFrame::slice_native_workspace()
{
    if (!m_slice_btn || !is_prepare_or_preview_tab()) return;
    wxCommandEvent event(wxEVT_BUTTON, m_slice_btn->GetId());
    event.SetEventObject(m_slice_btn);
    m_slice_btn->GetEventHandler()->ProcessEvent(event);
}

// Native workspace and redesigned surface composition.

namespace {

bool ui_redesign_drag_trace_enabled()
{
    static const bool enabled = [] {
        const char *value = std::getenv("ORCASLICER_UI_REDESIGN_DRAG_TRACE");
        const char *latency = std::getenv("ORCASLICER_UI_LATENCY_TRACE");
        if (latency && *latency=='1') return true;
        return value != nullptr && (*value == '1' || *value == 'y' || *value == 'Y' ||
                                    *value == 't' || *value == 'T');
    }();
    return enabled;
}

}

// Native workspace and redesigned surface composition.

void MainFrame::on_dpi_changed(const wxRect& suggested_rect)
{
    if (m_redesign_shell) m_redesign_shell->cancel_page_fade();
#ifdef __WXMSW__
    // Re-select the embedded small and large taskbar icons at the new DPI.
    if (m_redesign_shell_requested && !GetIcons().IsEmpty()) SetIcons(GetIcons());
#endif
    wxGetApp().update_fonts(this);
    this->SetFont(this->normal_font());
    if (m_ai_feature_host) refresh_ai_appearance(m_ai_feature_host->model_generation_panel());

#ifdef _MSW_DARK_MODE
    // update common mode sizer
    if (!wxGetApp().tabs_as_menu())
        dynamic_cast<Notebook*>(m_tabpanel)->Rescale();
#endif

#ifndef __APPLE__
    // BBS
    m_topbar->Rescale();
#endif

    m_tabpanel->Rescale();

    update_side_button_style();

    m_slice_btn->Rescale();
    m_print_btn->Rescale();
    m_slice_option_btn->Rescale();
    m_print_option_btn->Rescale();

    // update Plater
    wxGetApp().plater()->msw_rescale();

    // update Tabs
    //BBS GUI refactor: remove unused layout new/dlg
    //if (m_layout != ESettingsLayout::Dlg) // Do not update tabs if the Settings are in the separated dialog
    m_param_panel->msw_rescale();
    // A panel mid-build gets the pass once it is complete.
    ProjectPanel::when_built([](ProjectPanel& project) { project.msw_rescale(); });
    MonitorPanel::when_built([](MonitorPanel& monitor) { monitor.msw_rescale(); });
    MultiMachinePage::when_built([](MultiMachinePage& multi_machine) { multi_machine.msw_rescale(); });
    CalibrationPanel::when_built([](CalibrationPanel& calibration) { calibration.msw_rescale(); });
#ifdef SLIC3R_CAD
    DesignPanel::when_built([](DesignPanel& design) { design.msw_rescale(); });
#endif

    // BBS
#if 0
    for (size_t id = 0; id < m_menubar->GetMenuCount(); id++)
        msw_rescale_menu(m_menubar->GetMenu(id));
#endif

#ifndef __WXMSW__
    // Workarounds for correct Window rendering after rescale

    /* Even if Window is maximized during moving,
     * first of all we should imitate Window resizing. So:
     * 1. cancel maximization, if it was set
     * 2. imitate resizing
     * 3. set maximization, if it was set
     */
    const bool is_maximized = this->IsMaximized();
    if (is_maximized)
        this->Maximize(false);

    /* To correct window rendering (especially redraw of a status bar)
     * we should imitate window resizing.
     */
    const wxSize& sz = this->GetSize();
    this->SetSize(sz.x + 1, sz.y + 1);
    this->SetSize(sz);

    this->Maximize(is_maximized);
#endif

    fit_tab_labels(); // ORCA
}

void MainFrame::start_workflow_services()
{
    bind_workspace_window_events();
    if (wxGetApp().is_editor() && m_ai_feature_host) m_ai_feature_host->start();
}

void MainFrame::init_ai_feature_host()
{
    if (!wxGetApp().is_editor())
        return;
    m_ai_feature_host = std::make_unique<AIDesktopFeatureHost>(m_tabpanel, m_plater, [this] {
        m_plater->exit_gizmo();
        m_plater->update(true, true);
        select_tab(TAB_ID_PREPARE);
        if (m_redesign_shell == nullptr || !m_redesign_shell->owns_model_workflow())
            m_plater->show_smart_slicing(true);
    }, [this] { register_ai_assistant(); });
    m_tabpanel->AddPage(TAB_ID_GENERATE_3D, m_ai_feature_host->model_generation_panel(), _L("3D 生成"),
                        "tab_generate_3d_active");
}

#ifdef __WXMSW__
bool MainFrame::MSWPrintChild(WXHDC dc, wxWindow* child)
{
    if (!m_redesign_shell_active || !dc || !child)
        return wxFrame::MSWPrintChild(dc, child);
    auto colour = child->GetBackgroundColour().IsOk()
        ? child->GetBackgroundColour() : RedesignTheme::background_colour();
    if (colour.GetLuminance() > 0.5)
        colour = RedesignTheme::background_colour();
    const HBRUSH brush = ::CreateSolidBrush(RGB(colour.Red(), colour.Green(), colour.Blue()));
    RECT bounds {0, 0, child->GetClientSize().x, child->GetClientSize().y};
    ::FillRect(reinterpret_cast<HDC>(dc), &bounds, brush);
    ::DeleteObject(brush);
    return true;
}

WXLRESULT MainFrame::MSWWindowProc(WXUINT nMsg, WXWPARAM wParam, WXLPARAM lParam)
{
    HWND hWnd = GetHandle();
    const bool custom_caption = m_redesign_shell_requested || m_redesign_shell_active;
    // UxTheme can issue these NC draw messages independently of WM_NCPAINT.
    constexpr UINT theme_draw_caption = 0x00AE; // WM_NCUAHDRAWCAPTION
    constexpr UINT theme_draw_frame = 0x00AF;   // WM_NCUAHDRAWFRAME
    const auto paint_border = [this, hWnd](HDC target = nullptr) {
        paint_redesign_frame_border(hWnd, m_topbar && m_topbar->IsShown() ? m_topbar->GetHandle() : nullptr, target);
    };
    // The main frame owns the one native move loop on this GUI thread. Emit a
    // bounded summary, not one synchronous log write per mouse/window message.
    struct DragSample {
        bool active {false}; wxSize size; int dpi {0}; unsigned positions {0}, paints {0};
        std::chrono::steady_clock::time_point started;
        std::uint64_t snapshots {0};
        unsigned messages {0}, slow_messages {0}, slowest_message {0};
        double max_message_ms {0};
    };
    static thread_local DragSample drag;
    if (m_redesign_shell_active && ui_redesign_drag_trace_enabled()) {
        if (nMsg==WM_ENTERSIZEMOVE) drag={true,GetClientSize(),GetDPI().x,0,0,std::chrono::steady_clock::now(),redesign_restore_snapshot_count()};
        if (drag.active && nMsg==WM_WINDOWPOSCHANGED) ++drag.positions;
        if (drag.active && nMsg==WM_PAINT) ++drag.paints;
        if (drag.active && nMsg==WM_EXITSIZEMOVE) {
            BOOST_LOG_TRIVIAL(info) << "[UiWindowMotion] kind="
                << (drag.size==GetClientSize() && drag.dpi==GetDPI().x ? "move" : "resize_or_dpi")
                << " positions=" << drag.positions << " paints=" << drag.paints
                << " messages=" << drag.messages << " slow_messages=" << drag.slow_messages
                << " max_message_ms=" << drag.max_message_ms << " slowest_message=" << drag.slowest_message
                << " snapshot_requests=" << redesign_restore_snapshot_count()-drag.snapshots << " elapsed_ms="
                << std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-drag.started).count();
            drag.active=false;
        }
    }
    struct MessageSample {
        DragSample& drag;
        WXUINT message;
        bool measure;
        std::chrono::steady_clock::time_point started {std::chrono::steady_clock::now()};
        ~MessageSample() {
            if (!measure) return;
            const auto elapsed = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
            ++drag.messages;
            if (elapsed>50.) ++drag.slow_messages;
            if (elapsed>drag.max_message_ms) { drag.max_message_ms=elapsed; drag.slowest_message=message; }
        }
    } message_sample {drag,nMsg,drag.active};
    /* When we have a custom titlebar in the window, we don't need the non-client area of a normal window
     * to be painted. In order to achieve this, we handle the "WM_NCCALCSIZE" which is responsible for the
     * size of non-client area of a window and set the return value to 0. Also we have to tell the
     * application to not paint this area on activate and deactivation events so we also handle
     * "WM_NCACTIVATE" message. */
    switch (nMsg) {
    case WM_ENTERSIZEMOVE:
        // Native movement preserves client dimensions and pixels. It must not
        // synchronously read back every image/control or a GL front buffer.
        break;
    case WM_PRINT:
        if (custom_caption) {
            const auto result = wxFrame::MSWWindowProc(nMsg, wParam, lParam & ~PRF_NONCLIENT);
            if (wParam && (lParam & PRF_NONCLIENT) &&
                (!(lParam & PRF_CHECKVISIBLE) || ::IsWindowVisible(hWnd)))
                paint_border(reinterpret_cast<HDC>(wParam));
            return result;
        }
        break;
    case WM_NCPAINT:
    case theme_draw_frame:
        if (custom_caption) {
            paint_border();
            return 0;
        }
        break;
    case theme_draw_caption:
        if (custom_caption) return 0;
        break;
    case WM_PRINTCLIENT:
        if (m_redesign_shell_active && wParam) {
            MSWPrintChild(reinterpret_cast<WXHDC>(wParam), this);
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        if (m_redesign_shell_active && wParam) {
            MSWPrintChild(reinterpret_cast<WXHDC>(wParam), this);
            return 1;
        }
        break;
    case WM_NCACTIVATE: {
        /* Returning 0 from this message disable the window from receiving activate events which is not
        desirable. However When a visual style is not active (?) for this window, "lParam" is a handle to an
        optional update region for the nonclient area of the window. If this parameter is set to -1,
        DefWindowProc does not repaint the nonclient area to reflect the state change. */
        if (custom_caption) {
            paint_border();
            return TRUE;
        }
        lParam = -1;
        break;
    }
    case WM_NCCALCSIZE:
        if (lParam && (wParam || custom_caption)) {
            RECT& client = wParam ? reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam)->rgrc[0]
                                  : *reinterpret_cast<RECT*>(lParam);
            const auto border = main_frame_sizing_border(hWnd, custom_caption ? GetDPI().x : 0);
            client.left -= border.left;
            client.right -= border.right;
            client.top += ::IsZoomed(hWnd) ? -border.top : 1;
            client.bottom -= border.bottom;
            return 0;
        }
        break;

    case WM_WINDOWPOSCHANGING:
        if (m_redesign_shell && lParam) {
            const auto flags = reinterpret_cast<const WINDOWPOS*>(lParam)->flags;
            if (!(flags & SWP_NOMOVE) || !(flags & SWP_NOSIZE) || (flags & SWP_HIDEWINDOW))
                m_redesign_shell->cancel_page_fade();
        }
        break;
    case WM_NCLBUTTONDOWN:
    case WM_EXITSIZEMOVE:
    case WM_WINDOWPOSCHANGED:
    case WM_SIZE:
    case WM_PAINT:
        break;

    case WM_NCHITTEST: {
        const auto begin = std::chrono::steady_clock::now();
        const int screen_x = static_cast<int>(static_cast<short>(LOWORD(lParam)));
        const int screen_y = static_cast<int>(static_cast<short>(HIWORD(lParam)));
        WXLRESULT result = 0;
        if (IsMaximized()) {
            result = HTCAPTION;
        } else if (m_topbar != nullptr) {
            // Use the coordinates supplied by Windows. Calling wxGetMousePosition()
            // here can synchronously query the desktop input state while Windows is
            // beginning a move, which makes this path a suspect for drag latency.
            const wxPoint mouse_pos(screen_x, screen_y);
            if (m_topbar->GetScreenRect().GetBottom() >= mouse_pos.y) {
                const auto border = main_frame_sizing_border(hWnd, custom_caption ? GetDPI().x : 0);
                const wxPoint client_pos = this->ScreenToClient(mouse_pos);
                const bool on_top_border = client_pos.y <= -border.top;
                if (client_pos.x <= -border.left)
                    result = on_top_border ? HTTOPLEFT : HTLEFT;
                else if (client_pos.x >= GetClientSize().x - border.right)
                    result = on_top_border ? HTTOPRIGHT : HTRIGHT;
                else
                    result = on_top_border ? HTTOP : HTCAPTION;
            }
        }
        if (ui_redesign_drag_trace_enabled()) {
            const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - begin).count();
            if (elapsed_us>50000) BOOST_LOG_TRIVIAL(info) << "[UiRedesignDrag][MainFrame] WM_NCHITTEST"
                                     << " screen=" << screen_x << "," << screen_y
                                     << " result=" << static_cast<long long>(result)
                                     << " elapsed_us=" << elapsed_us;
        }
        if (result != 0)
            return result;
        break;
    }

    case WM_GETMINMAXINFO: {
        auto mmi = (MINMAXINFO*) lParam;
        HandleGetMinMaxInfo(mmi);
        AdjustWorkingAreaForAutoHide(hWnd, mmi);
        return 0;
    }
    }
    return wxFrame::MSWWindowProc(nMsg, wParam, lParam);
}

#endif

void MainFrame::update_layout()
{
    auto restore_to_creation = [this]() {
        auto clean_sizer = [](wxSizer* sizer) {
            while (!sizer->GetChildren().IsEmpty()) {
                sizer->Detach(0);
            }
        };

        // On Linux m_plater needs to be removed from m_tabpanel before to reparent it
        int plater_page_id = m_tabpanel->FindPage(m_plater);
        if (plater_page_id != wxNOT_FOUND)
            m_tabpanel->RemovePage(plater_page_id);

        if (m_plater->GetParent() != this)
            m_plater->Reparent(this);

        if (m_tabpanel->GetParent() != this)
            m_tabpanel->Reparent(this);

        plater_page_id = (m_plater_page != nullptr) ? m_tabpanel->FindPage(m_plater_page) : wxNOT_FOUND;
        if (plater_page_id != wxNOT_FOUND) {
            m_tabpanel->DeletePage(plater_page_id);
            m_plater_page = nullptr;
        }

        clean_sizer(m_main_sizer);
        clean_sizer(m_settings_dialog.GetSizer());

        if (m_settings_dialog.IsShown())
            m_settings_dialog.Close();

        m_tabpanel->Hide();
        m_plater->Hide();

        Layout();
    };

    // The redesign shell owns the visible workspace once selected. Keep the
    // legacy notebook and Plater alive as migration hosts, but do not expose
    // them or allow a layout refresh to switch back to them.
    if (m_redesign_shell_requested && wxGetApp().is_editor()) {
        // Detach any notebook page before the shell reparents the native Plater.
        if (m_redesign_shell == nullptr || m_tabpanel->FindPage(m_plater) != wxNOT_FOUND)
            restore_to_creation();
        if (m_ai_feature_host != nullptr)
            m_ai_feature_host->initialize_model_generation_for_shell();
        if (m_redesign_shell == nullptr) {
            m_redesign_shell = new RedesignShell(
                this, m_ai_feature_host != nullptr ? m_ai_feature_host->model_generation_host() : nullptr,
                m_plater, m_ai_feature_host != nullptr ? m_ai_feature_host->text_feature_host() : nullptr);
            if (m_ai_feature_host != nullptr)
                m_ai_feature_host->set_service_status_handler([this](AIServiceStatus status) {
                    if (m_redesign_shell != nullptr)
                        m_redesign_shell->set_service_status(status);
                });
        }
        m_redesign_shell_active = true;
#ifndef __APPLE__
        if (m_topbar) m_topbar->ShowHonorBranding(true);
#endif
        m_redesign_shell->Show();
        m_tabpanel->Hide();
        m_plater->Hide();
        m_main_sizer->Add(m_redesign_shell, 1, wxEXPAND);
        m_redesign_shell->refresh_workflow_layout();
        Layout();
        return;
    }

    //BBS GUI refactor: remove unused layout new/dlg
    //ESettingsLayout layout = wxGetApp().is_gcode_viewer() ? ESettingsLayout::GCodeViewer : ESettingsLayout::Old;
    ESettingsLayout layout =  ESettingsLayout::Old;

    if (m_layout == layout)
        return;

    wxBusyCursor busy;

    wxWindowUpdateLocker no_updates;
    if (IsShownOnScreen())
        no_updates.Lock(this);

    // Remove old settings
    if (m_layout != ESettingsLayout::Unknown)
        restore_to_creation();

    ESettingsLayout old_layout = m_layout;
    m_layout = layout;

    // From the very beginning the Print settings should be selected
    //m_last_selected_tab = m_layout == ESettingsLayout::Dlg ? TAB_ID_HOME : TAB_ID_PREPARE;
    m_last_selected_tab = TAB_ID_PREPARE;

    // Set new settings
    switch (m_layout)
    {
    case ESettingsLayout::Old:
    {
        m_plater->Reparent(m_tabpanel);
        int anchor_idx = m_tabpanel->FindPageByName(TAB_ID_GENERATE_3D);
        if (anchor_idx == wxNOT_FOUND)
            anchor_idx = m_tabpanel->FindPageByName(TAB_ID_HOME);
        size_t prepare_pos = (anchor_idx == wxNOT_FOUND) ? 0 : static_cast<size_t>(anchor_idx) + 1;
#ifdef SLIC3R_CAD
        if (m_design_page != nullptr) {
            m_design_page->Reparent(m_tabpanel);
            m_tabpanel->InsertPage(prepare_pos++, TAB_ID_DESIGN, m_design_page, _L("Design"), "tab_design_active");
        }
#endif
        m_tabpanel->InsertPage(prepare_pos, TAB_ID_PREPARE, m_plater, _L("Prepare"), "tab_3d_active");
        m_tabpanel->InsertPage(prepare_pos + 1, TAB_ID_PREVIEW, m_plater, _L("Preview"), "tab_preview_active");
        m_main_sizer->Add(m_tabpanel, 1, wxEXPAND | wxTOP, 0);

        m_tabpanel->Bind(wxCUSTOMEVT_NOTEBOOK_SEL_CHANGED, [this](wxCommandEvent& evt)
        {
            // jump to 3deditor under preview_only mode
            if (evt.GetId() == m_tabpanel->FindPageByName(TAB_ID_PREPARE)) {
                Sidebar& sidebar = GUI::wxGetApp().sidebar();
                if (sidebar.need_auto_sync_after_connect_printer()) {
                    sidebar.set_need_auto_sync_after_connect_printer(false);
                    sidebar.sync_extruder_list();
                }

                m_plater->update(true);

                if (!preview_only_hint())
                    return;
            }
            evt.Skip();
        });

        m_plater->Show();
        m_tabpanel->Show();

        break;
    }
    case ESettingsLayout::GCodeViewer:
    {
        m_main_sizer->Add(m_plater, 1, wxEXPAND);
        //BBS: add bed exclude area
        m_plater->set_bed_shape({{0.0, 0.0}, {200.0, 0.0}, {200.0, 200.0}, {0.0, 200.0}}, {}, {}, 0.0, {}, {}, {}, {}, true);
        m_plater->get_collapse_toolbar().set_enabled(false);
        m_plater->enable_sidebar(false);
        m_plater->Show();
        break;
    }
    default:
        break;
    }

    //BBS GUI refactor: remove unused layout new/dlg
//#ifdef __APPLE__
//    // Using SetMinSize() on Mac messes up the window position in some cases
//    // cf. https://groups.google.com/forum/#!topic/wx-users/yUKPBBfXWO0
//    // So, if we haven't possibility to set MinSize() for the MainFrame,
//    // set the MinSize() as a half of regular  for the m_plater and m_tabpanel, when settings layout is in slNew mode
//    // Otherwise, MainFrame will be maximized by height
//    if (m_layout == ESettingsLayout::New) {
//        wxSize size = wxGetApp().get_min_size();
//        size.SetHeight(int(0.5 * size.GetHeight()));
//        m_plater->SetMinSize(size);
//        m_tabpanel->SetMinSize(size);
//    }
//#endif

#ifdef __APPLE__
    m_plater->sidebar().change_top_border_for_mode_sizer(m_layout != ESettingsLayout::Old);
#endif

    Layout();
}

#ifdef __WXMSW__
void MainFrame::request_external_model_import(const std::vector<boost::filesystem::path>& files)
{
    if (files.size() > 1) {
        wxMessageBox(_L("请一次导入一个模型文件"), _L("导入模型"), wxOK | wxICON_INFORMATION, this);
        return;
    }
    if (!files.empty()) {
        const auto& file = files.front();
        const auto filename = into_u8(from_path(file));
        if (is_gcode_file(filename) || is_gcode_3mf(filename)) {
            select_tab(TAB_ID_PREPARE);
            if (is_gcode_3mf(filename))
                m_plater->load_project(from_path(file), "<loadall>");
            else
                m_plater->load_gcode(from_path(file));
            return;
        }
        if (!is_external_model_file(filename)) {
            wxMessageBox(_L("无法读取这个模型文件。"), _L("导入未完成"), wxOK | wxICON_ERROR, this);
            return;
        }
    }

    if (!m_redesign_shell_active) show_redesign_shell(true);
    if (auto* host = m_ai_feature_host ? m_ai_feature_host->model_generation_host() : nullptr)
        host->request_external_model_import(files.empty() ? boost::filesystem::path{} : files.front());
}
#endif

bool MainFrame::settings_printer_switch_blocked() const
{
    return m_redesign_shell && m_redesign_shell->settings_printer_switch_blocked();
}

void MainFrame::settings_printer_switch_applied()
{
    if (m_redesign_shell)
        m_redesign_shell->settings_printer_switch_applied();
}

void MainFrame::show_redesign_shell(bool show)
{
    if (!show && m_redesign_shell_active) {
        BOOST_LOG_TRIVIAL(warning) << "[UiRedesign] refusing request to return from the redesign shell to the legacy workspace";
        return;
    }

    m_redesign_shell_requested = show;
    if (m_loaded)
        update_layout();
}

void MainFrame::SetTitle(const wxString& title)
{
    const wxString legacy_suffix = " - OrcaSlicer";
    DPIFrame::SetTitle(title.EndsWith(legacy_suffix)
        ? title.Left(title.length() - legacy_suffix.length()) + " - " + SLIC3R_APP_NAME : title);
}

wxString MainFrame::selected_tab_id() const
{
    if (m_redesign_shell_active && m_redesign_shell != nullptr)
        return m_redesign_shell->active_tab_id();
    if (m_tabpanel != nullptr)
        return m_tabpanel->GetSelectedPageName();
    return wxString();
}

void MainFrame::focus_workspace_navigation()
{
    if (m_redesign_shell_active && m_redesign_shell != nullptr) {
        m_redesign_shell->SetFocus();
        return;
    }
    if (m_tabpanel != nullptr)
        m_tabpanel->SetFocus();
}

void MainFrame::set_workspace_enabled(bool enabled)
{
    if (m_redesign_shell_active && m_redesign_shell != nullptr) {
        m_redesign_shell->Enable(enabled);
#ifdef __WXMSW__
        if (enabled && !IsIconized() && IsShownOnScreen()) {
            // The startup cover has just been hidden. Commit the exposed
            // client surfaces before returning to the Windows message loop.
            constexpr UINT redraw = RDW_INVALIDATE | RDW_NOERASE | RDW_ALLCHILDREN | RDW_UPDATENOW;
            ::RedrawWindow(m_topbar->GetHandle(), nullptr, nullptr, redraw);
            ::RedrawWindow(m_redesign_shell->GetHandle(), nullptr, nullptr, redraw);
            ::GdiFlush();
        }
#endif
    } else if (m_tabpanel != nullptr)
        m_tabpanel->Enable(enabled);
}

void MainFrame::jump_to_monitor_hms()
{
    if (m_redesign_shell_active) { select_tab(TAB_ID_MONITOR); return; }
    jump_to_monitor();
    if (MonitorPanel* monitor = MonitorPanel::ensure()) monitor->jump_to_HMS();
}

void MainFrame::jump_to_monitor_upgrade()
{
    if (m_redesign_shell_active) { select_tab(TAB_ID_MONITOR); return; }
    jump_to_monitor();
    if (MonitorPanel* monitor = MonitorPanel::ensure()) monitor->jump_to_Upgrade();
}

void MainFrame::jump_to_monitor_live_view()
{
    if (m_redesign_shell_active) { select_tab(TAB_ID_MONITOR); return; }
    jump_to_monitor();
    if (MonitorPanel* monitor = MonitorPanel::ensure()) monitor->jump_to_LiveView();
}

void MainFrame::jump_to_monitor_rack()
{
    if (m_redesign_shell_active) { select_tab(TAB_ID_MONITOR); return; }
    jump_to_monitor();
    if (MonitorPanel* monitor = MonitorPanel::ensure()) monitor->jump_to_Rack();
}

void MainFrame::jump_to_monitor_playback(const std::string& dev_id)
{
    jump_to_monitor(dev_id);
    if (!m_redesign_shell_active)
        if (MonitorPanel* monitor = MonitorPanel::ensure()) monitor->jump_to_LiveView();
}

void MainFrame::select_monitor_status(const std::string& dev_id)
{
    select_device(dev_id);
    select_tab(TAB_ID_MONITOR);
    if (!m_redesign_shell_active)
        if (MonitorPanel* monitor = MonitorPanel::ensure())
            monitor->get_tabpanel()->ChangeSelection(MonitorPanel::PT_STATUS);
}

void MainFrame::jump_to_monitor_media()
{
    if (m_redesign_shell_active) {
        if (m_redesign_shell != nullptr) m_redesign_shell->show_printer_media();
        return;
    }
    jump_to_monitor();
    if (MonitorPanel* monitor = MonitorPanel::ensure())
        monitor->get_tabpanel()->ChangeSelection(MonitorPanel::PT_MEDIA);
}

void MainFrame::notify_hms_read(const wxString& error_code)
{
    MonitorPanel* monitor = MonitorPanel::if_built();
    if (m_redesign_shell_active || monitor == nullptr)
        return;
    wxCommandEvent event(EVT_ALREADY_READ_HMS);
    event.SetString(error_code);
    wxPostEvent(monitor, event);
}

void MainFrame::refresh_device_surface()
{
    if (m_redesign_shell_active) {
        if (m_redesign_shell != nullptr) m_redesign_shell->refresh_printer_state();
        return;
    }
    if (MonitorPanel* monitor = MonitorPanel::if_built()) {
        monitor->update_network_version_footer();
        monitor->set_default();
    }
}

void MainFrame::select_device(const std::string& dev_id)
{
    if (dev_id.empty())
        return;
    if (m_redesign_shell_active) {
        if (auto* manager = wxGetApp().getDeviceManager())
            manager->set_selected_machine(dev_id);
        return;
    }
    if (MonitorPanel* monitor = MonitorPanel::if_built())
        monitor->select_machine(dev_id);
    else if (auto* manager = wxGetApp().getDeviceManager())
        manager->set_selected_machine(dev_id);
}

void MainFrame::update_monitor_error(MachineObject* obj)
{
    MonitorPanel* monitor = MonitorPanel::if_built();
    if (m_redesign_shell_active || monitor == nullptr)
        return;
    StatusPanel* status_panel = monitor->get_status_panel();
    if (status_panel != nullptr) {
        status_panel->obj = obj;
        status_panel->update_error_message();
    }
}

void MainFrame::layout_device_surface()
{
    if (m_redesign_shell_active) {
        if (m_redesign_shell != nullptr) m_redesign_shell->Layout();
        return;
    }
    if (MonitorPanel* monitor = MonitorPanel::if_built())
        monitor->Layout();
}

void MainFrame::notify_calibration_job_finished(int tab_index, const wxString& payload)
{
    select_tab(TAB_ID_CALIBRATION);
    if (m_redesign_shell_active)
        return;
    CalibrationPanel* calibration = CalibrationPanel::ensure();
    if (calibration == nullptr)
        return;
    auto* page = static_cast<CalibrationWizard*>(calibration->get_tabpanel()->GetPage(tab_index));
    if (page == nullptr)
        return;
    wxCommandEvent event(EVT_CALIBRATION_JOB_FINISHED);
    event.SetString(payload);
    event.SetEventObject(page);
    wxPostEvent(page, event);
}

void MainFrame::update_print_error_info(int code, const std::string& message, const std::string& extra)
{
    CalibrationPanel* calibration = CalibrationPanel::if_built();
    if (m_redesign_shell_active || calibration == nullptr)
        return;
    calibration->update_print_error_info(code, message, extra);
}

void MainFrame::register_ai_assistant()
{
    if (m_plater != nullptr && m_view_menu != nullptr) {
        m_plater->enable_ai_assistant();
        append_menu_check_item(
            m_view_menu, wxID_ANY, _L("高级参数助手"), _L("打开高级参数问答工具。"),
            [this](wxCommandEvent&) { m_plater->show_ai_assistant(!m_plater->is_ai_assistant_shown()); }, this,
            [this]() { return is_prepare_or_preview_tab(); },
            [this]() { return m_plater->is_ai_assistant_shown(); }, this);
    }
}

bool MainFrame::is_prepare_or_preview_tab() const
{
    const wxString tab = selected_tab_id();
    if (m_redesign_shell_active && !m_redesign_shell->native_workspace_visible())
        return false;
    return tab == TAB_ID_PREPARE || tab == TAB_ID_PREVIEW;
}

bool MainFrame::route_legacy_command_to_redesign(const char *command, const wxString &tab_id)
{
    if (!m_redesign_shell_active)
        return false;
    const bool import_model = std::strcmp(command, "Ctrl+I") == 0 || std::strcmp(command, "Import model") == 0;
#ifdef __WXMSW__
    // The shared import entry restores the current page on cancel or failure.
    if (import_model) return false;
#endif
    if (m_redesign_shell && m_redesign_shell->owns_model_workflow() &&
        (std::strcmp(command, "Ctrl+O") == 0 || std::strcmp(command, "Open Project") == 0 ||
         std::strcmp(command, "Ctrl+N") == 0 || std::strcmp(command, "New Project") == 0 ||
         std::strcmp(command, "Ctrl+S") == 0 || std::strcmp(command, "Ctrl+Shift+S") == 0 ||
         import_model || std::strcmp(command, "Import Zip Archive") == 0)) {
        if (!m_plater || m_plater->is_background_process_slicing()) return true;
        return !m_redesign_shell->navigate_to_tab(TAB_ID_PREPARE);
    }
    if (m_redesign_shell && m_redesign_shell->native_slicing_visible() && tab_id != TAB_ID_MONITOR)
        return false;
    if (is_prepare_or_preview_tab() && tab_id != TAB_ID_MONITOR &&
        std::strcmp(command, "Ctrl+Shift+G") != 0 && std::strcmp(command, "Print button") != 0 &&
        std::strcmp(command, "Ctrl+P") != 0)
        return false;

    BOOST_LOG_TRIVIAL(warning) << "[UiRedesign] routed legacy command to redesign shell: " << command;
    select_tab(tab_id.empty() ? TAB_ID_PROJECT : tab_id);
    return true;
}

void MainFrame::select_tab(wxPanel* panel)
{
    if (!panel)
        return;

    if (m_redesign_shell_active) {
        // Legacy callers still pass panel pointers. Resolve them to semantic
        // routes without looking them up in the hidden legacy notebook.
        wxString route;
        if (panel == m_param_panel || panel == m_plater)
            route = selected_tab_id() == TAB_ID_PREVIEW ? TAB_ID_PREVIEW : TAB_ID_PREPARE;
        else if (panel == m_monitor_page || panel == m_printer_view_page ||
                 panel == MonitorPanel::if_built() || panel == PrinterWebView::if_built())
            route = TAB_ID_MONITOR;
        else if (panel == m_multi_machine_page || panel == MultiMachinePage::if_built())
            route = TAB_ID_MULTI_DEVICE;
        else if (panel == m_calibration_page || panel == CalibrationPanel::if_built())
            route = TAB_ID_CALIBRATION;
        else if (panel == m_project_page || panel == ProjectPanel::if_built())
            route = TAB_ID_PROJECT;

        if (!route.empty())
            select_tab(route);
        else
            BOOST_LOG_TRIVIAL(warning) << "[UiRedesign] ignored legacy panel route while redesign shell is active";
        return;
    }

    if (panel == m_param_panel) {
        panel = m_plater;
    } else if (dynamic_cast<ParamsPanel*>(panel)) {
        wxGetApp().params_dialog()->Popup();
        return;
    }
    // Not panel->GetName(): Prepare and Preview share the single m_plater window, so the
    // window has no one correct name. The slot -> id lookup is the only correct resolution.
    int page_idx = m_tabpanel->FindPage(panel);
    wxString page_name = (page_idx == wxNOT_FOUND) ? wxString() : m_tabpanel->GetPageName(static_cast<size_t>(page_idx));
    if (page_name == TAB_ID_PREPARE && m_tabpanel->GetSelectedPageName() == TAB_ID_PREVIEW)
        return;
    //BBS GUI refactor: remove unused layout new/dlg
    /*if (page_idx != wxNOT_FOUND && m_layout == ESettingsLayout::Dlg)
        page_idx++;*/
    select_tab(page_name);
}

void MainFrame::select_tab(const wxString& id/* = wxString()*/)
{
    if (m_redesign_shell_active && m_redesign_shell != nullptr) {
        const wxString requested = id.empty() ? m_redesign_shell->active_tab_id() : id;
        if (!m_redesign_shell->navigate_to_tab(requested))
            BOOST_LOG_TRIVIAL(warning) << "[UiRedesign] failed to navigate to tab " << requested;
        return;
    }

    //bool tabpanel_was_hidden = false;

    // Controls on page are created on active page of active tab now.
    // We should select/activate tab before its showing to avoid an UI-flickering
    auto select = [this, id](bool was_hidden) {
        // when id is empty, it means we should show the last selected tab
        //BBS GUI refactor: remove unused layout new/dlg
        //size_t new_selection = tab == (size_t)(-1) ? m_last_selected_tab : (m_layout == ESettingsLayout::Dlg && tab != 0) ? tab - 1 : tab;
        wxString new_selection = id.empty() ? m_last_selected_tab : id;

        if (m_tabpanel->GetSelectedPageName() != new_selection)
            m_tabpanel->SelectPageByName(new_selection);
#ifdef _MSW_DARK_MODE
        /*if (wxGetApp().tabs_as_menu()) {
            if (Tab* cur_tab = dynamic_cast<Tab*>(m_tabpanel->GetPage(new_selection)))
                update_marker_for_tabs_menu((m_layout == ESettingsLayout::Old ? m_menubar : m_settings_dialog.menubar()), cur_tab->title(), m_layout == ESettingsLayout::Old);
            else if (tab == 0 && m_layout == ESettingsLayout::Old)
                m_plater->get_current_canvas3D()->render();
        }*/
#endif
        // Intentionally `id`, not `new_selection`: the fallback-to-last-tab path must not
        // trigger this render even when the last selected tab was Prepare.
        if (id == TAB_ID_PREPARE && m_layout == ESettingsLayout::Old)
            m_plater->canvas3D()->render();
        else if (was_hidden) {
            Tab* cur_tab = dynamic_cast<Tab*>(m_tabpanel->GetPageByName(new_selection));
            if (cur_tab)
                cur_tab->OnActivate();
        }
    };

    select(false);
}

bool MainFrame::get_enable_slice_status()
{
    bool enable = true;

    bool on_slicing = m_plater->is_background_process_slicing();
    if (on_slicing || m_plater->is_empty_project()) {
        BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << ": on slicing or empty project, return false directly!";
        return false;
    }
    else if  (m_plater->only_gcode_mode() || m_plater->using_exported_file()) {
        BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(": in gcode/exported 3mf mode, return false directly!");
        return false;
    }

    PartPlateList &part_plate_list = m_plater->get_partplate_list();
    PartPlate *current_plate = part_plate_list.get_curr_plate();

    if (m_slice_select == eSliceAll)
    {
        /*if (part_plate_list.is_all_slice_results_valid())
        {
            enable = false;
        }
        else if (!part_plate_list.is_all_plates_ready_for_slice())
        {
            enable = false;
        }*/
        //always enable slice_all button
        enable = true;
    }
    else if (m_slice_select == eSlicePlate)
    {
        if (current_plate->is_slice_result_valid())
        {
            enable = false;
        }
        else if (!current_plate->can_slice() || !current_plate->has_printable_instances())
        {
            enable = false;
        }
    }

    // A mixed filament whose components were deleted, or whose components disagree in type,
    // cannot be resolved at slicing time. Block the slice until the user fixes it.
    if (enable && m_plater->sidebar().has_broken_mixed_filament())
        enable = false;

    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(": m_slice_select %1%, enable= %2% ")%m_slice_select %enable;
    return enable;
}

bool MainFrame::get_enable_print_status()
{
    bool enable = true;

    PartPlateList &part_plate_list = m_plater->get_partplate_list();
    PartPlate *current_plate = part_plate_list.get_curr_plate();
    bool is_all_plates = wxGetApp().plater()->get_preview_canvas3D()->is_all_plates_selected();
    if (m_print_select == ePrintAll)
    {
        if (!part_plate_list.is_all_slice_results_ready_for_print())
        {
            enable = false;
        }
    }
    else if (m_print_select == ePrintPlate)
    {
        if (!current_plate->is_slice_result_ready_for_print())
        {
            enable = false;
        }
        enable = enable && !is_all_plates;
    }
    else if (m_print_select == eExportGcode)
    {
        if (!current_plate->is_slice_result_valid())
        {
            enable = false;
        }
        enable = enable && !is_all_plates;
    }
    else if (m_print_select == eSendGcode)
    {
        if (!current_plate->is_slice_result_valid())
            enable = false;
        if (!can_send_gcode())
            enable = false;
        enable = enable && !is_all_plates;
    }
    else if (m_print_select == eUploadGcode)
    {
        if (!current_plate->is_slice_result_valid())
            enable = false;
        if (!can_send_gcode())
            enable = false;
        enable = enable && !is_all_plates;
    }
    else if (m_print_select == eExportSlicedFile)
    {
        if (!current_plate->is_slice_result_ready_for_export())
        {
            enable = false;
        }
        enable = enable && !is_all_plates;
	}
	else if (m_print_select == eSendToPrinter)
	{
		if (!current_plate->is_slice_result_ready_for_print())
		{
			enable = false;
		}
        enable = enable && !is_all_plates;
	}
    else if (m_print_select == eSendToPrinterAll)
    {
        if (!part_plate_list.is_all_slice_results_ready_for_print())
        {
            enable = false;
        }
    }
    else if (m_print_select == eExportAllSlicedFile)
    {
        if (!part_plate_list.is_all_slice_result_ready_for_export())
        {
            enable = false;
        }
    }
    else if (m_print_select == ePrintMultiMachine)
    {
        if (!current_plate->is_slice_result_ready_for_print())
        {
            enable = false;
        }
        enable = enable && !is_all_plates;
    }

    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(": m_print_select %1%, enable= %2% ")%m_print_select %enable;

    return enable;
}

void MainFrame::update_slice_print_status(SlicePrintEventType event, bool can_slice, bool can_print)
{
    bool enable_print = true, enable_slice = true;

    if (!can_slice)
    {
        if (m_slice_select == eSlicePlate)
            enable_slice = false;
    }
    if (!can_print)
        enable_print = false;


    //process print logic
    if (enable_print)
    {
        enable_print = get_enable_print_status();
    }

    //process slice logic
    if (enable_slice)
    {
        enable_slice = get_enable_slice_status();
    }

    bool old_slice_status = m_slice_btn->IsEnabled();

    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(" m_slice_select %1%: can_slice= %2%, can_print %3%, enable_slice %4%, enable_print %5% ")%m_slice_select % can_slice %can_print %enable_slice %enable_print;
    m_print_btn->Enable(enable_print);
    m_slice_btn->Enable(enable_slice);
    m_slice_enable = enable_slice;
    m_print_enable = enable_print;

    if (!old_slice_status && enable_slice)
        m_plater->reset_check_status();

    if (wxGetApp().mainframe)
        wxGetApp().plater()->update_title_dirty_status();
}

void MainFrame::bind_workspace_shortcuts()
{
    this->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent &evt) {
#ifdef __APPLE__
        if (evt.CmdDown() && (evt.GetKeyCode() == 'H')) {
            //call parent_menu hide behavior
            return;}
        if (evt.CmdDown() && (!evt.ShiftDown()) && (evt.GetKeyCode() == 'M')) {
            this->Iconize();
            return;
        }
        if (evt.CmdDown() && evt.GetKeyCode() == 'Q') { wxPostEvent(this, wxCloseEvent(wxEVT_CLOSE_WINDOW)); return;}
        if (evt.CmdDown() && evt.RawControlDown() && evt.GetKeyCode() == 'F') {
            EnableFullScreenView(true);
            if (IsFullScreen()) {
                ShowFullScreen(false);
            } else {
                ShowFullScreen(true);
            }
            return;}
#endif
        if (evt.CmdDown() && evt.GetKeyCode() == 'R') {
            if (m_redesign_shell_active && m_redesign_shell && m_redesign_shell->native_workspace_visible()) {
                m_redesign_shell->start_slicing_from_workspace();
                return;
            }
            if (m_slice_enable) {
                if (m_redesign_shell_active) {
                    // Preview is currently a migration host. Keep the shortcut in
                    // the new shell instead of invoking the hidden legacy Plater.
                    BOOST_LOG_TRIVIAL(warning) << "[UiRedesign] Ctrl+R ignored legacy slice event while redesign shell is active";
                    select_tab(TAB_ID_PREVIEW);
                } else {
                    wxGetApp().plater()->update(true, true);
                    wxPostEvent(m_plater, SimpleEvent(EVT_GLTOOLBAR_SLICE_PLATE));
                    m_tabpanel->SelectPageByName(TAB_ID_PREVIEW);
                }
            }
            return;
        }
        if (evt.CmdDown() && evt.ShiftDown() && evt.GetKeyCode() == 'G') {
            if (route_legacy_command_to_redesign("Ctrl+Shift+G", TAB_ID_PREVIEW))
                return;
            m_plater->apply_background_progress();
            m_print_enable = get_enable_print_status();
            m_print_btn->Enable(m_print_enable);
            if (m_print_enable) {
                if (wxGetApp().preset_bundle->use_bbl_network() || wxGetApp().app_config->get_bool("use_printer_agents"))
                    wxPostEvent(m_plater, SimpleEvent(EVT_GLTOOLBAR_PRINT_PLATE));
                else
                    wxPostEvent(m_plater, SimpleEvent(EVT_GLTOOLBAR_SEND_GCODE));
            }
            evt.Skip();
            return;
        }
        else if (evt.CmdDown() && evt.GetKeyCode() == 'G') {
            if (route_legacy_command_to_redesign("Ctrl+G", TAB_ID_PREVIEW))
                return;
            if (can_export_gcode())
                wxPostEvent(m_plater, SimpleEvent(EVT_GLTOOLBAR_EXPORT_SLICED_FILE));
            evt.Skip();
            return;
        }
        if (evt.CmdDown() && evt.GetKeyCode() == 'J') {
            if (route_legacy_command_to_redesign("Ctrl+J", TAB_ID_MONITOR))
                return;
            m_printhost_queue_dlg->Show();
            return;
        }
        if (evt.CmdDown() && evt.GetKeyCode() == 'N') {
            if (route_legacy_command_to_redesign("Ctrl+N", TAB_ID_PROJECT))
                return;
            m_plater->new_project();
            return;
        }
        if (evt.CmdDown() && evt.GetKeyCode() == 'O') {
            if (route_legacy_command_to_redesign("Ctrl+O", TAB_ID_PROJECT))
                return;
            m_plater->load_project();
            return;
        }
        if (evt.CmdDown() && evt.ShiftDown() && evt.GetKeyCode() == 'S') {
            if (route_legacy_command_to_redesign("Ctrl+Shift+S", TAB_ID_PROJECT))
                return;
            if (can_save_as()) m_plater->save_project(true);
            return;
        }
        else if (evt.CmdDown() && evt.GetKeyCode() == 'S') {
            if (route_legacy_command_to_redesign("Ctrl+S", TAB_ID_PROJECT))
                return;
            if (can_save()) m_plater->save_project();
            return;
        }
        if (evt.CmdDown() && evt.GetKeyCode() == 'F') {
            if (route_legacy_command_to_redesign("Ctrl+F", TAB_ID_PROJECT))
                return;
            if (m_plater && is_prepare_or_preview_tab()) {
                m_plater->sidebar().can_search();
            }
        }
#ifdef __APPLE__
        if (evt.CmdDown() && evt.GetKeyCode() == ',')
#else
        if (evt.CmdDown() && evt.GetKeyCode() == 'P')
#endif
        {
            if (route_legacy_command_to_redesign("Ctrl+P"))
                return;
            // Orca: Use GUI_App::open_preferences instead of direct call so windows associations are updated on exit
            wxGetApp().open_preferences();
            plater()->get_current_canvas3D()->force_set_focus();
            return;
        }

        if (evt.CmdDown() && evt.GetKeyCode() == 'I' && !evt.ShiftDown()) {
            if (route_legacy_command_to_redesign("Ctrl+I", TAB_ID_PROJECT))
                return;
            if (!can_add_models()) return;
            if (m_plater) { m_plater->add_file(); }
            return;
        }
#ifndef __APPLE__
        // The native topbar has no edit accelerators. Forward edit shortcuts when the canvas
        // loses focus while leaving text fields and the object sidebar in control of their keys.
        if (m_plater && is_prepare_or_preview_tab() &&
            (!m_redesign_shell_active || (m_redesign_shell && m_redesign_shell->native_workspace_visible()))) {
            const KeyChord chord = KeyChord::from_event(evt);
            const auto shortcut = wxGetApp().shortcuts().lookup(ShortcutContext::Plater, chord);
            if (shortcut == Shortcut::Cut || shortcut == Shortcut::Copy || shortcut == Shortcut::Paste ||
                shortcut == Shortcut::DeleteSelected) {
                GLCanvas3D* canvas = m_plater->get_current_canvas3D();
                wxWindow* focus = wxWindow::FindFocus();
                if (canvas && focus && wxGetTopLevelParent(focus) == this &&
                    !focus_is_text_field(focus) && !m_plater->sidebar().IsDescendant(focus) &&
                    canvas->handle_forwarded_shortcut(chord, evt.IsAutoRepeat()))
                    return;
            }
        }
#endif
        evt.Skip();
    });

}

MainFrame::~MainFrame()
{
    // Member-owned hosts are destroyed before wxWidgets destroys child windows.
    if (m_redesign_shell != nullptr)
        m_redesign_shell->disconnect_model_generation_host();
}

void MainFrame::init_close_controller()
{
    m_close_controller = std::make_unique<Presentation::WindowCloseController>(*this,
        [this] { return !m_plater || m_plater->request_printer_transfer_shutdown(); },
        [this] { return !m_plater || m_plater->poll_printer_transfer_shutdown(); },
        [] { MarkdownTip::ExitTip(); wxGetApp().set_closing(true); });
    m_close_controller->set_confirmations({
        [this] { return !m_plater->get_view3D_canvas3D()->get_gizmos_manager().is_in_editing_mode(true); },
        [this] {
            const auto check = [](bool yes) {
                return yes || wxGetApp().check_and_save_current_preset_changes(_L("Closing application"),
                    _L("Closing Application while some presets are modified."));
            };
            return m_plater->close_with_confirm(check) != wxID_CANCEL;
        },
        [] { return wxGetApp().check_print_host_queue(); }
    });
}
