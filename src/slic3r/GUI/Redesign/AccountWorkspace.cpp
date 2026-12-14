#include "AccountWorkspace.hpp"
#include "PlatformAccountService.hpp"
#include "RedesignWidgets.hpp"
#include "RedesignTheme.hpp"
#include "HonorAccountWebTheme.hpp"
#include "HonorBrandMark.hpp"
#include "AccountAvatar.hpp"
#include "HonorBrowserProfile.hpp"
#include "libslic3r/Utils.hpp"

#include <boost/log/trivial.hpp>
#include <wx/access.h>
#include <wx/checkbox.h>
#include <wx/dialog.h>
#include <wx/dcclient.h>
#include <wx/filedlg.h>
#include <wx/sizer.h>
#include <wx/statbmp.h>
#include <wx/stattext.h>
#include <wx/webview.h>

namespace Slic3r::GUI {
using namespace RedesignTheme;
namespace HA = HonorAccount;
namespace {
wxString text(const char* s) { return wxString::FromUTF8(s); }
wxString text(const std::string& s) { return wxString::FromUTF8(s); }
RoundedActionButton* action(wxWindow* parent,const char* label,bool primary=false,int width=160)
{
    auto* button=new RoundedActionButton(parent,text(label),primary,44);
    button->SetMinSize(parent->FromDIP(wxSize(width,44)));
    // wxPanel's native dialog navigation can consume Enter before KEY_DOWN.
    button->Bind(wxEVT_CHAR_HOOK,[button](wxKeyEvent& event) {
        if(button->IsEnabled()&&event.GetModifiers()==wxMOD_NONE&&
           (event.GetKeyCode()==WXK_RETURN||event.GetKeyCode()==WXK_NUMPAD_ENTER)) {
            wxCommandEvent command(wxEVT_BUTTON,button->GetId());
            command.SetEventObject(button);button->ProcessWindowEvent(command);
            return;
        }
        event.Skip();
    });
    button->SetCursor(wxCursor(wxCURSOR_HAND));return button;
}
#if wxUSE_ACCESSIBILITY
class CheckboxAccessible final : public wxAccessible {
public:
    explicit CheckboxAccessible(wxWindow* window) : wxAccessible(window) {}
    wxAccStatus GetName(int child, wxString* name) override
    { if (child != wxACC_SELF) return wxACC_NOT_IMPLEMENTED; *name = GetWindow()->GetName(); return wxACC_OK; }
};
class AvatarAccessible final : public wxAccessible {
public:
    explicit AvatarAccessible(wxWindow* window) : wxAccessible(window) {}
    wxAccStatus GetRole(int child, wxAccRole* role) override
    { if (child != wxACC_SELF) return wxACC_NOT_IMPLEMENTED; *role = wxROLE_SYSTEM_PUSHBUTTON; return wxACC_OK; }
    wxAccStatus GetName(int child, wxString* name) override
    { if (child != wxACC_SELF) return wxACC_NOT_IMPLEMENTED; *name = GetWindow()->GetName(); return wxACC_OK; }
    wxAccStatus GetDefaultAction(int child, wxString* name) override
    { if (child != wxACC_SELF) return wxACC_NOT_IMPLEMENTED; *name = text("更换头像"); return wxACC_OK; }
    wxAccStatus DoDefaultAction(int child) override
    {
        if (child != wxACC_SELF || !GetWindow()->IsEnabled()) return wxACC_NOT_SUPPORTED;
        auto* window = GetWindow();
        wxCommandEvent event(wxEVT_BUTTON, window->GetId());
        event.SetEventObject(window);wxPostEvent(window,event);
        return wxACC_OK;
    }
};
#endif
}
AccountWorkspace::AccountWorkspace(wxWindow* parent,Changed changed,std::function<void()> enter,
    std::shared_ptr<PlatformAccountService> account)
    :wxPanel(parent,wxID_ANY,wxDefaultPosition,wxDefaultSize,wxTAB_TRAVERSAL),
     m_account(std::move(account)),m_session(m_account->session()),m_changed(std::move(changed)),m_enter_workspace(std::move(enter)),m_timer(this)
{
    SetName(text("我的账号"));SetBackgroundColour(background_colour());
    auto* outer=new wxBoxSizer(wxVERTICAL);SetSizer(outer);
    auto* header=new wxBoxSizer(wxHORIZONTAL);
    header->SetMinSize(0,FromDIP(44));
    auto* title=new wxStaticText(this,wxID_ANY,text("我的账号"));style_text(title,primary_text_colour(),24,true);
    header->Add(title,0,wxALIGN_CENTER_VERTICAL|wxRIGHT,FromDIP(20));
    m_browser_status=new wxStaticText(this,wxID_ANY,text("请在荣耀官方页面完成登录或注册"),wxDefaultPosition,wxDefaultSize,wxST_ELLIPSIZE_END);
    style_text(m_browser_status,primary_text_colour(),11);m_browser_status->SetMinSize(wxSize(0,-1));
    header->Add(m_browser_status,1,wxALIGN_CENTER_VERTICAL|wxRIGHT,FromDIP(16));
    m_cancel_login=action(this,"取消登录",false,110);header->Add(m_cancel_login,0,wxALIGN_CENTER_VERTICAL);
    m_browser_status->Hide();m_cancel_login->Hide();
    outer->Add(header,0,wxEXPAND|wxALL,FromDIP(28));

    m_summary=new RoundedPanel(this,wxDefaultSize,panel_colour(),background_colour(),16);
    m_summary->SetBackgroundColour(panel_colour());
    auto* card=new wxBoxSizer(wxVERTICAL);m_summary->SetSizer(card);
    card->AddStretchSpacer(2);
    auto* brand=new wxStaticText(m_summary,wxID_ANY,"HONOR");style_text(brand,primary_text_colour(),28,true);
    card->Add(brand,0,wxALIGN_CENTER|wxBOTTOM,FromDIP(24));
    // Match the accepted summary avatar's on-screen diameter. The former
    // wxStaticBitmap implicitly doubled its untagged bitmap on this Windows UI.
    m_avatar=action(m_summary,"",false,144);
    m_avatar->SetMinSize(FromDIP(wxSize(144,144)));m_avatar->SetMaxSize(FromDIP(wxSize(144,144)));
    m_avatar->set_secondary_face(panel_colour());
    m_avatar->SetBackgroundColour(panel_colour());
#if wxUSE_ACCESSIBILITY
    m_avatar->SetAccessible(new AvatarAccessible(m_avatar));
#endif
    m_avatar->Bind(wxEVT_BUTTON,[this](wxCommandEvent&){edit_avatar();});
    card->Add(m_avatar,0,wxALIGN_CENTER|wxBOTTOM,FromDIP(20));
    m_name=new wxStaticText(m_summary,wxID_ANY,text("未登录"));style_text(m_name,primary_text_colour(),20,true);
    card->Add(m_name,0,wxALIGN_CENTER|wxBOTTOM,FromDIP(12));
    auto* description=new wxStaticText(m_summary,wxID_ANY,text("使用荣耀账号登录，开启你的创作"));style_text(description,secondary_text_colour(),12);
    card->Add(description,0,wxALIGN_CENTER|wxBOTTOM,FromDIP(20));
    m_status=new wxStaticText(m_summary,wxID_ANY,wxEmptyString,wxDefaultPosition,wxDefaultSize,wxALIGN_CENTER);
    style_text(m_status,secondary_text_colour(),10);m_status->SetMinSize(FromDIP(wxSize(420,42)));
    card->Add(m_status,0,wxALIGN_CENTER|wxLEFT|wxRIGHT|wxBOTTOM,FromDIP(24));
    const auto clear_caption=text("清除登录状态和验证身份记录，您下次登录时可能需要重新验证身份");
    m_clear_login_row=new wxPanel(m_summary,wxID_ANY,wxDefaultPosition,wxDefaultSize,wxTAB_TRAVERSAL);
    m_clear_login_row->SetBackgroundColour(panel_colour());
    auto* clear_row=new wxBoxSizer(wxHORIZONTAL);m_clear_login_row->SetSizer(clear_row);
    m_clear_login=new wxCheckBox(m_clear_login_row,wxID_ANY,wxEmptyString);
    style_text(m_clear_login,secondary_text_colour(),10);m_clear_login->SetBackgroundColour(panel_colour());
    m_clear_login->SetName(clear_caption);m_clear_login->SetValue(false);
#if wxUSE_ACCESSIBILITY
    m_clear_login->SetAccessible(new CheckboxAccessible(m_clear_login));
#endif
    // Native static text wraps CJK at the available width, without forcing a
    // sentence break. Keep the checkbox aligned with the first text line.
    auto* clear_label=new wxStaticText(m_clear_login_row,wxID_ANY,clear_caption,
        wxDefaultPosition,wxDefaultSize,wxST_WRAP|wxST_NO_AUTORESIZE);
    style_text(clear_label,secondary_text_colour(),10);
    const wxSize clear_text_size(FromDIP(230),2*clear_label->GetCharHeight());
    clear_label->SetMinSize(clear_text_size);clear_label->SetMaxSize(clear_text_size);
    clear_label->Bind(wxEVT_LEFT_UP,[this](wxMouseEvent&) {
        m_clear_login->SetValue(!m_clear_login->GetValue());m_clear_login->SetFocus();
    });
    clear_row->Add(m_clear_login,0,wxALIGN_TOP|wxRIGHT,FromDIP(6));
    clear_row->Add(clear_label);
    card->Add(m_clear_login_row,0,wxALIGN_CENTER|wxBOTTOM,FromDIP(14));
    auto* buttons=new wxBoxSizer(wxHORIZONTAL);
    m_login=action(m_summary,"荣耀账号登录 / 注册",true,230);buttons->Add(m_login);
    m_logout=action(m_summary,"退出登录",false,230);buttons->Add(m_logout);
    m_logout->SetToolTip(text("退出本软件；勾选上方选项可同时清除本机荣耀网页登录记录"));
    card->Add(buttons,0,wxALIGN_CENTER);
    auto* guest=action(m_summary,"进入创作工作台",false,230);
    card->Add(guest,0,wxALIGN_CENTER|wxTOP,FromDIP(14));
    // Keep the summary above the actions anchored while reducing their gap.
    wxClientDC measure(m_summary);auto hint_font=m_status->GetFont();hint_font.SetPointSize(9);measure.SetFont(hint_font);
    m_hint_space=card->AddSpacer(measure.GetMultiLineTextExtent(text("国\n国")).y+FromDIP(12));
    card->AddStretchSpacer(3);
    auto* note=new wxStaticText(m_summary,wxID_ANY,text("登录和注册由荣耀官方页面提供"));style_text(note,secondary_text_colour(),9);
    card->Add(note,0,wxALIGN_CENTER|wxBOTTOM,FromDIP(28));
    outer->Add(m_summary,1,wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM,FromDIP(28));
    m_browser_host=new wxPanel(this);m_browser_host->SetBackgroundColour(panel_colour());
    auto* browser_sizer=new wxBoxSizer(wxVERTICAL);m_browser_host->SetSizer(browser_sizer);
    outer->Add(m_browser_host,1,wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM,FromDIP(28));m_browser_host->Hide();
    m_browser_host->Bind(wxEVT_SIZE,[this](wxSizeEvent& event){event.Skip();update_browser_zoom();});
    m_login->Bind(wxEVT_BUTTON,[this](wxCommandEvent&){login();});
    m_logout->Bind(wxEVT_BUTTON,[this](wxCommandEvent&){logout();});
    guest->Bind(wxEVT_BUTTON,[this](wxCommandEvent&){m_enter_workspace();});
    m_cancel_login->Bind(wxEVT_BUTTON,[this](wxCommandEvent&){m_session.cancel();close_browser();render();});
    Bind(wxEVT_TIMER,[this](wxTimerEvent&){poll();},m_timer.GetId());
    m_account->subscribe(this, [this] { render(); });
    m_view_refresh.configure([this] { return IsShownOnScreen(); },
        [this](Presentation::Dirty) { commit_view(); }, "account");
    Bind(wxEVT_SHOW,[this](wxShowEvent& event) {
        event.Skip(); if(event.IsShown()) m_view_refresh.resume();
    });
    Bind(wxEVT_DPI_CHANGED, [this](wxDPIChangedEvent& event) {
        event.Skip();
        CallAfter([this] {
            const auto size = m_avatar->FromDIP(wxSize(144, 144));
            m_avatar->SetMinSize(size);
            m_avatar->SetMaxSize(size);
            update_avatar();
            m_view_refresh.request(Presentation::Dirty::Layout);
        });
    });
    // start() runs after the shell's page table has been assembled.
}
AccountWorkspace::~AccountWorkspace()
{
    m_view_refresh.stop();
    m_timer.Stop();
    m_account->unsubscribe(this); m_changed={};
}
void AccountWorkspace::start() { m_account->start();render();m_timer.Start(150); }
void AccountWorkspace::render()
{
    Presentation::assert_gui_thread();
    // Identity notifications are business results, independent of page visibility.
    update_avatar();
    if(m_changed)m_changed(m_session.snapshot(),m_avatar_bitmap);
    m_view_refresh.request(Presentation::Dirty::Content | Presentation::Dirty::Layout);
}
void AccountWorkspace::commit_view()
{
    const auto& s=m_session.snapshot();
    m_name->SetLabel(text(s.has_identity()?(s.identity.name.empty()?"荣耀用户":s.identity.name):"未登录"));
    auto message=!s.has_identity()&&!m_logout_message.empty()?m_logout_message:s.message;
    if(!s.has_identity()&&!m_logout_message.empty()&&
       s.message.find("撤销")!=std::string::npos&&s.message.find("未确认")!=std::string::npos)
        message += "；远端撤销未确认";
    m_status->SetLabel(text(message.empty()?"登录后将在本机安全保持会话":message));m_status->Wrap(FromDIP(520));
    m_login->Show(!s.has_identity());
    if(m_login->Enable(!s.busy()&&!m_clear_only))m_login->Refresh();
    m_hint_space->Show(!s.has_identity());
    m_clear_login_row->Show(s.has_identity());
    if(!s.has_identity())m_clear_login->SetValue(false);
    m_logout->Show(s.has_identity());
    const bool can_edit_avatar = m_session.access().has_value();
    m_avatar->Enable(can_edit_avatar);
    m_avatar->SetName(text(s.has_identity()?"更换头像":"未登录头像"));
    m_avatar->SetToolTip(text(can_edit_avatar?"更换头像":s.has_identity()?"连接账号服务后可更换头像":"登录后可更换头像"));
    m_avatar->SetCursor(wxCursor(can_edit_avatar?wxCURSOR_HAND:wxCURSOR_ARROW));
    const bool login_active=s.state==HA::State::Preparing||s.state==HA::State::Authorizing||s.state==HA::State::Exchanging;
    m_browser_status->SetLabel(text(m_browser && !m_browser->IsShown() && s.state==HA::State::Authorizing
        ? "正在打开荣耀登录页…" : s.message));
    m_browser_status->Show(login_active&&!m_clear_only);m_cancel_login->Show(login_active&&!m_clear_only);
    m_summary->Layout();Layout();
}
void AccountWorkspace::poll()
{
    bool changed=false;
    if(auto authorization=m_session.take_authorization_url()) {
        if(m_browser||m_clear_only||!open_browser(*authorization))
            m_session.fail_authorization("登录页面需要可用的 Microsoft Edge WebView2 运行时及可写的用户数据目录");
        changed=true;
    }
    if(m_browser_reset&&m_browser_reset->done.load()) {
        const bool cleared=m_browser_reset->success&&m_session.complete_browser_reset();
        m_browser_reset.reset();
        BOOST_LOG_TRIVIAL(info) << "[HonorAccount] stage=browser_reset result=" << (cleared?"completed":"failed");
        if(!cleared) {
            m_browser_initializing=false;
            browser_failed("登录记录未能完全清除，下次登录会重试清理；若仍失败，请重新打开软件");
            close_browser();
        } else if(m_clear_only) {
            m_logout_message="本机荣耀登录状态和验证记录已清除";
            close_browser();
        } else navigate_authorization();
        changed=true;
    }
    if(m_browser&&m_browser_initializing&&std::chrono::steady_clock::now()>=m_browser_deadline) {
        BOOST_LOG_TRIVIAL(warning) << "[HonorAccount] stage=browser_prepare result=timeout";
        m_browser_deadline=std::chrono::steady_clock::time_point::max();
        m_browser_initializing=false;
        browser_failed("荣耀登录页面准备超时，请重试；若仍在清理账号记录，请重新打开软件");
        close_browser();changed=true;
    }
    const auto state=m_session.snapshot().state;
    if(m_browser&&!m_clear_only&&state==HA::State::Authorizing&&!m_browser->IsShown()&&
       !m_browser_initializing) {
        if(std::chrono::steady_clock::now()>=m_browser_show_deadline) {
            BOOST_LOG_TRIVIAL(warning) << "[HonorAccount] stage=auth_presentation result=timeout";
            browser_failed("荣耀登录页面加载超时，请重试");
            close_browser();changed=true;
        } else probe_browser_presentation();
    }
    if(m_browser&&!m_browser_initializing&&!m_clear_only&&state==HA::State::Authorizing&&
       m_browser_deadline!=std::chrono::steady_clock::time_point::max()&&
       std::chrono::steady_clock::now()>=m_browser_deadline) {
        const auto generation=m_browser_generation;
        m_browser_deadline=std::chrono::steady_clock::time_point::max();
        BOOST_LOG_TRIVIAL(warning) << "[HonorAccount] attempt=" << generation
            << " stage=auth_submit result=timeout page=submit_wait";
        browser_failed("荣耀登录提交后未收到页面响应，请重试");
        close_browser();changed=true;
    }
    if(m_browser && !m_clear_only && state!=HA::State::Authorizing && state!=HA::State::Exchanging) {close_browser();changed=true;}
    if(m_browser && m_clear_only && !m_browser_initializing && !m_browser_reset) {close_browser();changed=true;}
    if(changed)render();
}
void AccountWorkspace::update_avatar()
{
    const auto revision = m_account->avatar_revision();
    const auto pixels = m_avatar->FromDIP(144);
    if (m_avatar_bitmap.IsOk() && revision == m_avatar_revision && m_avatar_bitmap.GetWidth() == pixels) return;
    m_avatar_revision = revision;
    const auto image = AccountAvatar::circle(m_account->avatar().image, pixels);
    m_avatar_bitmap = image.IsOk() ? wxBitmap(image) : wxBitmap();
    m_avatar->set_icon(m_avatar_bitmap);
}
void AccountWorkspace::edit_avatar()
{
    using HA::AvatarUpdate;
    const auto access = m_session.access();
    if (!access) return;
    const auto same_account = [&] {
        return m_session.generation() == access->generation && m_session.snapshot().identity.subject == access->subject;
    };
    wxDialog dialog(this,wxID_ANY,text("更换头像"),wxDefaultPosition,wxDefaultSize,wxBORDER_SIMPLE);
    dialog.SetBackgroundColour(panel_colour());
    auto* layout=new wxBoxSizer(wxVERTICAL);dialog.SetSizer(layout);
    auto* title=new wxStaticText(&dialog,wxID_ANY,text("更换头像"));style_text(title,primary_text_colour(),18,true);
    auto* header=new wxBoxSizer(wxHORIZONTAL);
    header->Add(new HonorBrandMark(&dialog),0,wxALIGN_CENTER_VERTICAL|wxRIGHT,FromDIP(10));
    header->Add(title,1,wxALIGN_CENTER_VERTICAL);
    layout->Add(header,0,wxEXPAND|wxALL,FromDIP(24));
    wxImage candidate = m_account->avatar().image;
    auto preview_bitmap=[&] {
        wxBitmap bitmap(AccountAvatar::circle(candidate,dialog.FromDIP(128)));
        bitmap.SetScaleFactor(dialog.GetDPIScaleFactor());return bitmap;
    };
    auto* preview=new wxStaticBitmap(&dialog,wxID_ANY,preview_bitmap());
    layout->Add(preview,0,wxALIGN_CENTER|wxBOTTOM,FromDIP(16));
    auto* hint=new wxStaticText(&dialog,wxID_ANY,text("支持 PNG / JPG，文件不超过 10MB\n图片宽高不超过 4096 像素"),wxDefaultPosition,wxDefaultSize,wxALIGN_CENTER);
    style_text(hint,secondary_text_colour(),10);layout->Add(hint,0,wxALIGN_CENTER|wxLEFT|wxRIGHT|wxBOTTOM,FromDIP(24));
    auto* choose=action(&dialog,"选择图片",false,150);
    layout->Add(choose,0,wxALIGN_CENTER|wxBOTTOM,FromDIP(18));
    auto* status=new wxStaticText(&dialog,wxID_ANY,wxEmptyString,wxDefaultPosition,FromDIP(wxSize(390,48)),wxALIGN_CENTER);
    style_text(status,secondary_text_colour(),10);status->SetMinSize(dialog.FromDIP(wxSize(320,42)));
    layout->Add(status,0,wxALIGN_CENTER|wxLEFT|wxRIGHT,FromDIP(24));
    auto* footer=new wxBoxSizer(wxHORIZONTAL);
    auto* cancel=action(&dialog,"取消",false,150);footer->Add(cancel,0,wxRIGHT,FromDIP(12));
    auto* save=action(&dialog,"保存头像",true,150);save->Enable(false);footer->Add(save);
    layout->Add(footer,0,wxALIGN_CENTER|wxALL,FromDIP(24));
    std::string png;
    bool choosing = false;
    bool submitted = false;
    auto update = [&] {
        const auto state = m_session.snapshot().avatar_update;
        if (state == AvatarUpdate::Complete && submitted && dialog.IsModal()) {
            dialog.EndModal(wxID_OK);
            return;
        }
        const bool busy = state == AvatarUpdate::Saving || state == AvatarUpdate::Synchronizing;
        const bool retry = state == AvatarUpdate::SyncFailed;
        if (choose->Enable(!busy && !retry)) choose->Refresh();
        save->SetLabel(text(retry ? "重试同步" : "保存头像"));
        save->Enable(!busy && (retry || !png.empty()));
        save->Refresh();
        const char* message = "";
        if (state == AvatarUpdate::Saving) message = "正在保存账号头像…";
        else if (state == AvatarUpdate::Synchronizing) message = "正在同步账号头像…";
        else if (retry) message = "已保存，待同步";
        else if (state == AvatarUpdate::SaveFailed && submitted) message = "头像保存失败，原头像已保留。请重试。";
        status->SetLabel(text(message));
        dialog.Layout();
    };
    choose->Bind(wxEVT_BUTTON,[&](wxCommandEvent&) {
        wxString selected;
        {
            wxFileDialog picker(&dialog,text("选择头像图片"),wxEmptyString,wxEmptyString,
                "PNG / JPG (*.png;*.jpg;*.jpeg)|*.png;*.jpg;*.jpeg",wxFD_OPEN|wxFD_FILE_MUST_EXIST);
            choosing = true;
            if (picker.ShowModal() == wxID_OK) selected = picker.GetPath();
            choosing = false;
        } // Native picker restores its parent's enabled state before painting.
        if (!same_account()) { dialog.EndModal(wxID_CANCEL); return; }
        if (selected.empty()) return;
        auto image = AccountAvatar::square(AccountAvatar::read(selected));
        auto encoded = AccountAvatar::png_data(image);
        if (encoded.empty()) {
            status->SetLabel(text("无法读取图片，请选择有效的 PNG / JPG\n文件不超过 10MB，宽高不超过 4096 像素"));return;
        }
        candidate = std::move(image);
        png = std::move(encoded);
        submitted = false;
        preview->SetBitmap(preview_bitmap());
        update();
    });
    cancel->Bind(wxEVT_BUTTON,[&](wxCommandEvent&) {dialog.EndModal(wxID_CANCEL);});
    dialog.Bind(wxEVT_CHAR_HOOK,[&](wxKeyEvent& event) {
        if(event.GetKeyCode()==WXK_ESCAPE)dialog.EndModal(wxID_CANCEL);else event.Skip();
    });
    save->Bind(wxEVT_BUTTON,[&](wxCommandEvent&) {
        if (!same_account()) {
            dialog.EndModal(wxID_CANCEL);
            return;
        }
        const bool retry = m_session.snapshot().avatar_update == AvatarUpdate::SyncFailed;
        if (!(retry ? m_session.retry_avatar_sync() : !png.empty() && m_session.save_avatar(png))) {
            status->SetLabel(text("账号服务暂不可用，请稍后重试"));
            return;
        }
        submitted = true;
        update();
    });
    m_account->subscribe(&dialog, [&] {
        if (!dialog.IsModal() || choosing) return;
        if (!same_account()) dialog.EndModal(wxID_CANCEL);
        else update();
    });
    update();
    dialog.Fit();dialog.CentreOnParent();
    if (choose->IsEnabled()) choose->SetFocus();
    else if (save->IsEnabled()) save->SetFocus();
    dialog.ShowModal();
    m_account->unsubscribe(&dialog);
}
void AccountWorkspace::close_browser()
{
    m_browser_deadline=std::chrono::steady_clock::time_point::max();
    m_browser_show_deadline=std::chrono::steady_clock::time_point::max();
    m_browser_loaded_url.clear();
    m_browser_probe_pending=false;
    if(m_browser) {
        if(m_browser_reset&&!m_browser_reset->done.load()) {
            // Native completion can be lost if the controller is destroyed.
            // Keep it hidden until the timer finishes; shutdown is safe because
            // the durable request forces another reset before future login.
            m_clear_only=true;m_pending_authorization.clear();
            m_browser->Stop();m_browser->Hide();
            m_browser_status->Hide();m_cancel_login->Hide();
            m_browser_host->Hide();m_summary->Show();Layout();return;
        }
        // Keep the dedicated site's trusted-browser/session data across normal
        // success, cancellation, failure and restarts. No legacy native bridge.
        m_browser_ready=false;
        m_browser->Stop();
        m_browser_host->GetSizer()->Detach(m_browser);m_browser->Hide();
        m_browser->Destroy();
        m_browser=nullptr;
    }
    m_browser_initializing=false;m_clear_only=false;m_browser_reset.reset();m_pending_authorization.clear();
    m_browser_generation=0;
    m_browser_status->Hide();m_cancel_login->Hide();
    m_browser_host->Hide();m_summary->Show();Layout();
}
void AccountWorkspace::browser_failed(const char* message)
{
    if(m_clear_only)m_logout_message=message;
    else m_session.fail_authorization(message);
}
bool AccountWorkspace::open_browser(const std::string& url,bool clear_only)
{
    auto config=HonorBrowserProfile::configuration(text(Slic3r::data_dir()),m_session.config());
    if(!config)return false;
    m_browser=wxWebView::New(*config);
    if(!m_browser)return false;
    m_browser_ready=false;
    if(!m_browser->Create(m_browser_host,wxID_ANY,"about:blank",wxDefaultPosition,wxDefaultSize,wxBORDER_NONE)) {
        m_browser->Destroy();m_browser=nullptr;return false;
    }
    // The native host can paint the dark background while the hidden browser
    // prepares its profile and the remote document.
    auto* browser=m_browser;
    browser->Hide();
    const auto generation=m_session.generation();
    m_browser_generation=generation;
    m_browser_initializing=true;m_clear_only=clear_only;m_pending_authorization=url;
    m_browser_deadline=std::chrono::steady_clock::now()+std::chrono::seconds(20);
    m_browser->EnableAccessToDevTools(false);m_browser->EnableContextMenu(false);m_browser->EnableHistory(false);
    m_browser->SetBackgroundColour(panel_colour());
    const auto theme_script=honor_account_theme_script();
    const auto submit_script=honor_account_submit_watchdog_script();
    const bool submit_bridge=m_browser->AddScriptMessageHandler("honorAuthSubmit");
    BOOST_LOG_TRIVIAL(info) << "[HonorAccount] attempt=" << generation
        << " stage=auth_bridge result=" << (submit_bridge?"ready":"unavailable")
        << " page=blank";
    m_browser->AddUserScript(theme_script,wxWEBVIEW_INJECT_AT_DOCUMENT_START);
    if(submit_bridge)m_browser->AddUserScript(submit_script,wxWEBVIEW_INJECT_AT_DOCUMENT_START);
    m_browser->Bind(wxEVT_WEBVIEW_SCRIPT_MESSAGE_RECEIVED,[this,generation](wxWebViewEvent& event) {
        if(!m_browser||m_clear_only||generation!=m_browser_generation||generation!=m_session.generation()||
           event.GetString()!="honor-submit-v1"||m_session.snapshot().state!=HA::State::Authorizing)return;
        const auto page=HA::classify_authorization_page(
            m_browser->GetCurrentURL().ToStdString(wxConvUTF8),m_session.config().callback_uri);
        if(!HA::authorization_submit_allowed(page))return;
        m_browser_deadline=std::chrono::steady_clock::now()+std::chrono::seconds(30);
        BOOST_LOG_TRIVIAL(info) << "[HonorAccount] attempt=" << generation
            << " stage=auth_submit result=received page=" << HA::authorization_page_name(page);
    });
    m_browser->Bind(wxEVT_WEBVIEW_LOADED,[this,browser,theme_script,submit_script,submit_bridge,generation](wxWebViewEvent& event) {
        if(m_browser!=browser||generation!=m_browser_generation||generation!=m_session.generation()||
           event.GetURL()!=browser->GetCurrentURL())return;
        m_browser_ready=true;
        update_browser_zoom();
        if(event.GetURL()=="about:blank") {
            if(!m_browser_initializing)return;
            // Start outside the native callback; cancellation can close a view
            // before this queued preparation runs.
            CallAfter([this,browser,generation] {
                if(m_browser==browser&&m_browser_initializing&&generation==m_browser_generation&&
                   (m_clear_only||generation==m_session.generation()))prepare_browser();
            });
            return;
        }
        if(m_clear_only||m_browser_initializing||m_session.snapshot().state!=HA::State::Authorizing)return;
        m_browser_deadline=std::chrono::steady_clock::time_point::max();
        m_browser_loaded_url=event.GetURL();
        const auto page=HA::classify_authorization_page(
            event.GetURL().ToStdString(wxConvUTF8),m_session.config().callback_uri);
        BOOST_LOG_TRIVIAL(info) << "[HonorAccount] attempt=" << generation
            << " stage=auth_loaded result=ready page=" << HA::authorization_page_name(page);
        // Reapply idempotently if a backend couldn't inject before first paint.
        browser->RunScriptAsync(theme_script);
        if(submit_bridge)browser->RunScriptAsync(submit_script);
    });
    m_browser->Bind(wxEVT_WEBVIEW_SCRIPT_RESULT,[this,browser,generation](wxWebViewEvent& event) {
        if(m_browser!=browser||generation!=m_browser_generation||generation!=m_session.generation()||
           event.GetClientData()!=&m_browser_probe_navigation)return;
        m_browser_probe_pending=false;
        if(m_clear_only||browser->IsShown()||m_session.snapshot().state!=HA::State::Authorizing||
           m_browser_navigation!=m_browser_probe_navigation||m_browser_loaded_url.empty()||
           m_browser_loaded_url!=browser->GetCurrentURL()||event.IsError()||
           event.GetString()!="honor-page-ready")return;
        m_browser_show_deadline=std::chrono::steady_clock::time_point::max();
        browser->Show();
        m_browser_host->Layout();
        BOOST_LOG_TRIVIAL(info) << "[HonorAccount] attempt=" << generation
            << " stage=auth_presentation result=shown page=" << HA::authorization_page_name(
                HA::classify_authorization_page(m_browser_loaded_url.ToStdString(wxConvUTF8),m_session.config().callback_uri));
        render();
    });
    m_browser->Bind(wxEVT_WEBVIEW_NAVIGATING,[this,browser,generation](wxWebViewEvent& event) {
        if(m_browser!=browser||generation!=m_browser_generation)return;
        const auto url=event.GetURL().ToStdString(wxConvUTF8);
        const auto page=HA::classify_authorization_page(url,m_session.config().callback_uri);
        if(event.IsTargetMainFrame() && page!=HA::AuthorizationPage::Blank) {
            ++m_browser_navigation;
            m_browser_loaded_url.clear();
            m_browser_deadline=std::chrono::steady_clock::time_point::max();
        }
        BOOST_LOG_TRIVIAL(info) << "[HonorAccount] attempt=" << generation
            << " stage=auth_navigation result=observed page=" << HA::authorization_page_name(page);
        if(m_session.callback(url,generation)) {
            event.Veto();
            // Destroying the native controller from its own navigation callback
            // is unsafe. The timer closes it after verification or failure.
            render();return;
        }
        if(url!="about:blank"&&url.compare(0,8,"https://")!=0)event.Veto();
    });
    m_browser->Bind(wxEVT_WEBVIEW_NEWWINDOW,[this,browser,generation](wxWebViewEvent& event) {
        event.Veto();
        if(m_browser!=browser||generation!=m_browser_generation)return;
        auto url=event.GetURL().ToStdString(wxConvUTF8);
        if(m_session.callback(url,generation))render();
        else if(url.compare(0,8,"https://")==0 && m_browser)m_browser->LoadURL(text(url));
    });
    m_browser->Bind(wxEVT_WEBVIEW_ERROR,[this,browser,generation](wxWebViewEvent& event) {
        if(m_browser!=browser||generation!=m_browser_generation||
           (!event.GetURL().empty()&&event.GetURL()!=browser->GetCurrentURL()))return;
        m_browser_deadline=std::chrono::steady_clock::time_point::max();
        // Do not display WebView's error text: it may contain the full URL.
        if(m_clear_only||m_session.snapshot().state==HA::State::Authorizing) {
            BOOST_LOG_TRIVIAL(warning) << "[HonorAccount] attempt=" << generation
                << " stage=webview result=error page=unknown error_category=" << event.GetInt();
            m_browser_initializing=false;
            browser_failed("荣耀授权页面未能打开，请稍后重试或联系软件提供方");render();
        }
    });
    m_browser_host->GetSizer()->Add(m_browser,1,wxEXPAND|wxRESERVE_SPACE_EVEN_IF_HIDDEN);
    if(!clear_only) {m_summary->Hide();m_browser_host->Show();}
    Layout();
    m_browser->LoadURL("about:blank");return true;
}
void AccountWorkspace::probe_browser_presentation()
{
    if(m_browser_probe_pending||m_browser_loaded_url.empty()||
       m_browser_loaded_url!=m_browser->GetCurrentURL())return;
    const auto page=HA::classify_authorization_page(
        m_browser_loaded_url.ToStdString(wxConvUTF8),m_session.config().callback_uri);
    if(page==HA::AuthorizationPage::Blank||page==HA::AuthorizationPage::Callback||
       page==HA::AuthorizationPage::Blocked)return;
    m_browser_probe_pending=true;
    m_browser_probe_navigation=m_browser_navigation;
    m_browser->RunScriptAsync(honor_account_first_presentation_probe(page!=HA::AuthorizationPage::OtherHttps),
        &m_browser_probe_navigation);
}
void AccountWorkspace::update_browser_zoom()
{
    if(!m_browser||!m_browser_host)return;
    const auto viewport=m_browser_host->ToDIP(m_browser_host->GetClientSize());
    const auto zoom=honor_account_zoom_factor_if_ready(m_browser_ready,viewport);
    if(zoom)m_browser->SetZoomFactor(*zoom);
}
void AccountWorkspace::prepare_browser()
{
    if(m_browser_reset)return; // Multiple about:blank events share one reset.
    if(!HonorBrowserProfile::prepare(m_browser)) {
        BOOST_LOG_TRIVIAL(warning) << "[HonorAccount] stage=browser_prepare result=failed";
        m_browser_initializing=false;
        browser_failed("荣耀登录页面无法准备，请检查 WebView2 运行时后重试；待清理记录将保留清理请求");return;
    }
    BOOST_LOG_TRIVIAL(info) << "[HonorAccount] stage=browser_prepare result=ready persistent=1";
    if(m_session.browser_reset_pending()) {
        BOOST_LOG_TRIVIAL(info) << "[HonorAccount] stage=browser_reset result=start";
        m_browser_reset=HonorBrowserProfile::reset(m_browser);return;
    }
    if(m_clear_only) {
        m_browser_initializing=false;m_logout_message="本机荣耀登录状态和验证记录已清除";return;
    }
    navigate_authorization();
}
void AccountWorkspace::navigate_authorization()
{
    if(!m_browser||!m_browser_initializing||m_session.snapshot().state!=HA::State::Authorizing)return;
    const auto url=std::move(m_pending_authorization);m_pending_authorization.clear();
    m_browser_initializing=false;
    m_browser_deadline=std::chrono::steady_clock::time_point::max();
    m_browser_show_deadline=std::chrono::steady_clock::now()+std::chrono::seconds(20);
    BOOST_LOG_TRIVIAL(info) << "[HonorAccount] attempt=" << m_browser_generation
        << " stage=auth_navigation result=start page="
        << HA::authorization_page_name(HA::classify_authorization_page(url,m_session.config().callback_uri));
    m_browser->LoadURL(text(url));render();
}
void AccountWorkspace::login()
{
    if(m_clear_only||m_browser)return;
    m_logout_message.clear();
    m_session.login();
    render();
}
void AccountWorkspace::logout()
{
    const bool clear=m_clear_login->GetValue();
    if(!m_account->logout(clear)) {render();return;}
    m_logout_message.clear();close_browser();
    if(clear) {
        if(m_session.browser_reset_pending()) {
            m_logout_message="已退出，正在清除本机荣耀登录和验证记录…";
            if(!open_browser({},true))m_logout_message="已退出，本机登录记录清理未确认；请重新打开软件后重试";
        } else {
            m_logout_message="已退出；本机荣耀网页登录记录清理未确认";
        }
    }
    render();
}
} // namespace Slic3r::GUI
