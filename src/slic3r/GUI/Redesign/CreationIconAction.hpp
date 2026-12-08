#pragma once

#include <functional>
#include <utility>
#include <wx/access.h>
#include <wx/window.h>

namespace Slic3r::GUI {

#if wxUSE_ACCESSIBILITY
class CreationIconActionAccessible final : public wxAccessible
{
public:
    CreationIconActionAccessible(wxWindow* window, wxAccRole role, wxString default_action,
                              std::function<bool()> selected = {})
        : wxAccessible(window), m_role(role), m_default_action(std::move(default_action)), m_selected(std::move(selected))
    {
    }
    wxAccStatus GetName(int child, wxString* name) override
    {
        if (child != 0) return wxACC_NOT_IMPLEMENTED;
        *name = GetWindow()->GetName();
        return wxACC_OK;
    }
    wxAccStatus GetRole(int child, wxAccRole* role) override
    {
        if (child != 0) return wxACC_NOT_IMPLEMENTED;
        *role = m_role;
        return wxACC_OK;
    }
    wxAccStatus GetState(int child, long* state) override
    {
        if (!m_selected) return wxAccessible::GetState(child, state);
        if (child != 0) return wxACC_NOT_IMPLEMENTED;
        const auto* window = GetWindow();
        *state = window->IsEnabled() ? wxACC_STATE_SYSTEM_FOCUSABLE : wxACC_STATE_SYSTEM_UNAVAILABLE;
        if (window->HasFocus()) *state |= wxACC_STATE_SYSTEM_FOCUSED;
        if (!window->IsShownOnScreen()) *state |= wxACC_STATE_SYSTEM_INVISIBLE;
        *state |= wxACC_STATE_SYSTEM_SELECTABLE;
        if (m_selected()) *state |= wxACC_STATE_SYSTEM_SELECTED;
        return wxACC_OK;
    }
    wxAccStatus GetDefaultAction(int child, wxString* action) override
    {
        if (child != 0) return wxACC_NOT_IMPLEMENTED;
        *action = m_default_action;
        return wxACC_OK;
    }
    wxAccStatus DoDefaultAction(int child) override
    {
        if (child != 0 || !GetWindow()->IsEnabled()) return wxACC_NOT_SUPPORTED;
        wxCommandEvent event(wxEVT_BUTTON, GetWindow()->GetId());
        event.SetEventObject(GetWindow());
        wxPostEvent(GetWindow(), event);
        return wxACC_OK;
    }

private:
    wxAccRole m_role;
    wxString m_default_action;
    std::function<bool()> m_selected;
};
#endif

inline void bind_creation_icon_enter(wxWindow* control)
{
    // wxWidgets may handle Enter as a top-level dialog navigation key before
    // the focused custom panel receives wxEVT_KEY_DOWN.
    control->Bind(wxEVT_CHAR_HOOK, [control](wxKeyEvent& event) {
        if (control->HasFocus() && control->IsEnabled() && event.GetModifiers() == wxMOD_NONE &&
            (event.GetKeyCode() == WXK_RETURN || event.GetKeyCode() == WXK_NUMPAD_ENTER)) {
            wxCommandEvent command(wxEVT_BUTTON, control->GetId());
            command.SetEventObject(control);
            control->ProcessWindowEvent(command);
        } else {
            event.Skip();
        }
    });
}

} // namespace Slic3r::GUI
