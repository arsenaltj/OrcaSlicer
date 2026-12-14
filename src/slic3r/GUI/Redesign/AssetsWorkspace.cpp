#include "AssetsWorkspace.hpp"
#include "RedesignTheme.hpp"
#include "RedesignWidgets.hpp"
#include "../AI/ModelGeneration/LibraryWorkspaceService.hpp"
#include "../Widgets/WebView.hpp"
#include "../GUI.hpp"
#include "../I18N.hpp"
#include "slic3r/Utils/HonorAccount/HonorOAuth.hpp"
#include "libslic3r/Utils.hpp"
#include <wx/filename.h>
#include <wx/filedlg.h>
#include <wx/filesys.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/webview.h>
#include <wx/uri.h>
#include <wx/weakref.h>

namespace Slic3r::GUI {
namespace {
wxString installed_url() {
    return wxFileSystem::FileNameToURL(wxFileName(from_u8(resources_dir())+"/web/model_library/index.html"));
}
bool installed_document(const wxString& url) {
    const wxURI uri(url);
    if (uri.GetScheme() != "file" || !uri.GetServer().empty() || uri.HasQuery() || uri.HasFragment()) return false;
    auto actual = wxFileSystem::URLToFileName(url);
    auto expected = wxFileSystem::URLToFileName(installed_url());
    const int flags = wxPATH_NORM_DOTS | wxPATH_NORM_ABSOLUTE;
    return actual.Normalize(flags) && expected.Normalize(flags) && actual.SameAs(expected);
}
}
AssetsWorkspace::AssetsWorkspace(wxWindow* parent)
    :wxPanel(parent)
{
    SetBackgroundColour(RedesignTheme::background_colour());SetSizer(new wxBoxSizer(wxVERTICAL));
    m_messages.configure([this] { return m_loaded && m_web && IsShownOnScreen(); },
        [this](Presentation::Dirty) { flush_messages(); }, "library-html");
    Bind(wxEVT_SHOW,[this](wxShowEvent& event) {
        if (event.GetEventObject() == this) {
            // Both creating the WebView and suspending its script belong
            // outside the synchronous Show/Hide path.
            CallAfter([this] { set_presented(IsShownOnScreen()); });
        }
        event.Skip();
    });
}
AssetsWorkspace::~AssetsWorkspace() {
    m_messages.stop();
    if(m_service) {m_service->subscribe({});m_service->visible(false);}
}
void AssetsWorkspace::attach(std::shared_ptr<LibraryWorkspaceService> service,
                             std::function<void(bool)> detail_layout) {
    m_service=std::move(service);
    m_detail_layout=std::move(detail_layout);
    wxWeakRef<AssetsWorkspace> weak(this);
    m_service->set_publication_picker([weak](const std::string& pattern) {
        std::vector<boost::filesystem::path> paths;
        if (!weak || !weak->IsShownOnScreen()) return paths;
        wxFileDialog dialog(weak.get(), _L("选择发布文件"), wxEmptyString, wxEmptyString,
            _L("支持的文件") + wxS("|") + wxString::FromUTF8(pattern), wxFD_OPEN | wxFD_FILE_MUST_EXIST | wxFD_MULTIPLE);
        if (dialog.ShowModal() == wxID_OK) {
            wxArrayString files;
            dialog.GetPaths(files);
            for (const auto& file : files) paths.emplace_back(file.ToStdWstring());
        }
        return paths;
    });
    m_service->subscribe([this](const nlohmann::json& value){send(value);});
    m_service->set_project_available(m_project);
    if(IsShownOnScreen()) set_presented(true);
}
void AssetsWorkspace::set_presented(bool value) {
    Presentation::assert_gui_thread();
    if (m_presented == value && (m_web || m_fallback || !value)) return;
    if (m_presented != value && m_detail_active) {
        m_presented=value;
        update_detail_layout();
    } else m_presented=value;
    if(value) load();
    if(m_service && !m_fallback) m_service->visible(value);
    if(value) {
        if(m_loaded && !m_channel.ready()) send_initialization();
        m_messages.resume();
    }
}
void AssetsWorkspace::prepare()
{
    load();
}
void AssetsWorkspace::update_detail_layout()
{
    // Resizing the WebView from the message callback can reenter its host.
    CallAfter([this] {
        if (m_detail_layout) m_detail_layout(m_presented && m_detail_active);
    });
}
void AssetsWorkspace::set_project_available(bool available) {
    m_project=available;if(m_service) m_service->set_project_available(available);
}
void AssetsWorkspace::send(const nlohmann::json& value) {
    Presentation::assert_gui_thread();
    if(!m_web || !m_loaded || !installed_document(m_web->GetCurrentURL())) return;
    const auto type = value.value("type", "");
    if (type == "publicationComplete") m_publication_success = true;
    if (type == "account" && !value.value("hasDetail", false)) m_publication_success = false;
    if (type == "publicationComplete" && m_detail_active) {
        m_detail_active = false;
        update_detail_layout();
    } else if ((type == "detail" || (type == "publication" && !value.value("active", false) &&
                  value.value("hasDetail", false))) && !m_detail_active && !m_publication_success) {
        m_detail_active=true;
        update_detail_layout();
    } else if ((type == "account" && m_detail_active && !value.value("hasDetail",false)) ||
               (type == "publication" && value.value("active", false) && m_detail_active)) {
        m_detail_active=false;
        update_detail_layout();
    }
    m_channel.push(value);
    // Account/geometry/control messages keep their order. Inactive must reach
    // WebGL even after wx has hidden the host, to stop its animation loop.
    // Import progress reaches the WebView as the native reader pumps UI events.
    if (value.value("type",std::string()) == "inactive" || value.contains("importPercent")) {
        flush_messages();
        return;
    }
    m_messages.request(Presentation::Dirty::Content);
}
void AssetsWorkspace::flush_messages() {
    Presentation::assert_gui_thread();
    if (!m_loaded || !m_web || !installed_document(m_web->GetCurrentURL())) return;
    if (!m_channel.ready()) { send_initialization();return; }
    auto batch = m_channel.take();
    if (batch.empty()) return;
    // The shared adapter submits without waiting. wxWebView::RunScript pumps
    // wxYield and can deadlock when inactive is sent from a show/freeze event.
    if (!WebView::RunScript(m_web,"window.modelLibraryReceiveBatch("+wxString::FromUTF8(nlohmann::json(batch).dump())+");")) {
        m_channel.retry(std::move(batch));
        wxLogWarning("模型库页面消息提交失败，请重新进入模型库。");
    }
}
void AssetsWorkspace::send_initialization() {
    Presentation::assert_gui_thread();
    if(!m_loaded || !m_web || m_channel.ready() || !m_initialization.is_object() ||
        !installed_document(m_web->GetCurrentURL())) return;
    // Retain the same control message until its matching ready response. An
    // explicit re-presentation can recover a failed script submission without
    // creating a new document/account identity or reloading the whole page.
    if(!WebView::RunScript(m_web,"window.modelLibraryReceive("+wxString::FromUTF8(m_initialization.dump())+");"))
        wxLogWarning("模型库页面初始化失败，请重新进入模型库。");
}
void AssetsWorkspace::show_unavailable() {
    if (m_fallback) return;
    m_loaded=false;
    m_detail_active=false;
    update_detail_layout();
    m_service->visible(false);
    m_service->ready(false);
    if (m_web) m_web->Hide();

    auto* panel = new wxPanel(this);
    m_fallback = panel;
    panel->SetBackgroundColour(RedesignTheme::background_colour());
    auto* layout = new wxBoxSizer(wxVERTICAL);
    panel->SetSizer(layout);
    layout->AddStretchSpacer();
    auto* message = new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("暂时无法打开线上模型库"));
    RedesignTheme::style_text(message, RedesignTheme::primary_text_colour(), 14);
    layout->Add(message, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, FromDIP(12));
    auto* retry = new RoundedActionButton(panel, wxString::FromUTF8("重试"), true, 40);
    retry->SetMinSize(FromDIP(wxSize(120, 40)));
    layout->Add(retry, 0, wxALIGN_CENTER_HORIZONTAL);
    layout->AddStretchSpacer();
    retry->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        CallAfter([this] {
            if (!m_fallback) return;
            if (m_web) {
                GetSizer()->Detach(m_web);
                m_web->Destroy();
                m_web=nullptr;
            }
            GetSizer()->Detach(m_fallback);
            m_fallback->Hide();
            m_fallback->Destroy();
            m_fallback=nullptr;
            set_presented(m_presented);
        });
    });
    GetSizer()->Add(panel, 1, wxEXPAND);
    Layout();
}
void AssetsWorkspace::load() {
    if(m_web || m_fallback || !m_service) return;
    m_web=WebView::CreateWebView(this,"about:blank");
    if(!m_web) {
        show_unavailable();
        return;
    }
    m_web->Hide();m_web->SetBackgroundColour(RedesignTheme::background_colour());GetSizer()->Add(m_web,1,wxEXPAND);
    m_web->EnableContextMenu(false);
    m_web->Bind(wxEVT_WEBVIEW_NAVIGATING,[](wxWebViewEvent& event) {
        if(!installed_document(event.GetURL()) && event.GetURL()!="about:blank") event.Veto();
    });
    m_web->Bind(wxEVT_WEBVIEW_NEWWINDOW,[this](wxWebViewEvent& event) {
        event.Veto();
        const wxURI link(event.GetURL());
        if (m_loaded && m_presented && m_web && installed_document(m_web->GetCurrentURL()) &&
            link.GetScheme() == "https" && !link.GetServer().empty() && link.GetUserInfo().empty())
            wxLaunchDefaultBrowser(event.GetURL());
    });
    m_web->Bind(wxEVT_WEBVIEW_ERROR,[this](wxWebViewEvent& event) {
        if (event.GetEventObject()==m_web) show_unavailable();
    });
    m_web->Bind(wxEVT_WEBVIEW_LOADED,[this](wxWebViewEvent& event) {
        if(event.GetEventObject()!=m_web || !installed_document(event.GetURL()) || m_fallback) return;
        m_service->ready(false);m_loaded=true;
        m_detail_active=false;update_detail_layout();
        m_initialization=m_channel.begin(HonorAccount::random_value());
        // Handshake control bypasses the account-data batch.
        send_initialization();
    });
    m_web->Bind(wxEVT_WEBVIEW_SCRIPT_MESSAGE_RECEIVED,[this](wxWebViewEvent& event) {
        if(event.GetEventObject()!=m_web || !m_loaded || !installed_document(m_web->GetCurrentURL())) return;
        const auto text=std::string(event.GetString().utf8_string());if(text.size()>131072) return;
        auto value=nlohmann::json::parse(text,nullptr,false);
        if(!value.is_object()) return;
        const bool publication = value.contains("command") && value.at("command") == "publication";
        if (!publication && text.size() > 8192) return;
        // Commands carry opaque registered identities; the service never accepts a URL or local path.
        for(const auto& field:value.items())
            if(field.key()!="nonce" && field.key()!="command" && field.key()!="scope" && field.key()!="filter" &&
               field.key()!="query" && field.key()!="key" && field.key()!="action" &&
               field.key()!="file" && field.key()!="kind" && field.key()!="active" && field.key()!="comment" &&
               field.key()!="documentGeneration" && field.key()!="accountTag" &&
               field.key()!="accountGeneration" && field.key()!="requestGeneration" && field.key()!="downloadRequest" &&
               !(publication && (field.key()=="publicationSession" || field.key()=="form" ||
                                 field.key()=="selection" || field.key()=="offset"))) return;
        try {
            const auto accepted=m_channel.accept(value);
            if(accepted==LibraryPresentationChannel::Acceptance::Ready) {
                m_web->Show();Layout();m_service->ready();m_messages.resume();
            } else if(accepted==LibraryPresentationChannel::Acceptance::Command && m_presented && IsShownOnScreen()) {
                const auto command=value.value("command","");
                if (command == "back" || command == "query" || command == "detail") m_publication_success = false;
                if (m_detail_active && (command=="back" || command=="query")) {
                    m_detail_active=false;update_detail_layout();
                }
                m_service->command(value);
            }
        } catch(const nlohmann::json::exception&) { /* Reject malformed internal messages. */ }
    });
    WebView::LoadUrl(m_web,installed_url());
}
}
