#pragma once
#include "../../Utils/HonorAccount/HonorSession.hpp"
#include <functional>
#include <chrono>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/panel.h>
#include <wx/timer.h>
#include "../Presentation/UiRuntime.hpp"

class wxWebView;
class wxStaticText;
class wxSizerItem;
class wxCheckBox;
namespace Slic3r::GUI {
class PlatformAccountService;
namespace HonorBrowserProfile { struct Reset; }
class RoundedActionButton;
class AccountWorkspace final : public wxPanel {
public:
    using Changed = std::function<void(const HonorAccount::Snapshot&, const wxBitmap&)>;
    AccountWorkspace(wxWindow*, Changed, std::function<void()> enter_workspace,
                     std::shared_ptr<PlatformAccountService> account);
    ~AccountWorkspace() override;
    void start();
private:
    void render();
    void commit_view();
    Presentation::RefreshScheduler m_view_refresh;
    void login();
    void logout();
    void browser_failed(const char* message);
    void close_browser();
    bool open_browser(const std::string& url, bool clear_only = false);
    void prepare_browser();
    void navigate_authorization();
    void probe_browser_presentation();
    void update_browser_zoom();
    void poll();
    void update_avatar();
    void edit_avatar();
    std::shared_ptr<PlatformAccountService> m_account;
    HonorAccount::Session& m_session;
    Changed m_changed;
    std::function<void()> m_enter_workspace;
    wxTimer m_timer;
    wxPanel* m_summary {nullptr};
    wxPanel* m_clear_login_row {nullptr};
    wxPanel* m_browser_host {nullptr};
    wxWebView* m_browser {nullptr};
    wxStaticText* m_name {nullptr};
    wxStaticText* m_status {nullptr};
    wxStaticText* m_browser_status {nullptr};
    RoundedActionButton* m_avatar {nullptr};
    RoundedActionButton* m_login {nullptr};
    RoundedActionButton* m_logout {nullptr};
    wxCheckBox* m_clear_login {nullptr};
    RoundedActionButton* m_cancel_login {nullptr};
    wxSizerItem* m_hint_space {nullptr};
    wxBitmap m_avatar_bitmap;
    std::uint64_t m_avatar_revision {0};
    bool m_browser_initializing {false};
    bool m_browser_ready {false};
    bool m_browser_probe_pending {false};
    bool m_clear_only {false};
    std::shared_ptr<HonorBrowserProfile::Reset> m_browser_reset;
    std::string m_logout_message;
    std::string m_pending_authorization;
    wxString m_browser_loaded_url;
    std::chrono::steady_clock::time_point m_browser_deadline {std::chrono::steady_clock::time_point::max()};
    std::chrono::steady_clock::time_point m_browser_show_deadline {std::chrono::steady_clock::time_point::max()};
    std::uint64_t m_browser_generation {0};
    std::uint64_t m_browser_navigation {0};
    std::uint64_t m_browser_probe_navigation {0};
};
} // namespace Slic3r::GUI
