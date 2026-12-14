#include "PrinterWorkspace.hpp"
#include "PrinterTransferDialogStyle.hpp"
#include "RedesignWidgets.hpp"
#include "slic3r/GUI/Widgets/Button.hpp"
#include "RedesignMessageDialog.hpp"
#include "RedesignSettingsDialog.hpp"
#include "../GUI_App.hpp"
#include "../DeviceManager.hpp"
#include "../DeviceCore/DevManager.h"
#include "../MediaPlayCtrl.h"
#include "../WebMediaController.hpp"
#include "../Widgets/WebView.hpp"
#include "../wxMediaCtrl3.h"
#include "../../Utils/NetworkAgent.hpp"
#include "../../Utils/HonorForgePrinterAgent.hpp"
#include "../../Utils/NetworkAgentFactory.hpp"
#include "../Printer/PrinterFileSystem.h"
#include "../wxExtensions.hpp"
#include "libslic3r/Utils.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <sstream>
#include <boost/lexical_cast.hpp>
#include <boost/make_shared.hpp>
#include <wx/dcbuffer.h>
#include <wx/dir.h>
#include <wx/dialog.h>
#include <wx/dirdlg.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/graphics.h>
#include <wx/menu.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/utils.h>
#include <wx/weakref.h>
#include <wx/webview.h>
#include <wx/wupdlock.h>

namespace Slic3r::GUI {
namespace {

wxString text(const char* value) { return wxString::FromUTF8(value); }
wxString text(const std::string& value) { return wxString::FromUTF8(value); }

wxColour surface_colour(wxWindow* parent)
{
    if (auto* rounded = dynamic_cast<RoundedPanel*>(parent)) return rounded->face_colour();
    return parent->GetBackgroundColour();
}

wxStaticText* label(wxWindow* parent, const wxString& value, int points = 11, bool secondary = false)
{
    auto* result = new wxStaticText(parent, wxID_ANY, value, wxDefaultPosition, wxDefaultSize,
                                    wxST_NO_AUTORESIZE | wxST_ELLIPSIZE_END);
    result->SetBackgroundColour(surface_colour(parent));
    RedesignTheme::style_text(result, secondary ? RedesignTheme::secondary_text_colour() :
                              RedesignTheme::primary_text_colour(), points);
    return result;
}

template<class Control>
void update_label(Control* control, const wxString& value)
{
    if (control->GetLabel() != value) control->SetLabel(value);
}

void update_tooltip(wxWindow* control, const wxString& value)
{
    if (control->GetToolTipText() != value) control->SetToolTip(value);
}

void update_enabled(wxWindow* control, bool value)
{
    if (control->IsThisEnabled() != value) control->Enable(value);
}

bool update_visibility(wxWindow* control, bool value)
{
    return control->IsShown() != value && control->Show(value);
}

wxString phase_label(PrinterTaskPhase phase)
{
    switch (phase) {
    case PrinterTaskPhase::Idle: return text("等待打印");
    case PrinterTaskPhase::Preparing: return text("正在准备打印");
    case PrinterTaskPhase::Printing: return text("正在打印");
    case PrinterTaskPhase::Paused: return text("打印已暂停");
    case PrinterTaskPhase::Complete: return text("打印完成");
    case PrinterTaskPhase::Failed: return text("打印已停止或失败");
    case PrinterTaskPhase::Unknown: return text("等待设备状态");
    }
    return {};
}

wxString work_status_label(PrinterTaskPhase phase)
{
    switch (phase) {
    case PrinterTaskPhase::Idle: return text("空闲");
    case PrinterTaskPhase::Preparing: return text("准备中");
    case PrinterTaskPhase::Printing: return text("打印中");
    case PrinterTaskPhase::Paused: return text("已暂停");
    case PrinterTaskPhase::Complete: return text("已完成");
    case PrinterTaskPhase::Failed: return text("已停止或失败");
    case PrinterTaskPhase::Unknown: return text("状态未知");
    }
    return text("状态未知");
}

wxString temperature_value_label(const std::optional<int>& value)
{
    if (!value)
        return "--";
    return wxString::Format("%d ", *value) + wxUniChar(0x00B0) + "C";
}

wxString temperature_target_label(const std::optional<int>& target)
{
    return target ? text("设定 ") + temperature_value_label(target) : text("设定 --");
}

std::pair<wxString, wxString> remaining_time_labels(const std::optional<int>& seconds)
{
    if (!seconds)
        return {"--", text("设备未上报")};
    const int minutes = std::max(0, *seconds) / 60 + (*seconds % 60 != 0);
    if (minutes < 60)
        return {wxString::Format(text("%d 分钟"), minutes), text("剩余时间")};
    return {wxString::Format(text("%d 小时"), minutes / 60),
            wxString::Format(text("%d 分钟"), minutes % 60)};
}

std::string path_component(const std::string& value)
{
    // Device ids must not become paths or mingle another device's captures.
    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    for (unsigned char c : value) { result += hex[c >> 4]; result += hex[c & 15]; }
    return result.empty() ? "local" : result;
}

std::string media_scope(const PrinterWorkspaceSnapshot& state)
{
    return state.device_id.empty() ? "profile:" + state.preset_name : "device:" + state.device_id;
}

std::string camera_config_key(const PrinterWorkspaceSnapshot& state)
{
    return "source_" + path_component(state.active_agent_id + ":" + media_scope(state));
}

std::string custom_camera_url(const PrinterWorkspaceSnapshot& state)
{
    return wxGetApp().app_config->get("camera", camera_config_key(state));
}

std::string camera_play_scope(const PrinterWorkspaceSnapshot& state, const std::string& custom_url)
{
    if (!custom_url.empty()) return camera_config_key(state) + ":" + custom_url;
    if (!state.info_ready || !state.has_camera || state.device_id.empty()) return {};
    const auto* agent = wxGetApp().getAgent();
    return camera_config_key(state) + (agent ? ":" + agent->get_local_camera_stream_url() : "");
}

bool video_extension(const wxString& extension)
{
    const auto ext = extension.Lower();
    for (const auto* allowed : {"mp4", "avi", "mkv", "wmv", "3gp", "mov", "webm", "mpg", "mpeg", "m4v"})
        if (ext == allowed) return true;
    return false;
}

constexpr auto printer_discovery_timeout = std::chrono::seconds(10);

const char* discovery_trigger_name(PrinterDiscoveryTrigger trigger)
{
    switch (trigger) {
    case PrinterDiscoveryTrigger::Activation: return "activation";
    case PrinterDiscoveryTrigger::Picker: return "picker";
    case PrinterDiscoveryTrigger::Retry: return "retry";
    }
    return "unknown";
}

const char* discovery_error_name(PrinterDiscoveryError error)
{
    switch (error) {
    case PrinterDiscoveryError::None: return "none";
    case PrinterDiscoveryError::DeviceManagerUnavailable: return "no_device_manager";
    case PrinterDiscoveryError::NetworkAgentUnavailable: return "no_network_agent";
    case PrinterDiscoveryError::PrinterAgentUnavailable: return "no_printer_agent";
    case PrinterDiscoveryError::AgentMismatch: return "agent_mismatch";
    case PrinterDiscoveryError::DiscoveryUnsupported: return "discovery_unsupported";
    case PrinterDiscoveryError::RequestRejected: return "request_rejected";
    case PrinterDiscoveryError::AgentChanged: return "agent_changed";
    case PrinterDiscoveryError::SelectionChanged: return "selection_changed";
    case PrinterDiscoveryError::BackendEmpty: return "backend_empty";
    case PrinterDiscoveryError::NoEligibleInterface: return "no_eligible_interface";
    case PrinterDiscoveryError::AuthenticationRequired: return "authentication_required";
    case PrinterDiscoveryError::ProtocolMismatch: return "protocol_mismatch";
    case PrinterDiscoveryError::BackendNetworkFailure: return "backend_network_failure";
    case PrinterDiscoveryError::BackendTimeout: return "backend_timeout";
    case PrinterDiscoveryError::BackendInternalError: return "backend_internal_error";
    }
    return "unknown";
}

wxString discovery_error_message(PrinterDiscoveryError error)
{
    switch (error) {
    case PrinterDiscoveryError::DeviceManagerUnavailable:
        return text("设备管理器尚未就绪，请稍后重试。");
    case PrinterDiscoveryError::NetworkAgentUnavailable:
        return text("网络组件尚未就绪，请检查网络插件后重试。");
    case PrinterDiscoveryError::PrinterAgentUnavailable:
        return text("当前打印机适配器不可用，请检查打印机预设或网络插件。");
    case PrinterDiscoveryError::AgentMismatch:
        return text("打印机适配器正在切换，请稍后重新发现。");
    case PrinterDiscoveryError::DiscoveryUnsupported:
        return text("当前打印机适配器没有局域网自动发现能力，请选择支持发现的打印机预设。");
    case PrinterDiscoveryError::RequestRejected:
        return text("当前打印机适配器未能启动发现，请检查网络后重试。");
    case PrinterDiscoveryError::AgentChanged:
        return text("发现期间打印机适配器已变化，请重新发现。");
    case PrinterDiscoveryError::SelectionChanged:
        return text("设备列表已变化，未发起连接。请重新发现后选择。");
    case PrinterDiscoveryError::BackendEmpty:
        return text("发现已完成，但没有找到兼容的打印机。请确认打印机已开机并连接同一局域网后重试。");
    case PrinterDiscoveryError::NoEligibleInterface:
        return text("没有可用于局域网发现的 WiFi 或有线网卡。请连接网络后重试。");
    case PrinterDiscoveryError::AuthenticationRequired:
        return text("发现了设备，但设备要求认证。请配置该打印机的 API Key 后重试。");
    case PrinterDiscoveryError::ProtocolMismatch:
        return text("局域网内有设备响应，但不是兼容的 Honor Forge / Moonraker 打印机。");
    case PrinterDiscoveryError::BackendNetworkFailure:
        return text("发现候选设备后无法访问打印机服务。请检查防火墙、打印机端口和 WiFi 隔离设置。");
    case PrinterDiscoveryError::BackendTimeout:
        return text("打印机发现超时。请检查 WiFi、防火墙和打印机网络后重试。");
    case PrinterDiscoveryError::BackendInternalError:
        return text("打印机发现组件发生内部错误，请重试并保留日志。");
    case PrinterDiscoveryError::None:
        break;
    }
    return {};
}

void observe_discovery_backend(PrinterDiscoveryState& state, std::uint64_t request_id,
                               const PrinterDiscoveryBackendStatus& backend)
{
    if (state.phase != PrinterDiscoveryPhase::Discovering || !request_id || backend.request_id != request_id ||
        backend.emitted_count != 0 || (backend.phase != PrinterDiscoveryBackendPhase::Completed &&
                                      backend.phase != PrinterDiscoveryBackendPhase::Failed))
        return;
    switch (backend.result) {
    case PrinterDiscoveryBackendResult::Empty: state.reject(PrinterDiscoveryError::BackendEmpty); break;
    case PrinterDiscoveryBackendResult::NoEligibleInterface: state.reject(PrinterDiscoveryError::NoEligibleInterface); break;
    case PrinterDiscoveryBackendResult::AuthenticationRequired: state.reject(PrinterDiscoveryError::AuthenticationRequired); break;
    case PrinterDiscoveryBackendResult::ProtocolMismatch: state.reject(PrinterDiscoveryError::ProtocolMismatch); break;
    case PrinterDiscoveryBackendResult::NetworkFailure: state.reject(PrinterDiscoveryError::BackendNetworkFailure); break;
    case PrinterDiscoveryBackendResult::Timeout: state.reject(PrinterDiscoveryError::BackendTimeout); break;
    case PrinterDiscoveryBackendResult::InternalError: state.reject(PrinterDiscoveryError::BackendInternalError); break;
    default: break;
    }
}

wxString device_state_label(const PrinterWorkspaceDevice& device)
{
    wxString value;
    switch (printer_device_connection_state(
        device.online, device.connecting, device.connected, device.information_ready)) {
    case PrinterDeviceConnectionState::Ready: value = text("已连接"); break;
    case PrinterDeviceConnectionState::Connected: value = text("已连接，等待设备状态"); break;
    case PrinterDeviceConnectionState::Connecting: value = text("正在连接"); break;
    case PrinterDeviceConnectionState::Available: value = text("已发现，尚未连接"); break;
    case PrinterDeviceConnectionState::Offline: value = text("离线"); break;
    }
    if (device.configured_host_target)
        value += text(" · 已配置 PrintHost");
    return value;
}

std::string discovery_device_ref(const std::string& id)
{
    std::ostringstream output;
    output << std::hex << std::hash<std::string>{}(id);
    return output.str();
}

} // namespace

class PrinterToggle final : public wxPanel
{
public:
    PrinterToggle(wxWindow* parent, const wxString& name, std::function<void(bool)> action)
        : wxPanel(parent, wxID_ANY, wxDefaultPosition, parent->FromDIP(wxSize(42, 24))), m_action(std::move(action))
    {
        SetMinSize(FromDIP(wxSize(42, 24)));
        SetName(name);
        SetLabel(name);
        SetCanFocus(true);
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxAutoBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(surface_colour(GetParent()))); dc.Clear();
            auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
            if (!gc) return;
            const auto size = GetClientSize();
            gc->SetPen(FindFocus() == this ? wxPen(RedesignTheme::accent_colour()) : *wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(!IsEnabled() ? wxColour(63, 63, 67) :
                m_value ? RedesignTheme::accent_colour() : wxColour(76, 76, 81)));
            gc->DrawRoundedRectangle(1, 1, size.x - 2, size.y - 2, size.y / 2.0);
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(IsEnabled() ? *wxWHITE : wxColour(145, 145, 148)));
            const int diameter = size.y - FromDIP(6);
            gc->DrawEllipse(m_value ? size.x - diameter - FromDIP(3) : FromDIP(3), FromDIP(3), diameter, diameter);
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) { if (IsEnabled()) { SetFocus(); m_action(!m_value); } });
        Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& e) {
            if (IsEnabled() && (e.GetKeyCode() == WXK_SPACE || e.GetKeyCode() == WXK_RETURN)) m_action(!m_value);
            else e.Skip();
        });
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& e) { Refresh(); e.Skip(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& e) { Refresh(); e.Skip(); });
    }
    void set_value(bool value) { if (m_value != value) { m_value = value; Refresh(); } }
private:
    bool m_value { false };
    std::function<void(bool)> m_action;
};

class PrinterProgress final : public wxPanel
{
public:
    explicit PrinterProgress(wxWindow* parent)
        : wxPanel(parent, wxID_ANY, wxDefaultPosition, parent->FromDIP(wxSize(92, 92)))
    {
        SetMinSize(FromDIP(wxSize(92, 92)));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        RedesignTheme::style_text(this, RedesignTheme::primary_text_colour(), 12);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxAutoBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(surface_colour(GetParent()))); dc.Clear();
            auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
            if (!gc) return;
            const auto size = GetClientSize();
            const double radius = std::min(size.x, size.y) / 2.0 - FromDIP(5);
            const double cx = size.x / 2.0, cy = size.y / 2.0;
            gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->SetPen(wxPen(wxColour(65, 67, 75), FromDIP(4)));
            gc->DrawEllipse(cx - radius, cy - radius, radius * 2, radius * 2);
            if (m_percent && *m_percent > 0) {
                auto arc = gc->CreatePath();
                constexpr double pi = 3.14159265358979323846;
                arc.AddArc(cx, cy, radius, -pi / 2, -pi / 2 + 2 * pi * *m_percent / 100.0, true);
                gc->SetPen(wxPen(wxColour(26, 108, 255), FromDIP(4))); gc->StrokePath(arc);
            }
            dc.SetFont(GetFont()); dc.SetTextForeground(RedesignTheme::primary_text_colour());
            const wxString value = m_percent ? wxString::Format("%d%%", *m_percent) : "--";
            const auto extent = dc.GetTextExtent(value);
            dc.DrawText(value, (size.x - extent.x) / 2, (size.y - extent.y) / 2);
        });
    }
    void set_value(std::optional<int> percent)
    {
        if (percent != m_percent) { m_percent = percent; SetLabel(percent ? wxString::Format("%d%%", *percent) : "--"); Refresh(); }
    }
private:
    std::optional<int> m_percent;
};

class PrinterImage final : public wxPanel
{
public:
    PrinterImage(wxWindow* parent, const wxString& empty, bool grid = false, int padding = 16)
        : wxPanel(parent), m_empty(empty), m_grid(grid), m_padding(padding)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(RedesignTheme::flow_background_colour());
        SetMinSize(FromDIP(wxSize(160, 160)));
        RedesignTheme::style_text(this, RedesignTheme::secondary_text_colour(), 11);
        Bind(wxEVT_SIZE, [this](wxSizeEvent& e) { m_scaled = {}; Refresh(); e.Skip(); });
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxAutoBufferedPaintDC dc(this); dc.SetBackground(wxBrush(GetBackgroundColour())); dc.Clear();
            const auto size = GetClientSize();
            if (m_grid) {
                dc.SetPen(wxPen(wxColour(63, 63, 70)));
                const int base = size.y * 3 / 4;
                for (int row = 0; row < 7; ++row) {
                    int y = base + row * row * FromDIP(2);
                    dc.DrawLine(size.x / 6, y, size.x * 5 / 6, y);
                }
                for (int column = -6; column <= 6; ++column)
                    dc.DrawLine(size.x / 2 + column * FromDIP(10), base,
                                size.x / 2 + column * FromDIP(38), std::min(size.y, base + FromDIP(75)));
            }
            if (!m_image.IsOk()) {
                dc.SetFont(GetFont()); dc.SetTextForeground(RedesignTheme::secondary_text_colour());
                const auto extent = dc.GetTextExtent(m_empty);
                dc.DrawText(m_empty, std::max(0, (size.x - extent.x) / 2), (size.y - extent.y) / 2); return;
            }
            if (!m_scaled.IsOk()) {
                const double scale = (m_grid ? 0.58 : 1.0) *
                    std::min(double(std::max(1, size.x - FromDIP(m_padding * 2))) / m_image.GetWidth(),
                             double(std::max(1, size.y - FromDIP(m_padding * 2))) / m_image.GetHeight());
                m_scaled = wxBitmap(m_image.Scale(std::max(1, int(m_image.GetWidth() * scale)),
                                                  std::max(1, int(m_image.GetHeight() * scale)), wxIMAGE_QUALITY_HIGH));
            }
            dc.DrawBitmap(m_scaled, (size.x - m_scaled.GetWidth()) / 2, (size.y - m_scaled.GetHeight()) / 2, true);
        });
    }
    void set_image(const wxImage& image) { m_image = image; m_scaled = {}; Refresh(); }
    bool has_image() const { return m_image.IsOk(); }
private:
    wxImage m_image;
    wxBitmap m_scaled;
    wxString m_empty;
    bool m_grid;
    int m_padding;
};

class PrinterDiscoveryDialog final : public wxDialog
{
public:
    PrinterDiscoveryDialog(wxWindow* parent, OrcaPrinterAdapter& adapter, std::uint64_t& sequence,
                           std::unique_ptr<HonorForgePrinterAgent>& honor_discovery)
        : wxDialog(wxGetTopLevelParent(parent), wxID_ANY, {}, wxDefaultPosition, wxDefaultSize,
                   wxBORDER_NONE | wxFRAME_NO_TASKBAR | wxFRAME_FLOAT_ON_PARENT)
        , m_adapter(adapter)
        , m_sequence(sequence)
        , m_honor_discovery(honor_discovery)
        , m_timer(this)
    {
        SetName(text("打印机发现"));
        SetBackgroundColour(RedesignTheme::panel_colour());
        SetMinSize(FromDIP(wxSize(520, 460)));
        SetSize(FromDIP(wxSize(560, 520)));

        auto* root = new wxBoxSizer(wxVERTICAL);
        auto* header = new wxBoxSizer(wxHORIZONTAL);
        auto* title = label(this, text("选择打印机"), 16);
        RedesignTheme::style_medium_text(title, RedesignTheme::primary_text_colour(), 16);
        header->Add(title, 1, wxALIGN_CENTER_VERTICAL);
        m_refresh = new RoundedActionButton(this, {}, false, 36);
        m_refresh->SetMinSize(FromDIP(wxSize(36, 36)));
        m_refresh->SetName(text("重新发现打印机"));
        m_refresh->SetToolTip(text("重新发现打印机"));
        m_refresh->set_icon(create_scaled_bitmap("refresh", m_refresh, 18));
        m_refresh->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            start_discovery(m_state.phase == PrinterDiscoveryPhase::Idle ?
                PrinterDiscoveryTrigger::Picker : PrinterDiscoveryTrigger::Retry);
        });
        header->Add(m_refresh, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(12));
        root->Add(header, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(20));

        m_status = label(this, {}, 10, true);
        root->Add(m_status, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(20));

        m_scroll = new wxScrolledWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                        wxVSCROLL | wxBORDER_NONE);
        m_scroll->SetBackgroundColour(RedesignTheme::panel_colour());
        m_scroll->SetScrollRate(0, FromDIP(12));
        m_items = new wxBoxSizer(wxVERTICAL);
        m_scroll->SetSizer(m_items);
        root->Add(m_scroll, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(20));

        auto* footer = new wxBoxSizer(wxHORIZONTAL);
        m_retry = new RoundedActionButton(this, text("重试"), false, 40);
        m_retry->SetMinSize(FromDIP(wxSize(112, 40)));
        m_retry->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { start_discovery(PrinterDiscoveryTrigger::Retry); });
        footer->Add(m_retry, 0, wxALIGN_CENTER_VERTICAL); m_retry->Hide();
        footer->AddStretchSpacer();
        auto* close = new RoundedActionButton(this, text("关闭"), false, 40);
        close->SetMinSize(FromDIP(wxSize(112, 40)));
        close->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });
        footer->Add(close, 0, wxALIGN_CENTER_VERTICAL);
        root->Add(footer, 0, wxEXPAND | wxALL, FromDIP(20));
        SetSizer(root);

        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { poll(); }, m_timer.GetId());
        Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
            if (event.GetKeyCode() == WXK_ESCAPE) EndModal(wxID_CANCEL);
            else event.Skip();
        });
        m_timer.Start(500);
        start_discovery(PrinterDiscoveryTrigger::Picker);
        CentreOnParent();
    }

    ~PrinterDiscoveryDialog() override
    {
        m_timer.Stop();
        cancel_honor_discovery();
    }

    const std::string& switch_target() const { return m_switch_target; }
    const std::function<bool()>& project_scope() const { return m_project_current; }

private:
    void cancel_honor_discovery()
    {
        if (m_honor_request_id)
            m_honor_discovery->start_discovery(false, false);
        m_honor_request_id = 0;
        m_honor_state = {};
    }

    void start_discovery(PrinterDiscoveryTrigger trigger)
    {
        cancel_honor_discovery();
        m_project_current = m_adapter.capture_discovery_scope();
        const auto result = m_adapter.request_discovery();
        m_state.begin(++m_sequence, trigger, result.agent_id, result.device_count);
        m_started_at = std::chrono::steady_clock::now();
        m_backend_request_id = result.backend_request_id;
        BOOST_LOG_TRIVIAL(info) << "[PrinterDiscovery] request_started request=" << m_state.request_id
                                << " trigger=" << discovery_trigger_name(trigger)
                                << " agent=" << (result.agent_id.empty() ? "none" : result.agent_id)
                                << " before_count=" << result.device_count
                                << " backend_request=" << result.backend_request_id;
        if (!result.accepted) {
            m_state.reject(result.error);
            BOOST_LOG_TRIVIAL(warning) << "[PrinterDiscovery] request_rejected request=" << m_state.request_id
                                       << " reason=" << discovery_error_name(result.error);
        } else {
            BOOST_LOG_TRIVIAL(info) << "[PrinterDiscovery] request_accepted request=" << m_state.request_id
                                    << " agent=" << result.agent_id;
        }
        if (m_project_current && m_adapter.active_agent_id() != HONOR_FORGE_PRINTER_AGENT_ID) {
            m_honor_state.begin(m_state.request_id, trigger, HONOR_FORGE_PRINTER_AGENT_ID, 0);
            if (!m_honor_discovery)
                m_honor_discovery = std::make_unique<HonorForgePrinterAgent>(data_dir());
            m_honor_request_id = m_honor_discovery->start_read_only_discovery();
            if (!m_honor_request_id)
                m_honor_state.reject(PrinterDiscoveryError::RequestRejected);
        }
        m_signature.clear();
        poll();
    }

    std::vector<PrinterWorkspaceDevice> current_devices() const
    {
        auto devices = m_adapter.devices();
        const auto current_agent = m_adapter.active_agent_id();
        devices.erase(std::remove_if(devices.begin(), devices.end(), [&](const auto& device) {
            return !printer_discovery_device_matches(m_state.agent_id, current_agent, device.agent_id);
        }), devices.end());
        return devices;
    }

    HonorForgePrinterAgent::DiscoverySnapshot honor_snapshot() const
    {
        if (m_honor_request_id) {
            auto scan = m_honor_discovery->discovery_snapshot();
            if (scan.status.request_id == m_honor_request_id)
                return scan;
        }
        return {};
    }

    void poll()
    {
        if (m_project_current && !m_project_current()) {
            cancel_honor_discovery();
            m_state.reject(PrinterDiscoveryError::SelectionChanged);
            rebuild_devices({});
            update_status(0);
            return;
        }
        auto devices = current_devices();
        const auto current_agent = m_adapter.active_agent_id();
        const auto previous_phase = m_state.phase;
        const size_t previous_count = m_state.current_count;
        const size_t discovered_count = static_cast<size_t>(std::count_if(devices.begin(), devices.end(), [](const auto& device) {
            return device.discovered_on_network;
        }));
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - m_started_at);
        m_state.observe(current_agent, discovered_count, elapsed, printer_discovery_timeout);
        observe_discovery_backend(m_state, m_backend_request_id, m_adapter.discovery_status());
        if (previous_count != discovered_count) {
            size_t online = 0, connecting = 0, connected = 0;
            for (const auto& device : devices) {
                online += device.online ? 1 : 0;
                connecting += device.connecting ? 1 : 0;
                connected += device.connected ? 1 : 0;
            }
            BOOST_LOG_TRIVIAL(info) << "[PrinterDiscovery] inventory_changed request=" << m_state.request_id
                                    << " before_count=" << previous_count
                                    << " after_count=" << discovered_count
                                    << " online=" << online << " connecting=" << connecting
                                    << " connected=" << connected;
        }
        if (m_state.phase != previous_phase) {
            if (m_state.phase == PrinterDiscoveryPhase::DevicesAvailable) {
                BOOST_LOG_TRIVIAL(info) << "[PrinterDiscovery] request_finished request=" << m_state.request_id
                                        << " outcome=devices_available after_count=" << discovered_count
                                        << " elapsed_ms=" << elapsed.count();
            } else if (m_state.phase == PrinterDiscoveryPhase::TimedOut) {
                BOOST_LOG_TRIVIAL(warning) << "[PrinterDiscovery] request_finished request=" << m_state.request_id
                                           << " outcome=timeout after_count=" << discovered_count
                                           << " elapsed_ms=" << elapsed.count();
            } else if (m_state.phase == PrinterDiscoveryPhase::Failed) {
                BOOST_LOG_TRIVIAL(warning) << "[PrinterDiscovery] request_finished request=" << m_state.request_id
                                           << " outcome=failed reason=" << discovery_error_name(m_state.error)
                                           << " elapsed_ms=" << elapsed.count();
            }
        }
        const auto honor = honor_snapshot();
        observe_discovery_backend(m_honor_state, m_honor_request_id, honor.status);
        m_honor_state.observe(HONOR_FORGE_PRINTER_AGENT_ID, honor.devices.size(), elapsed, printer_discovery_timeout);
        for (const auto& discovered : honor.devices) {
            if (std::none_of(devices.begin(), devices.end(), [&](const auto& device) {
                return device.agent_id == HONOR_FORGE_PRINTER_AGENT_ID && device.id == discovered.id;
            })) {
                PrinterWorkspaceDevice device;
                device.id = discovered.id;
                device.name = discovered.name;
                device.address = discovered.address;
                device.agent_id = HONOR_FORGE_PRINTER_AGENT_ID;
                device.online = true;
                device.discovered_on_network = true;
                devices.push_back(std::move(device));
            }
        }
        rebuild_devices(devices);
        update_status(devices.size(), honor.status.phase == PrinterDiscoveryBackendPhase::Running &&
                                      elapsed < printer_discovery_timeout);
    }

    void update_status(size_t count, bool honor_running = false)
    {
        wxString status;
        wxColour colour = RedesignTheme::secondary_text_colour();
        const bool searching = m_state.phase == PrinterDiscoveryPhase::Discovering ||
            m_honor_state.phase == PrinterDiscoveryPhase::Discovering || honor_running;
        const auto& preferred = m_honor_state.phase == PrinterDiscoveryPhase::Idle ? m_state : m_honor_state;
        const auto phase = searching ? PrinterDiscoveryPhase::Discovering :
            count != 0 ? PrinterDiscoveryPhase::DevicesAvailable : preferred.phase;
        switch (phase) {
        case PrinterDiscoveryPhase::Idle:
            status = text("准备发现打印机");
            break;
        case PrinterDiscoveryPhase::Discovering:
            status = count == 0 ? text("正在发现局域网打印机… 当前设备列表为空") :
                                  wxString::Format(text("正在刷新… 当前共 %zu 台设备"), count);
            break;
        case PrinterDiscoveryPhase::DevicesAvailable:
            status = wxString::Format(text("当前共 %zu 台设备，可随时重新发现"), count);
            break;
        case PrinterDiscoveryPhase::Failed:
            status = discovery_error_message(preferred.error);
            colour = wxColour(255, 172, 100);
            break;
        case PrinterDiscoveryPhase::TimedOut:
            status = text("等待发现结果超时，当前仍无设备。请检查 WiFi、防火墙和打印机网络后重试。");
            colour = wxColour(255, 172, 100);
            break;
        }
        m_status->SetLabel(status);
        m_status->SetForegroundColour(colour);
        m_status->Wrap(std::max(FromDIP(320), GetClientSize().x - FromDIP(40)));
        m_retry->Show(phase == PrinterDiscoveryPhase::Failed || phase == PrinterDiscoveryPhase::TimedOut);
        Layout();
    }

    std::string device_signature(const std::vector<PrinterWorkspaceDevice>& devices) const
    {
        std::ostringstream signature;
        for (const auto& device : devices)
            signature << device.id << ':' << device.name << ':' << device.address << ':' << device.agent_id << ':'
                      << device.online << device.connecting << device.connected
                      << device.information_ready << device.selected << device.configured_host_target
                      << device.discovered_on_network << ';';
        return signature.str();
    }

    void rebuild_devices(const std::vector<PrinterWorkspaceDevice>& devices)
    {
        const auto signature = device_signature(devices);
        if (signature == m_signature) return;
        m_signature = signature;
        m_scroll->Freeze();
        m_items->Clear(true);
        if (devices.empty()) {
            auto* empty = label(m_scroll, text("当前设备列表为空"), 11, true);
            m_items->Add(empty, 0, wxEXPAND | wxTOP | wxBOTTOM, FromDIP(24));
        }
        for (const auto& device : devices) {
            auto* card = new RoundedPanel(m_scroll, FromDIP(wxSize(-1, 72)),
                                          RedesignTheme::control_colour(), RedesignTheme::panel_colour(), 8);
            card->SetMinSize(FromDIP(wxSize(-1, 72)));
            auto* row = new wxBoxSizer(wxHORIZONTAL);
            auto* details = new wxBoxSizer(wxVERTICAL);
            const std::string display_name = printer_device_display_name(device.name, device.address);
            wxString name = display_name.empty() ? text("未命名打印机") : text(display_name);
            if (device.selected) name += text("（已选择）");
            details->Add(label(card, name, 11), 0, wxEXPAND | wxBOTTOM, FromDIP(6));
            auto* state = label(card, device_state_label(device), 9, true);
            const auto connection = printer_device_connection_state(
                device.online, device.connecting, device.connected, device.information_ready);
            if (connection == PrinterDeviceConnectionState::Ready)
                state->SetForegroundColour(wxColour(56, 204, 150));
            else if (connection == PrinterDeviceConnectionState::Connecting)
                state->SetForegroundColour(RedesignTheme::accent_colour());
            details->Add(state, 0, wxEXPAND);
            row->Add(details, 1, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(16));
            const bool needs_preset = device.agent_id == HONOR_FORGE_PRINTER_AGENT_ID && !m_adapter.honor_forge_preset_active();
            const bool ready_selected = !needs_preset && device.selected && connection == PrinterDeviceConnectionState::Ready;
            auto* select = new RoundedActionButton(card, needs_preset ? text("切换配置") :
                ready_selected ? text("已选择") : device.selected ? text("重新连接") : text("选择"),
                !ready_selected, 34);
            select->SetMinSize(FromDIP(wxSize(100, 34)));
            select->Enable(!ready_selected);
            select->Bind(wxEVT_BUTTON, [this, target = device.id, agent = device.agent_id,
                                        request = m_state.request_id](wxCommandEvent&) {
                if (request == m_state.request_id)
                    select_device(target, agent);
            });
            row->Add(select, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, FromDIP(16));
            card->SetSizer(row);
            m_items->Add(card, 0, wxEXPAND | wxBOTTOM, FromDIP(10));
        }
        m_scroll->Layout();
        m_scroll->FitInside();
        m_scroll->Thaw();
    }

    void select_device(const std::string& target, const std::string& agent)
    {
        if (!m_project_current || !m_project_current()) {
            poll();
            return;
        }
        const auto before = current_devices();
        const bool live = std::any_of(before.begin(), before.end(), [&](const auto& device) {
            return device.id == target && device.agent_id == agent;
        });
        if (agent == HONOR_FORGE_PRINTER_AGENT_ID && !m_adapter.honor_forge_preset_active()) {
            const auto scan = honor_snapshot();
            if (live || std::any_of(scan.devices.begin(), scan.devices.end(),
                        [&](const auto& device) { return device.id == target; })) {
                m_switch_target = target;
                EndModal(wxID_OK);
                return;
            }
        }
        BOOST_LOG_TRIVIAL(info) << "[PrinterDiscovery] selection_requested request=" << m_state.request_id
                                << " device_ref=" << discovery_device_ref(target)
                                << " present=" << live;
        if (!live || !m_adapter.select_device(target)) {
            BOOST_LOG_TRIVIAL(warning) << "[PrinterDiscovery] selection_result request=" << m_state.request_id
                                       << " device_ref=" << discovery_device_ref(target)
                                       << " accepted=false";
            m_state.reject(PrinterDiscoveryError::SelectionChanged);
            m_signature.clear();
            poll();
            return;
        }
        const auto after = m_adapter.devices();
        const auto selected = std::find_if(after.begin(), after.end(), [&](const auto& device) {
            return device.id == target;
        });
        BOOST_LOG_TRIVIAL(info) << "[PrinterDiscovery] selection_result request=" << m_state.request_id
                                << " device_ref=" << discovery_device_ref(target)
                                << " accepted=true connecting=" << (selected != after.end() && selected->connecting)
                                << " connected=" << (selected != after.end() && selected->connected);
        EndModal(wxID_OK);
    }

    OrcaPrinterAdapter& m_adapter;
    std::uint64_t& m_sequence;
    std::unique_ptr<HonorForgePrinterAgent>& m_honor_discovery;
    std::uint64_t m_backend_request_id {0};
    std::uint64_t m_honor_request_id {0};
    PrinterDiscoveryState m_state;
    PrinterDiscoveryState m_honor_state;
    std::function<bool()> m_project_current;
    std::string m_switch_target;
    std::chrono::steady_clock::time_point m_started_at {std::chrono::steady_clock::now()};
    wxTimer m_timer;
    wxStaticText* m_status {nullptr};
    wxScrolledWindow* m_scroll {nullptr};
    wxBoxSizer* m_items {nullptr};
    RoundedActionButton* m_refresh {nullptr};
    RoundedActionButton* m_retry {nullptr};
    std::string m_signature;
};

PrinterWorkspace::PrinterWorkspace(wxWindow* parent, Plater* plater)
    : wxPanel(parent), m_adapter(plater), m_timer(this)
{
    SetBackgroundColour(RedesignTheme::flow_background_colour());
    prepare_redesign_restore_background(this);
    build_workspace();
    Bind(wxEVT_TIMER, [this](wxTimerEvent&) { if (!m_destroying) refresh_state(); });
    Bind(wxEVT_WEBREQUEST_STATE, &PrinterWorkspace::on_snapshot_request_state, this);
    Bind(wxEVT_SIZE, [this](wxSizeEvent& event) { update_compact_layout(); event.Skip(); });
}

PrinterWorkspace::~PrinterWorkspace()
{
    m_destroying = true;
    m_active = false;
    m_timer.Stop();
    Unbind(wxEVT_WEBREQUEST_STATE, &PrinterWorkspace::on_snapshot_request_state, this);
    cancel_snapshot_request();
    disconnect_media();
    // MediaPlayCtrl borrows both renderers and owns a worker; destroy it first.
    delete m_media_play; m_media_play = nullptr;
    m_web_media_controller.reset();
    delete m_camera_view; m_camera_view = nullptr;
    delete m_media_ctrl; m_media_ctrl = nullptr;
}

void PrinterWorkspace::build_workspace()
{
    using namespace RedesignTheme;
    auto* root = new wxBoxSizer(wxHORIZONTAL);
    m_settings = new RoundedPanel(this, FromDIP(wxSize(344, -1)), panel_colour(), flow_background_colour(), 12);
    m_settings->SetMinSize(FromDIP(wxSize(344, -1)));
    auto* settings = new wxBoxSizer(wxVERTICAL);
    m_settings_scroll = new wxScrolledWindow(m_settings, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);
    m_settings_scroll->SetBackgroundColour(panel_colour());
    prepare_redesign_restore_background(m_settings_scroll, true);
    m_settings_scroll->SetScrollRate(0, FromDIP(12));
    auto* sections = new wxBoxSizer(wxVERTICAL);
    m_prepare = new wxPanel(m_settings_scroll); m_prepare->SetBackgroundColour(panel_colour());
    prepare_redesign_restore_background(m_prepare);
    auto* prepare = new wxBoxSizer(wxVERTICAL);
    m_preview_back = new RoundedActionButton(m_prepare, text("返回切片"), false, 40);
    m_preview_back->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_return_to_preview) m_return_to_preview();
    });
    prepare->Add(m_preview_back, 0, wxEXPAND | wxBOTTOM, FromDIP(16));
    m_preview_back->Hide();
    auto* printer_header = new wxBoxSizer(wxHORIZONTAL);
    printer_header->Add(label(m_prepare, text("打印机"), 14), 1, wxALIGN_CENTER_VERTICAL);
    m_printer_refresh = new RoundedActionButton(m_prepare, {}, false, 32);
    m_printer_refresh->SetMinSize(FromDIP(wxSize(32, 32)));
    m_printer_refresh->SetName(text("重新发现打印机"));
    m_printer_refresh->SetToolTip(text("重新发现打印机"));
    m_printer_refresh->set_icon(create_scaled_bitmap("refresh", m_printer_refresh, 16));
    m_printer_refresh->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { choose_printer(); });
    printer_header->Add(m_printer_refresh, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(12));
    prepare->Add(printer_header, 0, wxEXPAND | wxBOTTOM, FromDIP(12));
    m_printer_choice = new RoundedActionButton(m_prepare, text("选择打印机"), false, 56);
    m_printer_choice->set_alignment(wxALIGN_LEFT);
    style_medium_text(m_printer_choice, primary_text_colour(), 14);
    m_printer_choice->set_icon(create_scaled_bitmap("redesign_print_arrow", m_printer_choice, 20));
    m_printer_choice->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { choose_printer(); });
    prepare->Add(m_printer_choice, 0, wxEXPAND | wxBOTTOM, FromDIP(8));
    m_device_status = label(m_prepare, text("请选择已连接的打印机"), 12);
    prepare->Add(m_device_status, 0, wxEXPAND | wxBOTTOM, FromDIP(20));
    prepare->Add(label(m_prepare, text("关键信息"), 14), 0, wxEXPAND | wxBOTTOM, FromDIP(12));
    auto* options = new RoundedPanel(m_prepare, wxDefaultSize, control_colour(), panel_colour(), 12);
    auto* rows = new wxBoxSizer(wxVERTICAL);
    for (int i = 0; i < 2; ++i) {
        auto* row = new wxBoxSizer(wxHORIZONTAL);
        row->Add(label(options, i == 0 ? "G-code" : text("预计打印时间"), 9, true), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(12));
        auto* value = label(options, "--", 9, true);
        if (i == 0) m_gcode = value; else m_estimate = value;
        row->Add(value, 1, wxALIGN_CENTER_VERTICAL);
        rows->Add(row, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(16));
    }
    rows->AddSpacer(FromDIP(16)); options->SetSizer(rows);
    prepare->Add(options, 0, wxEXPAND | wxBOTTOM, FromDIP(24));
    prepare->Add(label(m_prepare, text("视频截图"), 14), 0, wxEXPAND | wxBOTTOM, FromDIP(12));
    auto* media = new RoundedActionButton(m_prepare, text("录制视频与截图"), false, 48);
    media->set_alignment(wxALIGN_LEFT);
    style_text(media, primary_text_colour(), 12);
    media->set_icon(create_scaled_bitmap("redesign_print_arrow", media, 20));
    media->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { show_media(); });
    prepare->Add(media, 0, wxEXPAND | wxBOTTOM, FromDIP(12));
    auto* live = new RoundedActionButton(m_prepare, text("实时监控"), false, 40);
    live->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { show_monitor(); });
    prepare->Add(live, 0, wxEXPAND);
    m_prepare_back = new RoundedActionButton(m_prepare, text("返回打印准备"), false, 40);
    m_prepare_back->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { show_prepare(); });
    prepare->Add(m_prepare_back, 0, wxEXPAND | wxTOP, FromDIP(12)); m_prepare_back->Hide();
    m_prepare->SetSizer(prepare);
    sections->Add(m_prepare, 0, wxEXPAND);

    m_monitor = new wxPanel(m_settings_scroll); m_monitor->SetBackgroundColour(panel_colour());
    prepare_redesign_restore_background(m_monitor);
    auto* monitor = new wxBoxSizer(wxVERTICAL);
    monitor->Add(label(m_monitor, text("智能监控"), 14), 0, wxEXPAND | wxBOTTOM, FromDIP(20));
    auto* metrics = new RoundedPanel(m_monitor, wxDefaultSize, control_colour(), panel_colour(), 12);
    auto* metric_rows = new wxBoxSizer(wxVERTICAL);
    m_progress = new PrinterProgress(metrics);
    metric_rows->Add(m_progress, 0, wxALIGN_CENTER | wxTOP | wxBOTTOM, FromDIP(20));
    auto* telemetry = new wxBoxSizer(wxHORIZONTAL);
    const std::array<wxString, 3> headings { text("喷头"), text("热床"), text("剩余时间") };
    for (size_t i = 0; i < headings.size(); ++i) {
        auto* column = new wxBoxSizer(wxVERTICAL);
        column->Add(label(metrics, headings[i], 12, true), 0, wxALIGN_CENTER | wxBOTTOM, FromDIP(12));
        m_telemetry[i] = new wxStaticText(metrics, wxID_ANY, "--", wxDefaultPosition,
                                          wxDefaultSize,
                                          wxALIGN_CENTER_HORIZONTAL | wxST_NO_AUTORESIZE);
        m_telemetry[i]->SetMinSize(wxSize(-1, FromDIP(28)));
        m_telemetry[i]->SetBackgroundColour(surface_colour(metrics));
        RedesignTheme::style_text(m_telemetry[i], RedesignTheme::primary_text_colour(), 18);
        column->Add(m_telemetry[i], 0, wxEXPAND | wxBOTTOM, FromDIP(4));
        m_telemetry_details[i] = new wxStaticText(metrics, wxID_ANY, {}, wxDefaultPosition,
                                                  wxDefaultSize,
                                                  wxALIGN_CENTER_HORIZONTAL | wxST_NO_AUTORESIZE);
        m_telemetry_details[i]->SetMinSize(wxSize(-1, FromDIP(18)));
        m_telemetry_details[i]->SetBackgroundColour(surface_colour(metrics));
        RedesignTheme::style_text(m_telemetry_details[i], RedesignTheme::secondary_text_colour(), 9);
        column->Add(m_telemetry_details[i], 0, wxEXPAND);
        telemetry->Add(column, 1, wxEXPAND);
    }
    metric_rows->Add(telemetry, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(16));
    m_task_status = label(metrics, text("等待设备状态"), 9, true);
    metric_rows->Add(m_task_status, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(16));
    metrics->SetSizer(metric_rows);
    monitor->Add(metrics, 0, wxEXPAND | wxBOTTOM, FromDIP(20));
    auto* health = new RoundedPanel(m_monitor, wxDefaultSize, control_colour(), panel_colour(), 12);
    auto* health_rows = new wxBoxSizer(wxVERTICAL);
    const std::array<wxString, 2> health_headings { text("设备告警"), text("耗材余量") };
    for (size_t i = 0; i < health_headings.size(); ++i) {
        auto* row = new wxBoxSizer(wxHORIZONTAL);
        row->Add(label(health, health_headings[i], 12), 1, wxALIGN_CENTER_VERTICAL);
        m_health_status[i] = label(health, text("未上报"), 9, true);
        m_health_status[i]->SetMinSize(FromDIP(wxSize(68, -1)));
        row->Add(m_health_status[i], 0, wxALIGN_CENTER_VERTICAL);
        health_rows->Add(row, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(16));
        m_health_details[i] = label(health, text("未上报"), 9, true);
        health_rows->Add(m_health_details[i], 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(16));
    }
    health_rows->AddSpacer(FromDIP(16)); health->SetSizer(health_rows);
    monitor->Add(health, 0, wxEXPAND | wxBOTTOM, FromDIP(16));
    m_device_print_options = new RoundedPanel(m_monitor, wxDefaultSize, control_colour(), panel_colour(), 12);
    auto* device_options = new wxBoxSizer(wxVERTICAL);
    device_options->Add(label(m_device_print_options, text("设备打印选项"), 12), 0, wxEXPAND | wxALL, FromDIP(16));
    auto* detection_row = new wxBoxSizer(wxHORIZONTAL);
    detection_row->Add(label(m_device_print_options, text("AI 失败预警"), 11), 1, wxALIGN_CENTER_VERTICAL);
    m_detection_option = new PrinterToggle(m_device_print_options, text("AI 失败预警"),
        [this](bool value) { request_detection(value); });
    detection_row->Add(m_detection_option, 0, wxALIGN_CENTER_VERTICAL);
    device_options->Add(detection_row, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(16));
    m_detection_status = label(m_device_print_options, text("等待设备确认"), 9, true);
    device_options->Add(m_detection_status, 0, wxEXPAND | wxALL, FromDIP(16));
    m_device_print_options->SetSizer(device_options);
    monitor->Add(m_device_print_options, 0, wxEXPAND | wxBOTTOM, FromDIP(16));
    m_device_print_options->Hide();
    auto* back = new RoundedActionButton(m_monitor, text("打印机设置与媒体"), false, 40);
    back->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { set_view(View::Media); });
    monitor->Add(back, 0, wxEXPAND);
    m_monitor->SetSizer(monitor);
    sections->Add(m_monitor, 0, wxEXPAND); m_monitor->Hide();
    m_settings_scroll->SetSizer(sections);
    settings->Add(m_settings_scroll, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(21));
    m_error = label(m_settings, {}, 9, true);
    m_error->SetForegroundColour(wxColour(255, 172, 100)); m_error->Hide();
    settings->Add(m_error, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(21));
    m_start = new RoundedActionButton(m_settings, text("开始打印"), true, 48);
    style_medium_text(m_start, wxColour(20, 20, 20), 14);
    m_start->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { request_start(); });
    settings->Add(m_start, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(16));
    m_pause = new RoundedActionButton(m_settings, text("暂停打印"), false, 48);
    style_medium_text(m_pause, primary_text_colour(), 14);
    m_pause->set_secondary_face(wxColour(80, 80, 84));
    m_pause->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        request_task_action(m_state.phase == PrinterTaskPhase::Paused ? PrinterTaskAction::Resume : PrinterTaskAction::Pause);
    });
    settings->Add(m_pause, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(16)); m_pause->Hide();
    m_stop = new RoundedActionButton(m_settings, text("停止打印"), true, 48);
    style_medium_text(m_stop, wxColour(20, 20, 20), 14);
    m_stop->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { request_task_action(PrinterTaskAction::Stop); });
    settings->Add(m_stop, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(16)); m_stop->Hide();
    settings->AddSpacer(FromDIP(16));
    m_settings->SetSizer(settings);
    root->Add(m_settings, 0, wxEXPAND | wxRIGHT, FromDIP(12));

    m_stage = new wxPanel(this); m_stage->SetBackgroundColour(flow_background_colour());
    prepare_redesign_restore_background(m_stage);
    auto* stage = new wxBoxSizer(wxVERTICAL);
    m_prepare_visual = new wxPanel(m_stage); m_prepare_visual->SetBackgroundColour(flow_background_colour());
    auto* preview = new wxBoxSizer(wxVERTICAL);
    m_preview_controls = new wxPanel(m_prepare_visual);
    auto* controls = new wxBoxSizer(wxHORIZONTAL);
    for (int mode = 0; mode < 2; ++mode) {
        auto* button = new RoundedActionButton(m_preview_controls, mode ? text("逐层预览") : text("成品模型"), false, 36);
        button->SetMinSize(FromDIP(wxSize(112, 36)));
        button->Bind(wxEVT_BUTTON, [this, mode](wxCommandEvent&) { m_layer_preview = mode != 0; update_preview(); });
        controls->Add(button, 0, wxRIGHT, FromDIP(8));
    }
    auto* supports = new RoundedActionButton(m_preview_controls, text("隐藏支撑"), false, 36);
    supports->SetMinSize(FromDIP(wxSize(112, 36)));
    supports->Bind(wxEVT_BUTTON, [this, supports](wxCommandEvent&) {
        m_show_support = !m_show_support;
        supports->SetLabel(m_show_support ? text("隐藏支撑") : text("显示支撑"));
        m_layer_preview = true; update_preview();
    });
    controls->Add(supports, 0);
    m_preview_controls->SetSizer(controls);
    preview->Add(m_preview_controls, 0, wxEXPAND | wxALL, FromDIP(10));
    m_preview_controls->Hide();
    m_interactive_host = new wxPanel(m_prepare_visual);
    m_interactive_host->SetMinSize(wxSize(1, 1));
    m_interactive_host->SetSizer(new wxBoxSizer(wxVERTICAL));
    preview->Add(m_interactive_host, 1, wxEXPAND);
    m_interactive_host->Hide();
    m_model_image = new PrinterImage(m_prepare_visual, text("请先导入模型并完成切片"), true);
    preview->Add(m_model_image, 1, wxEXPAND);
    m_import = new RoundedActionButton(m_prepare_visual, text("导入模型"), false, 40);
    m_import->SetMinSize(FromDIP(wxSize(180, 40)));
    m_import->SetBackgroundColour(flow_background_colour());
    m_import->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_modal) return;
        m_modal = true;
        m_adapter.import_model();
        m_modal = false;
        m_preview_key.clear();
        refresh_state();
    });
    preview->Add(m_import, 0, wxALIGN_CENTER | wxBOTTOM, FromDIP(24));
    m_prepare_visual->SetSizer(preview); stage->Add(m_prepare_visual, 1, wxEXPAND);
    m_video_panel = new RoundedPanel(m_stage, wxDefaultSize, panel_colour(), flow_background_colour(), 12);
    auto* video = new wxBoxSizer(wxVERTICAL);
    auto* video_header = new wxBoxSizer(wxHORIZONTAL);
    video_header->Add(label(m_video_panel, text("实时视频"), 14), 1, wxALIGN_CENTER_VERTICAL);
    m_snapshot_mode_label = label(m_video_panel, text("快照模式"), 10, true);
    video_header->Add(m_snapshot_mode_label, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(12));
    m_snapshot_mode_label->Hide();
    auto* camera_settings = new RoundedActionButton(m_video_panel, text("摄像头设置"), false, 40);
    camera_settings->SetMinSize(FromDIP(wxSize(108, 40)));
    camera_settings->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { show_camera_settings(); });
    video_header->Add(camera_settings, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(8));
    auto* camera = new RoundedActionButton(m_video_panel, {}, false, 40);
    camera->SetMinSize(FromDIP(wxSize(40, 40))); camera->SetName(text("保存视频截图"));
    camera->set_icon(create_scaled_bitmap("redesign_print_camera", camera, 32));
    camera->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { request_snapshot(); }); m_camera = camera;
    video_header->Add(camera, 0, wxALIGN_CENTER_VERTICAL);
    video->Add(video_header, 0, wxEXPAND | wxALL, FromDIP(16));
    // Decode/network workers are created only when this view is first visited.
    m_video_panel->SetSizer(video); stage->Add(m_video_panel, 1, wxEXPAND); m_video_panel->Hide();
    m_media_visual = new wxPanel(m_stage); m_media_visual->SetBackgroundColour(flow_background_colour());
    auto* media_view = new wxBoxSizer(wxVERTICAL);
    m_media_image = new PrinterImage(m_media_visual, text("选择右侧视频或图片查看"));
    media_view->Add(m_media_image, 1, wxEXPAND);
    m_file_toggle = new RoundedActionButton(m_media_visual, text("播放视频"), false, 40);
    m_file_toggle->SetMinSize(FromDIP(wxSize(140, 40)));
    m_file_toggle->SetBackgroundColour(flow_background_colour());
    m_file_toggle->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_file_media || !m_active || m_view != View::Media || !m_file_media_requested ||
            m_file_media_device != media_scope(m_adapter.snapshot())) return;
        const bool accepted = m_file_media->GetState() == wxMEDIASTATE_PLAYING ?
            m_file_media->Pause() : m_file_media->Play();
        if (!accepted) set_error(text("视频播放失败，可导出后使用本地播放器查看。"));
    });
    media_view->Add(m_file_toggle, 0, wxALIGN_RIGHT | wxRIGHT | wxBOTTOM, FromDIP(16)); m_file_toggle->Hide();
    m_media_visual->SetSizer(media_view); stage->Add(m_media_visual, 1, wxEXPAND); m_media_visual->Hide();
    m_stage->SetSizer(stage); root->Add(m_stage, 1, wxEXPAND);

    m_gallery = new RoundedPanel(this, FromDIP(wxSize(373, -1)), panel_colour(), flow_background_colour(), 12);
    m_gallery->SetMinSize(FromDIP(wxSize(373, -1)));
    auto* gallery = new wxBoxSizer(wxVERTICAL);
    auto* tabs = new wxBoxSizer(wxHORIZONTAL);
    const std::array<wxString, 3> filters { text("全部"), text("视频"), text("图片") };
    for (size_t i = 0; i < filters.size(); ++i) {
        auto* button = new RoundedActionButton(m_gallery, filters[i], false, 40);
        button->set_secondary_face(panel_colour()); m_filter_buttons[i] = button;
        style_medium_text(button, primary_text_colour(), 12);
        button->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) {
            m_filter = static_cast<Filter>(i); m_media_limit = 100; rebuild_media();
        });
        tabs->Add(button, 1, wxEXPAND);
    }
    gallery->Add(tabs, 0, wxEXPAND | wxALL, FromDIP(12));
    m_gallery_status = label(m_gallery, {}, 9, true);
    gallery->Add(m_gallery_status, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(16));
    m_gallery_scroll = new wxScrolledWindow(m_gallery, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);
    m_gallery_scroll->SetBackgroundColour(panel_colour()); m_gallery_scroll->SetScrollRate(0, FromDIP(12));
    prepare_redesign_restore_background(m_gallery_scroll, true);
    m_gallery_items = new wxBoxSizer(wxVERTICAL); m_gallery_scroll->SetSizer(m_gallery_items);
    gallery->Add(m_gallery_scroll, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(16));
    m_gallery->SetSizer(gallery); root->Add(m_gallery, 0, wxEXPAND | wxLEFT, FromDIP(12)); m_gallery->Hide();
    SetSizer(root);
}

void PrinterWorkspace::set_active(bool active)
{
    if (m_active == active) return;
    m_active = active;
    if (active) {
        m_preview_key.clear();
        m_timer.Start(1000);
        refresh_state();
        if (!m_auto_discovery_requested) {
            m_auto_discovery_requested = true;
            request_discovery(PrinterDiscoveryTrigger::Activation);
        }
    }
    else {
        if (!m_pending && !m_pending_printer_selection && !printer_task_active(m_state.phase)) m_timer.Stop();
        if (m_interactive_preview) m_interactive_preview(false, m_layer_preview, m_show_support);
        cancel_snapshot_request();
        if (m_media_play) m_media_play->SetMachineObject(nullptr);
        m_camera_autoplay_scope.clear();
        m_camera_autoplay_scheduled = false;
        m_file_media_requested = false;
        if (m_file_media) m_file_media->Stop();
        disconnect_media();
    }
}

void PrinterWorkspace::apply_ai_theme(bool)
{
    // This subtree already owns the Figma palette and point sizes. A legacy
    // recursive theme refresh must not repaint its controls or media pixels.
    Refresh(false);
}

void PrinterWorkspace::update_compact_layout()
{
    if (!m_settings || !m_gallery || GetClientSize().x <= 0) return;
    const int width = GetClientSize().x;
    const int settings_width = std::clamp(width / (m_view == View::Media ? 3 : 2), FromDIP(280), FromDIP(344));
    const int gallery_width = std::clamp(width / 4, FromDIP(180), FromDIP(373));
    if (m_settings->GetMinSize().x == settings_width && m_gallery->GetMinSize().x == gallery_width) return;
    m_settings->SetMinSize(wxSize(settings_width, -1));
    m_gallery->SetMinSize(wxSize(gallery_width, -1));
    Layout();
    m_settings_scroll->FitInside();
    m_gallery_scroll->FitInside();
}

void PrinterWorkspace::show_prepare() { m_layer_preview = false; set_view(View::Prepare); refresh_state(); }
void PrinterWorkspace::set_interactive_preview_handler(std::function<bool(bool, bool, bool)> handler)
{
    m_interactive_preview = std::move(handler);
}
void PrinterWorkspace::set_preparation_notice(const wxString& notice)
{
    if (m_preparation_notice == notice) return;
    m_preparation_notice = notice;
    set_error(m_action_error);
}
void PrinterWorkspace::set_slice_navigation(std::function<void()> handler, std::function<bool()> current_result)
{
    m_return_to_preview = std::move(handler);
    m_slice_result_current = std::move(current_result);
    m_preview_back->Show(bool(m_return_to_preview) && m_view == View::Prepare && m_state.gcode_ready);
    update_compact_layout();
}
void PrinterWorkspace::show_monitor() { set_view(View::Monitor); refresh_state(); }
void PrinterWorkspace::show_media() { set_view(View::Media); refresh_state(); }
bool PrinterWorkspace::monitoring() const { return m_view != View::Prepare; }

void PrinterWorkspace::set_view(View view)
{
    if (view != View::Prepare && m_interactive_preview) m_interactive_preview(false, m_layer_preview, m_show_support);
    const bool entering_monitor = view == View::Monitor && m_view != View::Monitor;
    const bool monitor = view == View::Monitor;
    if (monitor && !m_media_ctrl) {
        m_media_ctrl = new wxMediaCtrl3(m_video_panel);
        m_media_ctrl->SetMinSize(FromDIP(wxSize(160, 120)));
        m_camera_view = WebView::CreateWebView(m_video_panel, wxEmptyString);
        m_camera_view->SetMinSize(FromDIP(wxSize(160, 120)));
        m_camera_view->EnableContextMenu(false);
        m_web_media_controller = std::make_unique<WebMediaController>(m_camera_view);
        m_media_play = new MediaPlayCtrl(m_video_panel, m_media_ctrl);
        m_media_play->SetWebMediaController(m_web_media_controller.get());
        const wxString honor_idle_image = text(resources_dir() + "/images/honor_forge_live_stream_default.png");
        const wxString fallback_idle_image = text(resources_dir() + "/images/honor_titlebar.png");
        const bool honor_idle_image_available = wxFileExists(honor_idle_image);
        m_media_play->SetIdleImage(honor_idle_image_available ? honor_idle_image : fallback_idle_image);
        if (honor_idle_image_available) {
            BOOST_LOG_TRIVIAL(info) << "[PrinterCamera] idle_artwork result=honor_forge"
                                    << " resource=honor_forge_live_stream_default.png";
        } else {
            BOOST_LOG_TRIVIAL(warning) << "[PrinterCamera] idle_artwork result=fallback_honor_mark"
                                       << " resource=honor_titlebar.png";
        }
        m_media_play->SetBackgroundColour(RedesignTheme::panel_colour());
        for (auto* child : m_media_play->GetChildren()) {
            child->SetBackgroundColour(RedesignTheme::panel_colour());
            child->SetForegroundColour(RedesignTheme::primary_text_colour());
            if (auto* button = dynamic_cast<::Button*>(child)) {
                button->SetBackgroundColorNormal(RedesignTheme::panel_colour());
                button->SetBorderColorNormal(RedesignTheme::panel_colour());
            }
        }
        m_video_panel->GetSizer()->Add(m_media_ctrl, 1, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(16));
        m_video_panel->GetSizer()->Add(m_camera_view, 1, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(16));
        m_video_panel->GetSizer()->Add(m_media_play, 0, wxEXPAND | wxALL, FromDIP(16));
        m_camera_view->Hide();
    }
    wxWindowUpdateLocker lock(this);
    m_view = view;
    if (entering_monitor) {
        m_camera_autoplay_scope.clear();
        m_camera_autoplay_scheduled = false;
    }
    if (!monitor) {
        cancel_snapshot_request();
        if (m_media_play) m_media_play->SetMachineObject(nullptr);
    }
    update_camera_view();
    if (view != View::Media) {
        m_file_media_requested = false;
        if (m_file_media) { m_file_media->Stop(); m_file_media->Hide(); m_media_image->Show(); }
        m_file_toggle->Hide();
        disconnect_media();
    }
    m_prepare->Show(!monitor); m_monitor->Show(monitor);
    m_prepare_back->Show(view == View::Media);
    m_preview_back->Show(bool(m_return_to_preview) && view == View::Prepare);
    m_start->Show(); m_pause->Show(monitor); m_stop->Show(monitor);
    m_prepare_visual->Show(view == View::Prepare); m_video_panel->Show(monitor); m_media_visual->Show(view == View::Media);
    m_gallery->Show(view == View::Media);
    update_compact_layout();
    m_settings_scroll->FitInside(); m_settings->Layout(); m_stage->Layout(); Layout();
    if (view == View::Media) { m_media_dirty = true; connect_media(); rebuild_media(); }
}

void PrinterWorkspace::refresh_state()
{
    if (m_destroying) return;
    select_printer_after_discovery();
    auto state = m_adapter.snapshot();
    if (state.gcode_ready && m_slice_result_current && !m_slice_result_current()) {
        state.gcode_ready = false;
        state.estimated_seconds.reset();
    }
    const bool connection_changed = state.device_id != m_state.device_id ||
        state.device_selected != m_state.device_selected || state.device_online != m_state.device_online ||
        state.connecting != m_state.connecting || state.connected != m_state.connected ||
        state.device_info_ready != m_state.device_info_ready;
    const bool monitoring_changed = state.info_ready != m_state.info_ready || state.phase != m_state.phase ||
        state.has_camera != m_state.has_camera;
    if (connection_changed && (state.device_selected || m_state.device_selected)) {
        BOOST_LOG_TRIVIAL(info) << "[PrinterDiscovery] connection_changed device_ref="
                                << (state.device_id.empty() ? "none" : discovery_device_ref(state.device_id))
                                << " agent=" << (state.active_agent_id.empty() ? "none" : state.active_agent_id)
                                << " selected=" << state.device_selected
                                << " online=" << state.device_online
                                << " connecting=" << state.connecting
                                << " connected=" << state.connected
                                << " device_info_ready=" << state.device_info_ready;
    }
    if (monitoring_changed && state.device_selected) {
        BOOST_LOG_TRIVIAL(info) << "[PrinterMonitoring] snapshot_changed device_ref="
                                << (state.device_id.empty() ? "none" : discovery_device_ref(state.device_id))
                                << " agent=" << (state.active_agent_id.empty() ? "none" : state.active_agent_id)
                                << " connected=" << state.connected
                                << " telemetry_ready=" << state.info_ready
                                << " phase=" << static_cast<int>(state.phase)
                                << " camera_available=" << state.has_camera;
    }
    const bool device_changed = state.active_agent_id != m_state.active_agent_id || media_scope(state) != media_scope(m_state);
    const bool connection_lost = m_state.info_ready && !state.info_ready;
    if (device_changed) {
        m_pending.reset(); m_ever_printing = false; m_preview_key.clear(); set_error({});
        m_pending_detection.reset();
        cancel_snapshot_request();
        m_camera_autoplay_scope.clear(); m_camera_autoplay_scheduled = false;
        disconnect_media(); m_media_image->set_image({}); m_media_message.clear();
        m_local_thumbnails.clear(); m_media_limit = 100; m_file_media_requested = false;
        if (m_file_media) { m_file_media->Stop(); m_file_media->Hide(); m_media_image->Show(); }
        m_file_toggle->Hide();
    }
    if (connection_lost) {
        m_pending_detection.reset();
        disconnect_media(); m_media_message = text("打印机未连接，仅显示本地媒体");
        cancel_snapshot_request();
        m_camera_autoplay_scope.clear(); m_camera_autoplay_scheduled = false;
    }
    m_state = state;
    if (m_pending_detection) {
        if (!state.can_detect || state.detection_enabled == *m_pending_detection) {
            m_pending_detection.reset();
        } else if (std::chrono::steady_clock::now() - m_detection_since > std::chrono::seconds(15)) {
            m_pending_detection.reset();
            set_error(text("设备尚未确认 AI 失败预警设置，请检查连接后重试。"));
        }
    }
    if (m_pending) {
        const bool target_changed = state.device_id != m_pending_target.device_id || state.task_id != m_pending_target.task_id;
        const bool acknowledged = (*m_pending == PrinterTaskAction::Pause && state.phase == PrinterTaskPhase::Paused) ||
            (*m_pending == PrinterTaskAction::Resume && state.phase == PrinterTaskPhase::Printing) ||
            (*m_pending == PrinterTaskAction::Stop && state.info_ready && !printer_task_active(state.phase));
        if (target_changed || acknowledged) { m_pending.reset(); set_error({}); }
        else if (std::chrono::steady_clock::now() - m_pending_since > std::chrono::seconds(15)) {
            m_pending.reset(); set_error(text("设备尚未确认操作，请检查连接后重试。"));
        }
    }
    if (m_active && !m_modal) {
        if (printer_task_active(state.phase)) {
            if ((!m_ever_printing || device_changed) && m_view != View::Media) set_view(View::Monitor);
            m_ever_printing = true;
        } else if (m_ever_printing && state.info_ready && state.phase == PrinterTaskPhase::Complete) {
            m_ever_printing = false; set_view(View::Media);
        }
    }
    apply_state(state);
    if (!m_active && !m_pending && !m_pending_printer_selection && !printer_task_active(m_state.phase)) m_timer.Stop();
    if (m_active && m_view == View::Monitor && m_media_play) {
        auto* manager = wxGetApp().getDeviceManager();
        auto* machine = manager ? manager->get_selected_machine() : nullptr;
        const auto custom_url = custom_camera_url(state);
        m_media_play->SetMachineObject(state.info_ready && state.has_camera ? machine : nullptr,
                                       custom_url, camera_config_key(state));
        update_camera_view();
        const auto* agent = wxGetApp().getAgent();
        const bool snapshot_mode = custom_url.empty() && agent && agent->get_camera_stream_mode() == CameraStreamMode::http_snapshot;
        const bool snapshot_request_active = m_snapshot_request.IsOk() &&
            m_snapshot_request.GetState() == wxWebRequest::State_Active;
        update_enabled(m_camera, !snapshot_request_active &&
            ((snapshot_mode && state.info_ready && state.has_camera) || m_media_ctrl->GetState() == wxMEDIASTATE_PLAYING));
        schedule_camera_autoplay(state);
        m_media_play->RetryPlayback();
    }
    if (m_active && m_view == View::Media) { connect_media(); if (m_media_dirty && !m_modal) rebuild_media(); }
    if (m_active && m_view == View::Media && m_file_media && m_file_media_requested) {
        // Windows media backends can omit loaded/state events for local files.
        const auto video_state = m_file_media->GetState();
        const auto caption = video_state == wxMEDIASTATE_PLAYING ? text("暂停播放") : text("播放视频");
        if (m_file_toggle->GetLabel() != caption) {
            m_file_toggle->SetLabel(caption); m_file_toggle->Refresh();
            BOOST_LOG_TRIVIAL(info) << "[PrinterWorkspace] local video polled state=" << int(video_state);
        }
    }
    if (m_view == View::Prepare) update_preview();
}

void PrinterWorkspace::apply_state(const PrinterWorkspaceSnapshot& state)
{
    const std::string display_name = printer_device_display_name(state.device_name, state.device_address);
    const bool named_device = state.device_selected && !display_name.empty();
    update_label(m_printer_choice, named_device ? text(display_name) : text("选择打印机"));
    update_tooltip(m_printer_choice, named_device ? text(display_name) : wxString());
    update_enabled(m_printer_choice, !m_modal);
    update_enabled(m_printer_refresh, !m_modal);
    wxString status;
    if (state.device_selected) {
        status = state.connecting ? text("正在连接 · 工作状态未知") :
            state.connected && state.info_ready ? text("已连接 · ") + work_status_label(state.phase) :
            state.connected ? text("已连接 · 状态同步中") :
            state.device_online ? text("已发现 · 尚未连接") : text("已离线 · 工作状态未知");
    } else if (!state.native_dispatch && state.configured_host) {
        status = text("已配置打印主机，尚未选择发现设备");
    } else {
        status = text("请选择真实发现的打印机");
    }
    update_label(m_device_status, status);
    update_label(m_gcode, state.gcode_ready ? text(state.gcode_name) : text("未生成"));
    update_tooltip(m_gcode, text(state.gcode_name));
    update_label(m_estimate, state.estimated_seconds ? text(printer_duration(*state.estimated_seconds)) : text("—"));
    const bool detection_visibility_changed = update_visibility(m_device_print_options, state.can_detect);
    m_detection_option->set_value(state.detection_enabled);
    update_enabled(m_detection_option, state.info_ready && !m_modal && !m_pending_detection);
    update_label(m_detection_status, m_pending_detection ? text("等待设备确认") :
        !state.info_ready ? text("等待设备状态") : state.detection_enabled ? text("设备已开启") : text("设备已关闭"));
    const bool go_to_slice = m_return_to_preview && !state.gcode_ready;
    const bool can_slice_here = !m_return_to_preview && printer_can_slice(state);
    update_label(m_start, m_view == View::Media ? text("再次准备打印") :
                     go_to_slice ? text("去切片") :
                     m_view == View::Monitor ? text("G-code 发送选项") :
                     state.slicing ? text("正在切片…") :
                     can_slice_here ? text("切片并准备打印") : text("开始打印"));
    update_enabled(m_start, !m_modal && !m_pending &&
        (m_view == View::Media || go_to_slice || printer_can_review(state) || can_slice_here));
    update_tooltip(m_start, m_view == View::Media ? text("返回准备页，重新核对当前工程与设备") :
        go_to_slice ? text("先完成当前盘的切片") :
        m_view == View::Monitor ? text("打开导出、仅上传 G-code 和上传并打印选项") :
        state.gcode_ready ? text("核对当前切片后，进入设备确认或本地导出") : text("先完成当前工程的正式切片"));
    if (update_visibility(m_preview_back, bool(m_return_to_preview) && m_view == View::Prepare && state.gcode_ready))
        m_prepare->Layout();
    const bool show_import = !m_return_to_preview && !state.gcode_ready && !state.can_slice && !state.slicing;
    if (m_import->IsShown() != show_import) { m_import->Show(show_import); m_prepare_visual->Layout(); }
    update_enabled(m_import, !m_modal && m_adapter.can_import_model());
    m_progress->set_value(state.progress);
    update_label(m_telemetry[0], temperature_value_label(state.nozzle_temperature));
    update_label(m_telemetry_details[0], temperature_target_label(state.nozzle_target_temperature));
    update_label(m_telemetry[1], temperature_value_label(state.bed_temperature));
    update_label(m_telemetry_details[1], temperature_target_label(state.bed_target_temperature));
    const auto remaining = remaining_time_labels(state.remaining_seconds);
    update_label(m_telemetry[2], remaining.first);
    update_label(m_telemetry_details[2], remaining.second);
    const wxString task_status = m_pending ? text("等待打印机确认…") :
        !state.info_ready ? text("打印机未连接或尚未上报状态") :
        state.phase == PrinterTaskPhase::Failed ? phase_label(state.phase) :
        state.phase == PrinterTaskPhase::Unknown ? text("等待设备工作状态") : wxString();
    update_label(m_task_status, task_status);
    const bool task_visibility_changed = update_visibility(m_task_status, !task_status.empty());
    update_tooltip(m_task_status, text(state.task_name));
    update_label(m_health_status[0], !state.info_ready ? text("未上报") : state.device_warning ? text("有告警") : text("正常"));
    const wxColour warning_colour = state.info_ready && state.device_warning ? wxColour(255, 149, 86) : RedesignTheme::secondary_text_colour();
    if (m_health_status[0]->GetForegroundColour() != warning_colour) {
        m_health_status[0]->SetForegroundColour(warning_colour);
        m_health_status[0]->Refresh(false);
    }
    update_label(m_health_details[0], state.device_warning ? text("请查看打印机告警并检查打印状态") : text("告警详情由设备上报"));
    update_label(m_health_status[1], state.filament_percent ? wxString::Format("%d%%", *state.filament_percent) : text("未上报"));
    update_label(m_health_details[1], state.filament_percent ? text("当前耗材剩余比例") : text("设备未提供耗材余量"));
    const PrinterCommandTarget target { state.device_id, state.task_id };
    const auto action = state.phase == PrinterTaskPhase::Paused ? PrinterTaskAction::Resume : PrinterTaskAction::Pause;
    update_label(m_pause, action == PrinterTaskAction::Resume ? text("继续打印") : text("暂停打印"));
    update_enabled(m_pause, !m_modal && !m_pending && printer_command_allowed(state, target, action));
    update_enabled(m_stop, !m_modal && !m_pending && printer_command_allowed(state, target, PrinterTaskAction::Stop));
    if (detection_visibility_changed || task_visibility_changed) {
        m_monitor->Layout();
        if (m_view == View::Monitor) {
            m_settings_scroll->Layout();
            m_settings_scroll->FitInside();
        }
    }
}

void PrinterWorkspace::request_discovery(PrinterDiscoveryTrigger trigger)
{
    const auto result = m_adapter.request_discovery();
    const auto request = ++m_discovery_sequence;
    BOOST_LOG_TRIVIAL(info) << "[PrinterDiscovery] request_started request=" << request
                            << " trigger=" << discovery_trigger_name(trigger)
                            << " agent=" << (result.agent_id.empty() ? "none" : result.agent_id)
                            << " before_count=" << result.device_count;
    if (result.accepted) {
        BOOST_LOG_TRIVIAL(info) << "[PrinterDiscovery] request_accepted request=" << request
                                << " agent=" << result.agent_id;
        set_error({});
    } else {
        BOOST_LOG_TRIVIAL(warning) << "[PrinterDiscovery] request_rejected request=" << request
                                   << " reason=" << discovery_error_name(result.error);
        if (result.error != PrinterDiscoveryError::DiscoveryUnsupported)
            set_error(discovery_error_message(result.error));
    }
    refresh_state();
}

void PrinterWorkspace::choose_printer()
{
    if (m_modal) return;
    m_pending_printer_selection.reset();
    m_modal = true;
    apply_state(m_adapter.snapshot());
    std::string target;
    std::function<bool()> project_current;
    {
        PrinterDiscoveryDialog dialog(this, m_adapter, m_discovery_sequence, m_honor_discovery);
        if (dialog.ShowModal() == wxID_OK) {
            target = dialog.switch_target();
            project_current = dialog.project_scope();
        }
    }
    const bool applied = !target.empty() && project_current && project_current() &&
        open_redesign_printer_settings("Honor Forge 0.4 nozzle", std::move(project_current));
    m_modal = false;
    if (applied) {
        if (m_return_to_preview)
            m_return_to_preview();
        if (m_adapter.honor_forge_preset_active()) {
            const auto scan = m_adapter.request_discovery();
            if (scan.accepted && scan.backend_request_id) {
                m_pending_printer_selection = PendingPrinterSelection{std::move(target), scan.backend_request_id,
                    m_adapter.capture_discovery_scope(), std::chrono::steady_clock::now() + printer_discovery_timeout};
                m_timer.Start(1000);
            } else {
                set_error(discovery_error_message(scan.error));
            }
        }
    }
    refresh_state();
}

void PrinterWorkspace::select_printer_after_discovery()
{
    if (!m_pending_printer_selection)
        return;
    auto pending = std::move(*m_pending_printer_selection);
    m_pending_printer_selection.reset();
    if (!pending.project_current || !pending.project_current())
        return;
    if (m_adapter.select_rediscovered_honor_device(pending.id, pending.request_id)) {
        set_error({});
        return;
    }
    if (m_adapter.discovery_status().request_id == pending.request_id &&
        std::chrono::steady_clock::now() < pending.deadline) {
        m_pending_printer_selection = std::move(pending);
        return;
    }
    set_error(text("所选打印机未能重新确认，请重新发现后选择。"));
}

void PrinterWorkspace::request_start()
{
    if (m_modal || m_pending) return;
    if (m_view == View::Media) { show_prepare(); return; }
    const auto state = m_adapter.snapshot();
    if (m_return_to_preview && (!state.gcode_ready || (m_slice_result_current && !m_slice_result_current()))) {
        m_return_to_preview();
        return;
    }
    const bool slicing = !m_return_to_preview && printer_can_slice(state);
    m_modal = true;
    apply_state(m_adapter.snapshot());
    const bool accepted = slicing ? m_adapter.start_slice() : m_adapter.review_print(this);
    m_modal = false;
    if (!accepted) set_error(slicing ? text("切片未启动，请检查模型、耗材和打印设置。") :
                                     text("请连接打印机并完成当前盘的切片后再开始打印。"));
    else set_error({});
    refresh_state();
}

void PrinterWorkspace::request_task_action(PrinterTaskAction action)
{
    if (m_modal || m_pending) return;
    const auto state = m_adapter.snapshot();
    const PrinterCommandTarget target { state.device_id, state.task_id };
    if (!printer_command_allowed(state, target, action)) { refresh_state(); return; }
    if (action != PrinterTaskAction::Resume) {
        m_modal = true; apply_state(state);
        const bool pause = action == PrinterTaskAction::Pause;
        auto* top = wxGetTopLevelParent(this);
        wxDialog shade(top, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize,
                       wxBORDER_NONE | wxFRAME_NO_TASKBAR | wxFRAME_FLOAT_ON_PARENT);
        shade.SetBackgroundColour(*wxBLACK);
        shade.SetSize(top->GetScreenRect());
        const bool dimmed = shade.SetTransparent(140);
        if (dimmed) shade.ShowWithoutActivating();
        RedesignMessageDialog dialog(dimmed ? static_cast<wxWindow*>(&shade) : this,
                                     pause ? text("是否暂停打印？") : text("是否停止当前打印？停止后无法继续此任务。"),
                                     pause ? text("暂停打印") : text("停止打印"), wxYES_NO | wxNO_DEFAULT, true);
        const int result = dialog.ShowModal(); m_modal = false;
        if (result != wxID_YES) { refresh_state(); return; }
    }
    if (!m_adapter.control_task(target, action)) set_error(text("设备或任务状态已变化，操作未发送。请检查后重试。"));
    else {
        m_pending = action; m_pending_target = target; m_pending_since = std::chrono::steady_clock::now(); set_error({});
    }
    refresh_state();
}

void PrinterWorkspace::request_detection(bool value)
{
    if (m_modal || m_pending_detection) return;
    if (m_adapter.set_detection(m_state.device_id, value)) {
        m_pending_detection = value;
        m_detection_since = std::chrono::steady_clock::now();
        set_error({});
    } else {
        set_error(text("无法发送 AI 失败预警设置，请检查设备连接。"));
    }
    refresh_state();
}

void PrinterWorkspace::show_camera_settings()
{
    if (m_modal || m_view != View::Monitor) return;
    const auto state = m_adapter.snapshot();
    const auto key = camera_config_key(state);
    wxMenu menu;
    auto* source = menu.Append(wxID_ANY, text("自定义视频流地址…"));
    wxMenuItem* record = nullptr;
    if (state.info_ready && state.can_record) {
        record = menu.AppendCheckItem(wxID_ANY, text("打印时自动录像"));
        record->Check(state.recording);
    }
    const int choice = GetPopupMenuSelectionFromUser(menu);
    if (record && choice == record->GetId()) {
        if (!m_adapter.set_recording(state.device_id, !state.recording))
            set_error(text("录像设置发送失败，请检查设备连接和存储状态。"));
    } else if (choice == source->GetId()) {
        m_modal = true;
        const auto title = text("自定义视频流");
        wxDialog dialog(this, wxID_ANY, title, wxDefaultPosition, wxDefaultSize, printer_transfer_dialog_style(true));
        dialog.SetBackgroundColour(RedesignTheme::panel_colour());
        auto* layout = new wxBoxSizer(wxVERTICAL);
        layout->Add(new PrinterTransferTitleBar(&dialog, title), 0, wxEXPAND);
        auto* content = new wxBoxSizer(wxVERTICAL);
        auto* description = new wxStaticText(&dialog, wxID_ANY,
            text("输入 MJPEG、RTSP 或 HLS 直连地址。留空恢复设备自带摄像头。"));
        RedesignTheme::style_text(description, RedesignTheme::secondary_text_colour(), 10);
        description->Wrap(dialog.FromDIP(352));
        content->Add(description, 0, wxBOTTOM, dialog.FromDIP(10));
        auto* address = new wxTextCtrl(&dialog, wxID_ANY, text(custom_camera_url(state)),
                                       wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
        address->SetMinSize(dialog.FromDIP(wxSize(352, 30)));
        address->SetBackgroundColour(RedesignTheme::control_colour());
        address->SetForegroundColour(RedesignTheme::primary_text_colour());
        address->Bind(wxEVT_TEXT_ENTER, [&dialog](wxCommandEvent&) { dialog.EndModal(wxID_OK); });
        content->Add(address, 0, wxEXPAND | wxBOTTOM, dialog.FromDIP(16));
        auto* actions = new wxBoxSizer(wxHORIZONTAL);
        actions->AddStretchSpacer();
        auto* cancel = new RoundedActionButton(&dialog, text("取消"), false, 36);
        auto* confirm = new RoundedActionButton(&dialog, text("确认"), true, 36);
        cancel->SetMinSize(dialog.FromDIP(wxSize(90, 36)));
        confirm->SetMinSize(dialog.FromDIP(wxSize(90, 36)));
        cancel->Bind(wxEVT_BUTTON, [&dialog](wxCommandEvent&) { dialog.EndModal(wxID_CANCEL); });
        confirm->Bind(wxEVT_BUTTON, [&dialog](wxCommandEvent&) { dialog.EndModal(wxID_OK); });
        actions->Add(cancel, 0, wxRIGHT, dialog.FromDIP(8));
        actions->Add(confirm, 0);
        content->Add(actions, 0, wxEXPAND);
        layout->Add(content, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, dialog.FromDIP(20));
        dialog.SetSizerAndFit(layout);
        dialog.Bind(wxEVT_CLOSE_WINDOW, [&dialog](wxCloseEvent&) { dialog.EndModal(wxID_CANCEL); });
        dialog.Bind(wxEVT_CHAR_HOOK, [&dialog](wxKeyEvent& event) {
            if (event.GetKeyCode() == WXK_ESCAPE) dialog.EndModal(wxID_CANCEL);
            else event.Skip();
        });
        dialog.CentreOnParent();
        address->SetFocus();
        address->SelectAll();
        if (dialog.ShowModal() == wxID_OK && key == camera_config_key(m_adapter.snapshot())) {
            const wxString value = address->GetValue().Trim(true).Trim(false);
            const wxURI uri(value);
            const auto scheme = uri.GetScheme().Lower();
            if (value.empty() || (uri.HasServer() && (scheme == "http" || scheme == "https" || scheme == "rtsp" || scheme == "rtsps"))) {
                if (value.empty()) wxGetApp().app_config->erase("camera", key);
                else wxGetApp().app_config->set("camera", key, std::string(value.ToUTF8().data()));
                cancel_snapshot_request();
                m_camera_autoplay_scope.clear();
                set_error({});
            } else {
                set_error(text("视频流地址应以 http://、https://、rtsp:// 或 rtsps:// 开头。"));
            }
        }
        m_modal = false;
    }
    refresh_state();
}

void PrinterWorkspace::set_error(const wxString& message)
{
    m_action_error = message;
    wxString shown = m_preparation_notice;
    if (!message.empty()) { if (!shown.empty()) shown += "\n"; shown += message; }
    if (m_shown_error == shown) return;
    m_shown_error = shown;
    m_error->SetLabel(shown);
    m_error->Wrap(FromDIP(325));
    update_visibility(m_error, !shown.empty());
    m_settings->Layout();
}

void PrinterWorkspace::update_preview()
{
    const bool interactive = m_interactive_preview && m_interactive_preview(
        m_active && m_view == View::Prepare && m_state.gcode_ready && !m_state.slicing, m_layer_preview, m_show_support);
    const bool changed = m_interactive_host->IsShown() != interactive;
    m_interactive_host->Show(interactive);
    m_preview_controls->Show(interactive);
    m_model_image->Show(!interactive);
    m_import->Show(!m_return_to_preview && !interactive && !m_state.gcode_ready && !m_state.can_slice && !m_state.slicing);
    if (changed) {
        m_prepare_visual->Layout(); m_stage->Layout(); Layout();
        m_preview_controls->Layout(); m_interactive_host->Layout();
        // Mounting happens while this host is hidden. Revisit the native
        // canvas after its ancestors have their visible, final sizes.
        if (interactive) m_interactive_preview(true, m_layer_preview, m_show_support);
    }
    if (interactive) return;
    const auto key = m_state.gcode_name + (m_state.gcode_ready ? ":ready" : ":unready") +
                     (m_state.slicing ? ":slicing" : "");
    if (key != m_preview_key || !m_model_image->has_image()) {
        m_preview_key = key; m_model_image->set_image(m_adapter.plate_preview());
    }
}

wxString PrinterWorkspace::media_directory() const
{
    wxFileName directory;
    directory.AssignDir(text(data_dir()));
    directory.AppendDir("printer-media");
    directory.AppendDir(text(path_component(m_state.device_id.empty() ? m_state.preset_name : m_state.device_id)));
    return directory.GetPath();
}

void PrinterWorkspace::request_snapshot()
{
    if (!m_media_ctrl || !m_active || m_view != View::Monitor || m_modal) return;
    const auto current = m_adapter.snapshot();
    if (camera_config_key(current) != camera_config_key(m_state)) { refresh_state(); return; }
    const auto custom_url = custom_camera_url(current);
    if (!current.info_ready && custom_url.empty()) return;
    auto* agent = wxGetApp().getAgent();
    if (custom_url.empty() && agent && agent->get_camera_stream_mode() == CameraStreamMode::http_snapshot) {
        if (m_snapshot_request.IsOk() && m_snapshot_request.GetState() == wxWebRequest::State_Active) {
            set_error(text("正在获取摄像头画面，请稍候。"));
            return;
        }
        const std::string url = agent->get_local_camera_stream_url();
        if (url.empty()) {
            set_error(text("摄像头快照地址不可用，请等待设备状态同步。"));
            BOOST_LOG_TRIVIAL(warning) << "[PrinterCamera] snapshot_capture_rejected reason=url_missing";
            return;
        }
        const auto directory = media_directory();
        const wxString name = "image_" + wxDateTime::UNow().Format("%Y%m%d_%H%M%S") +
                              wxString::Format("_%03d.png", wxDateTime::UNow().GetMillisecond());
        if (!wxDirExists(directory) && !wxFileName::Mkdir(directory, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL)) {
            set_error(text("截图保存失败，请检查文件夹权限。"));
            return;
        }
        m_snapshot_request_device = current.device_id;
        m_snapshot_request_path = wxFileName(directory, name).GetFullPath();
        m_snapshot_request_id = wxWindow::NewControlId();
        m_snapshot_request = wxWebSession::GetDefault().CreateRequest(this, text(url), m_snapshot_request_id);
        if (!m_snapshot_request.IsOk()) {
            m_snapshot_request_device.clear();
            m_snapshot_request_path.clear();
            set_error(text("无法请求摄像头快照，请检查网络后重试。"));
            BOOST_LOG_TRIVIAL(warning) << "[PrinterCamera] snapshot_capture_rejected reason=request_create_failed";
            return;
        }
        m_snapshot_request.SetTimeouts(3000, 5000);
        m_snapshot_request.Start();
        m_camera->Enable(false);
        set_error(text("正在保存摄像头截图…"));
        BOOST_LOG_TRIVIAL(info) << "[PrinterCamera] snapshot_capture_requested device_ref="
                                << discovery_device_ref(current.device_id);
        return;
    }
    const auto frame = m_media_ctrl->GetCurrentFrame();
    if (!frame.IsOk()) { set_error(text("暂无可保存的视频画面，请等待视频连接。")); return; }
    const auto directory = media_directory();
    const wxString name = "image_" + wxDateTime::UNow().Format("%Y%m%d_%H%M%S") +
                          wxString::Format("_%03d.png", wxDateTime::UNow().GetMillisecond());
    if ((!wxDirExists(directory) && !wxFileName::Mkdir(directory, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL)) ||
        !frame.SaveFile(wxFileName(directory, name).GetFullPath(), wxBITMAP_TYPE_PNG)) {
        set_error(text("截图保存失败，请检查文件夹权限。")); return;
    }
    m_media_dirty = true; set_error(text("截图已保存，可在‘录制视频与截图’中查看。"));
}

void PrinterWorkspace::cancel_snapshot_request()
{
    auto pending = m_snapshot_request;
    m_snapshot_request = wxWebRequest();
    m_snapshot_request_device.clear();
    m_snapshot_request_path.clear();
    if (pending.IsOk() && pending.GetState() == wxWebRequest::State_Active)
        pending.Cancel();
}

void PrinterWorkspace::on_snapshot_request_state(wxWebRequestEvent& event)
{
    if (!m_snapshot_request.IsOk() || event.GetId() != m_snapshot_request.GetId()) {
        event.Skip();
        return;
    }
    const auto request_state = event.GetState();
    if (request_state == wxWebRequest::State_Active || request_state == wxWebRequest::State_Idle)
        return;

    const std::string request_device = std::move(m_snapshot_request_device);
    const wxString request_path = std::move(m_snapshot_request_path);
    m_snapshot_request_device.clear();
    m_snapshot_request_path.clear();
    m_snapshot_request = wxWebRequest();
    if (m_destroying)
        return;

    if (request_state == wxWebRequest::State_Completed) {
        auto* stream = event.GetResponse().GetStream();
        wxImage frame;
        if (stream)
            frame.LoadFile(*stream, wxBITMAP_TYPE_ANY);
        if (request_device.empty() || request_device != m_state.device_id) {
            set_error(text("打印机已变化，本次截图未保存。"));
            BOOST_LOG_TRIVIAL(warning) << "[PrinterCamera] snapshot_capture_finished result=device_changed";
        } else if (!frame.IsOk() || request_path.empty() || !frame.SaveFile(request_path, wxBITMAP_TYPE_PNG)) {
            set_error(text("摄像头截图无效或保存失败，请重试。"));
            BOOST_LOG_TRIVIAL(warning) << "[PrinterCamera] snapshot_capture_finished result=invalid_or_save_failed";
        } else {
            m_media_dirty = true;
            set_error(text("截图已保存，可在‘录制视频与截图’中查看。"));
            BOOST_LOG_TRIVIAL(info) << "[PrinterCamera] snapshot_capture_finished result=success";
        }
    } else {
        set_error(text("摄像头截图请求失败，请检查网络后重试。"));
        BOOST_LOG_TRIVIAL(warning) << "[PrinterCamera] snapshot_capture_finished result=request_failed state="
                                   << static_cast<int>(request_state)
                                   << " error=" << event.GetErrorDescription().ToUTF8().data();
    }
    refresh_state();
}

void PrinterWorkspace::update_camera_view()
{
    if (!m_media_ctrl || !m_camera_view || !m_media_play)
        return;
    const auto* agent = wxGetApp().getAgent();
    const auto mode = agent ? agent->get_camera_stream_mode() : CameraStreamMode::none;
    const bool use_webview = m_view == View::Monitor && m_state.info_ready &&
                             custom_camera_url(m_state).empty() && mode == CameraStreamMode::http_snapshot;
    const bool webview_changed = update_visibility(m_camera_view, use_webview);
    const bool player_changed = update_visibility(m_media_ctrl, !use_webview);
    const bool label_changed = update_visibility(m_snapshot_mode_label, use_webview);
    if (webview_changed && !use_webview) m_media_play->StopWebStream();
    if (webview_changed || player_changed || label_changed) {
        m_video_panel->Layout();
    }
}

void PrinterWorkspace::schedule_camera_autoplay(const PrinterWorkspaceSnapshot& state)
{
    if (!m_active || m_view != View::Monitor || !m_media_play || m_camera_autoplay_scheduled)
        return;

    const std::string scope = camera_play_scope(state, custom_camera_url(state));
    if (scope.empty() || m_camera_autoplay_scope == scope)
        return;

    m_camera_autoplay_scope = scope;
    m_camera_autoplay_scheduled = true;
    BOOST_LOG_TRIVIAL(info) << "[PrinterCamera] autoplay_decision action=schedule"
                            << " device_ref=" << discovery_device_ref(state.device_id)
                            << " agent=" << (state.active_agent_id.empty() ? "none" : state.active_agent_id);
    CallAfter([this, scope] {
        m_camera_autoplay_scheduled = false;
        if (m_destroying || scope != m_camera_autoplay_scope)
            return;

        const auto current = m_adapter.snapshot();
        const std::string current_scope = camera_play_scope(current, custom_camera_url(current));
        if (!m_active || m_view != View::Monitor || current_scope != scope) {
            BOOST_LOG_TRIVIAL(info) << "[PrinterCamera] autoplay_skipped reason=state_changed";
            m_camera_autoplay_scope.clear();
            return;
        }

        if (m_media_play->TryAutoPlay()) {
            BOOST_LOG_TRIVIAL(info) << "[PrinterCamera] autoplay_decision action=handled"
                                    << " device_ref=" << discovery_device_ref(current.device_id);
        } else {
            BOOST_LOG_TRIVIAL(info) << "[PrinterCamera] autoplay_decision action=retry"
                                    << " device_ref=" << discovery_device_ref(current.device_id);
            m_camera_autoplay_scope.clear();
        }
    });
}

void PrinterWorkspace::rebuild_media()
{
    if (m_destroying || m_modal) { m_media_dirty = true; return; }
    m_media_dirty = false;
    std::vector<MediaEntry> entries;
    wxDir directory;
    if (wxDirExists(media_directory())) directory.Open(media_directory());
    if (directory.IsOpened()) {
        wxString name;
        for (bool more = directory.GetFirst(&name, {}, wxDIR_FILES); more; more = directory.GetNext(&name)) {
            wxFileName file(media_directory(), name);
            const auto extension = file.GetExt().Lower();
            const bool video = video_extension(extension);
            if (!video && extension != "png" && extension != "jpg" && extension != "jpeg") continue;
            MediaEntry entry;
            entry.name = name.ToUTF8().data(); entry.path = file.GetFullPath();
            entry.video = video;
            entry.time = file.GetModificationTime().IsValid() ? file.GetModificationTime().GetTicks() : 0;
            entries.push_back(std::move(entry));
        }
    }
    bool loading = false, failed = false;
    for (size_t i = 0; i < m_filesystems.size(); ++i) {
        const auto& fs = m_filesystems[i]; if (!fs) continue;
        loading |= fs->GetStatus() != PrinterFileSystem::ListReady && fs->GetStatus() != PrinterFileSystem::Failed;
        failed |= fs->GetStatus() == PrinterFileSystem::Failed;
        const size_t count = fs->GetCount();
        fs->SetFocusRange(0, std::min(count, m_media_limit));
        for (size_t j = 0; j < count; ++j) {
            const auto& file = fs->GetFile(j);
            auto local = std::find_if(entries.begin(), entries.end(), [&](const auto& entry) {
                return entry.path == text(file.local_path);
            });
            if (!file.local_path.empty() && local != entries.end()) {
                if (file.thumbnail.IsOk()) local->thumbnail = file.thumbnail;
                if (file.time) local->time = file.time;
                continue;
            }
            entries.push_back({file.name, text(file.local_path), file.thumbnail, file.time, true, int(i), j});
        }
    }
    for (auto& entry : entries) entry.scope = media_scope(m_state);
    std::stable_sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.time > b.time; });
    m_gallery_scroll->Freeze(); m_gallery_items->Clear(true);
    size_t total = 0;
    for (auto& entry : entries) {
        if ((m_filter == Filter::Video && !entry.video) || (m_filter == Filter::Image && entry.video)) continue;
        if (++total > m_media_limit) continue;
        if (!entry.video && !entry.thumbnail.IsOk()) {
            auto cached = m_local_thumbnails.find(entry.path);
            if (cached == m_local_thumbnails.end() || cached->second.first != entry.time) {
                wxImage thumbnail;
                wxBitmap bitmap;
                if (thumbnail.LoadFile(entry.path)) {
                    const double scale = std::min(120.0 / thumbnail.GetWidth(), 90.0 / thumbnail.GetHeight());
                    bitmap = wxBitmap(thumbnail.Scale(std::max(1, int(thumbnail.GetWidth() * scale)),
                                                       std::max(1, int(thumbnail.GetHeight() * scale)), wxIMAGE_QUALITY_HIGH));
                }
                cached = m_local_thumbnails.insert_or_assign(entry.path, std::make_pair(entry.time, bitmap)).first;
            }
            entry.thumbnail = cached->second.second;
        }
        auto* card = new RoundedPanel(m_gallery_scroll, FromDIP(wxSize(-1, 90)), RedesignTheme::control_colour(),
                                      RedesignTheme::panel_colour(), 8);
        card->SetMinSize(FromDIP(wxSize(-1, 90)));
        auto* row = new wxBoxSizer(wxHORIZONTAL);
        auto* thumb = new PrinterImage(card, entry.video ? text("视频") : text("图片"), false, 0);
        thumb->SetBackgroundColour(RedesignTheme::control_colour()); thumb->SetMinSize(FromDIP(wxSize(120, 90)));
        if (entry.thumbnail.IsOk()) thumb->set_image(entry.thumbnail.ConvertToImage());
        row->Add(thumb, 0, wxEXPAND);
        auto* info = new wxBoxSizer(wxVERTICAL);
        auto* name = label(card, text(entry.name), 12); name->SetToolTip(text(entry.name));
        name->SetMinSize(wxSize(1, -1));
        info->Add(name, 0, wxEXPAND | wxTOP, FromDIP(12));
        const wxString date = entry.time ? wxDateTime(entry.time).Format("%Y-%m-%d %H:%M") : text("日期未上报");
        auto* timestamp = label(card, date, 9, true);
        timestamp->SetMinSize(wxSize(1, -1));
        timestamp->SetToolTip(date);
        info->Add(timestamp, 0, wxEXPAND | wxTOP, FromDIP(8));
        auto* export_button = new RoundedActionButton(card, {}, false, 24);
        export_button->SetMinSize(FromDIP(wxSize(24, 24))); export_button->SetName(text("导出媒体"));
        export_button->SetToolTip(text("导出到本地"));
        export_button->set_icon(create_scaled_bitmap("redesign_print_export", export_button, 16));
        export_button->Bind(wxEVT_BUTTON, [this, entry](wxCommandEvent&) { export_media(entry); });
        info->Add(export_button, 0, wxALIGN_RIGHT | wxTOP, FromDIP(4));
        row->Add(info, 1, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(12)); card->SetSizer(row);
        for (auto* window : std::array<wxWindow*, 3>{card, thumb, name})
            window->Bind(wxEVT_LEFT_UP, [this, entry](wxMouseEvent&) { open_media(entry); });
        card->SetCanFocus(true);
        card->Bind(wxEVT_KEY_DOWN, [this, entry](wxKeyEvent& e) {
            if (e.GetKeyCode() == WXK_RETURN || e.GetKeyCode() == WXK_SPACE) open_media(entry); else e.Skip();
        });
        m_gallery_items->Add(card, 0, wxEXPAND | wxBOTTOM, FromDIP(12));
    }
    if (total > m_media_limit) {
        auto* more = new RoundedActionButton(m_gallery_scroll, text("加载更多"), false, 40);
        more->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            m_media_limit += 100; m_media_dirty = true;
            // Rebuild on the timer, after this button's event has returned.
        });
        m_gallery_items->Add(more, 0, wxEXPAND | wxBOTTOM, FromDIP(12));
    }
    for (size_t i = 0; i < m_filter_buttons.size(); ++i)
        m_filter_buttons[i]->set_text_colour(static_cast<size_t>(m_filter) == i ? RedesignTheme::accent_colour() :
                                             RedesignTheme::secondary_text_colour());
    m_gallery_status->SetLabel(!m_media_message.empty() ? m_media_message : loading ? text("正在读取打印机媒体…") :
        failed ? text("设备媒体读取失败，可重新进入此页面重试") : total == 0 ? text("暂无媒体文件") :
        wxString::Format(text("%zu 个文件"), total));
    m_gallery_scroll->FitInside(); m_gallery_scroll->Layout(); m_gallery_scroll->Thaw(); m_gallery->Layout();
}

void PrinterWorkspace::open_media(const MediaEntry& entry)
{
    const auto state = m_adapter.snapshot();
    if (media_scope(state) != entry.scope) { refresh_state(); return; }
    m_open_after_download.clear();
    if (entry.filesystem >= 0) {
        if (state.media_state != OrcaDeviceMediaState::Available) {
            set_error(text("设备媒体状态已变化，请检查连接与存储后重试。")); refresh_state(); return;
        }
        const auto fs = m_filesystems[entry.filesystem];
        if (!fs || entry.remote_index >= fs->GetCount() || fs->GetFile(entry.remote_index).name != entry.name) {
            set_error(text("媒体列表已变化，请重新选择。")); return;
        }
        const auto path = text(fs->GetFile(entry.remote_index).local_path);
        if (path.empty() || !wxFileExists(path)) {
            const auto directory = media_directory();
            if (!wxDirExists(directory) && !wxFileName::Mkdir(directory, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL)) { set_error(text("无法创建媒体下载目录。")); return; }
            m_open_after_download = std::to_string(entry.filesystem) + ":" + entry.name;
            fs->DownloadFiles(entry.remote_index, directory.ToUTF8().data());
            set_error(text("正在下载视频，完成后打开。")); return;
        }
        open_local_video(path);
        return;
    }
    if (entry.video) { open_local_video(entry.path); return; }
    wxImage image;
    if (!image.LoadFile(entry.path)) { set_error(text("图片无法读取，请确认文件仍然存在。")); return; }
    m_file_media_requested = false;
    if (m_file_media) { m_file_media->Stop(); m_file_media->Hide(); }
    m_file_toggle->Hide();
    m_media_image->Show(); m_media_visual->Layout();
    m_media_image->set_image(image); set_error({});
}

void PrinterWorkspace::open_local_video(const wxString& path)
{
    if (!video_extension(wxFileName(path).GetExt())) {
        set_error(text("此文件格式不支持视频预览，可导出到本地。")); return;
    }
    if (!m_file_media) {
        auto* player = new wxMediaCtrl;
        if (!player->Create(m_media_visual, wxID_ANY)) {
            delete player;
            if (!wxLaunchDefaultApplication(path)) set_error(text("无法打开视频，请安装支持此格式的播放器。"));
            return;
        }
        m_file_media = player;
        player->SetMinSize(FromDIP(wxSize(160, 120)));
        player->SetBackgroundColour(*wxBLACK);
        player->ShowPlayerControls(wxMEDIACTRLPLAYERCONTROLS_NONE);
        m_media_visual->GetSizer()->Insert(1, player, 1, wxEXPAND | wxALL, FromDIP(16));
        player->Bind(wxEVT_MEDIA_LOADED, [this](wxMediaEvent&) {
            BOOST_LOG_TRIVIAL(info) << "[PrinterWorkspace] local video loaded";
            if (m_destroying || !m_active || !m_file_media_requested || !m_file_media->IsShown() ||
                m_view != View::Media || m_file_media_device != media_scope(m_state)) {
                m_file_media->Stop(); return;
            }
            m_media_visual->Layout();
            // Some Windows backends finish Load before returning and then stop.
            // Start after that event has returned, while rechecking the view.
            CallAfter([this] {
                if (m_destroying || !m_active || !m_file_media_requested || m_view != View::Media ||
                    m_file_media_device != media_scope(m_state)) return;
                m_file_toggle->Enable(true);
                if (!m_file_media->Play()) set_error(text("视频播放失败，可导出后使用本地播放器查看。"));
            });
        });
        player->Bind(wxEVT_MEDIA_STATECHANGED, [this](wxMediaEvent&) {
            const auto state = m_file_media->GetState();
            m_file_toggle->SetLabel(state == wxMEDIASTATE_PLAYING ? text("暂停播放") : text("播放视频"));
            m_file_toggle->Refresh();
            BOOST_LOG_TRIVIAL(info) << "[PrinterWorkspace] local video state=" << int(state);
        });
    }
    m_file_media->Stop(); m_file_media_device = media_scope(m_state); m_file_media_requested = true;
    m_media_image->Hide(); m_file_media->Show(); m_file_toggle->Show(); m_file_toggle->Enable(false);
    m_media_visual->Layout();
    if (!m_file_media->Load(path)) {
        m_file_media_requested = false;
        m_file_media->Hide(); m_media_image->Show(); m_file_toggle->Hide(); m_media_visual->Layout();
        if (!wxLaunchDefaultApplication(path)) set_error(text("此视频格式无法播放，可导出后使用本地播放器查看。"));
        return;
    }
    set_error({});
    m_file_toggle->Enable(true);
    // Load accepting a local file is sufficient to request playback. Waiting
    // exclusively for wxEVT_MEDIA_LOADED leaves some Windows files stopped.
    CallAfter([this] {
        if (m_destroying || !m_active || !m_file_media_requested || m_view != View::Media ||
            m_file_media_device != media_scope(m_state)) return;
        const bool playing = m_file_media->Play();
        BOOST_LOG_TRIVIAL(info) << "[PrinterWorkspace] local video play requested=" << playing;
        if (!playing) set_error(text("视频播放失败，可导出后使用本地播放器查看。"));
    });
}

void PrinterWorkspace::export_media(const MediaEntry& entry)
{
    if (m_modal) return;
    if (media_scope(m_adapter.snapshot()) != entry.scope) { refresh_state(); return; }
    m_modal = true;
    if (entry.filesystem >= 0) {
        const auto fs = m_filesystems[entry.filesystem];
        wxDirDialog dialog(this, text("选择媒体导出文件夹"));
        if (dialog.ShowModal() == wxID_OK) {
            const auto state = m_adapter.snapshot();
            if (media_scope(state) == entry.scope && state.media_state == OrcaDeviceMediaState::Available &&
                fs && fs == m_filesystems[entry.filesystem] && entry.remote_index < fs->GetCount() &&
                fs->GetFile(entry.remote_index).name == entry.name) {
                fs->DownloadFiles(entry.remote_index, dialog.GetPath().ToUTF8().data()); set_error(text("正在导出媒体…"));
            } else set_error(text("设备或媒体列表已变化，导出未开始。"));
        }
    } else {
        wxFileDialog dialog(this, text("导出媒体"), {}, text(entry.name), "All files (*.*)|*.*", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
        if (dialog.ShowModal() == wxID_OK && !wxCopyFile(entry.path, dialog.GetPath(), true)) set_error(text("媒体导出失败。"));
    }
    m_modal = false; refresh_state();
}

void PrinterWorkspace::disconnect_media()
{
    m_media_device.clear(); m_open_after_download.clear();
    for (auto& fs : m_filesystems) { if (fs) { fs->Stop(true); fs.reset(); } }
    m_media_dirty = true;
}

void PrinterWorkspace::connect_media()
{
    if (!m_active || m_view != View::Media) return;
    const auto state = m_adapter.snapshot();
    if (state.media_state != OrcaDeviceMediaState::Available || state.device_id != m_state.device_id) {
        if (!m_media_device.empty()) disconnect_media();
        const wxString reason = !state.info_ready ? text("设备信息缺失或已过期，仅显示本地媒体") :
            state.media_state == OrcaDeviceMediaState::StorageUnavailable ? text("设备存储不可用，仅显示本地媒体") :
            state.media_state == OrcaDeviceMediaState::Busy ? text("设备媒体正忙，仅显示本地媒体") :
            text("设备没有可用的文件浏览协议，仅显示本地媒体");
        if (m_media_message != reason) { m_media_message = reason; m_media_dirty = true; }
        return;
    }
    if (m_media_device == m_state.device_id) return;
    disconnect_media();
    auto* manager = wxGetApp().getDeviceManager(); auto* machine = manager ? manager->get_selected_machine() : nullptr;
    if (!machine || machine->get_dev_id() != m_state.device_id) return;
    m_media_device = m_state.device_id;
    if (!machine->file_local && !machine->get_file_remote()) {
        m_media_message = text("此设备暂不支持媒体浏览，本地截图仍可查看"); return;
    }
    m_media_message.clear();
    for (int i = 0; i < 2; ++i) {
        auto fs = boost::make_shared<PrinterFileSystem>(); m_filesystems[i] = fs;
        fs->SetFileType(i == 0 ? PrinterFileSystem::F_VIDEO : PrinterFileSystem::F_TIMELAPSE);
        fs->SetGroupMode(PrinterFileSystem::G_NONE);
        const wxWeakRef<PrinterWorkspace> weak(this);
        const boost::weak_ptr<PrinterFileSystem> weak_fs(fs);
        fs->Bind(EVT_STATUS_CHANGED, [weak, weak_fs, i](wxCommandEvent& event) {
            auto current = weak_fs.lock();
            if (!weak || weak->m_destroying || !current || current != weak->m_filesystems[i]) return;
            weak->m_media_dirty = true;
            if (event.GetInt() == PrinterFileSystem::Initializing) weak->fetch_media_url(i);
        });
        for (const auto type : {EVT_FILE_CHANGED, EVT_THUMBNAIL})
            fs->Bind(type, [weak, weak_fs, i](wxCommandEvent&) {
                if (weak && !weak->m_destroying && weak_fs.lock() == weak->m_filesystems[i]) weak->m_media_dirty = true;
            });
        fs->Bind(EVT_DOWNLOAD, [weak, weak_fs, i](wxCommandEvent& event) {
            auto current = weak_fs.lock();
            if (!weak || weak->m_destroying || !current || current != weak->m_filesystems[i]) return;
            weak->m_media_dirty = true;
            if (event.GetExtraLong() > 1) {
                weak->m_open_after_download.clear(); weak->set_error(text("媒体下载失败，请检查设备存储及网络连接。"));
            } else if (event.GetExtraLong() == 0 && event.GetInt() >= 0 && size_t(event.GetInt()) < current->GetCount()) {
                const auto& file = current->GetFile(event.GetInt());
                if (std::to_string(i) + ":" + file.name == weak->m_open_after_download && !file.local_path.empty()) {
                    weak->m_open_after_download.clear();
                    weak->open_local_video(text(file.local_path));
                } else weak->set_error(text("媒体已导出。"));
            }
        });
        fs->Attached(); fs->Start();
    }
}

extern void refresh_agora_url(char const*, char const*, char const*, void*, void (*)(void*, char const*));

void PrinterWorkspace::fetch_media_url(int index)
{
    const auto fs = m_filesystems[index]; if (!fs) return;
    auto* manager = wxGetApp().getDeviceManager(); auto* machine = manager ? manager->get_selected_machine() : nullptr;
    const auto state = m_adapter.snapshot();
    if (!m_active || m_view != View::Media || !machine || machine->get_dev_id() != m_media_device ||
        state.device_id != m_media_device || state.media_state != OrcaDeviceMediaState::Available) { fs->SetUrl("0"); return; }
    if (machine->is_camera_busy_off()) { m_media_message = text("设备正忙，请稍后重新进入媒体页面"); fs->SetUrl("0"); return; }
    auto* agent = wxGetApp().getAgent();
    const std::string version = agent ? agent->get_version() : "";
    const auto device = m_media_device, firmware = machine->get_ota_version();
    const int remote = machine->get_file_remote();
    if ((machine->is_lan_mode_printer() || !remote) && machine->file_local && !machine->get_dev_ip().empty()) {
        std::string url = "bambu:///local/" + machine->get_dev_ip() + ".?port=6000&user=bblp&passwd=" + machine->get_access_code();
        url += "&device=" + device + "&net_ver=" + version + "&dev_ver=" + firmware;
        url += "&cli_id=" + wxGetApp().app_config->get("slicer_uuid") + "&cli_ver=" + std::string(SLIC3R_VERSION);
        fs->SetUrl(url); return;
    }
    if (!agent || machine->is_lan_mode_printer() || remote < 1 || remote > 3) {
        m_media_message = text("无法连接设备媒体，请检查设备地址和网络"); fs->SetUrl("0"); return;
    }
    const std::array<std::string, 4> protocols { "", "\"tutk\"", "\"agora\"", "\"tutk\",\"agora\"" };
    const wxWeakRef<PrinterWorkspace> weak(this);
    const boost::weak_ptr<PrinterFileSystem> weak_fs(fs);
    agent->get_camera_url(device + "|" + firmware + "|" + protocols[remote],
        [weak, weak_fs, index, device, firmware, version](std::string url) {
            wxGetApp().CallAfter([weak, weak_fs, index, device, firmware, version, url = std::move(url)]() mutable {
                const auto current = weak_fs.lock();
                if (!weak || weak->m_destroying || !weak->m_active || !current ||
                    current != weak->m_filesystems[index] || weak->m_media_device != device) return;
                const auto state = weak->m_adapter.snapshot();
                if (state.device_id != device || state.media_state != OrcaDeviceMediaState::Available) {
                    current->SetUrl("0"); return;
                }
                if (url.rfind("bambu:///", 0) != 0) {
                    weak->m_media_message = text("设备媒体连接失败，请检查网络后重试"); current->SetUrl("0"); return;
                }
                url += "&device=" + device + "&net_ver=" + version + "&dev_ver=" + firmware;
                url += "&refresh_url=" + boost::lexical_cast<std::string>(&refresh_agora_url);
                url += "&cli_id=" + wxGetApp().app_config->get("slicer_uuid") + "&cli_ver=" + std::string(SLIC3R_VERSION);
                current->SetUrl(url);
            });
        }, wxGetApp().get_printer_cloud_provider());
}

} // namespace Slic3r::GUI
