#pragma once

#include <wx/dcbuffer.h>

namespace Slic3r::GUI {

#ifdef __WXMSW__
class ClientBufferedPaintDC final : public wxBufferedDC {
public:
    explicit ClientBufferedPaintDC(wxWindow* window) : m_paint(window)
    {
        SetWindow(window);
        const wxRect client = window->GetClientRect();
        wxSize extent = client.GetSize();
        extent.IncTo(wxSize(1, 1));
        // Match the paint DC depth so GDI can copy the client buffer directly.
        m_bitmap.CreateWithLogicalSize(extent, m_paint.GetContentScaleFactor(), wxBITMAP_SCREEN_DEPTH);
        Init(&m_paint, m_bitmap);
        GetImpl()->InheritAttributes(window);
        SetClippingRegion(client);
    }

    ~ClientBufferedPaintDC() override { UnMask(); }

private:
    wxPaintDC m_paint;
    wxBitmap m_bitmap;
};
#else
using ClientBufferedPaintDC = wxAutoBufferedPaintDC;
#endif

} // namespace Slic3r::GUI
