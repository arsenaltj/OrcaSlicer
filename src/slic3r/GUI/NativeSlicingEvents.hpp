#pragma once

#include <wx/event.h>

namespace Slic3r {
class SlicingProcessCompletedEvent;

namespace GUI {
// Defined and handled by Plater. Presentation adapters observe this event
// without changing native completion, cancellation or error handling.
wxDECLARE_EVENT(EVT_PROCESS_COMPLETED, Slic3r::SlicingProcessCompletedEvent);
// Raised after the native height-range editor replaces its child controls.
wxDECLARE_EVENT(EVT_OBJECT_LAYER_CONTROLS_REBUILT, wxCommandEvent);
}
}
