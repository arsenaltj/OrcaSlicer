#include "slic3r/GUI/ModelGenerationPanel.hpp"
#include "WorkbenchStyle.hpp"
#include "ModelGenerationPresentation.hpp"
#include "WorkbenchHistorySnapshot.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/GUI/I18N.hpp"
#include "slic3r/GUI/Redesign/RedesignPaintPanel.hpp"
#include "slic3r/GUI/Widgets/TextInput.hpp"
#include <wx/statbmp.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/scrolwin.h>
#include <wx/notebook.h>
#include <wx/dialog.h>
#include <wx/menu.h>
#include <wx/sizer.h>
#include <wx/wupdlock.h>
#include <wx/choicdlg.h>
#include <wx/weakref.h>
#include <wx/datetime.h>
#include <cstring>

namespace Slic3r::GUI {
using namespace ModelGenerationPresentation;
namespace {
class WorkbenchHistoryThumbnail final : public wxPanel {
public:
    explicit WorkbenchHistoryThumbnail(wxWindow* parent) : wxPanel(parent)
    {
        SetBackgroundColour(wxColour(22, 22, 25));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        prepare_redesign_restore_background(this, true);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(GetBackgroundColour()));
            dc.Clear();
            const wxBitmap& bitmap = m_bitmap.IsOk() ? m_bitmap : m_fallback;
            if (bitmap.IsOk())
                dc.DrawBitmap(bitmap, (GetClientSize().x - bitmap.GetWidth()) / 2,
                              (GetClientSize().y - bitmap.GetHeight()) / 2, true);
        });
        rescale();
    }

    void set_image(const wxImage& image)
    {
        m_source = image.IsOk() ? image.Copy() : wxImage();
        rebuild_bitmap();
    }

    void rescale()
    {
        const wxSize extent = FromDIP(wxSize(96, 96));
        SetMinSize(extent);
        SetMaxSize(extent);
        m_fallback = create_scaled_bitmap("workbench_object", this, 40);
        rebuild_bitmap();
    }

private:
    void rebuild_bitmap()
    {
        m_bitmap = wxBitmap();
        if (m_source.IsOk()) {
            const wxSize target = FromDIP(wxSize(96, 96));
            const wxSize fitted = fit_workbench_thumbnail_size(
                m_source.GetWidth(), m_source.GetHeight(), target.x, target.y);
            if (fitted.x > 0 && fitted.y > 0)
                m_bitmap = wxBitmap(m_source.Scale(fitted.x, fitted.y, wxIMAGE_QUALITY_BILINEAR));
        }
        Refresh(false);
    }

    wxBitmap m_bitmap, m_fallback;
    wxImage m_source;
};

class WorkbenchHistoryCard final : public wxPanel {
public:
    WorkbenchHistoryCard(wxWindow* parent, std::function<void(const std::string&)> open,
                         std::function<void(const std::string&, bool)> action)
        : wxPanel(parent)
    {
        SetCanFocus(true);
        SetBackgroundColour(wxColour(22, 22, 25));
        prepare_redesign_restore_background(this, true);
        m_surface = new WorkbenchPanel(this, true);
        m_surface->SetBackgroundColour(GetBackgroundColour());
        prepare_redesign_restore_background(m_surface, true);
        auto* container = new wxBoxSizer(wxVERTICAL);
        container->Add(m_surface, 1, wxEXPAND);
        SetSizer(container);
        auto* row = new wxBoxSizer(wxVERTICAL);
        m_visual = new WorkbenchHistoryThumbnail(m_surface);
        row->Add(m_visual, 0, wxALIGN_CENTER_HORIZONTAL | wxALL, FromDIP(6));
        m_name = new wxStaticText(m_surface, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
            wxST_ELLIPSIZE_END | wxST_NO_AUTORESIZE);
        m_name->SetForegroundColour(wxColour(235, 235, 235));
        m_name->SetBackgroundColour(GetBackgroundColour());
        row->Add(m_name, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(8));
        m_state = new wxStaticText(m_surface, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
            wxST_ELLIPSIZE_END | wxST_NO_AUTORESIZE);
        m_state->SetBackgroundColour(GetBackgroundColour());
        row->Add(m_state, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(8));
        m_surface->SetSizer(row);
        Bind(wxEVT_CHAR_HOOK, [this, open](wxKeyEvent& event) {
            const int key = event.GetKeyCode();
            if (event.GetModifiers() != wxMOD_NONE ||
                (key != WXK_RETURN && key != WXK_NUMPAD_ENTER && key != WXK_SPACE)) {
                event.Skip();
                return;
            }
            if (IsEnabled() && !m_key.empty()) {
                const std::string selected_key = m_key;
                open(selected_key);
            }
        });
        for (wxWindow* window : std::array<wxWindow*, 5>{{this, m_surface, m_visual, m_name, m_state}}) {
            window->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
                SetFocus();
                event.Skip();
            });
            window->Bind(wxEVT_LEFT_UP, [this, open](wxMouseEvent&) { open(m_key); });
            window->Bind(wxEVT_CONTEXT_MENU, [this, action](wxContextMenuEvent& event) {
                const std::string key = m_key;
                if (key.empty()) return;
                wxMenu menu;
                const int export_id = wxWindow::NewControlId();
                const int remove_id = wxWindow::NewControlId();
                menu.Append(export_id, _L("导出模型"));
                menu.AppendSeparator();
                menu.Append(remove_id, _L("删除模型"));
                menu.Enable(export_id, m_actions_allowed);
                menu.Enable(remove_id, m_actions_allowed);
                menu.Bind(wxEVT_MENU, [action, key, remove_id](wxCommandEvent& command) {
                    action(key, command.GetId() == remove_id);
                });
                wxPoint position = event.GetPosition();
                position = position == wxDefaultPosition ? wxPoint(GetClientSize().x / 2, GetClientSize().y / 2)
                                                        : ScreenToClient(position);
                PopupMenu(&menu, position);
            });
        }
    }

    void update(const ModelLibraryEntry& entry, const ModelGenerationUIHistoryEntry* image,
                bool current, bool can_switch, bool highlighted)
    {
        m_entry = entry;
        m_actions_allowed = can_switch;
        m_key = workbench_history_key(entry);
        for (wxWindow* window : std::array<wxWindow*, 5>{{this, m_surface, m_visual, m_name, m_state}})
            if (window->GetBackgroundColour() != wxColour(22, 22, 25)) window->SetBackgroundColour(wxColour(22, 22, 25));
        const auto size = FromDIP(wxSize(112, 162));
        const bool resized = GetMinSize() != size;
        if (resized) {
            SetMinSize(size);
            m_visual->rescale();
            m_name->SetMinSize(FromDIP(wxSize(96, 18)));
            m_state->SetMinSize(FromDIP(wxSize(96, 22)));
        }
        if (m_name->GetLabel() != entry.title) m_name->SetLabel(entry.title);
        const auto label = current ? _L("当前模型") : entry.accepted_finishing ? _L("已接受版本") : _L("历史模型");
        if (m_state->GetLabel() != label) m_state->SetLabel(label);
        const auto state_colour = current ? wxColour(255, 194, 39) : wxColour(165, 165, 170);
        if (!m_initialized || m_current != current || m_highlighted != highlighted || m_state->GetForegroundColour() != state_colour) {
            m_surface->set_selected(current || highlighted);
            m_state->SetForegroundColour(state_colour);
            m_current = current; m_highlighted = highlighted;
        }
        const bool enabled = can_switch || current;
        if (IsEnabled() != enabled) Enable(enabled);
        const auto tooltip = entry.title + "\n" + entry.details;
        if (GetToolTipText() != tooltip)
            for (wxWindow* window : std::array<wxWindow*, 5>{{this, m_surface, m_visual, m_name, m_state}}) window->SetToolTip(tooltip);
        if (image && image->thumbnail_ready && (!m_initialized || resized || m_thumbnail_revision != image->thumbnail_revision)) {
            if (image->thumbnail_width > 0 && image->thumbnail_height > 0 &&
                image->thumbnail_rgb.size() == size_t(image->thumbnail_width) * image->thumbnail_height * 3) {
                wxImage pixels(image->thumbnail_width, image->thumbnail_height);
                std::memcpy(pixels.GetData(), image->thumbnail_rgb.data(), image->thumbnail_rgb.size());
                if (image->thumbnail_alpha.size() == size_t(image->thumbnail_width) * image->thumbnail_height) {
                    pixels.InitAlpha();
                    std::memcpy(pixels.GetAlpha(), image->thumbnail_alpha.data(), image->thumbnail_alpha.size());
                }
                m_visual->set_image(pixels);
            } else m_visual->set_image(wxImage());
            m_thumbnail_revision = image->thumbnail_revision;
        }
        m_initialized = true;
    }
    void update_actions(bool can_switch, const boost::filesystem::path& displayed)
    {
        m_actions_allowed = can_switch;
        const bool current = m_entry.model_path == displayed;
        if (m_current != current) {
            m_surface->set_selected(current || m_highlighted);
            m_state->SetLabel(current ? _L("当前模型") :
                m_entry.accepted_finishing ? _L("已接受版本") : _L("历史模型"));
            m_state->SetForegroundColour(current ? wxColour(255, 194, 39) : wxColour(165, 165, 170));
            m_current = current;
        }
        const bool enabled = can_switch || current;
        if (IsEnabled() != enabled) Enable(enabled);
    }
private:
    ModelLibraryEntry m_entry;
    std::string m_key;
    WorkbenchPanel* m_surface;
    WorkbenchHistoryThumbnail* m_visual;
    wxStaticText *m_name, *m_state;
    uint64_t m_thumbnail_revision {0};
    bool m_highlighted {false};
    bool m_initialized {false}, m_current {false}, m_actions_allowed {false};
};


}

void ModelGenerationPanel::update_workbench_history_actions()
{
    if (!m_workbench_history.upload) return;
    const bool allowed = can_replace_model_asset();
    if (m_workbench_history.upload->IsEnabled() != allowed) m_workbench_history.upload->Enable(allowed);
    for (auto* view : {&m_workbench_history, &m_creation_history})
        for (const auto& pair : view->cards)
            static_cast<WorkbenchHistoryCard*>(pair.second)->update_actions(allowed, m_displayed_model_path);
}

wxWindow* ModelGenerationPanel::build_workbench_history(wxWindow* parent, WorkbenchHistoryView& view)
{
    auto* panel = view.panel = new WorkbenchPanel(parent);
    panel->SetMinSize(FromDIP(wxSize(workbench_overview_history_width, 200)));
    panel->SetBackgroundColour(wxColour(32, 32, 34));
    prepare_redesign_restore_background(panel, true);
    auto* root = new wxBoxSizer(wxVERTICAL);
    view.title = new wxStaticText(panel, wxID_ANY,
        m_shell_smart_creation ? _L("历史模型") : _L("选择模型"));
    view.title->SetForegroundColour(wxColour(235, 235, 235));
    auto* heading = new wxBoxSizer(wxHORIZONTAL);
    heading->Add(view.title, 1, wxALIGN_CENTER_VERTICAL);
    root->Add(heading, 0, wxEXPAND | wxALL, FromDIP(12));
    auto* search = new TextInput(panel, wxEmptyString, wxEmptyString, "workbench_search");
    const wxColour search_background(49, 49, 54);
    const wxColour search_text(235, 235, 235);
    search->SetName("ai_content_color");
    search->SetBackgroundColor(StateColor(search_background));
    search->SetTextColor(StateColor(search_text));
    search->SetMinSize(FromDIP(wxSize(160, 32)));
    view.search = search->GetTextCtrl();
    // TextInput paints the rounded frame around a separate native editor.
    view.search->SetBackgroundColour(search_background);
    prepare_redesign_restore_background(view.search, true);
    view.search->SetForegroundColour(search_text);
    view.search->SetHint(_L("搜索模型"));
    view.search->Bind(wxEVT_TEXT, [this](wxCommandEvent& event) {
        const auto& query = event.GetString();
        if (m_workbench_history.search->GetValue() != query)
            m_workbench_history.search->ChangeValue(query);
        m_workbench_history_page = 0;
        refresh_workbench_history();
    });
    auto* search_row = new wxBoxSizer(wxHORIZONTAL);
    search_row->Add(search, 1, wxALIGN_CENTER_VERTICAL);
    view.upload = workbench_button(panel, wxEmptyString);
    view.upload->SetIcon("workbench_upload");
    view.upload->SetName(_L("导入模型"));
    view.upload->SetToolTip(_L("导入模型"));
    view.upload->SetMinSize(FromDIP(wxSize(32, 32)));
    view.upload->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_workbench_import_feedback && can_replace_model_asset()) choose_local_model();
    });
    search_row->Add(view.upload, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(6));
    root->Add(search_row, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(12));
    auto* tools = new wxBoxSizer(wxHORIZONTAL);
    const std::array<wxString, 4> labels {_L("全部模型"), _L("单色模型"), _L("多色模型"), _L("原始模型")};
    const std::array<wxString, 4> icons {"workbench_history_all", "workbench_history_monochrome",
        "workbench_history_multicolor", "workbench_history_original"};
    for (size_t index = 0; index < labels.size(); ++index) {
        auto* filter = view.filters[index] = workbench_button(panel, wxEmptyString);
        filter->SetName(labels[index]);
        filter->SetToolTip(labels[index]);
        filter->SetIcon(icons[index]);
        filter->SetMinSize(FromDIP(wxSize(32, 32)));
        filter->SetBackgroundColor(index == 0 ? wxColour(77, 77, 79) : wxColour(22, 22, 25));
        filter->Bind(wxEVT_BUTTON, [this, index](wxCommandEvent&) {
            m_workbench_history_filter = int(index);
            m_workbench_history_page = 0;
            refresh_workbench_history();
        });
        tools->Add(filter, 0, wxRIGHT, FromDIP(6));
    }
    tools->AddStretchSpacer();
    auto* refresh = workbench_button(panel, _L("刷新"));
    refresh->SetIcon("refresh");
    refresh->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { cancel_library_loading(); load_library_entries(true); });
    refresh->SetLabel(wxEmptyString);
    refresh->SetToolTip(_L("刷新模型"));
    refresh->SetMinSize(FromDIP(wxSize(32, 32)));
    tools->Add(refresh, 0);
    root->Add(tools, 0, wxEXPAND | wxALL, FromDIP(12));
    view.status = new wxStaticText(panel, wxID_ANY, wxEmptyString);
    view.status->SetForegroundColour(wxColour(165, 165, 170));
    root->Add(view.status, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(12));
    view.scroller = new WorkbenchScrolledWindow(panel, wxID_ANY,
        wxDefaultPosition, wxDefaultSize, wxVSCROLL);
    view.scroller->SetScrollRate(0, FromDIP(12));
    view.scroller->SetBackgroundColour(panel->GetBackgroundColour());
    prepare_redesign_restore_background(view.scroller, true);
    auto* scroller_sizer = new wxBoxSizer(wxVERTICAL);
    view.scroller->SetSizer(scroller_sizer);
    view.grid = new wxGridSizer(2, FromDIP(8), FromDIP(8));
    scroller_sizer->Add(view.grid, 0, wxEXPAND);
    root->Add(view.scroller, 1, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(12));
    auto* pages = new wxBoxSizer(wxHORIZONTAL);
    pages->AddStretchSpacer();
    const auto page_button = [&](const wxString& icon, const wxString& label, bool mirror, auto action) {
        auto* button = workbench_button(panel, wxEmptyString);
        button->set_scaled_icon(icon.ToStdString(), 16, mirror);
        button->SetName(label);
        button->SetToolTip(label);
        button->SetMinSize(FromDIP(wxSize(28, 28)));
        button->Bind(wxEVT_BUTTON, [this, action](wxCommandEvent&) { action(); refresh_workbench_history(); });
        pages->Add(button, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(4));
        return button;
    };
    view.first = page_button("workbench_page_edge", _L("首页"), true,
        [this] { m_workbench_history_page = 0; });
    view.previous = page_button("workbench_page_step", _L("上一页"), true,
        [this] { if (m_workbench_history_page) --m_workbench_history_page; });
    view.page_label = new wxStaticText(panel, wxID_ANY, "1 / 1");
    view.page_label->SetForegroundColour(wxColour(165, 165, 170));
    pages->Add(view.page_label, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, FromDIP(6));
    view.next = page_button("workbench_page_step", _L("下一页"), false,
        [this] { ++m_workbench_history_page; });
    view.last = page_button("workbench_page_edge", _L("末页"), false,
        [this] { m_workbench_history_page = m_workbench_history_pages - 1; });
    pages->AddStretchSpacer();
    root->Add(pages, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(12));
    root->AddSpacer(FromDIP(12));
    panel->SetSizer(root);
    panel->Hide();
    return panel;
}

void ModelGenerationPanel::set_smart_creation_presentation(bool smart)
{
    m_shell_smart_creation = smart;
    const wxString title = smart ? _L("历史模型") : _L("选择模型");
    for (auto* view : {&m_workbench_history, &m_creation_history}) {
        if (!view->title || view->title->GetLabel() == title) continue;
        view->title->SetLabel(title);
        view->panel->Layout();
    }
}

void ModelGenerationPanel::set_workbench_history_status(const wxString& status)
{
    for (auto* view : {&m_workbench_history, &m_creation_history})
        if (view->status && view->status->GetLabel() != status) view->status->SetLabel(status);
}

void ModelGenerationPanel::refresh_workbench_history()
{
    if (!m_workbench_history.panel || m_shutdown) return;
    const auto search = m_workbench_history.search->GetValue();
    if (m_creation_history.search && m_creation_history.search->GetValue() != search)
        m_creation_history.search->ChangeValue(search);
    const bool can_switch = !m_workbench_import_feedback && can_replace_model_asset();
    const auto entries = filtered_workbench_history_entries(
        m_library_entries, search.Lower(), m_workbench_history_filter);
    constexpr size_t page_size = 10;
    const size_t pages = std::max<size_t>(1, (entries.size() + page_size - 1) / page_size);
    m_workbench_history_pages = pages;
    if (m_workbench_history_reveal) {
        const auto target = std::find_if(entries.begin(), entries.end(), [&](const auto* entry) {
            return entry->job_id == m_workbench_history_highlight;
        });
        if (target != entries.end()) m_workbench_history_page = size_t(target - entries.begin()) / page_size;
    }
    m_workbench_history_page = std::min(m_workbench_history_page, pages - 1);
    std::set<std::string> all_keys;
    for (const auto& entry : m_library_entries) all_keys.insert(workbench_history_key(entry));

    for (auto* history : {&m_workbench_history, &m_creation_history}) {
        if (!history->panel) continue;
        auto& view = *history;
        const int scroll_y = view.scroller->GetViewStart().y;
        view.page_label->SetLabel(wxString::Format("%llu / %llu",
            static_cast<unsigned long long>(m_workbench_history_page + 1), static_cast<unsigned long long>(pages)));
        view.first->Enable(m_workbench_history_page > 0);
        view.previous->Enable(m_workbench_history_page > 0);
        view.next->Enable(m_workbench_history_page + 1 < pages);
        view.last->Enable(m_workbench_history_page + 1 < pages);
        view.upload->Enable(can_switch);
        std::vector<std::string> visible;
        bool sizes_changed = false;
        const size_t begin = m_workbench_history_page * page_size;
        for (size_t index = begin; index < std::min(entries.size(), begin + page_size); ++index) {
            const auto& entry = *entries[index];
            const auto key = workbench_history_key(entry);
            visible.push_back(key);
            const bool current = entry.model_path == m_displayed_model_path;
            auto& cached = view.cards[key];
            if (!cached) {
                cached = new WorkbenchHistoryCard(view.scroller,
                    [this](const auto& selected_key) { open_workbench_history_entry(selected_key); },
                    [this](const auto& selected_key, bool remove) {
                        if (remove) delete_workbench_history_entry(selected_key);
                        else export_workbench_history_entry(selected_key);
                    });
                cached->Hide();
            }
            const auto found = std::find_if(m_ui_history_entries.begin(), m_ui_history_entries.end(),
                [&](const auto& value) { return value.asset_key == key; });
            sizes_changed = sizes_changed || cached->GetMinSize() != FromDIP(wxSize(112, 162));
            static_cast<WorkbenchHistoryCard*>(cached)->update(entry,
                found == m_ui_history_entries.end() ? nullptr : &*found, current, can_switch, entry.job_id == m_workbench_history_highlight);
        }
        for (size_t i = 0; i < view.filters.size(); ++i) {
            const StateColor colour(i == size_t(m_workbench_history_filter)
                ? wxColour(77, 77, 79) : wxColour(22, 22, 25));
            if (view.filters[i]->GetBackgroundColor() != colour)
                view.filters[i]->SetBackgroundColor(colour);
        }
        if (visible != view.visible_keys || sizes_changed) {
            wxWindowUpdateLocker lock(view.scroller);
            view.grid->Clear(false);
            for (const auto& pair : view.cards) pair.second->Hide();
            for (const auto& key : visible) {
                auto* card = view.cards.at(key);
                card->Show(); view.grid->Add(card, 0, wxEXPAND);
            }
            view.visible_keys = std::move(visible);
            view.scroller->Layout();
            view.scroller->FitInside();
            view.scroller->Scroll(0, m_workbench_history_reveal ? 0 : scroll_y);
        }
        for (auto it = view.cards.begin(); it != view.cards.end();) {
            if (!all_keys.count(it->first)) { it->second->Destroy(); it = view.cards.erase(it); }
            else ++it;
        }
    }
    m_workbench_history_reveal = false;
    const auto status = m_ui_history_loading ? _L("正在读取模型…") :
        !m_ui_history_error.empty() ? wxString::FromUTF8(m_ui_history_error.c_str()) :
        wxString::Format(_L("%llu 个模型"), static_cast<unsigned long long>(entries.size()));
    set_workbench_history_status(status);
}

void ModelGenerationPanel::open_workbench_history_entry(const std::string& key)
{
    if (m_workbench_import_feedback || !can_replace_model_asset()) return;
    const auto found = std::find_if(m_library_entries.begin(), m_library_entries.end(),
        [&](const auto& entry) { return workbench_history_key(entry) == key; });
    if (found == m_library_entries.end()) {
        set_workbench_history_status(_L("模型列表已变化，请刷新后重试。"));
        return;
    }
    if (!AI::is_model_artifact(found->model_path)) {
        if (found->can_direct_import && m_history_native_import && !m_library_removals->blocked(*found)) {
            // The progress dialog processes events that can replace the entry vector.
            const auto path = found->model_path;
            m_history_native_import(path);
        } else set_workbench_history_status(_L("当前模型暂不能导入切片。"));
        return;
    }
    load_library_entry(found->model_path, found->reference_image_path, found->ai_image_path,
        found->palette, found->palette_roles, found->use_printable_colors, found->color_intent_path,
        found->color_intent_schema, found->color_intent_sha256, found->job_id, found->title, false, found->repair_index);
}

void ModelGenerationPanel::export_workbench_history_entry(const std::string& key)
{
    if (m_workbench_import_feedback || !can_replace_model_asset()) return;
    const auto found = std::find_if(m_library_entries.begin(), m_library_entries.end(),
        [&](const auto& entry) { return workbench_history_key(entry) == key; });
    if (found == m_library_entries.end()) {
        set_workbench_history_status(_L("模型列表已变化，旧菜单操作已取消。"));
        return;
    }
    export_library_entry(*found);
}

void ModelGenerationPanel::delete_workbench_history_entry(const std::string& key)
{
    if (m_shutdown) return;
    if (!can_replace_model_asset()) {
        report_library_deletion_error(_L("当前模型正在处理或有未保存的修改，请完成或取消当前操作后再删除。"));
        return;
    }
    const auto found = std::find_if(m_library_entries.begin(), m_library_entries.end(),
        [&](const auto& entry) { return workbench_history_key(entry) == key; });
    if (found == m_library_entries.end()) {
        report_library_deletion_error(_L("模型列表已变化，旧菜单操作已取消。"));
        return;
    }

    delete_library_entry(*found);
}

} // namespace Slic3r::GUI
