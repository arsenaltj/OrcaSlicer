#pragma once

#include "slic3r/GUI/Redesign/RedesignRestorePresentation.hpp"

#include "slic3r/GUI/AI/Model/ModelFilePath.hpp"

#include "slic3r/GUI/3DScene.hpp"
#include "slic3r/GUI/Presentation/UiRuntime.hpp"
#include "slic3r/AI/Contracts/IModelArtifactConsumer.hpp"
#include "slic3r/GUI/AI/Model/VertexColorRegionEditor.hpp"
#include "slic3r/GUI/AI/Model/SurfaceSelection.hpp"
#include "slic3r/GUI/AI/Model/SurfaceSelectionRefinement.hpp"
#include "slic3r/GUI/AI/Model/SurfaceSelectionState.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/GUI/AI/Model/BeautyLeafEdits.hpp"
#include "slic3r/GUI/AI/Model/BeautyCellEdits.hpp"
#include "SecondaryRegionEvidence.hpp"
#include "ReadonlyEvidenceRender.hpp"
#include "ModelColorPreviewShader.hpp"
#include "ModelLibraryModelThumbnail.hpp"
#include "ModelPreviewTexture.hpp"
#include "ModelPreviewNormals.hpp"
#include "ModelPreviewGeometry.hpp"
#include "ModelPreviewFrame.hpp"
#include "ModelPreviewCamera.hpp"
#include "slic3r/GUI/View3DNavigator.hpp"
#include "BeautySourceSnapshot.hpp"
#include "ModelHistoryMetadata.hpp"
#include "ModelHistoryOpen.hpp"
#include "ModelOriginalAppearance.hpp"
#include "ModelOriginalSurfaceSampler.hpp"
#include "ModelPreviewPalette.hpp"
#include "ModelPreviewColorControls.hpp"
#include "HonorSuiteMix.hpp"
#include "WorkbenchRoundBasePreview.hpp"
#include "ModelSemanticColoring.hpp"
#include "PortraitColorBlockCache.hpp"
#include "PortraitNativePartitionCache.hpp"
#include "NativeWorkbenchCheckpoint.hpp"
#include "PrinterFilamentRestoreSnapshot.hpp"
#include "slic3r/GUI/I18N.hpp"
#include <unordered_set>
#include <functional>
#include <utility>
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/GUI_Utils.hpp"
#include "slic3r/GUI/GLModel.hpp"
#include "slic3r/GUI/GLShader.hpp"
#include "slic3r/GUI/GLTexture.hpp"
#include "slic3r/GUI/OpenGLManager.hpp"
#include "libslic3r/Format/OBJ.hpp"
#include "libslic3r/Geometry.hpp"
#include "libslic3r/Utils.hpp"
#include "libslic3r/Model.hpp"
#include "libslic3r/TriangleMesh.hpp"

#include <boost/log/trivial.hpp>
#include <boost/filesystem/fstream.hpp>
#include <glad/gl.h>
#include <wx/dcclient.h>
#include <wx/dialog.h>
#include <wx/glcanvas.h>
#include <wx/panel.h>
#include <wx/button.h>
#include <wx/scrolwin.h>
#include <wx/splitter.h>
#include <wx/stattext.h>
#include <wx/timer.h>
#include <wx/stdpaths.h>
#include <wx/weakref.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <exception>
#include <functional>
#include <memory>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

namespace Slic3r::GUI {
struct BeautyPaintGeometry;
struct External3mfFilamentDraft;
struct WorkbenchRegionColors;

class ModelPreview3D final : public wxPanel
{
public:
    enum class SelectionGesture { Lasso, Brush, Protect, Similar, Orbit, Paint, LassoPaint, LassoErase, BrushErase, Eyedropper };
    using SelectionState = AI::SurfaceSelectionPersistence::SelectionState;
    using FaceColorOverrides = AI::SurfaceSelectionPersistence::FaceColorOverrides;
    using SubfaceColorOverrides = AI::SemanticColoring::SubfaceColors;
    struct WorkbenchSurfaceColor {
        PreviewPalette::Color color {};
        std::optional<size_t> preferred_slot;
    };
    struct WorkbenchSurfaceSubface : WorkbenchSurfaceColor {
        size_t face_id {0};
        uint8_t depth {0}, path {0};
    };
    struct WorkbenchSurfacePalette {
        std::vector<WorkbenchSurfaceColor> faces;
        std::vector<WorkbenchSurfaceSubface> subfaces;
    };
    struct PrinterFilamentMatchResult {
        std::optional<AI::ModelMatchedColors> matched;
        std::vector<std::string> missing_colors;
        std::string error;
    };
    struct HonorSuiteSemanticPresentation {
        bool active {false};
        int progress {0};
        std::string geometry_id;
        std::string request_context;
        wxString message;
    };
    wxWindow* workbench_overlay_parent() const { return m_preview_host; }
    wxWindow* workbench_viewport_window() const { return m_canvas; }
    int workbench_viewport_top() const { return m_canvas ? m_canvas->GetPosition().y : 0; }
    void attach_workbench_navigation(wxWindow* parent, wxWindow* bottom_anchor) {
        if (!m_navigator) m_navigator = std::make_unique<WorkbenchViewNavigator>();
        wxWeakRef<ModelPreview3D> weak(this);
        m_navigator->attach_surface(parent, bottom_anchor,
            [weak]() -> Transform3d { return weak ? weak->view_rotation() : Transform3d::Identity(); },
            [weak](const Transform3d& rotation) {
                if (!weak) return;
                weak->set_auto_rotation(false);
                weak->invalidate_beauty_paint_view();
                weak->m_camera_rotation.set(rotation);
                weak->m_canvas->Refresh(false);
            },
            [weak] { return weak && !weak->viewport_layout_pending() && weak->viewport_shown(); });
    }
    enum class InitialView { Automatic, WorkbenchFront };
    using OrbitPolicy = ModelPreviewCameraRotation::OrbitPolicy;
    enum class WorkbenchShading { Palette, White, Material, Normals };

    explicit ModelPreview3D(wxWindow* parent, bool retain_surface_attributes = false,
                            InitialView initial_view = InitialView::Automatic,
                            OrbitPolicy orbit_policy = OrbitPolicy::Legacy)
        : wxPanel(parent), m_retain_surface_attributes(retain_surface_attributes), m_initial_view(initial_view),
          m_camera_rotation(orbit_policy)
    {
        Presentation::background_tasks().on_shutdown(this, [this] { begin_background_shutdown(); });
        wxString trace_value;
        const bool trace = wxGetEnv("ORCASLICER_UI_LATENCY_TRACE", &trace_value) && trace_value == "1";
        const auto started = std::chrono::steady_clock::now();
        auto trace_stage = [trace, &started](const char* stage) {
            if (trace)
                BOOST_LOG_TRIVIAL(info) << "AI canvas build: " << stage << " elapsed_ms="
                    << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
        };
        SetBackgroundColour(wxGetApp().get_window_default_clr());
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        m_splitter = new wxSplitterWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
            wxSP_LIVE_UPDATE | wxSP_3DSASH);
        m_splitter->SetMinimumPaneSize(FromDIP(170));
        m_saved_splitter_sash = FromDIP(360);
        m_preview_host = new wxPanel(m_splitter);
        auto* preview_sizer = new wxBoxSizer(wxVERTICAL);
        m_canvas = OpenGLManager::create_wxglcanvas(*m_preview_host);
        m_canvas->SetMinSize(wxSize(FromDIP(360), FromDIP(260)));
        preview_sizer->Add(m_canvas, 1, wxEXPAND);
        m_preview_host->SetSizer(preview_sizer);
        m_controls_scroll = new wxScrolledWindow(m_splitter, wxID_ANY, wxDefaultPosition, wxDefaultSize,
            wxVSCROLL | wxBORDER_NONE);
        m_controls_scroll->SetScrollRate(0, FromDIP(12));
        auto* controls_sizer = new wxBoxSizer(wxVERTICAL);
        m_color_trial = new ModelPreviewColorControls(m_controls_scroll);
        controls_sizer->Add(m_color_trial, 0, wxEXPAND);
        m_controls_scroll->SetSizer(controls_sizer);
        m_splitter->SplitHorizontally(m_preview_host, m_controls_scroll, FromDIP(360));
        m_splitter->Bind(wxEVT_SPLITTER_SASH_POS_CHANGED, [this](wxSplitterEvent& event) {
            m_saved_splitter_sash = event.GetSashPosition();
            event.Skip();
        });
        sizer->Add(m_splitter, 1, wxEXPAND);
        m_region_prepare_status = new wxStaticText(this, wxID_ANY, wxEmptyString);
        sizer->Add(m_region_prepare_status, 0, wxEXPAND | wxALL, FromDIP(6));
        m_region_prepare_status->Hide();
        m_region_prepare_timer.SetOwner(this);
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { finish_region_preparation(); }, m_region_prepare_timer.GetId());
        m_rotation_timer.SetOwner(this);
        Bind(wxEVT_TIMER,[this](wxTimerEvent&) {
            const auto now=std::chrono::steady_clock::now();
            const double seconds=std::chrono::duration<double>(now-m_rotation_tick).count();
            m_rotation_tick=now;
            if (!IsShownOnScreen() || !m_has_model || m_workbench_input_locked ||
                m_dragging || m_drawing_selection) {
                set_auto_rotation(false);return;
            }
            m_camera_rotation.turn(std::min(seconds,0.1)*0.35);
            m_canvas->Refresh(false);
        },m_rotation_timer.GetId());
        m_surface_timer.SetOwner(this);
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { finish_surface_selection(); }, m_surface_timer.GetId());
        m_semantic_timer.SetOwner(this);
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { finish_semantic_coloring(); }, m_semantic_timer.GetId());
        m_color_trial->Hide();
        m_controls_scroll->Hide();
        m_color_trial->on_project_colors_changed = [this] {
            // A filament transaction commits a remapped model before the
            // workbench has a chance to refresh its palette.  Defer this
            // callback until the transaction has published the new slot
            // table; otherwise the old face/semantic caches can be walked
            // while their slot identities are being removed.
            if (!m_project_color_sync_suspended) synchronize_project_colors();
        };
        m_color_trial->capture_native_palette_basis = [this]() -> WorkbenchNativePaletteBasis {
            if (!m_native_portrait_partition) return {};
            return [partition = m_native_portrait_partition, geometry = m_geometry_id,
                    triangles = m_triangle_count](size_t count) {
                return native_workbench_automatic_basis(*partition, geometry, triangles, count);
            };
        };
        m_color_trial->workbench_printer_source = [this]() -> ModelPreviewColorControls::State* {
            return m_printer_filament_restore && m_printer_filament_restore->geometry_id == m_geometry_id
                ? &m_printer_filament_restore->color_trial : nullptr;
        };
        m_color_trial->on_locks_changed = [this] { refresh_region_color_inputs(); };
        m_color_trial->on_changed = [this] {
            ++m_color_trial_revision;
            m_round_base_material_color.reset();
            m_trial_toggle_started = std::chrono::steady_clock::now();
            m_color_trial_enabled = m_color_trial->enabled();
            m_trial_palette = m_color_trial->colors();
            // Legacy portrait candidates remain readable from metadata, but
            // native automatic coloring now exclusively owns the rendered
            // palette.  Semantic evidence is retained for on-demand region
            // labels; old recoloring models and automatic overrides are not.
            if (!m_suppress_semantic_change && (m_semantic_ready || m_semantic_model)) {
                m_selected_color_block.reset();
                m_semantic_model.reset();
                m_selection_model.reset();
                m_automatic_face_colors.clear();
                m_automatic_subface_colors.clear();
                m_semantic_ready = false;
                m_color_trial->set_semantic_mode(false);
                m_color_trial->set_semantic_status(_L("已使用原生 AI 配色区域；语义只在自动划区时作为选区标签。"), false);
            }
            refresh_region_colors();
            m_canvas->Refresh(false);
            if (m_color_trial_changed) m_color_trial_changed(m_trial_palette.size());
            BOOST_LOG_TRIVIAL(info) << "AI color trial toggled: enabled=" << m_color_trial_enabled
                << ", palette=" << m_trial_palette.size() << ", geometry_reloaded=false";
        };
        m_color_trial->on_honor_mix_count = [this](int count) { request_honor_mix_preview(count); };
        m_color_trial->on_source_changed = [this](int previous, int next) {
            if (previous != next) clear_honor_mix();
            if (!m_restoring_printer_input && previous == 1 && next != 1 &&
                next != ModelPreviewColorControls::honor_suite_source)
                restore_printer_filament_preview_source();
            if (next == ModelPreviewColorControls::honor_suite_source) {
                m_printer_filament_restore.reset();
                if (m_color_trial->honor_suite_request_pending()) update_semantic_coloring();
                else if (m_honor_suite_application_complete) m_honor_suite_application_complete(false);
            } else if (previous == ModelPreviewColorControls::honor_suite_source) {
                const std::string request_context = m_semantic_submission_context;
                const std::string geometry_id = m_semantic_submission_geometry;
                if (m_semantic_controller) m_semantic_controller->cancel();
                m_semantic_timer.Stop();
                publish_honor_suite_semantic_progress(false, 0, wxEmptyString,
                    request_context, geometry_id);
                m_color_blocks.reset();
                m_selected_color_block.reset();
                m_automatic_face_colors.clear();
                m_automatic_subface_colors.clear();
                m_semantic_model.reset();
                m_semantic_ready = false;
                m_semantic_submission_context.clear();
                m_semantic_submission_geometry.clear();
                m_canvas->Refresh(false);
            }
        };
        trace_stage("color_controls");
        m_color_trial->on_region_changed = [this] {
            rebuild_semantic_preview_from_cached_result();
            m_canvas->Refresh(false);
        };
        SetSizer(sizer);

        m_context = wxGetApp().init_glcontext(*m_canvas);
        trace_stage("gl_context");
        m_canvas->Bind(wxEVT_PAINT, &ModelPreview3D::on_paint, this);
        m_canvas->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            invalidate_beauty_paint_view();
            request_viewport_refresh();
            event.Skip();
        });
        m_canvas->Bind(wxEVT_DPI_CHANGED, [this](wxDPIChangedEvent& event) {
            invalidate_beauty_paint_view();
            request_viewport_refresh();
            event.Skip();
        });
        m_canvas->Bind(wxEVT_IDLE, [this](wxIdleEvent& event) {
            if (!m_in_paint && !window_dpi_layout_pending(m_canvas) && m_preview_frame.take_viewport_refresh())
                m_canvas->Refresh(false);
            event.Skip();
        });
        m_canvas->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
            if (m_workbench_input_locked) return;
            if (handle_navigator_mouse(event)) return;
            set_auto_rotation(false);
            const bool edit_view = point_in_edit_view(event.GetPosition());
            if (edit_view && m_selection_enabled && !selection_busy() && !event.AltDown() &&
                m_selection_gesture != SelectionGesture::Orbit &&
                m_selection_gesture != SelectionGesture::Similar && m_selection_gesture != SelectionGesture::Eyedropper &&
                !beauty_color_stroke(m_selection_gesture))
                set_selection_preview_suppressed(false);
            m_dragging = true;
            m_drag_moved = false;
            m_drag_start = event.GetPosition();
            m_last_mouse = event.GetPosition();
            m_drawing_selection = edit_view && m_selection_enabled && !selection_busy() && !event.AltDown() &&
                m_selection_gesture != SelectionGesture::Orbit && m_selection_gesture != SelectionGesture::Similar &&
                m_selection_gesture != SelectionGesture::Eyedropper;
            if (m_drawing_selection) {
                m_stroke.clear();
                const wxPoint point = edit_view_point(event.GetPosition());
                m_stroke.emplace_back(point.x, point.y);
                if (m_beauty_paint_entry && beauty_color_stroke(m_selection_gesture) && !begin_beauty_paint_drag())
                    m_drawing_selection = false;
                m_canvas->Refresh(false);
            }
            if (!m_canvas->HasCapture())
                m_canvas->CaptureMouse();
            m_canvas->SetFocus();
        });
        m_canvas->Bind(wxEVT_LEFT_UP, [this](wxMouseEvent& event) {
            if (m_workbench_input_locked) return;
            if (handle_navigator_mouse(event)) return;
            if (m_drawing_selection) {
                const wxPoint point = edit_view_point(event.GetPosition());
                m_stroke.emplace_back(point.x, point.y);
                if (m_beauty_paint_entry && beauty_color_stroke(m_selection_gesture))
                    commit_beauty_paint_drag();
                else submit_surface_selection();
            } else if (m_selection_enabled && !m_drag_moved && !event.AltDown() &&
                       (m_selection_gesture == SelectionGesture::Similar || m_selection_gesture == SelectionGesture::Eyedropper) &&
                       point_in_edit_view(event.GetPosition())) {
                if (m_selection_gesture == SelectionGesture::Similar) set_selection_preview_suppressed(false);
                select_at(event.GetPosition());
            }
            finish_drag();
        });
        m_canvas->Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent&) {
            if (!wxGetMouseState().LeftIsDown())
                finish_drag();
        });
        m_canvas->Bind(wxEVT_MOTION, [this](wxMouseEvent& event) {
            if (m_workbench_input_locked) return;
            if (handle_navigator_mouse(event)) return;
            if (event.RightIsDown() && m_canvas->HasCapture()) {
                const wxPoint current = event.GetPosition();
                const auto bounds = preview_bounds();
                const double radius = std::max(0.001, 0.5 * bounds.size().norm());
                const double scale = 2.0 * fitted_half_height(bounds, edit_view_width(), m_canvas->GetClientSize().y)
                    / std::max(1, m_canvas->GetClientSize().y) / radius;
                invalidate_beauty_paint_view();
                m_pan_x += (current.x - m_last_mouse.x) * scale;
                m_pan_y -= (current.y - m_last_mouse.y) * scale;
                m_last_mouse = current; m_canvas->Refresh(false); return;
            }
            if (!m_dragging || !event.LeftIsDown())
                return;
            const wxPoint current = event.GetPosition();
            if (m_drawing_selection) {
                const wxPoint point = edit_view_point(current);
                if ((Vec2d(point.x, point.y) - m_stroke.back()).squaredNorm() >= 4.0) {
                    m_stroke.emplace_back(point.x, point.y);
                    if (m_beauty_paint_entry) advance_beauty_paint_drag();
                }
                m_canvas->Refresh(false);
                return;
            }
            if (!m_drag_moved) {
                const wxPoint distance = current - m_drag_start;
                m_drag_moved = distance.x * distance.x + distance.y * distance.y > FromDIP(3) * FromDIP(3);
            }
            if (!m_drag_moved)
                return;
            if (m_navigator) m_navigator->reset();
            invalidate_beauty_paint_view();
            m_camera_rotation.orbit((current.x - m_last_mouse.x) * 0.012,
                                    (current.y - m_last_mouse.y) * 0.012);
            m_last_mouse = current;
            m_canvas->Refresh(false);
        });
        m_canvas->Bind(wxEVT_MOUSEWHEEL, [this](wxMouseEvent& event) {
            if (m_workbench_input_locked) return;
            if (handle_navigator_mouse(event)) return;
            if (m_drawing_selection && !m_beauty_paint_entry) return;
            if (m_drawing_selection) finish_drag();
            invalidate_beauty_paint_view();
            const int delta = event.GetWheelDelta();
            if (delta == 0)
                return;
            const double turns = double(event.GetWheelRotation()) / double(delta);
            m_zoom = std::clamp(m_zoom * std::pow(1.15, turns), 0.45, 12.0);
            m_canvas->Refresh(false);
        });
        m_canvas->Bind(wxEVT_RIGHT_DOWN, [this](wxMouseEvent& event) {
            if (m_workbench_input_locked) return;
            if (handle_navigator_mouse(event)) return;
            set_auto_rotation(false);
            if (m_drawing_selection) finish_drag();
            m_last_mouse = event.GetPosition();
            if (!m_canvas->HasCapture()) m_canvas->CaptureMouse();
        });
        m_canvas->Bind(wxEVT_RIGHT_UP, [this](wxMouseEvent& event) {
            if (m_workbench_input_locked || handle_navigator_mouse(event)) return;
            finish_drag();
        });
        m_canvas->Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent&) {
            if (m_navigator) m_navigator->reset();
            cancel_beauty_paint_drag();
            m_dragging = false; m_drawing_selection = false; m_stroke.clear(); m_canvas->Refresh(false);
        });
        m_canvas->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& event) {
            if (m_workbench_input_locked) return;
            if (!event.ControlDown() && (event.GetKeyCode() == 'F' || event.GetKeyCode() == 'f')) {
                focus_selection(); return;
            }
            if (m_beauty_view && m_beauty_history && event.CmdDown() && !event.AltDown() &&
                (event.GetKeyCode() == 'Z' || event.GetKeyCode() == 'z' ||
                 ((event.GetKeyCode() == 'Y' || event.GetKeyCode() == 'y') && !event.ShiftDown()))) {
                m_beauty_history(event.ShiftDown() || event.GetKeyCode() == 'Y' || event.GetKeyCode() == 'y'); return;
            }
            if (!m_selection_enabled) {
                event.Skip();
                return;
            }
            if (event.ControlDown() && (event.GetKeyCode() == 'Z' || event.GetKeyCode() == 'z')) {
                if (event.ShiftDown()) redo_selection(); else undo_selection();
                return;
            }
            if (event.GetKeyCode() == WXK_ESCAPE) {
                if (m_drawing_selection || selection_busy() || m_deferred_selection) {
                    finish_drag();
                    m_deferred_selection = {};
                    cancel_surface_selection(); notify_selection_changed();
                } else if (!beauty_color_stroke(m_selection_gesture) && m_selection_gesture != SelectionGesture::Eyedropper)
                    clear_selection();
                return;
            }
            event.Skip();
        });
    }

    void begin_background_shutdown() {
        m_rotation_timer.Stop(); m_semantic_timer.Stop(); m_surface_timer.Stop(); m_region_prepare_timer.Stop();
        if (m_region_preparation) m_region_preparation->canceled = true;
        cancel_surface_selection();
        if (m_semantic_controller) m_semantic_controller->cancel();
        auto& runner = Presentation::background_tasks();
        runner.retire(m_surface_worker); runner.retire(m_region_prepare_worker);
        if (m_semantic_controller) { auto thread = m_semantic_controller->begin_shutdown(); runner.retire(thread); }
    }

    ~ModelPreview3D() override {
        Presentation::background_tasks().remove_shutdown_hook(this);
        const bool region_was_running = m_region_preparation && !m_region_preparation->done.load();
        if (m_region_preparation) m_region_preparation->canceled = true;
        m_rotation_timer.Stop();
        m_semantic_timer.Stop();
        publish_honor_suite_semantic_progress(false, 0, wxEmptyString,
            m_semantic_submission_context, m_semantic_submission_geometry);
        m_semantic_controller.reset();
        cancel_surface_selection();
        m_surface_timer.Stop();
        if (m_surface_worker.joinable()) m_surface_worker.join();
        m_region_prepare_timer.Stop();
        // The worker owns only CPU data. Cooperatively cancel before joining;
        // ordinary model switches invalidate the generation and never wait.
        if (m_region_prepare_worker.joinable()) {
            const auto started = std::chrono::steady_clock::now();
            m_region_prepare_worker.join();
            BOOST_LOG_TRIVIAL(info) << "AI selection preparation shutdown: wait_ms="
                << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count()
                << ", running_before_cancel=" << region_was_running;
        }
        clear();
        if (m_context && m_canvas) m_canvas->SetCurrent(*m_context);
        for (auto& label : m_comparison_label_textures) label.reset();
        m_workbench_backdrop_geometry.reset();
        m_workbench_backdrop_shader.reset();
        m_navigator.reset();
    }

    bool retains_surface_attributes() const { return m_retain_surface_attributes; }

    struct ViewState {
        ModelPreviewCameraRotation camera_rotation;
        double zoom;
        BoundingBoxf3 bounds;
        double pan_x, pan_y;
    };
    ViewState view_state() const {
        return {m_camera_rotation, m_zoom, m_bounds, m_pan_x, m_pan_y};
    }
    void restore_view(const ViewState& state) {
        invalidate_beauty_paint_view();
        m_camera_rotation = state.camera_rotation;
        if (m_navigator) m_navigator->reset();
        m_zoom = state.zoom; m_bounds = state.bounds;
        m_pan_x = state.pan_x; m_pan_y = state.pan_y;
        m_canvas->Refresh(false);
    }

    struct FileStamp {
        std::filesystem::file_time_type modified;
        uintmax_t bytes {0};
        bool valid {false};
    };

    // Appearance captured immediately before applying the printer palette.
    // It is separate from the applied slot mapping so switching back to an
    // automatic/manual source can restore the exact editable preview.
    using PrinterFilamentRestoreSnapshot = Slic3r::GUI::PrinterFilamentRestoreSnapshot;

    static bool model_prepare_timing_enabled()
    {
        const char* timing = std::getenv("ORCASLICER_MODEL_PREPARE_TIMING");
        return timing && timing[0] == '1' && timing[1] == '\0';
    }

    // CPU-only data: prepare on a worker, then adopt on the GUI thread. Neither
    // OBJ parsing nor per-triangle color/normal preparation needs an OpenGL context.
    struct PreparedModel {
        GLModel::Geometry geometry;
        std::optional<GLModel::PreparedGeometry> render_geometry;
        std::optional<GLModel::PreparedGeometry> manual_render_geometry;
        GLModel::Geometry current_appearance_geometry;
        std::optional<GLModel::PreparedGeometry> current_appearance_render_geometry;
        GLModel::Geometry direct_original_geometry;
        std::optional<GLModel::PreparedGeometry> direct_original_render_geometry;
        std::vector<float> surface_vertices;
        std::vector<Vec2f> surface_colors;
        bool surface_attributes_ready {false};
        std::optional<ModelPreviewTexture::Prepared> texture_upload, current_texture_upload, original_texture_upload;
        enum class RenderPreparation { Unprepared, Preparing, Ready, Failed, Canceled, Consumed };
        RenderPreparation render_preparation {RenderPreparation::Unprepared};

        bool installable() const
        { return render_preparation == RenderPreparation::Unprepared || render_preparation == RenderPreparation::Ready; }

        // Freeze CPU geometry and its exact bounds before the GUI adopts it.
        // Synchronous consumers can still use the unprepared geometry.
        void prepare_render_geometry(const std::function<bool()>& canceled = {}, bool share_exact_vertices = false)
        {
            if (render_preparation == RenderPreparation::Ready) return;
            // Cancellation restores all owned inputs below. An explicit retry
            // can prepare them again, while the canceled payload stays
            // un-installable until a complete new preparation succeeds.
            if (render_preparation == RenderPreparation::Canceled)
                render_preparation = RenderPreparation::Unprepared;
            if (render_preparation != RenderPreparation::Unprepared)
                throw std::runtime_error("模型预览准备结果已失效，请重新加载。");
            const bool trace_prepare = model_prepare_timing_enabled();
            const auto started = trace_prepare ? std::chrono::steady_clock::now() :
                std::chrono::steady_clock::time_point{};
            render_preparation = RenderPreparation::Preparing;
            bool was_canceled = false, shared_geometry = false;
            const auto stopped = [&] {
                if (!was_canceled && canceled && canceled()) was_canceled = true;
                return was_canceled;
            };
            std::optional<GLModel::PreparedGeometry> frozen, manual, current, original;
            std::optional<ModelPreviewTexture::Prepared> texture, current_texture, original_texture;
            std::vector<float> vertices;
            std::vector<Vec2f> colors;
            try {
            const auto check_canceled = [&] {
                if (stopped()) throw std::runtime_error("模型预览准备已取消。");
            };
            check_canceled();
            prepare_region_colors(stopped);
            check_canceled();
            // Build a complete payload locally. A cancellation or exception must
            // never expose a partially prepared texture/geometry set to the GUI.
            if (has_source_appearance && !face_color_overrides.empty())
                manual.emplace(GLModel::prepare_geometry(
                    ModelPreviewGeometry::manual_color_geometry(mesh, corner_normals, face_color_overrides, stopped), stopped));
            if (!texture_surface.faces.empty())
                texture.emplace(ModelPreviewTexture::prepare(texture_surface, mesh, corner_normals, {}, stopped));
            if (current_appearance_distinct && !current_appearance_texture_surface.faces.empty())
                current_texture.emplace(ModelPreviewTexture::prepare(current_appearance_texture_surface,
                    mesh, corner_normals, {}, stopped));
            if (direct_original_source && !direct_original_is_current &&
                !direct_original_source->origin_texture_surface().faces.empty())
                original_texture.emplace(ModelPreviewTexture::prepare(direct_original_source->origin_texture_surface(),
                    direct_original_source->origin_mesh().its, direct_original_corner_normals, {}, stopped));
            if (!share_exact_vertices) {
                vertices = geometry.vertices;
                colors.reserve(geometry.vertices_count());
                for (size_t v = 0; v < geometry.vertices_count(); ++v) {
                    if ((v & 16383) == 0) check_canceled();
                    colors.push_back(geometry.extract_tex_coord_2(v));
                }
            }
            if (share_exact_vertices) {
                auto shared = ModelPreviewGeometry::share_exact_vertices(mesh, geometry, stopped);
                if (shared) {
                    frozen.emplace(GLModel::prepare_geometry(std::move(*shared), stopped));
                    shared_geometry = true;
                }
            }
            if (!frozen) frozen.emplace(GLModel::prepare_geometry(std::move(geometry), stopped));
            if (!current_appearance_geometry.is_empty())
                current.emplace(GLModel::prepare_geometry(std::move(current_appearance_geometry), stopped));
            if (!direct_original_geometry.is_empty())
                original.emplace(GLModel::prepare_geometry(std::move(direct_original_geometry), stopped));
            check_canceled();
            if (shared_geometry) geometry = {}; // Release only after all cancellation points.
            render_geometry = std::move(frozen);
            manual_render_geometry = std::move(manual);
            current_appearance_render_geometry = std::move(current);
            direct_original_render_geometry = std::move(original);
            texture_upload = std::move(texture);
            current_texture_upload = std::move(current_texture);
            original_texture_upload = std::move(original_texture);
            surface_vertices = std::move(vertices);
            surface_colors = std::move(colors);
            surface_attributes_ready = !share_exact_vertices;
            render_preparation = RenderPreparation::Ready;
            if (trace_prepare)
                BOOST_LOG_TRIVIAL(info) << "AI preview prepare stage: render_geometry elapsed_ms="
                    << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
            } catch (...) {
                if (frozen && !shared_geometry) geometry = std::move(*frozen).release_geometry();
                if (current) current_appearance_geometry = std::move(*current).release_geometry();
                if (original) direct_original_geometry = std::move(*original).release_geometry();
                render_preparation = was_canceled ? RenderPreparation::Canceled : RenderPreparation::Failed;
                throw;
            }
        }
        const GLModel::Geometry& render_data() const
        { return render_geometry ? render_geometry->geometry() : geometry; }

        AI::ModelArtifactTextureSurface texture_surface;
        AI::ModelArtifactTextureSurface current_appearance_texture_surface;
        std::shared_ptr<ModelOriginalSurfaceSampler> direct_original_source;
        std::vector<Vec3f> direct_original_corner_normals;
        std::string direct_original_sha256;
        std::string direct_original_geometry_id;
        std::string direct_original_error;
        bool direct_original_is_current {false};
        indexed_triangle_set mesh;
        std::vector<RGBA> vertex_colors;
        BoundingBoxf3 bounds;
        boost::filesystem::path path;
        FileStamp stamp;
        size_t triangles {0};
        size_t vertices {0};
        size_t colors {0};
        std::vector<PreviewPalette::Color> trial_palette;
        std::shared_ptr<const PreviewPalette::Histogram> trial_histogram;
        int ai_source_color_count {0};
        std::shared_ptr<PreviewPalette::AutomaticColorUnits> automatic_color_units;
        std::string geometry_id;
        std::string artifact_sha256;
        std::vector<Vec3f> corner_normals;
        FaceColorOverrides face_color_overrides;
        std::optional<SelectionState> selection;
        std::optional<ModelPreviewColorControls::State> color_trial;
        std::vector<PreviewPalette::Color> discrete_colors;
        std::optional<std::vector<PreviewPalette::Color>> history_colors;
        std::optional<PreviewPalette::AutomaticColorBasis> default_workbench_palette;
        std::shared_ptr<const ModelHistoryScene> history_scene;
        bool reuse_history_scene {false};
        bool external_texture_dependencies {false};
        std::optional<PrinterFilamentRestoreSnapshot> printer_filament_restore;
        std::shared_ptr<const PortraitColorBlocks::Result> color_blocks;
        std::shared_ptr<const NativePortrait::NativePortraitPartition> native_portrait_partition;
        nlohmann::json native_workbench_partition_reference;
        std::shared_ptr<const NativeWorkbenchCheckpoint> native_workbench_checkpoint;
        // Short-lived read leases travel only to installation, never into the
        // retained preview/cache where they could block a later save.
        std::shared_ptr<const VerifiedModelFiles> installation_files;
        std::shared_ptr<const AI::SemanticColoring::MeshSnapshot> semantic_source;
        FaceColorOverrides saved_semantic_faces;
        SubfaceColorOverrides saved_semantic_subfaces;
        std::shared_ptr<const SemanticRegionEvidence> region_evidence;
        std::string region_runtime_identity, region_evidence_error;
        std::shared_ptr<const SecondaryRegionEvidence> secondary_region_evidence;
        std::string secondary_region_evidence_error;
        std::shared_ptr<const PortraitShapeDetails> shape_details;
        bool shapes_unlocked {false};
        bool has_source_appearance {false};
        bool current_appearance_distinct {false};
        bool baked_surface_paint {false};
        bool round_base_enabled {false};
        OriginalAppearanceReference original_appearance;
        std::string original_appearance_error;
        nlohmann::json leaf_edits;

        std::shared_ptr<const WorkbenchRegionColors> region_colors;
        void prepare_region_colors(const std::function<bool()>& stopped);
        void prepare_default_workbench_palette()
        {
            if (baked_surface_paint || !has_source_appearance || !trial_histogram || color_trial || history_colors ||
                printer_filament_restore || color_blocks || shape_details || !face_color_overrides.empty() ||
                !saved_semantic_faces.empty() || !saved_semantic_subfaces.empty() || !leaf_edits.empty()) return;
            const auto native_basis = [this](size_t count) -> std::optional<PreviewPalette::AutomaticColorBasis> {
                if (!native_portrait_partition) return std::nullopt;
                return native_workbench_automatic_basis(*native_portrait_partition, geometry_id, triangles, count);
            };
            auto result = prepare_workbench_palette_reset(geometry_id, *trial_histogram,
                automatic_color_units.get(), native_basis);
            if (result.basis.valid()) default_workbench_palette = std::move(result.basis);
        }
    };

    static bool prepare_model(const boost::filesystem::path& path, PreparedModel& prepared,
                              std::string& error, const FaceColorOverrides& explicit_overrides = {},
                              const boost::filesystem::path& metadata_path = {}, bool restore_saved_edits = true,
                              const std::function<bool()>& canceled = {}, ModelHistoryMetadata* history_metadata = nullptr,
                              const std::optional<OriginalAppearanceReference>& original_appearance_override = std::nullopt,
                              bool baked_surface_paint = false)
    {
        if (history_metadata) history_metadata->clear();
        const auto started = std::chrono::steady_clock::now();
        const bool trace_prepare = model_prepare_timing_enabled();
        auto trace_tick = started;
        const auto trace_stage = [&](const char* stage) {
            if (!trace_prepare) return;
            const auto now = std::chrono::steady_clock::now();
            BOOST_LOG_TRIVIAL(info) << "AI preview prepare stage: " << stage
                << " elapsed_ms=" << std::chrono::duration<double, std::milli>(now - trace_tick).count();
            trace_tick = std::chrono::steady_clock::now();
        };
        prepared = PreparedModel {};
        auto stop_if_canceled = [&] {
            if (!canceled || !canceled()) return false;
            // No partial CPU result can be installed or cached by a caller.
            prepared = PreparedModel {};
            if (history_metadata) history_metadata->clear();
            error = "Model preview loading canceled.";
            return true;
        };
        if (stop_if_canceled()) return false;
        const FileStamp initial_stamp = file_stamp(path);
        auto record = metadata_path;
        if (record.empty())
            record = AI::beauty_metadata_path(path, original_appearance_library_root(path, {}));
        nlohmann::json restoration_metadata;
        boost::system::error_code record_error;
        const auto record_bytes = boost::filesystem::file_size(AI::model_io_path(record), record_error);
        boost::filesystem::ifstream record_stream(AI::model_io_path(record));
        // Bound auxiliary state independently of the mesh, before JSON allocates.
        if (restore_saved_edits && record_stream && !record_error && record_bytes <= 128ULL * 1024 * 1024) {
            const bool frozen_history = history_metadata && history_metadata->read(record, canceled);
            if (stop_if_canceled()) return false;
            restoration_metadata = frozen_history ? history_metadata->restoration_fields()
                : nlohmann::json::parse(record_stream, nullptr, false);
        }
        const std::string current_hash = AI::is_model_artifact(path) ? AI::model_artifact_sha256(path, canceled) : std::string{};
        if (stop_if_canceled()) return false;
        prepared.baked_surface_paint = baked_surface_paint ||
            AI::saved_surface_paint_matches(restoration_metadata, current_hash);
        TriangleMesh mesh;
        ObjInfo current_appearance;
        AI::ModelArtifactTextureSurface current_texture_surface;
        if (!AI::load_model_artifact(path, mesh, current_appearance, error, canceled, &current_texture_surface,
                nullptr, prepared.baked_surface_paint) || mesh.empty()) {
            if (error == "Model loading canceled.") error = "Model preview loading canceled.";
            else stop_if_canceled();
            return false;
        }
        // Assimp's ReadFile remains indivisible. Stop before the remaining
        // fingerprints, normals and large render arrays once it returns.
        if (stop_if_canceled()) return false;
        trace_stage("decode");
        const indexed_triangle_set& its = mesh.its;
        prepared.geometry_id = AI::SurfaceSelectionPersistence::geometry_fingerprint(its);
        if (stop_if_canceled()) return false;
        trace_stage("geometry_fingerprint");
        nlohmann::json region_reference, secondary_region_reference, shape_reference, restore_shape_reference,
            block_reference, restore_block_reference, native_partition_reference, region_semantics,
            native_color_reduction, final_slot_binding;
        std::string block_semantic_signature;
        prepared.face_color_overrides = explicit_overrides;
        if (restore_saved_edits) {
            const auto& metadata = restoration_metadata;
            std::string state_error;
            if (metadata.is_object()) {
                if (metadata.contains("portrait_preparation") && metadata["portrait_preparation"].is_object()) {
                    const auto& preparation = metadata["portrait_preparation"];
                    const auto preparation_schema = preparation.value("schema", std::string{});
                    prepared.round_base_enabled =
                        (preparation_schema == "orca.portrait-preparation/v1" ||
                         preparation_schema == "orca.portrait-preparation/v2") &&
                        preparation.value("round_base", false) && preparation.value("height_mm", 0.0) == 3.0 &&
                        preparation.value("overlap_mm", 0.0) == 0.2;
                }
                if (metadata.contains("portrait_color_blocks")) block_reference=metadata["portrait_color_blocks"];
                if (metadata.contains("native_portrait_partition"))
                    native_partition_reference = metadata["native_portrait_partition"];
                if (metadata.contains("region_semantics")) region_semantics = metadata["region_semantics"];
                if (metadata.contains("native_color_reduction"))
                    native_color_reduction = metadata["native_color_reduction"];
                if (metadata.contains("final_slot_binding"))
                    final_slot_binding = metadata["final_slot_binding"];
                if(metadata.contains("semantic_color_state") && metadata["semantic_color_state"].is_object())
                    block_semantic_signature=metadata["semantic_color_state"].value("signature",std::string{});
                if (metadata.contains("semantic_region_evidence")) region_reference = metadata["semantic_region_evidence"];
                if (metadata.contains("secondary_region_evidence")) secondary_region_reference = metadata["secondary_region_evidence"];
                if (metadata.contains("portrait_shape_reference")) shape_reference = metadata["portrait_shape_reference"];
                if (metadata.contains("beauty_leaf_edit")) prepared.leaf_edits=metadata["beauty_leaf_edit"];
                prepared.shapes_unlocked = metadata.value("portrait_shapes_unlocked", false);
                if (metadata.contains("color_trial")) {
                    ModelPreviewColorControls::State trial;
                    if (AI::ColorTrialPersistence::decode(metadata["color_trial"], its.indices.size(), prepared.geometry_id, trial, state_error)) {
                        AI::ColorTrialPersistence::restore_workbench_palette_mode(metadata["color_trial"], trial);
                        trial.notice = _L("已恢复此版本保存的试色。");
                        prepared.color_trial = std::move(trial);
                    }
                }
                if (metadata.contains("local_selection")) {
                    SelectionState selection;
                    if (AI::SurfaceSelectionPersistence::decode(metadata["local_selection"], its.indices.size(), prepared.geometry_id, selection, state_error))
                        prepared.selection = std::move(selection);
                }
                if (explicit_overrides.empty() && metadata.contains("face_color_intent"))
                    AI::SurfaceSelectionPersistence::decode_colors(metadata["face_color_intent"], its.indices.size(), prepared.geometry_id, prepared.face_color_overrides, state_error);
                if (metadata.contains("semantic_result") && metadata["semantic_result"].is_object()) {
                    decode_semantic_result(metadata["semantic_result"],prepared.geometry_id,its.indices.size(),
                        prepared.saved_semantic_faces,prepared.saved_semantic_subfaces);
                }
                if (metadata.contains("printer_filament_restore") && metadata["printer_filament_restore"].is_object()) {
                    const auto& restore = metadata["printer_filament_restore"];
                    if(restore.contains("portrait_color_blocks"))restore_block_reference=restore["portrait_color_blocks"];
                    PrinterFilamentRestoreSnapshot snapshot;
                    snapshot.geometry_id = restore.value("geometry_id", std::string());
                    std::string restore_error;
                    ModelPreviewColorControls::State restore_trial;
                    const bool geometry_ok = snapshot.geometry_id == prepared.geometry_id;
                    const bool trial_ok = geometry_ok && restore.contains("color_trial") &&
                        AI::ColorTrialPersistence::decode(restore["color_trial"], its.indices.size(), prepared.geometry_id,
                            restore_trial, restore_error);
                    if (trial_ok) {
                        AI::ColorTrialPersistence::restore_workbench_palette_mode(restore["color_trial"], restore_trial);
                        snapshot.color_trial = std::move(restore_trial);
                        if (restore.contains("face_color_intent") &&
                            !AI::SurfaceSelectionPersistence::decode_colors(restore["face_color_intent"],
                                its.indices.size(), prepared.geometry_id, snapshot.face_color_overrides, restore_error) &&
                            restore_error.empty())
                            restore_error = "Invalid printer restore face colors.";
                        if (restore_error.empty() && restore.contains("semantic_result") && restore["semantic_result"].is_object() &&
                            !decode_semantic_result(restore["semantic_result"], prepared.geometry_id, its.indices.size(),
                                snapshot.saved_semantic_faces, snapshot.saved_semantic_subfaces))
                            restore_error = "Invalid printer restore semantic colors.";
                        if (restore_error.empty() && restore.contains("automatic_semantic_result") && restore["automatic_semantic_result"].is_object() &&
                            !decode_semantic_result(restore["automatic_semantic_result"], prepared.geometry_id, its.indices.size(),
                                snapshot.automatic_face_colors, snapshot.automatic_subface_colors))
                            restore_error = "Invalid printer restore automatic semantic colors.";
                        if (restore.contains("leaf_edits")) snapshot.leaf_edits = restore["leaf_edits"];
                        snapshot.shapes_unlocked = restore.value("shapes_unlocked", false);
                        if (restore.contains("portrait_shape_reference")) restore_shape_reference = restore["portrait_shape_reference"];
                        if (restore_error.empty()) prepared.printer_filament_restore = std::move(snapshot);
                    }
                    if (!restore_error.empty()) BOOST_LOG_TRIVIAL(warning) << "Printer-filament restore snapshot ignored: " << restore_error;
                }
            }
            if (!state_error.empty()) BOOST_LOG_TRIVIAL(warning) << "Saved local editing state ignored: " << state_error;
        }
        if (stop_if_canceled()) return false;
        trace_stage("saved_state");
        const std::string topology = AI::SurfaceSelectionPersistence::topology_fingerprint(its);
        const bool requires_original_resolution = original_appearance_override.has_value() ||
            (restoration_metadata.is_object() &&
             (restoration_metadata.contains("source_model") || restoration_metadata.contains("original_appearance")));
        ResolvedOriginalAppearance resolved_appearance;
        bool source_is_current = !requires_original_resolution;
        if (requires_original_resolution) {
            const auto library_root = original_appearance_library_root(path, record);
            const bool resolved = !library_root.empty() && (original_appearance_override
                ? resolve_original_appearance_reference(*original_appearance_override, its, library_root,
                    resolved_appearance, prepared.original_appearance_error, canceled)
                : resolve_original_appearance(path, its, restoration_metadata, library_root,
                    resolved_appearance, prepared.original_appearance_error, canceled));
            if (!resolved) {
                prepared.has_source_appearance = false;
                source_is_current = true; // Render the saved artifact, but never use it as AI evidence.
                if (prepared.original_appearance_error.empty())
                    prepared.original_appearance_error = "原始配色证据不可用。";
            } else {
                prepared.original_appearance = resolved_appearance.reference;
                prepared.has_source_appearance = true;
                source_is_current = resolved_appearance.reference.carrier_sha256 == current_hash;
            }
        } else {
            prepared.has_source_appearance = preview_has_source_appearance(
                current_appearance.vertex_colors.size() == its.vertices.size(),
                current_appearance.face_colors.size() == its.indices.size(), current_texture_surface);
            const auto library_root = original_appearance_library_root(path, record);
            if (prepared.has_source_appearance && !library_root.empty() &&
                AI::SurfaceSelectionPersistence::detail::valid_fingerprint(current_hash) &&
                AI::SurfaceSelectionPersistence::detail::valid_fingerprint(topology)) {
                boost::system::error_code canonical_error;
                const auto canonical = AI::canonical_model_path(path, canonical_error);
                if (!canonical_error)
                    prepared.original_appearance = {canonical, current_hash, topology, canonical, current_hash};
            }
        }
        const ObjInfo& source_appearance = source_is_current
            ? current_appearance : resolved_appearance.carrier_appearance;
        prepared.current_appearance_distinct = prepared.has_source_appearance && !source_is_current;
        if (prepared.current_appearance_distinct)
            prepared.current_appearance_texture_surface = std::move(current_texture_surface);
        prepared.texture_surface = source_is_current
            ? std::move(current_texture_surface) : std::move(resolved_appearance.carrier_texture);
        std::unordered_map<size_t, PreviewPalette::Color> locked_colors;
        for (const auto& item : prepared.face_color_overrides) {
            if (item.first >= its.indices.size()) { error = "Local face color no longer matches this model."; return false; }
            locked_colors[item.first] = item.second;
        }
        const bool has_vertex_colors = source_appearance.vertex_colors.size() == its.vertices.size();
        const bool has_face_colors = source_appearance.face_colors.size() == its.indices.size();
        if (prepared.has_source_appearance && (has_vertex_colors || has_face_colors)) {
            auto source = std::make_shared<AI::SemanticColoring::MeshSnapshot>();
            source->mesh = its;
            source->vertex_colors = source_appearance.vertex_colors;
            source->face_colors = source_appearance.face_colors;
            source->geometry_id = prepared.geometry_id;
            source->content_id = AI::SemanticColoring::content_fingerprint(*source);
            const auto origin = prepared.original_appearance.valid() ? prepared.original_appearance.origin_model : path;
            const auto origin_hash = prepared.original_appearance.valid() ? prepared.original_appearance.origin_sha256 : current_hash;
            const bool decoded_origin = origin_hash == current_hash;
            auto sampler = ModelOriginalSurfaceSampler::load(origin, origin_hash, its, error, canceled,
                decoded_origin ? &mesh : nullptr, decoded_origin ? &current_appearance : nullptr,
                decoded_origin ? &prepared.texture_surface : nullptr);
            if (!sampler) return false;
            prepared.direct_original_source = sampler;
            prepared.direct_original_sha256 = origin_hash;
            prepared.direct_original_geometry_id =
                AI::SurfaceSelectionPersistence::geometry_fingerprint(sampler->origin_mesh().its);
            prepared.direct_original_is_current = origin_hash == current_hash &&
                prepared.direct_original_geometry_id == prepared.geometry_id;
            source->sample_original = [sampler](size_t face, const auto& bary) { return sampler->sample(face,bary); };
            source->sampling_signature = "original-surface/v1:" + origin_hash;
            // A repaired file may itself be its appearance carrier while its
            // verified origin still owns the UVs. Carrier equality does not
            // mean the original textured surface is already loaded.
            if (!decoded_origin) {
                auto texture = sampler->texture_surface();
                if (!texture.faces.empty()) prepared.texture_surface = std::move(texture);
            }
            prepared.semantic_source = std::move(source);
        }
        if (stop_if_canceled()) return false;
        trace_stage("semantic_snapshot");
        prepared.ai_source_color_count = original_appearance_detail::ai_source_color_count(
            path, original_appearance_library_root(path, record), record);
        if(prepared.semantic_source) {
            const auto cache_root = boost::filesystem::path(Slic3r::data_dir()) / "cache";
            const auto root = cache_root / "portrait-color-blocks";
            std::string block_error;
            if (!native_partition_reference.is_null()) try {
                if (!native_partition_reference.is_object() ||
                    native_partition_reference.at("schema") !=
                        "orca.native-workbench-partition-reference/v2" ||
                    !NativePortrait::supported_partition_algorithm(native_partition_reference.at("algorithm").get<uint32_t>()) ||
                    native_partition_reference.at("coordinate_units") != "mm" ||
                    native_partition_reference.at("carrier_sha256") != current_hash ||
                    native_partition_reference.at("geometry_id") != prepared.geometry_id ||
                    native_partition_reference.at("appearance_id") !=
                        prepared.semantic_source->content_id)
                    throw std::runtime_error("原生工作台分区独立引用缺失或载体身份不匹配。");
                NativePortrait::NativeMillimeterBounds source_bounds_mm, carrier_bounds_mm;
                if (!NativePortrait::decode_native_workbench_bounds(
                        native_partition_reference.at("source_bounds_mm"), source_bounds_mm) ||
                    !NativePortrait::decode_native_workbench_bounds(
                        native_partition_reference.at("carrier_bounds_mm"), carrier_bounds_mm) ||
                    (!native_partition_reference.value("native_repair_compatible", false) &&
                     !NativePortrait::native_workbench_bounds_compatible(
                        source_bounds_mm, carrier_bounds_mm, block_error)) ||
                    !NativePortrait::native_workbench_bounds_compatible(
                        carrier_bounds_mm,
                        NativePortrait::native_workbench_bounds(its), block_error))
                    throw std::runtime_error(block_error.empty()
                        ? "原生工作台分区毫米尺寸证书无效。" : block_error);

                const auto& cache_reference = native_partition_reference.at("cache_reference");
                if (!cache_reference.is_object() ||
                    cache_reference.at("content_id") !=
                        native_partition_reference.at("cache_sha256") ||
                    cache_reference.at("partition_digest") !=
                        native_partition_reference.at("partition_digest") ||
                    cache_reference.at("geometry_id") != prepared.geometry_id)
                    throw std::runtime_error("原生工作台分区缓存引用不匹配。");

                NativePortrait::NativeWorkbenchPartitionIdentity identity;
                TriangleMesh exact_native_mesh;
                if (!NativePortrait::load_native_portrait_partition_cache(
                        cache_reference, cache_root / "native-workbench-partitions",
                        identity, block_error, &exact_native_mesh))
                    throw std::runtime_error(block_error);
                if (identity.partition_digest !=
                        native_partition_reference.at("partition_digest"))
                    throw std::runtime_error("原生工作台分区缓存摘要不一致。");

                if (!NativePortrait::same_native_triangle_corners(its, exact_native_mesh.its, canceled))
                    throw std::runtime_error("Native cached topology differs from the ordered carrier corners.");
                if (native_partition_reference.contains("native_acceptance") &&
                    !native_repair_receipt_matches(native_partition_reference.at("native_acceptance"), exact_native_mesh.its))
                    throw std::runtime_error("原生修复缓存与实际修复输出身份不匹配。");
                auto partition = NativePortrait::restore_native_workbench_partition(
                    exact_native_mesh.its, identity, block_error);
                if (!partition.valid())
                    throw std::runtime_error(block_error.empty()
                        ? "原生工作台分区无法恢复。" : block_error);
                prepared.native_portrait_partition =
                    std::make_shared<NativePortrait::NativeWorkbenchPartition>(std::move(partition));
                prepared.native_workbench_partition_reference = native_partition_reference;
                prepared.native_workbench_checkpoint = prepare_native_workbench_checkpoint(path, record,
                    restoration_metadata, current_hash, prepared.geometry_id,
                    prepared.semantic_source ? prepared.semantic_source->content_id : current_hash,
                    prepared.native_portrait_partition->partition_digest, native_partition_reference, canceled,
                    &prepared.installation_files);
            } catch (const std::exception& failure) {
                prepared.native_portrait_partition.reset();
                prepared.native_workbench_partition_reference = nullptr;
                block_error = failure.what();
            }
            if(!block_reference.is_null()) prepared.color_blocks=PortraitColorBlocks::load(block_reference,root,
                prepared.geometry_id,its.indices.size(),prepared.semantic_source->content_id,block_error);
            if (prepared.color_blocks && prepared.color_blocks->strategy ==
                    PortraitColorBlocks::Strategy::ColorRegionMajorityV2) {
                if (prepared.color_blocks->algorithm_version !=
                    PortraitColorBlocks::portrait_postprocess_algorithm_version) {
                    prepared.color_blocks.reset();
                    block_error = "旧版人物分区只读保留，需从原始模型重建 v11。";
                } else try {
                    if (!prepared.native_portrait_partition ||
                        !prepared.color_blocks->native_partition_identity ||
                        NativePortrait::encode_native_portrait_partition_identity(
                            NativePortrait::native_workbench_partition_identity(
                                *prepared.native_portrait_partition)) !=
                            NativePortrait::encode_native_portrait_partition_identity(
                                *prepared.color_blocks->native_partition_identity))
                        throw std::runtime_error("配色缓存与独立原生分区身份不一致。");

                    const auto encoded_blocks = PortraitColorBlocks::encode(*prepared.color_blocks);
                    if (!region_semantics.is_object() || !native_color_reduction.is_object() ||
                        !final_slot_binding.is_object() ||
                        !encoded_blocks.contains("region_semantics") ||
                        !encoded_blocks.contains("native_color_reduction") ||
                        !encoded_blocks.contains("final_slot_binding") ||
                        region_semantics != encoded_blocks.at("region_semantics") ||
                        native_color_reduction != encoded_blocks.at("native_color_reduction") ||
                        final_slot_binding != encoded_blocks.at("final_slot_binding") ||
                        region_semantics.at("partition_digest") !=
                            prepared.native_portrait_partition->partition_digest)
                        throw std::runtime_error("区域语义、减色映射或最终槽位与原生分区摘要不一致。");
                } catch (const std::exception& failure) {
                    prepared.color_blocks.reset();
                    block_error = failure.what();
                }
            }
            if(prepared.color_blocks && ((!block_semantic_signature.empty() &&
                block_semantic_signature!=prepared.color_blocks->semantic_signature) ||
                (prepared.color_trial && prepared.color_blocks->control_signature!=PortraitColorBlocks::controls_signature(
                    prepared.color_trial->mapping_colors,prepared.color_trial->colors)))) {
                prepared.color_blocks.reset();block_error="颜色块识别或普通配色签名已变化，沿用普通配色。";
            }
            if(!block_reference.is_null() && !prepared.color_blocks) {
                prepared.saved_semantic_faces.clear();prepared.saved_semantic_subfaces.clear();
            }
            if(prepared.printer_filament_restore && !restore_block_reference.is_null()) {
                auto restored_blocks = PortraitColorBlocks::load(restore_block_reference, root,
                    prepared.geometry_id, its.indices.size(), prepared.semantic_source->content_id, block_error);
                if (restored_blocks && restored_blocks->strategy ==
                        PortraitColorBlocks::Strategy::ColorRegionMajorityV2) {
                    const bool current_v11 = restored_blocks->algorithm_version ==
                        PortraitColorBlocks::portrait_postprocess_algorithm_version;
                    const bool same_partition = current_v11 && prepared.native_portrait_partition &&
                        restored_blocks->native_partition_identity &&
                        restored_blocks->native_partition_identity->partition_digest ==
                            prepared.native_portrait_partition->partition_digest;
                    const auto encoded = same_partition
                        ? PortraitColorBlocks::encode(*restored_blocks) : nlohmann::json();
                    if (!same_partition || !encoded.contains("region_semantics") ||
                        !encoded.contains("native_color_reduction") ||
                        !encoded.contains("final_slot_binding") ||
                        encoded.at("region_semantics") != region_semantics ||
                        encoded.at("native_color_reduction") != native_color_reduction ||
                        encoded.at("final_slot_binding") != final_slot_binding) {
                        restored_blocks.reset();
                        block_error =
                            "打印机恢复快照未绑定当前独立原生分区，已忽略旧人物配色。";
                    }
                }
                prepared.printer_filament_restore->color_blocks = std::move(restored_blocks);
            }
            if(!block_error.empty()) BOOST_LOG_TRIVIAL(warning)<<block_error;
        }
        const auto runtime = semantic_region_runtime_directory();
        const auto cache = std::filesystem::u8path(Slic3r::data_dir()) / "cache";
        if (!shape_reference.is_null()) try {
            if (shape_reference.at("model_sha256") != AI::model_artifact_sha256(path))
                throw std::invalid_argument("Portrait shape model hash changed.");
            prepared.shape_details = PortraitShapeCache::load(shape_reference, boost::filesystem::path(cache.native()),
                prepared.geometry_id, its.indices.size(), portrait_shape_runtime_fingerprint(), true);
        } catch (const std::exception& failure) {
            BOOST_LOG_TRIVIAL(warning) << "Portrait shape cache rejected: " << failure.what();
        }
        if (prepared.printer_filament_restore && !restore_shape_reference.is_null()) try {
            if (restore_shape_reference.at("model_sha256") != AI::model_artifact_sha256(path))
                throw std::invalid_argument("Printer restore shape model hash changed.");
            prepared.printer_filament_restore->portrait_shapes = PortraitShapeCache::load(restore_shape_reference,
                boost::filesystem::path(cache.native()), prepared.geometry_id, its.indices.size(),
                portrait_shape_runtime_fingerprint(), true);
        } catch (const std::exception& failure) {
            BOOST_LOG_TRIVIAL(warning) << "Printer restore shape cache rejected: " << failure.what();
            prepared.printer_filament_restore.reset();
        }
        prepared.region_runtime_identity = semantic_region_runtime_identity(runtime);
        if (!region_reference.is_null()) {
            const auto expected_hash = region_reference.is_object() ? region_reference.find("model_sha256") : region_reference.end();
            if (expected_hash == region_reference.end() || !expected_hash->is_string() ||
                expected_hash->get<std::string>() != AI::model_artifact_sha256(path))
                prepared.region_evidence_error = "Region evidence model source hash mismatch";
            else prepared.region_evidence = SemanticRegionEvidenceCache::load(region_reference,
                boost::filesystem::path((cache / "beauty_regions").native()), prepared.geometry_id,
                its.indices.size(), prepared.region_runtime_identity, prepared.region_evidence_error);
        } else if (prepared.semantic_source)
            prepared.region_evidence = load_legacy_semantic_region_evidence(*prepared.semantic_source,
                runtime, cache / "portrait_semantics", prepared.region_runtime_identity, prepared.region_evidence_error);
        if (!secondary_region_reference.is_null()) {
            const auto expected_hash = secondary_region_reference.is_object() ? secondary_region_reference.find("model_sha256") : secondary_region_reference.end();
            const auto source_hash = AI::model_artifact_sha256(path);
            if (expected_hash != secondary_region_reference.end() && expected_hash->is_string() && expected_hash->get<std::string>() != source_hash)
                prepared.secondary_region_evidence_error = "Secondary evidence model source hash mismatch";
            else {
                prepared.secondary_region_evidence = SecondaryRegionEvidenceCache::load(secondary_region_reference,
                    boost::filesystem::path((cache / "beauty_secondary_regions").native()), prepared.geometry_id,
                    source_hash, its.indices.size(), prepared.region_runtime_identity, prepared.secondary_region_evidence_error);
            }
        } else if (prepared.region_evidence && prepared.semantic_source) {
            prepared.secondary_region_evidence = SecondaryRegionEvidence::from_primary(
                *prepared.region_evidence, AI::model_artifact_sha256(path), prepared.semantic_source->content_id,
                prepared.secondary_region_evidence_error, !region_reference.is_null());
        }
        const RGBA fallback {ColorRGBA::ORCA().r(), ColorRGBA::ORCA().g(), ColorRGBA::ORCA().b(), 1.0f};
        std::unordered_set<uint32_t> observed_colors;
        auto trial_histogram = prepared.has_source_appearance
            ? std::make_shared<PreviewPalette::Histogram>() : std::shared_ptr<PreviewPalette::Histogram>();
        auto automatic_color_units = prepared.has_source_appearance
            ? std::make_shared<PreviewPalette::AutomaticColorUnits>() : std::shared_ptr<PreviewPalette::AutomaticColorUnits>();
        if (automatic_color_units) {
            automatic_color_units->colors.reserve(its.indices.size());
            automatic_color_units->area.reserve(its.indices.size());
        }
        std::function<void(const char*)> normal_trace;
        auto normal_tick = trace_prepare ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point {};
        if (trace_prepare) normal_trace = [&](const char* stage) {
            const auto now = std::chrono::steady_clock::now();
            BOOST_LOG_TRIVIAL(info) << "AI preview normals stage: " << stage
                << " elapsed_ms=" << std::chrono::duration<double, std::milli>(now - normal_tick).count();
            normal_tick = std::chrono::steady_clock::now();
        };
        auto corner_normals = ModelPreviewNormals::corner_normals(its, 45.f, normal_trace);
        if (stop_if_canceled()) return false;
        trace_stage("normals");
        std::chrono::steady_clock::duration texture_sampling_time{};
        const auto build_geometry = [&](const ObjInfo& appearance, bool collect_evidence,
                                        std::unordered_set<uint32_t>* observed) {
            GLModel::Geometry geometry;
            geometry.format = {GLModel::Geometry::EPrimitiveType::Triangles, GLModel::Geometry::EVertexLayout::P3N3T2};
            geometry.reserve_vertices(its.indices.size() * 3);
            geometry.reserve_indices(its.indices.size() * 3);
            const bool vertex_colors = appearance.vertex_colors.size() == its.vertices.size();
            const bool face_colors = appearance.face_colors.size() == its.indices.size();
            const bool texture_evidence = collect_evidence && prepared.semantic_source &&
                prepared.semantic_source->sample_original && !prepared.texture_surface.images.empty();
            const bool trace_sampling = trace_prepare && texture_evidence;
            std::vector<uint32_t> packed_vertex_colors;
            std::vector<uint8_t> counted_vertices;
            if (vertex_colors) {
                packed_vertex_colors.reserve(appearance.vertex_colors.size());
                counted_vertices.assign(appearance.vertex_colors.size(), 0);
                std::array<float, 3> previous_rgb {};
                uint32_t previous_packed = 0;
                bool previous_rgb_valid = false;
                for (const RGBA& color : appearance.vertex_colors) {
                    if (!previous_rgb_valid || std::memcmp(color.data(), previous_rgb.data(), sizeof(previous_rgb)) != 0) {
                        previous_packed = preview_rgb8(color[0], color[1], color[2]);
                        std::copy_n(color.data(), previous_rgb.size(), previous_rgb.begin());
                        previous_rgb_valid = std::all_of(previous_rgb.begin(), previous_rgb.end(),
                            [](float value) { return std::isfinite(value); });
                    }
                    packed_vertex_colors.push_back(previous_packed);
                }
            }
            for (size_t face_index = 0; face_index < its.indices.size(); ++face_index) {
                if ((face_index & 4095) == 0 && stop_if_canceled()) return GLModel::Geometry {};
                const auto lock = locked_colors.find(face_index);
                const auto& indices = its.indices[face_index];
                const Vec3f& a = its.vertices[indices[0]];
                const Vec3f& b = its.vertices[indices[1]];
                const Vec3f& c = its.vertices[indices[2]];
                const double area_weight = (b - a).cross(c - a).norm();
                const auto base = static_cast<unsigned int>(geometry.vertices_count());
                const RGBA uniform_color = face_colors ? appearance.face_colors[face_index] : fallback;
                const uint32_t uniform_packed = vertex_colors ? 0 :
                    preview_rgb8(uniform_color[0], uniform_color[1], uniform_color[2]);
                if (observed && !vertex_colors) observed->insert(uniform_packed);
                PreviewPalette::Color unit_color {};
                for (size_t corner = 0; corner < 3; ++corner) {
                    const auto vertex_index = indices[corner];
                    const RGBA& color = vertex_colors ? appearance.vertex_colors[vertex_index] : uniform_color;
                    const uint32_t packed = vertex_colors ? packed_vertex_colors[vertex_index] : uniform_packed;
                    if (collect_evidence) {
                        if (!texture_evidence) trial_histogram->add(packed, area_weight);
                        unit_color[0] += float((packed >> 16) & 255) / (3.f * 255.f);
                        unit_color[1] += float((packed >> 8) & 255) / (3.f * 255.f);
                        unit_color[2] += float(packed & 255) / (3.f * 255.f);
                    }
                    if (observed && vertex_colors && !counted_vertices[vertex_index]) {
                        observed->insert(packed);
                        counted_vertices[vertex_index] = 1;
                    }
                    const uint32_t shown = prepared.has_source_appearance || lock == locked_colors.end() ? packed
                        : preview_rgb8(lock->second[0], lock->second[1], lock->second[2]);
                    geometry.add_vertex(its.vertices[indices[corner]], corner_normals[face_index * 3 + corner],
                        Vec2f(float(shown), lock == locked_colors.end() ? color[3] : -1.0f));
                }
                if (collect_evidence) {
                    if (prepared.semantic_source && prepared.semantic_source->sample_original) {
                        const auto sample_started = trace_sampling ? std::chrono::steady_clock::now() :
                            std::chrono::steady_clock::time_point{};
                        unit_color = prepared.semantic_source->sample_original(face_index, {1.f/3,1.f/3,1.f/3});
                        if (trace_sampling)
                            texture_sampling_time += std::chrono::steady_clock::now() - sample_started;
                        const uint32_t sampled=preview_rgb8(unit_color[0],unit_color[1],unit_color[2]);
                        // Texture samples replace the carrier's averaged
                        // vertex evidence instead of giving both equal weight.
                        if (texture_evidence)
                            trial_histogram->add(sampled,area_weight*3);
                    }
                    automatic_color_units->colors.push_back(unit_color);
                    automatic_color_units->area.push_back(area_weight * 0.5);
                }
                geometry.add_triangle(base, base + 1, base + 2);
            }
            return geometry;
        };
        GLModel::Geometry geometry = build_geometry(source_appearance, prepared.has_source_appearance, &observed_colors);
        if (geometry.is_empty()) {
            if (stop_if_canceled()) return false;
            error = "The OBJ contains no renderable triangles.";
            return false;
        }
        if (prepared.current_appearance_distinct)
            prepared.current_appearance_geometry = build_geometry(current_appearance, false, nullptr);
        if (prepared.direct_original_source && !prepared.direct_original_is_current) {
            try {
                const auto& original_mesh = prepared.direct_original_source->origin_mesh().its;
                const auto& original_colors = prepared.direct_original_source->origin_colors();
                const auto& original_texture = prepared.direct_original_source->origin_texture_surface();
                prepared.direct_original_corner_normals =
                    ModelPreviewNormals::corner_normals(original_mesh, 45.f);
                if (original_texture.faces.empty()) {
                    auto& direct = prepared.direct_original_geometry;
                    direct.format = {GLModel::Geometry::EPrimitiveType::Triangles,
                        GLModel::Geometry::EVertexLayout::P3N3T2};
                    direct.reserve_vertices(original_mesh.indices.size() * 3);
                    direct.reserve_indices(original_mesh.indices.size() * 3);
                    const bool vertex_colors =
                        original_colors.vertex_colors.size() == original_mesh.vertices.size();
                    const bool face_colors =
                        original_colors.face_colors.size() == original_mesh.indices.size();
                    for (size_t face = 0; face < original_mesh.indices.size(); ++face) {
                        if ((face & 4095) == 0 && stop_if_canceled()) return false;
                        const auto base = static_cast<unsigned int>(direct.vertices_count());
                        const auto uniform = face_colors ? original_colors.face_colors[face] : fallback;
                        for (size_t corner = 0; corner < 3; ++corner) {
                            const auto vertex = original_mesh.indices[face][corner];
                            const auto& color = vertex_colors ? original_colors.vertex_colors[vertex] : uniform;
                            direct.add_vertex(original_mesh.vertices[vertex],
                                prepared.direct_original_corner_normals[face * 3 + corner],
                                Vec2f(float(preview_rgb8(color[0], color[1], color[2])), color[3]));
                        }
                        direct.add_triangle(base, base + 1, base + 2);
                    }
                }
            } catch (const std::exception& failure) {
                prepared.direct_original_error = failure.what();
                prepared.direct_original_source.reset();
                prepared.direct_original_corner_normals.clear();
                prepared.direct_original_geometry = {};
            }
        }
        if (stop_if_canceled()) return false;
        trace_stage("packed_colors");
        if (texture_sampling_time != std::chrono::steady_clock::duration::zero())
            BOOST_LOG_TRIVIAL(info) << "AI preview prepare stage: texture_sampling elapsed_ms="
                << std::chrono::duration<double, std::milli>(texture_sampling_time).count();

        if (stop_if_canceled()) return false;
        trace_stage("render");
        prepared.bounds = mesh.bounding_box();
        prepared.external_texture_dependencies = (AI::model_artifact_format(path) == "obj" &&
            (!prepared.current_appearance_texture_surface.images.empty() ||
                (source_is_current && !prepared.texture_surface.images.empty()))) ||
            (prepared.original_appearance.valid() &&
                AI::model_artifact_format(prepared.original_appearance.origin_model) == "obj" &&
                prepared.direct_original_source &&
                !prepared.direct_original_source->origin_texture_surface().images.empty());
        prepared.triangles = its.indices.size();
        prepared.vertices = its.vertices.size();
        prepared.colors = observed_colors.size();
        if (prepared.texture_surface.images.empty() && prepared.current_appearance_texture_surface.images.empty() &&
            source_is_current && observed_colors.size() <= PreviewPalette::max_preview_colors) {
            const std::set<uint32_t> sorted(observed_colors.begin(), observed_colors.end());
            for (const auto rgb : sorted)
                prepared.discrete_colors.push_back({float((rgb >> 16) & 255) / 255.f,
                    float((rgb >> 8) & 255) / 255.f, float(rgb & 255) / 255.f});
        }
        const auto palette_started = std::chrono::steady_clock::now();
        if (trial_histogram) {
            const size_t preview_color_count = std::clamp(prepared.colors, size_t(1), PreviewPalette::max_preview_colors);
            prepared.trial_palette = trial_histogram->palette(preview_color_count, {}, true);
            prepared.trial_histogram = std::move(trial_histogram);
            prepared.automatic_color_units = std::move(automatic_color_units);
        }
        if (stop_if_canceled()) return false;
        trace_stage("palette");
        BOOST_LOG_TRIVIAL(info) << "AI color trial palette: colors=" << prepared.trial_palette.size()
            << ", clustering_ms=" << std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - palette_started).count();
        prepared.geometry = std::move(geometry);
        // Reuse these worker-computed normals for manual colors and brush edits.
        prepared.corner_normals = std::move(corner_normals);
        prepared.path = path;
        try { prepared.artifact_sha256 = AI::model_artifact_sha256(path); }
        catch (...) { /* A cache failure must not reject a valid model. */ }
        prepared.stamp = file_stamp(path);
        if (!same_stamp(initial_stamp, prepared.stamp))
            prepared.stamp.valid = false;
        prepared.mesh = std::move(mesh.its);
        prepared.vertex_colors = (source_is_current || prepared.baked_surface_paint)
            ? std::move(current_appearance.vertex_colors)
            : std::move(resolved_appearance.carrier_appearance.vertex_colors);
        trace_stage("publish");
        BOOST_LOG_TRIVIAL(info) << "AI model preview CPU prepare: triangles=" << prepared.triangles
            << ", elapsed_ms=" << std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - started).count();
        return true;
    }

    bool load_prepared_model(PreparedModel&& prepared, const std::vector<std::string>& palette,
                             size_t& triangle_count, Vec3d& dimensions, size_t& color_count, std::string& error)
    {
        Presentation::assert_gui_thread();
        if (!prepared.installable()) {
            error = "模型预览准备未完成或结果已使用，请重新加载。";
            return false;
        }
        if (prepared.installation_files && !prepared.installation_files->current()) {
            error = "模型或检查凭证在预览准备期间发生变化，请重新打开。";
            return false;
        }
        if (m_canvas == nullptr || m_context == nullptr || !m_context->IsOK() || !m_canvas->SetCurrent(*m_context)) {
            error = "OpenGL preview context is unavailable.";
            return false;
        }
        const auto& geometry = prepared.render_data();
        if (geometry.is_empty()) {
            error = "The OBJ contains no renderable triangles.";
            return false;
        }
        prepared.render_preparation = PreparedModel::RenderPreparation::Consumed;
        std::vector<float> surface_vertices;
        std::vector<Vec2f> surface_colors;
        if (m_retain_surface_attributes) {
            if (prepared.surface_attributes_ready) {
                surface_vertices = std::move(prepared.surface_vertices);
                surface_colors = std::move(prepared.surface_colors);
            } else {
                // Legacy synchronous callers retain their original contract.
                surface_vertices = geometry.vertices;
                surface_colors.reserve(geometry.vertices_count());
                for (size_t v = 0; v < geometry.vertices_count(); ++v)
                    surface_colors.push_back(geometry.extract_tex_coord_2(v));
            }
        }
        // Async model loading can upload textures before the first paint initializes GLAD.
        if (!wxGetApp().init_opengl()) {
            error = "OpenGL preview initialization failed.";
            return false;
        }
        std::unique_ptr<ModelPreviewTexture> texture_model;
        std::unique_ptr<ModelPreviewTexture> current_appearance_texture_model;
        std::unique_ptr<GLModel> current_appearance_model;
        std::unique_ptr<ModelPreviewTexture> direct_original_texture_model;
        std::unique_ptr<GLModel> direct_original_model;
        bool direct_original_reuses_current = prepared.direct_original_is_current;
        auto model = std::make_unique<GLModel>();
        std::unique_ptr<GLModel> manual_color_model;
        try {
            if (prepared.manual_render_geometry) {
                manual_color_model = std::make_unique<GLModel>();
                manual_color_model->init_from(std::move(*prepared.manual_render_geometry));
            }
            if (prepared.texture_upload)
                texture_model = std::make_unique<ModelPreviewTexture>(std::move(*prepared.texture_upload));
            else if (!prepared.texture_surface.faces.empty())
                texture_model = std::make_unique<ModelPreviewTexture>(prepared.texture_surface,
                    prepared.mesh, prepared.corner_normals);
            if (prepared.current_appearance_distinct) {
                if (prepared.current_texture_upload)
                    current_appearance_texture_model = std::make_unique<ModelPreviewTexture>(std::move(*prepared.current_texture_upload));
                else if (!prepared.current_appearance_texture_surface.faces.empty())
                    current_appearance_texture_model = std::make_unique<ModelPreviewTexture>(
                        prepared.current_appearance_texture_surface, prepared.mesh, prepared.corner_normals);
                current_appearance_model = std::make_unique<GLModel>();
                if (prepared.current_appearance_render_geometry)
                    current_appearance_model->init_from(std::move(*prepared.current_appearance_render_geometry));
                else
                    current_appearance_model->init_from(std::move(prepared.current_appearance_geometry));
            }
            if (prepared.render_geometry)
                model->init_from(std::move(*prepared.render_geometry));
            else
                model->init_from(std::move(prepared.geometry));
        } catch (const std::exception& failure) { error = failure.what(); return false; }
        if (prepared.direct_original_source && !direct_original_reuses_current) {
            try {
                const auto& original_texture =
                    prepared.direct_original_source->origin_texture_surface();
                if (!original_texture.faces.empty()) {
                    if (prepared.original_texture_upload)
                        direct_original_texture_model = std::make_unique<ModelPreviewTexture>(std::move(*prepared.original_texture_upload));
                    else direct_original_texture_model = std::make_unique<ModelPreviewTexture>(
                            original_texture, prepared.direct_original_source->origin_mesh().its,
                            prepared.direct_original_corner_normals);
                } else {
                    direct_original_model = std::make_unique<GLModel>();
                    if (prepared.direct_original_render_geometry)
                        direct_original_model->init_from(
                            std::move(*prepared.direct_original_render_geometry));
                    else
                        direct_original_model->init_from(
                            std::move(prepared.direct_original_geometry));
                }
            } catch (const std::exception& failure) {
                prepared.direct_original_error = failure.what();
                direct_original_texture_model.reset();
                direct_original_model.reset();
            }
        }
        const bool keep_workbench_view = m_initial_view == InitialView::WorkbenchFront &&
            m_has_model && prepared.path == m_model_path && !m_model_sha256.empty() &&
            prepared.artifact_sha256 == m_model_sha256;
        cache_current_preview();
        clear_current_preview(true);
        m_manual_color_model = std::move(manual_color_model);
        m_manual_corner_normals = std::move(prepared.corner_normals);
        m_surface_vertices = std::move(surface_vertices);
        m_original_surface_colors = std::move(surface_colors);
        m_texture_model = std::move(texture_model);
        m_current_appearance_texture_model = std::move(current_appearance_texture_model);
        m_current_appearance_model = std::move(current_appearance_model);
        m_direct_original_texture_model = std::move(direct_original_texture_model);
        m_direct_original_model = std::move(direct_original_model);
        m_direct_original_reuses_current = direct_original_reuses_current;
        m_direct_original_sha256 = std::move(prepared.direct_original_sha256);
        m_direct_original_geometry_id = std::move(prepared.direct_original_geometry_id);
        m_original_comparison_error = std::move(prepared.direct_original_error);
        m_models.emplace_back(std::move(model));
        m_gpu_upload_pending = true;
        m_gpu_upload_driver_ms = model_prepare_timing_enabled() ? std::optional<double>{0.} : std::nullopt;
        m_bounds = prepared.bounds;
        m_pending_mesh = std::move(prepared.mesh);
        m_pending_vertex_colors = std::move(prepared.vertex_colors);
        m_baked_surface_paint = prepared.baked_surface_paint;
        m_geometry_id = std::move(prepared.geometry_id);
        m_round_base_preview.reset(m_geometry_id);
        m_round_base_material_color.reset();
        m_printer_filament_restore = std::move(prepared.printer_filament_restore);
        auto loaded_color_blocks = std::move(prepared.color_blocks);
        m_native_portrait_partition = std::move(prepared.native_portrait_partition);
        m_region_colors = std::move(prepared.region_colors);
        m_native_workbench_partition_reference =
            std::move(prepared.native_workbench_partition_reference);
        m_native_workbench_checkpoint = std::move(prepared.native_workbench_checkpoint);
        m_face_color_overrides = std::move(prepared.face_color_overrides);
        m_semantic_source = std::move(prepared.semantic_source);
        m_portrait_shapes = std::move(prepared.shape_details);
        m_shapes_unlocked = prepared.shapes_unlocked;
        if (m_portrait_shapes && m_portrait_shapes->derived_boundary()) m_pending_leaf_edits=std::move(prepared.leaf_edits);
        m_region_runtime_identity = std::move(prepared.region_runtime_identity);
        m_region_evidence = std::move(prepared.region_evidence);
        m_region_evidence_error = std::move(prepared.region_evidence_error);
        m_secondary_region_evidence = std::move(prepared.secondary_region_evidence);
        m_secondary_region_evidence_error = std::move(prepared.secondary_region_evidence_error);
        m_pending_selection = std::move(prepared.selection);
        m_model_path = std::move(prepared.path);
        m_model_stamp = prepared.stamp;
        m_triangle_count = prepared.triangles;
        m_vertex_count = prepared.vertices;
        m_color_count = prepared.colors;
        m_has_source_appearance = prepared.has_source_appearance;
        m_original_appearance = std::move(prepared.original_appearance);
        m_original_appearance_error = std::move(prepared.original_appearance_error);
        m_model_sha256 = prepared.artifact_sha256;
        m_trial_palette = std::move(prepared.trial_palette);
        m_trial_histogram = std::move(prepared.trial_histogram);
        triangle_count = m_triangle_count;
        dimensions = m_model_dimensions = prepared.bounds.size().cast<double>();
        color_count = m_color_count;
        m_palette = palette;
        m_has_model = true;
        m_restored_persisted_color_trial = prepared.color_trial.has_value();
        m_history_colors = std::move(prepared.history_colors);
        clear_honor_mix();
        m_color_trial->load(m_trial_histogram, m_trial_palette, m_geometry_id,
            std::move(prepared.automatic_color_units), m_history_colors ? &*m_history_colors : nullptr,
            std::move(prepared.default_workbench_palette));
        const bool default_palette_applied = m_color_trial->enabled();
        if (default_palette_applied) {
            m_color_trial_enabled = true;
            refresh_region_colors();
            m_trial_palette = m_color_trial->colors();
            m_trial_toggle_started = std::chrono::steady_clock::now();
        }
        if (prepared.color_trial) {
            m_suppress_semantic_change = m_beauty_view || !prepared.saved_semantic_faces.empty() || !prepared.saved_semantic_subfaces.empty();
            m_color_trial->restore(*prepared.color_trial);
            m_suppress_semantic_change = false;
        }
        // Legacy semantic appearance remains available for history/export
        // compatibility, but native automatic colors exclusively own preview
        // rendering and color-card membership.
        m_saved_semantic_faces = std::move(prepared.saved_semantic_faces);
        m_saved_semantic_subfaces = std::move(prepared.saved_semantic_subfaces);
        if (prepared.color_trial) synchronize_project_bound_semantics(*prepared.color_trial, m_color_trial->state());
        if (loaded_color_blocks) {
            if (active_honor_filament_suite() &&
                loaded_color_blocks->strategy == PortraitColorBlocks::Strategy::ColorRegionMajorityV2 &&
                restore_portrait_color_blocks(std::move(loaded_color_blocks), true)) {
                const size_t used = honor_suite_used_color_count();
                m_color_trial->set_honor_suite_used_color_count(used);
                BOOST_LOG_TRIVIAL(info) << "Honor portrait V2 color blocks restored: used_slots=" << used;
            } else {
                BOOST_LOG_TRIVIAL(info) << "Legacy portrait color-block metadata loaded read-only; native palette remains active";
            }
        }
        if (m_has_source_appearance && !m_face_color_overrides.empty() && !m_manual_color_model &&
            !restore_beauty_face_colors(m_face_color_overrides)) {
            error = "Unable to restore the current model appearance.";
            clear_current_preview();
            return false;
        }
        if(m_portrait_shapes && m_portrait_shapes->derived_boundary()) ensure_region_editor();
        m_paint_diagnostics_logged = false;
        m_render_diagnostics_logged = false;
        if (!keep_workbench_view) default_view();
        if (prepared.round_base_enabled && !set_round_base_preview(true, error)) return false;
        m_history_scene = std::move(prepared.history_scene);
        remember_initial_color_trial(default_palette_applied);
        m_pending_library_thumbnail_sha = std::move(prepared.artifact_sha256);
        notify_selection_changed();
        return true;
    }

    void retain_history_rollback(bool retain) {
        if (!retain && m_history_rollback_retained) {
            m_retained_history_palette.reset();
            if (m_cached_preview && !m_cached_preview->history_scene &&
                m_context && m_canvas && m_canvas->SetCurrent(*m_context))
                m_cached_preview.reset();
        }
        m_history_rollback_retained = retain;
    }

    std::vector<std::shared_ptr<const ModelHistoryScene>> reusable_history_scenes() const {
        std::vector<std::shared_ptr<const ModelHistoryScene>> scenes;
        if (history_scene_reusable()) scenes.push_back(m_history_scene);
        if (m_cached_preview && m_cached_preview->history_scene) scenes.push_back(m_cached_preview->history_scene);
        return scenes;
    }

    bool reuse_verified_history_scene(const std::shared_ptr<const ModelHistoryScene>& scene,
        const std::vector<std::string>& palette, size_t& triangles, Vec3d& dimensions, size_t& colors)
    {
        if (!scene) return false;
        if (m_history_scene == scene && history_scene_reusable()) {
            m_retained_history_palette = m_color_trial->state();
            restore_initial_color_trial_without_recognition();
            triangles = m_triangle_count;
            dimensions = m_model_dimensions;
            colors = m_color_count;
            return true;
        }
        if (!m_cached_preview || m_cached_preview->history_scene != scene) return false;
        return try_load_cached_model(scene->model, palette, triangles, dimensions, colors, false, true);
    }

    bool restore_retained_history_model(const boost::filesystem::path& path,
        const std::vector<std::string>& palette, size_t& triangles, Vec3d& dimensions, size_t& colors)
    {
        if (!m_history_rollback_retained) return false;
        if (m_has_model && m_model_path == path) {
            if (m_retained_history_palette) restore_color_trial_without_recognition(*m_retained_history_palette);
            triangles = m_triangle_count;
            dimensions = m_model_dimensions;
            colors = m_color_count;
            return true;
        }
        return try_load_cached_model(path, palette, triangles, dimensions, colors, true);
    }

    bool try_load_cached_model(const boost::filesystem::path& path, const std::vector<std::string>& palette,
                               size_t& triangle_count, Vec3d& dimensions, size_t& color_count,
                               bool history_rollback = false, bool verified_history = false)
    {
        const bool retained = history_rollback && m_history_rollback_retained;
        if (!m_cached_preview || m_cached_preview->path != path ||
            (!retained && !same_stamp(m_cached_preview->stamp, file_stamp(path))) ||
            m_context == nullptr || !m_context->IsOK() || !m_canvas->SetCurrent(*m_context))
            return false;
        if (!retained && !verified_history && (m_cached_preview->artifact_sha256.empty() ||
            AI::model_artifact_sha256(path) != m_cached_preview->artifact_sha256))
            return false;
        const auto& appearance = m_cached_preview->original_appearance;
        if (!retained && !verified_history && appearance.valid() &&
            (AI::model_artifact_sha256(appearance.carrier_model) != appearance.carrier_sha256 ||
             AI::model_artifact_sha256(appearance.origin_model) != appearance.origin_sha256))
            return false;
        auto cached = std::move(m_cached_preview);
        cache_current_preview();
        clear_current_preview();
        m_models = std::move(cached->models);
        m_texture_model = std::move(cached->texture_model);
        m_current_appearance_model = std::move(cached->current_appearance_model);
        m_current_appearance_texture_model = std::move(cached->current_appearance_texture_model);
        m_direct_original_model = std::move(cached->direct_original_model);
        m_direct_original_texture_model = std::move(cached->direct_original_texture_model);
        m_direct_original_reuses_current = cached->direct_original_reuses_current;
        m_direct_original_sha256 = std::move(cached->direct_original_sha256);
        m_direct_original_geometry_id = std::move(cached->direct_original_geometry_id);
        m_manual_color_model = std::move(cached->manual_color_model);
        m_manual_corner_normals = std::move(cached->manual_corner_normals);
        m_pending_mesh = std::move(cached->mesh);
        m_pending_vertex_colors = std::move(cached->vertex_colors);
        m_baked_surface_paint = cached->baked_surface_paint;
        m_geometry_id = std::move(cached->geometry_id);
        m_round_base_preview.reset(m_geometry_id);
        m_round_base_material_color.reset();
        m_face_color_overrides = std::move(cached->face_color_overrides);
        m_printer_filament_restore = std::move(cached->printer_filament_restore);
        auto loaded_color_blocks = std::move(cached->color_blocks);
        m_native_portrait_partition = std::move(cached->native_portrait_partition);
        m_region_colors = std::move(cached->region_colors);
        m_native_workbench_partition_reference =
            std::move(cached->native_workbench_partition_reference);
        m_native_workbench_checkpoint = std::move(cached->native_workbench_checkpoint);
        m_semantic_source = std::move(cached->semantic_source);
        m_portrait_shapes = std::move(cached->shape_details);
        m_shapes_unlocked = cached->shapes_unlocked;
        if (m_portrait_shapes && m_portrait_shapes->derived_boundary()) m_pending_leaf_edits=std::move(cached->leaf_edits);
        m_region_runtime_identity = semantic_region_runtime_identity(semantic_region_runtime_directory());
        m_region_evidence_error = std::move(cached->region_evidence_error);
        m_region_evidence = std::move(cached->region_evidence);
        m_secondary_region_evidence_error = std::move(cached->secondary_region_evidence_error);
        m_secondary_region_evidence = std::move(cached->secondary_region_evidence);
        const auto saved_faces = std::move(cached->saved_semantic_faces);
        const auto saved_subfaces = std::move(cached->saved_semantic_subfaces);
        m_pending_selection = std::move(cached->selection);
        m_model_path = std::move(cached->path);
        m_model_stamp = cached->stamp;
        m_bounds = cached->bounds;
        std::string base_error;
        if (cached->round_base_enabled && !set_round_base_preview(true, base_error)) return false;
        m_triangle_count = triangle_count = cached->triangles;
        m_vertex_count = cached->vertices;
        if (m_region_evidence) restore_semantic_region_evidence(m_region_evidence);
        m_color_count = color_count = cached->colors;
        m_has_source_appearance = cached->has_source_appearance;
        m_original_appearance = std::move(cached->original_appearance);
        m_original_appearance_error = std::move(cached->original_appearance_error);
        m_original_comparison_error = std::move(cached->original_comparison_error);
        m_model_sha256 = std::move(cached->artifact_sha256);
        m_trial_palette = std::move(cached->trial_palette);
        m_trial_histogram = std::move(cached->trial_histogram);
        dimensions = m_model_dimensions = cached->dimensions;
        m_palette = palette;
        m_has_model = true;
        m_restored_persisted_color_trial = cached->restored_persisted_color_trial;
        m_history_colors = std::move(cached->history_colors);
        clear_honor_mix();
        m_color_trial->load(m_trial_histogram, m_trial_palette, m_geometry_id,
            std::move(cached->automatic_color_units), m_history_colors ? &*m_history_colors : nullptr);
        const bool restored_initial = m_color_trial->set_initial_trial_snapshot(cached->initial_trial);
        const auto* trial = cached->color_trial ? &*cached->color_trial : nullptr;
        if (verified_history && restored_initial) {
            trial = &cached->initial_trial->trial;
            restore_initial_color_trial_without_recognition();
        } else if (trial && !trial->colors.empty()) {
            if (m_beauty_view || !saved_faces.empty() || !saved_subfaces.empty())
                restore_color_trial_without_recognition(*trial);
            else m_color_trial->restore(*trial);
        }
        m_saved_semantic_faces = saved_faces;
        m_saved_semantic_subfaces = saved_subfaces;
        if (trial) synchronize_project_bound_semantics(*trial, m_color_trial->state());
        if (loaded_color_blocks) {
            if (active_honor_filament_suite() &&
                loaded_color_blocks->strategy == PortraitColorBlocks::Strategy::ColorRegionMajorityV2 &&
                restore_portrait_color_blocks(std::move(loaded_color_blocks), true)) {
                const size_t used = honor_suite_used_color_count();
                m_color_trial->set_honor_suite_used_color_count(used);
                BOOST_LOG_TRIVIAL(info) << "Cached Honor portrait V2 color blocks restored: used_slots=" << used;
            } else {
                BOOST_LOG_TRIVIAL(info) << "Cached portrait color-block metadata ignored for rendering; native palette remains active";
            }
        }
        m_paint_diagnostics_logged = false;
        m_render_diagnostics_logged = false;
        m_history_scene = std::move(cached->history_scene);
        if (!restored_initial) remember_initial_color_trial();
        if (verified_history) m_pending_library_thumbnail_sha = m_model_sha256;
        default_view();
        notify_selection_changed();
        BOOST_LOG_TRIVIAL(info) << "AI model preview cache hit: triangles=" << triangle_count;
        return true;
    }

    bool try_use_current_model(const boost::filesystem::path& path, const std::vector<std::string>& palette,
                               size_t& triangle_count, Vec3d& dimensions, size_t& color_count) const
    {
        if (!m_has_model || path != m_model_path || palette != m_palette ||
            !same_stamp(m_model_stamp, file_stamp(path))) return false;
        triangle_count = m_triangle_count; color_count = m_color_count;
        dimensions = m_model_dimensions;
        return true;
    }

    bool load_model(const boost::filesystem::path& path, const std::vector<std::string>& palette,
                    size_t& triangle_count, Vec3d& dimensions, size_t& color_count, std::string& error,
                    const FaceColorOverrides& explicit_overrides = {},
                    const boost::filesystem::path& metadata_path = {},
                    const std::optional<OriginalAppearanceReference>& original_appearance_override = std::nullopt)
    {
        // Accepting an already displayed preview should not reparse the OBJ or
        // rebuild GPU buffers. The file stamp still invalidates external edits.
        if (!original_appearance_override &&
            try_use_current_model(path, palette, triangle_count, dimensions, color_count))
            return true;
        if (!original_appearance_override &&
            try_load_cached_model(path, palette, triangle_count, dimensions, color_count))
            return true;
        PreparedModel prepared;
        return prepare_model(path, prepared, error, explicit_overrides, metadata_path, true, {}, nullptr,
            original_appearance_override) && load_prepared_model(std::move(prepared), palette,
            triangle_count, dimensions, color_count, error);
    }

    void clear()
    {
        set_auto_rotation(false);
        clear_current_preview();
        m_cached_preview.reset();
    }

private:
    void clear_current_preview(bool preserve_frame = false)
    {
        m_preview_frame.invalidate();
        if (m_navigator) m_navigator->set_preview_frame(0, nullptr);
        if (m_navigator) m_navigator->reset();
        if (!preserve_frame) m_resize_frame_valid = false;
        m_gpu_upload_pending = m_gpu_upload_failed = false;
        m_gpu_upload_driver_ms.reset();
        m_installation_frame_completion.cancel();
        ++m_after_preview_sequence;
        m_after_preview_frame = {};
        cancel_surface_selection();
        end_beauty_surface_paint();
        const std::string semantic_context = m_semantic_submission_context;
        const std::string semantic_geometry = m_semantic_submission_geometry;
        if (m_semantic_controller) m_semantic_controller->cancel();
        m_semantic_timer.Stop();
        m_semantic_completion = {};
        publish_honor_suite_semantic_progress(false, 0, wxEmptyString,
            semantic_context, semantic_geometry);
        clear_honor_mix();
        m_semantic_source.reset(); m_automatic_face_colors.clear(); m_automatic_subface_colors.clear();
        m_portrait_shapes.reset(); m_shapes_unlocked = false; m_leaf_editing.reset();
        m_manual_leaf_colors.clear(); m_manual_cell_colors.clear(); m_pending_leaf_edits=nullptr;
        m_saved_semantic_faces.clear(); m_saved_semantic_subfaces.clear();
        m_semantic_analysis.reset(); m_semantic_ready = false;
        m_person_detected = false;
        m_semantic_error.clear();
        m_semantic_submission_context.clear();
        m_semantic_submission_geometry.clear();
        m_region_evidence.reset(); m_region_runtime_identity.clear(); m_region_evidence_error.clear();
        m_secondary_region_evidence.reset(); m_secondary_region_evidence_error.clear();
        m_protected_faces.clear();
        m_foreground_faces.clear(); m_selection_domain.clear();
        m_pending_selection.reset(); m_geometry_id.clear(); m_face_color_overrides.clear();
        m_round_base_preview.clear();
        m_round_base_material_color.reset();
        m_round_base_model.reset();
        m_printer_filament_restore.reset();
        m_color_blocks.reset(); m_selected_color_block.reset();
        m_native_portrait_partition.reset();
        m_native_workbench_partition_reference = nullptr;
        m_native_workbench_checkpoint.reset();
        m_selection_redo.clear();
        m_stroke.clear();
        m_drawing_selection = false;
        ++m_region_generation;
        if (m_region_preparation) m_region_preparation->canceled = true;
        m_deferred_selection = {};
        m_region_prepare_failed = false;
        m_region_prepare_status->Hide();
        if (m_context != nullptr && m_canvas != nullptr && m_canvas->SetCurrent(*m_context)) {
            if (!preserve_frame && m_resize_frame_texture != 0) {
                glsafe(::glDeleteTextures(1, &m_resize_frame_texture));
                m_resize_frame_texture = 0;
                m_resize_frame_size = {0, 0};
            }
        }
        m_models.clear();
        m_texture_model.reset();
        m_current_appearance_model.reset();
        m_current_appearance_texture_model.reset();
        m_direct_original_model.reset();
        m_direct_original_texture_model.reset();
        m_direct_original_reuses_current = false;
        m_direct_original_sha256.clear();
        m_direct_original_geometry_id.clear();
        m_original_comparison_error.clear();
        m_region_color_model.reset(); m_region_colors.reset();
        m_manual_color_model.reset(); m_manual_corner_normals.clear();
        m_surface_vertices.clear();
        m_original_surface_colors.clear();
        m_exact_surface_display = false;
        m_workbench_grid.reset();
        m_workbench_grid_geometry.clear();
        m_comparison_divider.reset();
        m_semantic_model.reset();
        m_partition_model.reset();
        m_beauty_pick = {};
        m_selection_model.reset();
        m_protection_model.reset();
        m_workbench_issue_model.reset();
        m_region_editor = std::make_shared<AI::VertexColorRegionEditor>();
        m_pending_mesh = indexed_triangle_set {};
        m_pending_vertex_colors = std::vector<RGBA> {};
        m_baked_surface_paint = false;
        m_selection_history.clear();
        m_palette.clear();
        m_has_model = false;
        m_has_source_appearance = false;
        m_restored_persisted_color_trial = false;
        m_original_appearance = {};
        m_original_appearance_error.clear();
        m_model_sha256.clear();
        set_original_comparison(false);
        m_vertex_count = 0;
        m_color_trial_enabled = false;
        m_trial_palette.clear();
        m_trial_histogram.reset();
        m_trial_toggle_started.reset();
        if (m_color_trial) m_color_trial->clear();
        m_selection_enabled = false;
        m_model_path.clear();
        m_pending_library_thumbnail_sha.clear();
        m_history_colors.reset();
        m_history_scene.reset();
        m_model_stamp = FileStamp {};
        if (m_canvas != nullptr)
            m_canvas->SetCursor(wxCursor(wxCURSOR_ARROW));
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
    }

public:
    void set_library_thumbnail_root(const boost::filesystem::path& root) { m_library_thumbnail_root = root; }
    void set_library_thumbnail_published_callback(std::function<void()> callback) {
        m_library_thumbnail_published = std::move(callback);
    }
    void set_preview_background(const wxColour& color)
    {
        m_preview_background = color;
        SetBackgroundColour(color);
        if (m_canvas != nullptr) m_canvas->Refresh(false);
    }

    void set_workbench_backdrop(bool enabled, bool history_open)
    {
        const auto backdrop = enabled ? std::optional<bool>(history_open) : std::nullopt;
        if (m_workbench_backdrop == backdrop) return;
        m_workbench_backdrop = backdrop;
        if (m_canvas) m_canvas->Refresh(false);
    }

    void reset_view()
    {
        set_auto_rotation(false);
        m_pan_x = m_pan_y = 0.0;
        m_camera_rotation.reset(-0.65, -1.05);
        if (m_navigator) m_navigator->reset();
        m_zoom = 1.0;
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
    }

    // The portrait front camera sees the Y-Z projection. Thin X-Z / X-Y
    // assets would collapse to a line, so their initial view uses the existing
    // Z-up three-dimensional angle. Explicit front-view actions stay literal.
    static std::pair<double, double> initial_view_angles(const Vec3d& dimensions,
                                                         InitialView initial_view = InitialView::Automatic)
    {
        const double extent = dimensions.maxCoeff();
        if (initial_view == InitialView::Automatic && extent > 0.0 &&
            std::min(dimensions.y(), dimensions.z()) < extent * 0.02)
            return {-0.65, -1.05};
        return ModelPreviewCameraRotation::front_angles;
    }

    void default_view()
    {
        set_auto_rotation(false);
        m_pan_x = m_pan_y = 0.0;
        const auto angles = initial_view_angles(m_bounds.size().cast<double>(), m_initial_view);
        m_camera_rotation.reset(angles.first, angles.second);
        if (m_navigator) m_navigator->reset();
        m_zoom = 1.0;
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
    }

    void front_view()
    {
        set_auto_rotation(false);
        m_pan_x = m_pan_y = 0.0;
        // Generated portrait OBJ files are Z-up and face +X. Rotate +X toward
        // the orthographic camera so identity can be compared without asking
        // the user to find a precise angle by dragging a two-million-face mesh.
        const auto angles = ModelPreviewCameraRotation::front_angles;
        m_camera_rotation.reset(angles.first, angles.second);
        if (m_navigator) m_navigator->reset();
        m_zoom = 1.0;
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
    }

    void request_pending_viewport_paint()
    {
        Presentation::assert_gui_thread();
        if (!m_preview_frame.viewport_refresh_pending() || m_in_paint || !viewport_shown() ||
            window_dpi_layout_pending(m_canvas) || m_canvas->IsFrozen()) return;
        const auto size = m_canvas->GetClientSize();
        if (size.x <= 0 || size.y <= 0) return;
        m_preview_frame.take_viewport_refresh();
        m_canvas->Refresh(false);
    }

    void refresh()
    {
        if (m_canvas != nullptr) {
            m_canvas->Refresh(false);
            m_canvas->Update();
        }
    }

    void set_selection_enabled(bool enabled)
    {
        if (!enabled) m_deferred_selection = {};
        const bool selection_enabled = enabled && region_editing_ready();
        if (selection_enabled == m_selection_enabled)
            return;
        m_selection_enabled = selection_enabled;
        update_selection_cursor();
        if (!m_selection_enabled) {
            m_deferred_selection = {};
            cancel_surface_selection();
            if (!m_region_prepare_failed) m_region_prepare_status->Hide();
        } else ensure_region_editor(!m_beauty_manual_overlay);
    }

    void set_selection_gesture(SelectionGesture gesture, double radius_pixels = 18.0)
    {
        if (m_selection_gesture != gesture &&
            (beauty_color_stroke(m_selection_gesture) || m_selection_gesture == SelectionGesture::Eyedropper))
            cancel_beauty_edit_input();
        m_selection_gesture = gesture;
        m_brush_radius = std::clamp(radius_pixels, 3.0, 100.0);
        update_selection_cursor();
    }
    bool beauty_edit_input_pending() const {
        return selection_busy() || bool(m_deferred_selection) ||
            (m_beauty_paint_entry && m_drawing_selection);
    }
    void cancel_beauty_edit_input() {
        m_deferred_selection = {};
        if (m_drawing_selection || m_dragging) finish_drag();
        cancel_surface_selection();
        if (m_region_prepare_status && !m_region_prepare_failed) m_region_prepare_status->Hide();
    }
    void focus_beauty_canvas() { if (m_canvas) m_canvas->SetFocus(); }
    SelectionState selection_state() const {
        if (!m_region_editor->ready() && m_pending_selection) return *m_pending_selection;
        return {m_region_editor->selected_faces(), m_protected_faces, m_foreground_faces, m_selection_domain};
    }
    const std::string& geometry_id() const { return m_geometry_id; }
    bool display_surface_colors(const std::vector<PreviewPalette::Color>& colors,
                                const std::string& geometry_id, std::string& error) {
        if (!m_retain_surface_attributes || m_models.size() != 1 || geometry_id != m_geometry_id ||
            m_surface_vertices.size() != m_triangle_count * 3 * 8 ||
            m_original_surface_colors.size() != m_triangle_count * 3 ||
            (!colors.empty() && colors.size() != m_triangle_count)) {
            error = "Surface preview does not match this model geometry."; return false;
        }
        for (const auto& color : colors) for (float value : color)
            if (!std::isfinite(value) || value < 0 || value > 1) {
                error = "Invalid surface preview color."; return false;
            }
        if (!m_context || !m_canvas->SetCurrent(*m_context)) {
            error = "OpenGL preview is unavailable."; return false;
        }
        for (size_t face = 0; face < m_triangle_count; ++face) for (size_t corner = 0; corner < 3; ++corner) {
            const size_t vertex = face * 3 + corner;
            m_surface_vertices[vertex * 8 + 6] = colors.empty() ? m_original_surface_colors[vertex].x() :
                float(preview_rgb8(colors[face][0], colors[face][1], colors[face][2]));
            m_surface_vertices[vertex * 8 + 7] = colors.empty() ? m_original_surface_colors[vertex].y() : -1.f;
        }
        if (!m_models.front()->update_vertex_attributes(m_surface_vertices)) {
            error = "Unable to update surface colors."; return false;
        }
        m_exact_surface_display = !colors.empty();
        m_color_trial_enabled = false;
        m_canvas->Refresh(false);
        return true;
    }
    // A surface-color preview is a separate display mode used by the native
    // color matcher.  It writes encoded colors directly into the GL vertex
    // attributes and disables the trial palette.  Applying printer filaments
    // must leave that mode before the workbench can show physical/mixed slot
    // colors again.
    bool clear_surface_color_display() {
        if (!m_exact_surface_display) return true;
        const size_t expected = m_triangle_count * 3 * 8;
        if (m_models.size() != 1 || m_surface_vertices.size() != expected ||
            m_original_surface_colors.size() != m_triangle_count * 3)
            return false;
        if (!m_canvas || !m_context || !m_canvas->SetCurrent(*m_context))
            return false;
        for (size_t vertex = 0; vertex < m_original_surface_colors.size(); ++vertex) {
            const auto& original = m_original_surface_colors[vertex];
            m_surface_vertices[vertex * 8 + 6] = original.x();
            m_surface_vertices[vertex * 8 + 7] = original.y();
        }
        if (!m_models.front()->update_vertex_attributes(m_surface_vertices)) return false;
        m_exact_surface_display = false;
        return true;
    }
    // Make printer-filament application the visible source of truth for the
    // current workbench frame.  This is intentionally separate from matching
    // and persistence so a failed save can still roll the model back.
    bool activate_printer_filament_preview(std::string* error = nullptr) {
        if (error) error->clear();
        const auto state = m_color_trial ? m_color_trial->state() : ModelPreviewColorControls::State {};
        if (!m_color_trial) {
            if (error) *error = "color controls unavailable";
            return false;
        }
        if (state.source != 1) {
            if (error) *error = "restored color source is not printer filaments";
            return false;
        }
        if (!state.enabled) {
            if (error) *error = "restored printer-filament preview is disabled";
            return false;
        }
        if (m_color_trial->colors().empty() ||
            m_color_trial->colors().size() != m_color_trial->mapping_colors().size()) {
            if (error) *error = "restored printer-filament palette is incomplete";
            return false;
        }
        if (!m_color_trial->project_matching_valid()) {
            if (error) *error = "restored printer-filament slot identity is stale";
            return false;
        }
        if (!clear_surface_color_display()) {
            if (error) *error = "exact surface display could not be cleared";
            return false;
        }
        m_color_trial_enabled = true;
        m_trial_palette = m_color_trial->colors();
        if (m_semantic_ready) rebuild_semantic_preview_from_cached_result();
        else if (!m_face_color_overrides.empty() && !restore_beauty_face_colors(m_face_color_overrides)) {
            if (error) *error = "manual face-color preview could not be restored";
            return false;
        }
        BOOST_LOG_TRIVIAL(info) << "AI printer-filament preview activated: source="
            << m_color_trial->state().source << ", colors=" << m_trial_palette.size()
            << ", semantic_ready=" << m_semantic_ready
            << ", exact_surface_display=" << m_exact_surface_display
            << ", original_comparison=" << m_original_comparison;
        if (m_canvas) m_canvas->Refresh(false);
        return true;
    }
    // Beauty adapters consume the already prepared immutable surface editor;
    // they never mutate the preview mesh or trigger semantic recognition.
    std::shared_ptr<const AI::VertexColorRegionEditor> beauty_editor() const {
        return m_region_editor->ready() ? m_region_editor : nullptr;
    }
    void prepare_beauty_editor() { ensure_region_editor(); }
    bool beauty_editor_failed() const { return m_region_prepare_failed; }
    bool leaf_editing() const { return bool(m_leaf_editing); }
    bool cell_editing() const { return m_leaf_editing && m_leaf_editing->contour(); }
    uint64_t leaf_edit_revision() const { return m_leaf_edit_revision; }
    nlohmann::json leaf_edit_metadata() const {
        if (!m_leaf_editing || !m_portrait_shapes) return m_pending_leaf_edits;
        if(cell_editing()) return AI::BeautyCellEdits::encode(*m_leaf_editing,m_manual_cell_colors,selection_state());
        return AI::BeautyLeafEdits::capture(*m_leaf_editing,m_portrait_shapes->locks,m_manual_leaf_colors,selection_state())
            .encode(*m_leaf_editing,m_portrait_shapes->locks);
    }
    bool restore_leaf_edits(const nlohmann::json& value) {
        ++m_leaf_edit_revision;
        if (value.is_null() || value.empty()) { m_manual_leaf_colors.clear();m_manual_cell_colors.clear(); m_pending_leaf_edits=nullptr; refresh_leaf_colors(); return true; }
        if (!m_leaf_editing) { m_pending_leaf_edits=value; ensure_region_editor(); return true; }
        try {
            if(cell_editing()) {
                const auto state=AI::BeautyCellEdits::decode(value,*m_leaf_editing);
                m_manual_cell_colors=state.colors;m_pending_leaf_edits=nullptr;
                restore_selection_state(state.selection);refresh_leaf_colors();return true;
            }
            const auto state=AI::BeautyLeafEdits::decode(value,*m_leaf_editing,m_portrait_shapes->locks);
            m_manual_leaf_colors=state.colors; m_pending_leaf_edits=nullptr;
            restore_selection_state(state.selection); refresh_leaf_colors(); return true;
        } catch (const std::exception& error) {
            BOOST_LOG_TRIVIAL(warning)<<"Leaf editing state rejected: "<<error.what();
            m_manual_leaf_colors.clear();m_manual_cell_colors.clear(); m_pending_leaf_edits=nullptr; refresh_leaf_colors(); return false;
        }
    }
    bool paint_selected_leaves(const RGBA& color) {
        if (!m_leaf_editing || !m_region_editor->ready()) return false;
        auto state=selection_state(); constrain_shape_selection(state);
        if(cell_editing()) {
            auto colors=m_manual_cell_colors;std::set<std::string> selected;
            for(size_t i=0;i<state.selected.size();++i) if(state.selected[i]) selected.insert(m_leaf_editing->cells->cell_id(i));
            size_t painted=0;
            for(const auto& id:selected) {
                const auto triangles=m_leaf_editing->cells->indices(id);
                if(std::any_of(triangles.begin(),triangles.end(),[&](size_t f){return f<state.protected_faces.size() && state.protected_faces[f];})) continue;
                colors[id]={color[0],color[1],color[2]};++painted;
            }
            if(!painted) return false;
            AI::BeautyCellEdits::encode(*m_leaf_editing,colors,state);
            m_manual_cell_colors=std::move(colors);++m_leaf_edit_revision;refresh_leaf_colors();return true;
        }
        auto colors=m_manual_leaf_colors; size_t painted=0;
        for (size_t i=0;i<state.selected.size();++i) if (state.selected[i] &&
            (i>=state.protected_faces.size() || !state.protected_faces[i])) {
            colors[m_leaf_editing->keys[i]]={color[0],color[1],color[2]}; ++painted;
        }
        if (!painted) return false;
        AI::BeautyLeafEdits::capture(*m_leaf_editing,m_portrait_shapes->locks,colors,state);
        m_manual_leaf_colors=std::move(colors); ++m_leaf_edit_revision; refresh_leaf_colors(); return true;
    }
    void refresh_leaf_colors() {
        if (!m_leaf_editing || !m_semantic_source || !m_context || !m_canvas->SetCurrent(*m_context)) return;
        const auto cells=import_cell_color_overrides();
        auto geometry=build_semantic_colored_geometry(*m_semantic_source,import_face_color_overrides(true),import_subface_color_overrides(true),{},
            m_portrait_shapes ? m_portrait_shapes->surface_partition.get() : nullptr,&cells);
        if (geometry.is_empty()) return;
        auto model=std::make_unique<GLModel>(); model->init_from(std::move(geometry)); m_semantic_model=std::move(model);
        m_semantic_ready=true; m_canvas->Refresh(false);
    }
    size_t editing_face_count() const { return m_leaf_editing ? m_leaf_editing->size() : m_triangle_count; }
    std::string beauty_geometry_id() const { return m_leaf_editing ? m_leaf_editing->surface->geometry_id : m_geometry_id; }
    std::shared_ptr<const AI::BeautySurface> beauty_leaf_surface() const { return m_leaf_editing ? m_leaf_editing->surface : nullptr; }
    std::vector<PortraitShapeDetails::Detail> portrait_detail_catalog(const std::string& parent = {}) const {
        return m_portrait_shapes ? m_portrait_shapes->catalog(parent,m_leaf_editing.get()) : std::vector<PortraitShapeDetails::Detail>{};
    }
    const AI::ShapeLockSet* active_editing_shape_locks() const {
        return active_shape_locks() ? (m_leaf_editing ? &m_leaf_editing->editing_locks : active_shape_locks()) : nullptr;
    }
    bool semantic_regions_ready() const {
        return m_region_evidence && m_region_evidence->compatible(
            m_geometry_id, m_triangle_count, m_region_runtime_identity);
    }
    std::shared_ptr<const SemanticRegionEvidence> semantic_region_evidence() const { return m_region_evidence; }
    bool portrait_person_detected() const { return m_person_detected; }
    std::string semantic_source_content_id() const { return m_semantic_source ? m_semantic_source->content_id : std::string{}; }
    const std::string& semantic_region_evidence_error() const { return m_region_evidence_error; }
    bool restore_semantic_region_evidence(std::shared_ptr<const SemanticRegionEvidence> evidence,
                                         const std::string& previous_error = {}) {
        if (!evidence) {
            m_region_evidence.reset();
            m_region_evidence_error = previous_error;
            return false;
        }
        if (!evidence->compatible(m_geometry_id, m_triangle_count, m_region_runtime_identity)) {
            m_region_evidence.reset();
            m_region_evidence_error = "Region evidence geometry, face order or runtime changed";
            return false;
        }
        m_region_evidence = std::move(evidence);
        m_region_evidence_error.clear();
        return true;
    }
    wxString semantic_region_status() const {
        if (m_semantic_controller && m_semantic_controller->busy()) return _L("正在为自动划区识别语义标签，请等待完成或取消。");
        if (semantic_regions_ready()) return _L("自动划区语义标签可用；颜色与区域边界保持不变。");
        if (!m_region_evidence_error.empty()) return _L("语义标签失效或恢复失败，请重新点击“自动划区”：") +
            wxString::FromUTF8(m_region_evidence_error);
        if (!m_semantic_error.empty()) return _L("自动划区语义识别未完成，请重新点击“自动划区”：") + m_semantic_error;
        return _L("当前尚无区域语义标签；点击“自动划区”后会按需识别，失败时仍按原生颜色槽划区。");
    }
    size_t semantic_selection_protected_count() const { return m_semantic_selection_protected; }
    size_t semantic_selection_low_confidence_count() const { return m_semantic_selection_low_confidence; }
    bool secondary_regions_ready() const {
        return m_secondary_region_evidence && m_secondary_region_evidence->compatible(
            m_geometry_id, AI::model_artifact_sha256(m_model_path), m_triangle_count, m_region_runtime_identity);
    }
    std::vector<std::string> secondary_region_details(const std::string& parent = {}) const {
        auto result = secondary_regions_ready() ? m_secondary_region_evidence->detail_ids(parent) : std::vector<std::string> {};
        result.erase(std::remove_if(result.begin(), result.end(), [](const auto& id) {
            return id == "iris" || id == "imouth" || AI::ShapeLockSet::supported_label(id);
        }), result.end());
        for (const auto& detail : portrait_detail_catalog(parent)) result.push_back(detail.key);
        return result;
    }
    std::shared_ptr<const PortraitShapeDetails> portrait_shape_details() const { return m_portrait_shapes; }
    std::map<std::string,AI::SemanticColoring::Color> import_cell_color_overrides() const {
        if(!m_portrait_shapes || !m_portrait_shapes->surface_partition) return {};
        auto result=m_portrait_shapes->cell_colors;
        const std::map<size_t,AI::SemanticColoring::Color> manual_roots(m_face_color_overrides.begin(),m_face_color_overrides.end());
        for(const auto& face:m_portrait_shapes->surface_partition->at("faces")) {
            const auto manual=manual_roots.find(face.at("source_face_id"));
            if(manual!=manual_roots.end()) for(const auto& cell:face.at("cells")) result[cell.at("id")]=manual->second;
        }
        for(const auto& entry:m_manual_cell_colors) result[entry.first]=entry.second;
        return result;
    }
    FaceColorOverrides implicit_cell_colors(FaceColorOverrides colors) const {
        if(!cell_editing()) return colors;
        std::map<size_t,AI::SemanticColoring::Color> result(colors.begin(),colors.end());
        for(const auto& entry:m_manual_cell_colors) if(entry.first.compare(0,7,"source:")==0) {
            const auto mapped=m_leaf_editing->cells->indices(entry.first);
            result[m_leaf_editing->source_face(mapped.front())]=entry.second;
        }
        return {result.begin(),result.end()};
    }
    SubfaceColorOverrides contour_subfaces(SubfaceColorOverrides colors) const {
        if(!m_portrait_shapes || !m_portrait_shapes->surface_partition) return colors;
        std::set<size_t> explicit_roots;
        for(const auto& face:m_portrait_shapes->surface_partition->at("faces")) explicit_roots.insert(face.at("source_face_id").get<size_t>());
        colors.erase(std::remove_if(colors.begin(),colors.end(),[&](const auto& item){return explicit_roots.count(item.face_id)!=0;}),colors.end());
        return colors;
    }
    bool portrait_shapes_unlocked() const { return m_shapes_unlocked; }
    void restore_portrait_shapes(std::shared_ptr<const PortraitShapeDetails> details, bool unlocked = false) {
        const bool changed_domain = m_portrait_shapes && details &&
            (m_portrait_shapes->boundary_fingerprint() != details->boundary_fingerprint() ||
             (m_portrait_shapes->surface_ownership ? m_portrait_shapes->surface_ownership->fingerprint() : std::string()) !=
             (details->surface_ownership ? details->surface_ownership->fingerprint() : std::string()));
        if (m_leaf_editing && (!details || changed_domain)) {
            cancel_surface_selection();
            m_region_editor = m_leaf_editing->canonical_editor;
            m_leaf_editing.reset();
            m_protected_faces.clear(); m_foreground_faces.clear(); m_selection_domain.clear();
            m_selection_history.clear(); m_selection_redo.clear();
            m_manual_leaf_colors.clear();m_manual_cell_colors.clear(); m_pending_leaf_edits=nullptr;
        }
        m_portrait_shapes = details && details->compatible(m_geometry_id, m_triangle_count) ? std::move(details) : nullptr;
        m_shapes_unlocked = m_portrait_shapes && unlocked;
        if (m_portrait_shapes && m_portrait_shapes->derived_boundary() && !m_leaf_editing && m_region_editor->ready()) {
            cancel_surface_selection();
            m_pending_mesh = m_region_editor->mesh(); m_pending_vertex_colors = m_region_editor->vertex_colors();
            m_pending_selection = selection_state();
            m_region_editor = std::make_shared<AI::VertexColorRegionEditor>();
            ensure_region_editor();
        }
        if(m_portrait_shapes && m_portrait_shapes->derived_boundary() && !m_leaf_editing) ensure_region_editor();
    }
    const AI::ShapeLockSet* active_shape_locks() const {
        if(m_portrait_shapes && m_portrait_shapes->surface_partition)
            return !m_shapes_unlocked && m_leaf_editing ? &m_leaf_editing->editing_locks : nullptr;
        return m_portrait_shapes && !m_shapes_unlocked && !m_portrait_shapes->locks.empty() ? &m_portrait_shapes->locks : nullptr;
    }
    nlohmann::json portrait_shape_metadata(const boost::filesystem::path& model = {}) const {
        if (!m_portrait_shapes || !m_portrait_shapes->compatible(m_geometry_id, m_triangle_count)) return nlohmann::json();
        auto reference = PortraitShapeCache::save(*m_portrait_shapes, boost::filesystem::path(Slic3r::data_dir()) / "cache");
        reference["model_sha256"] = AI::model_artifact_sha256(model.empty() ? m_model_path : model);
        return reference;
    }
    void constrain_shape_selection(SelectionState& state, bool parent_selection = false) const {
        if (m_leaf_editing && active_shape_locks()) { m_leaf_editing->constrain(state,parent_selection); return; }
        if (cell_editing()) { m_leaf_editing->normalize_cells(state); return; }
        if (!active_shape_locks() || state.selected.size() != m_triangle_count) return;
        const auto owned = m_portrait_shapes->ownership();
        bool has_locked = false;
        if (!parent_selection) for (size_t f = 0; f < owned.size(); ++f) if (state.selected[f] && owned[f]) { has_locked = true; break; }
        for (size_t f = 0; f < owned.size(); ++f)
            if ((parent_selection && owned[f]) || (has_locked && !owned[f])) {
                state.selected[f] = 0;
                if (f < state.foreground.size()) state.foreground[f] = 0;
                if (f < state.domain.size()) state.domain[f] = 0;
            }
    }
    std::shared_ptr<const SecondaryRegionEvidence> secondary_region_evidence() const { return m_secondary_region_evidence; }
    const std::string& secondary_region_evidence_error() const { return m_secondary_region_evidence_error; }
    bool restore_secondary_region_evidence(std::shared_ptr<const SecondaryRegionEvidence> evidence,
                                           const std::string& previous_error = {}) {
        if (!evidence) {
            m_secondary_region_evidence.reset();
            m_secondary_region_evidence_error = previous_error;
            return false;
        }
        if (!evidence->valid() || !evidence->compatible(m_geometry_id,
                AI::model_artifact_sha256(m_model_path), m_triangle_count, m_region_runtime_identity)) {
            m_secondary_region_evidence.reset();
            m_secondary_region_evidence_error = "Secondary evidence identity mismatch";
            return false;
        }
        m_secondary_region_evidence = std::move(evidence);
        m_secondary_region_evidence_error.clear();
        return true;
    }
    bool transfer_secondary_region_evidence(std::shared_ptr<const SecondaryRegionEvidence> original,
                                            const std::string& original_source_sha256) {
        std::string error;
        auto transferred = original ? SecondaryRegionEvidence::for_derived_model(*original,
            original_source_sha256, m_geometry_id, m_triangle_count, m_region_runtime_identity,
            AI::model_artifact_sha256(m_model_path), error) : nullptr;
        return restore_secondary_region_evidence(std::move(transferred), error);
    }
    bool import_secondary_region_evidence(const boost::filesystem::path& evidence_path, std::string& error) {
        error.clear();
        if (!m_has_model || m_model_path.empty()) { error = "No model is loaded"; return false; }
        boost::system::error_code file_error;
        const auto bytes = boost::filesystem::file_size(evidence_path, file_error);
        if (file_error || !boost::filesystem::is_regular_file(evidence_path, file_error) ||
            file_error || bytes == 0 || bytes > SecondaryRegionEvidenceCache::maximum_bytes) {
            error = "Secondary evidence file is missing or too large"; return false;
        }
        const auto source_hash = AI::model_artifact_sha256(m_model_path);
        if (!AI::SurfaceSelectionPersistence::detail::valid_fingerprint(source_hash)) {
            error = "Current model source hash is unavailable"; return false;
        }
        try {
            boost::filesystem::ifstream input(evidence_path, std::ios::binary);
            const auto document = nlohmann::json::parse(input, nullptr, false);
            if (document.is_discarded()) { error = "Secondary evidence JSON is invalid"; return false; }
            auto loaded = SecondaryRegionEvidence::decode(document, m_geometry_id, source_hash,
                m_triangle_count, m_region_runtime_identity, error);
            if (!loaded) return false;
            std::string cache_error;
            if (SecondaryRegionEvidenceCache::save(*loaded,
                    boost::filesystem::path(Slic3r::data_dir()) / "cache" / "beauty_secondary_regions",
                    cache_error).empty()) {
                error = cache_error.empty() ? "Secondary evidence cache write failed" : cache_error;
                return false;
            }
            m_secondary_region_evidence = std::move(loaded);
            m_secondary_region_evidence_error.clear();
            return true;
        } catch (const std::exception& exception) {
            error = exception.what(); return false;
        }
    }
    bool import_current_semantic_details(boost::filesystem::path& output, std::string& error) {
        output.clear();
        error.clear();
        if (!semantic_regions_ready() || !m_semantic_source ||
            m_region_evidence->source_content_id != m_semantic_source->content_id) {
            error = "当前模型没有同源的可靠语义缓存";
            return false;
        }
        const auto source_hash = AI::model_artifact_sha256(m_model_path);
        auto evidence = SecondaryRegionEvidence::from_primary(*m_region_evidence, source_hash,
            m_semantic_source->content_id, error);
        if (!evidence) return false;
        const auto cache = boost::filesystem::path(Slic3r::data_dir()) / "cache" / "beauty_secondary_regions";
        const auto reference = SecondaryRegionEvidenceCache::save(*evidence, cache, error);
        if (reference.empty()) return false;
        auto loaded = SecondaryRegionEvidenceCache::load(reference, cache, m_geometry_id,
            source_hash, m_triangle_count, m_region_runtime_identity, error);
        if (!loaded) return false;
        output = cache / (reference.at("sha256").get<std::string>() + ".json");
        m_secondary_region_evidence = std::move(loaded);
        m_secondary_region_evidence_error.clear();
        return true;
    }
    bool regenerate_readonly_evidence(boost::filesystem::path& output, std::string& error) const {
        output.clear();
        error.clear();
        if (!m_has_model || m_model_path.empty() || !m_semantic_source) {
            error = "当前模型没有可用的原始面颜色输入";
            return false;
        }
        const auto source_hash = AI::model_artifact_sha256(m_model_path);
        if (source_hash.size() != 64) {
            error = "当前模型 source hash 不可用";
            return false;
        }
        const auto root = boost::filesystem::path(Slic3r::data_dir()) /
            "cache" / "beauty_evidence_runs";
        boost::system::error_code fs_error;
        boost::filesystem::create_directories(root, fs_error);
        if (fs_error) { error = "无法创建证据缓存目录"; return false; }
        const auto stamp = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        const std::string base_name = "run-" + std::to_string(stamp);
        // The writer creates the directory atomically. A second click or a
        // partial prior run only moves to a new suffix; no run is overwritten.
        for (size_t suffix = 0; suffix < 32; ++suffix) {
            const std::string name = suffix == 0 ? base_name :
                base_name + "-" + std::to_string(suffix);
            output = root / name;
            ReadonlyEvidenceRenderResult result;
            if (write_readonly_evidence_render_package(*m_semantic_source, output, source_hash,
                    1024, result, error)) return true;
            if (error != "证据输出目录已存在，未覆盖已有运行") return false;
        }
        output.clear();
        error = "无法分配新的证据运行目录";
        return false;
    }
    size_t select_semantic_detail(const std::string& detail_id, bool record_history = true,
                                  bool include_protected_preview = false) {
        m_semantic_selection_protected = m_semantic_selection_low_confidence = 0;
        if ((!secondary_regions_ready() && !m_portrait_shapes) || !region_editing_ready()) return 0;
        if (!m_region_editor->ready()) {
            m_deferred_selection = [this, detail_id, record_history, include_protected_preview] {
                select_semantic_detail(detail_id, record_history, include_protected_preview);
            };
            ensure_region_editor(); return 0;
        }
        const auto before = selection_state();
        for (const auto& detail : portrait_detail_catalog()) if (detail.key == detail_id) {
            auto next = before;
            next.selected.assign(editing_face_count(), 0);
            next.foreground.assign(editing_face_count(), 0);
            next.domain.assign(editing_face_count(), 0);
            size_t count = 0;
            for (const auto face : detail.faces) {
                if (face < next.protected_faces.size() && next.protected_faces[face]) { ++m_semantic_selection_protected; continue; }
                next.selected[face] = next.foreground[face] = next.domain[face] = 1; ++count;
            }
            if (!count) return 0;
            if (record_history) push_selection_history(before.selected);
            m_selection_preview_suppressed = false; m_selection_overlay_visible = true; set_selection_enabled(true);
            restore_selection_state(std::move(next));
            return count;
        }
        if (!secondary_regions_ready() || detail_id == "iris" || detail_id == "imouth" || AI::ShapeLockSet::supported_label(detail_id)) return 0;
        auto match = m_secondary_region_evidence->select(detail_id,
            m_leaf_editing ? m_leaf_editing->collapse(before) : before, include_protected_preview);
        if (m_leaf_editing && match.selected) {
            match.selection = m_leaf_editing->expand(match.selection);
            match.selection.protected_faces = before.protected_faces;
            for (size_t i = 0; i < match.selection.selected.size(); ++i)
                if (i < before.protected_faces.size() && before.protected_faces[i]) match.selection.selected[i] = 0;
            constrain_shape_selection(match.selection,true);
            match.selected = size_t(std::count(match.selection.selected.begin(),match.selection.selected.end(),uint8_t(1)));
        }
        m_semantic_selection_protected = match.protected_count;
        m_semantic_selection_low_confidence = match.low_confidence;
        if (!match.selected) return 0;
        if (record_history) push_selection_history(before.selected);
        m_selection_preview_suppressed = false; m_selection_overlay_visible = true; set_selection_enabled(true);
        restore_selection_state(std::move(match.selection));
        return match.selected;
    }
    std::vector<std::string> beauty_semantic_names() const {
        std::vector<std::string> names = {"unknown", "background", "hair", "face", "body", "cloth", "accessories",
            "lips", "imouth", "eyes", "iris", "eyebrow"};
        if (secondary_regions_ready()) for (const auto& detail : m_secondary_region_evidence->regions) names.push_back(detail.detail_id);
        if (m_portrait_shapes) for (const auto& detail : m_portrait_shapes->catalog()) names.push_back(detail.label);
        return names;
    }
    std::vector<std::string> beauty_semantic_guidance() const { return beauty_semantic_names(); }
    nlohmann::json semantic_region_evidence_metadata() const {
        if (!semantic_regions_ready()) return nlohmann::json::object();
        std::string error;
        auto reference = SemanticRegionEvidenceCache::save(*m_region_evidence,
            boost::filesystem::path(Slic3r::data_dir()) / "cache" / "beauty_regions", error);
        if (!error.empty()) BOOST_LOG_TRIVIAL(warning) << "Region evidence cache save failed: " << error;
        if (!reference.empty()) {
            const auto hash = AI::model_artifact_sha256(m_model_path);
            if (hash.empty()) return nlohmann::json::object();
            reference["model_sha256"] = hash;
        }
        return reference;
    }
    nlohmann::json secondary_region_evidence_metadata() const {
        if (!secondary_regions_ready()) return nlohmann::json::object();
        std::string error;
        auto reference = SecondaryRegionEvidenceCache::save(*m_secondary_region_evidence,
            boost::filesystem::path(Slic3r::data_dir()) / "cache" / "beauty_secondary_regions", error);
        if (!error.empty()) BOOST_LOG_TRIVIAL(warning) << "Secondary region evidence cache save failed: " << error;
        if (!reference.empty()) reference["model_sha256"] = AI::model_artifact_sha256(m_model_path);
        return reference;
    }
    bool semantic_result_active() const {
        return m_semantic_ready && bool(m_semantic_analysis);
    }
    bool semantic_person_detected() const { return m_person_detected; }
    bool portrait_color_count_supported() const {
        return m_color_trial && m_color_trial->portrait_color_count_supported();
    }
    bool has_modern_portrait_color_blocks() const {
        return m_color_blocks && m_native_portrait_partition &&
            m_color_blocks->strategy == PortraitColorBlocks::Strategy::ColorRegionMajorityV2 &&
            m_color_blocks->algorithm_version == PortraitColorBlocks::portrait_postprocess_algorithm_version;
    }
    bool semantic_optimization_enabled() const {
        return m_color_trial_enabled && m_color_trial && m_color_trial->semantic_optimization();
    }
    // Internal automatic path: enable the semantic worker without exposing a
    // portrait mode selector or requiring the user to toggle a color-control
    // checkbox first.
    void activate_automatic_portrait_probe() {
        if (m_color_trial) m_color_trial->activate_for_beauty_semantics();
    }
    bool semantic_processing() const { return m_semantic_controller && m_semantic_controller->busy(); }
    bool semantic_reoptimization_available() const {
        return portrait_recognition_enabled() && !semantic_processing() && m_has_model && bool(m_semantic_source) && m_color_trial &&
            m_color_trial->portrait_color_count_supported();
    }

    // V2 binds semantic roles to the already established color regions.  The
    // selection UI must consume that same binding; selecting raw semantic
    // faces here would silently reintroduce the old semantic-boundary
    // partitioning path.  This is intentionally a selection-only operation:
    // it does not recolor, rerun recognition, or change printer materials.
    size_t select_portrait_color_region(const std::string& region, bool record_history = true)
    {
        if (!m_color_blocks || m_color_blocks->strategy != PortraitColorBlocks::Strategy::ColorRegionMajorityV2 ||
            !region_editing_ready()) return 0;
        if (!m_region_editor->ready()) {
            m_deferred_selection = [this, region, record_history] {
                select_portrait_color_region(region, record_history);
            };
            ensure_region_editor();
            return 0;
        }
        const auto role_matches = [&](AI::SemanticColoring::Label label) {
            using L = AI::SemanticColoring::Label;
            if (region == "hair") return label == L::Hair;
            if (region == "skin") return label == L::FaceSkin || label == L::BodySkin;
            if (region == "eyes") return label == L::EyeSclera || label == L::Iris || label == L::Eyebrow;
            if (region == "lips") return label == L::Lips || label == L::MouthInterior;
            if (region == "clothes") return label == L::Clothes || label == L::Accessories;
            // Secondary detail IDs are also accepted so an explicit detail
            // selection follows its color-region binding when available.
            if (region == "iris") return label == L::Iris;
            if (region == "sclera" || region == "eye_sclera") return label == L::EyeSclera;
            if (region == "eyebrow") return label == L::Eyebrow;
            if (region == "mouth" || region == "imouth") return label == L::Lips || label == L::MouthInterior;
            return false;
        };
        const auto before = selection_state();
        const auto partition = m_color_blocks->face_partition();
        if (partition.size() != before.selected.size()) return 0;
        auto next = before;
        next.selected.assign(partition.size(), 0);
        next.foreground.assign(partition.size(), 0);
        next.domain.assign(partition.size(), 0);
        m_semantic_selection_protected = m_semantic_selection_low_confidence = 0;
        size_t count = 0;
        for (size_t face = 0; face < partition.size(); ++face) {
            const uint32_t id = partition[face];
            if (!id || id - 1 >= m_color_blocks->current().blocks.size()) continue;
            const auto &block = m_color_blocks->current().blocks[id - 1];
            if (!role_matches(block.semantic)) continue;
            if (face < before.protected_faces.size() && before.protected_faces[face]) {
                ++m_semantic_selection_protected;
                continue;
            }
            if (block.status == PortraitColorBlocks::Status::Unresolved)
                ++m_semantic_selection_low_confidence;
            next.selected[face] = next.foreground[face] = next.domain[face] = 1;
            ++count;
        }
        if (!count) return 0;
        if (record_history) push_selection_history(before.selected);
        m_selection_preview_suppressed = false;
        m_selection_overlay_visible = true;
        set_selection_enabled(true);
        restore_selection_state(std::move(next));
        return count;
    }
    wxString semantic_reoptimization_reason() const {
        if (!portrait_recognition_enabled()) return _L("当前版本可直接自动划区、分区填色和画笔涂色。");
        if (semantic_processing()) return _L("正在识别人像区域，请等待完成或取消。");
        if (!m_has_model) return _L("当前没有已加载模型。");
        if (!m_semantic_source) return _L("当前模型缺少可用于人像识别的面颜色输入。");
        if (!m_color_trial || m_color_trial->colors().empty()) return _L("当前没有有效色卡。");
        if (!m_color_trial->portrait_color_count_supported()) return _L("人像颜色块后处理仅支持 AI配色四至六色；当前将使用普通配色。");
        return m_semantic_error;
    }
    const wxString& semantic_error() const { return m_semantic_error; }
    std::vector<int32_t> beauty_semantic_labels() const {
        const bool parents=m_leaf_editing && !cell_editing() && m_portrait_shapes && m_portrait_shapes->surface_ownership;
        const bool contour_parents=cell_editing() && m_portrait_shapes && m_portrait_shapes->surface_partition;
        if (!semantic_regions_ready() && !parents && !contour_parents) return {};
        std::vector<int32_t> labels;
        labels.reserve(m_triangle_count);
        for (size_t face = 0; face < m_triangle_count; ++face) {
            if (!semantic_regions_ready()) { labels.push_back(-1); continue; }
            const auto label = m_region_evidence->labels[face];
            labels.push_back(m_region_evidence->confidence[face] >= AI::SemanticColoring::minimum_confidence &&
                label != AI::SemanticColoring::Label::Unknown && label != AI::SemanticColoring::Label::Background
                    ? int32_t(label) : -1);
        }
        if (secondary_regions_ready()) {
            std::set<size_t> assigned;
            for (size_t index = 0; index < m_secondary_region_evidence->regions.size(); ++index) {
                const auto& detail = m_secondary_region_evidence->regions[index];
                if (detail.detail_id == "iris" || detail.detail_id == "imouth" || AI::ShapeLockSet::supported_label(detail.detail_id)) continue;
                if (!detail.selectable()) continue;
                const int32_t semantic_id = int32_t(AI::SemanticColoring::label_count + index);
                for (size_t face : detail.accepted_faces)
                    if (face < labels.size() && labels[face] >= 0 && assigned.insert(face).second)
                        labels[face] = semantic_id;
            }
        }
        if (m_leaf_editing) labels = m_leaf_editing->expand(labels,int32_t(-1));
        if (parents) m_portrait_shapes->surface_ownership->overlay_labels(m_leaf_editing->keys,labels);
        if (cell_editing() && m_portrait_shapes) m_portrait_shapes->overlay_parent_labels(*m_leaf_editing,labels);
        if (m_portrait_shapes) {
            const auto offset = int32_t(AI::SemanticColoring::label_count + (secondary_regions_ready() ? m_secondary_region_evidence->regions.size() : 0));
            const auto details = portrait_detail_catalog();
            for (size_t index = 0; index < details.size(); ++index)
                for (const auto f : details[index].faces) labels[f] = offset + int32_t(index);
        }
        return labels;
    }
    std::vector<float> beauty_semantic_confidence() const {
        const auto labels = beauty_semantic_labels();
        if (labels.empty()) return {};
        std::vector<float> confidence(m_triangle_count, 0.f);
        if (semantic_regions_ready()) {
            for (size_t face = 0; face < m_triangle_count; ++face) {
                const auto label = m_region_evidence->labels[face];
                if (m_region_evidence->confidence[face] >= AI::SemanticColoring::minimum_confidence &&
                    label != AI::SemanticColoring::Label::Unknown && label != AI::SemanticColoring::Label::Background)
                    confidence[face] = m_region_evidence->confidence[face];
            }
        }
        if (m_leaf_editing) confidence = m_leaf_editing->expand(confidence, 0.f);
        if (confidence.size() != labels.size()) return {};
        for (size_t unit = 0; unit < labels.size(); ++unit) {
            if (labels[unit] < 0) confidence[unit] = 0.f;
            else if (confidence[unit] <= 0.f) confidence[unit] = 1.f;
        }
        return confidence;
    }
    std::vector<size_t> beauty_automatic_source_slots() const {
        if (!m_color_trial) return {};
        const auto& basis = m_color_trial->automatic_color_basis();
        if (!basis.valid() || basis.unit_source_slots.size() != m_triangle_count) return {};
        return m_leaf_editing
            ? m_leaf_editing->expand(basis.unit_source_slots, basis.source_palette.size())
            : basis.unit_source_slots;
    }
    void set_beauty_pick_callback(std::function<void(size_t)> callback) { m_beauty_pick = std::move(callback); }
    bool beauty_partition_visible() const { return bool(m_partition_model); }
    void set_beauty_partition(const std::vector<uint32_t>& pieces,
                              const std::vector<std::vector<int32_t>>& neighbors) {
        m_partition_model.reset();
        if (!m_context || !m_canvas->SetCurrent(*m_context)) return;
        if (!m_region_editor->ready() || pieces.size() != m_region_editor->mesh().indices.size() ||
            neighbors.size() != pieces.size()) return;
        const auto& mesh = m_region_editor->mesh();
        GLModel::Geometry lines;
        lines.format = {GLModel::Geometry::EPrimitiveType::Lines, GLModel::Geometry::EVertexLayout::P3N3};
        const float offset = std::max(1e-5f, float(m_bounds.size().norm()) * 0.0001f);
        const bool actual_color_partition = m_color_blocks && !m_color_blocks->source_palette.empty() &&
            m_color_blocks->face_partition(neighbors) == pieces;
        if (actual_color_partition && m_color_blocks->algorithm_version == 7 &&
            !m_color_blocks->borders.empty()) for (const auto& border:m_color_blocks->borders) {
            const auto& face=m_semantic_source->mesh.indices[border.face];
            Vec3f normal=(m_semantic_source->mesh.vertices[face[1]]-m_semantic_source->mesh.vertices[face[0]]).cross(
                m_semantic_source->mesh.vertices[face[2]]-m_semantic_source->mesh.vertices[face[0]]);
            if (normal.squaredNorm()<1e-20f) continue;
            normal.normalize();const auto base=unsigned(lines.vertices_count());
            lines.add_vertex(Vec3f(border.points[0],border.points[1],border.points[2])+offset*normal,normal);
            lines.add_vertex(Vec3f(border.points[3],border.points[4],border.points[5])+offset*normal,normal);
            lines.add_line(base,base+1);
        }
        else if (m_leaf_editing) for (const auto& segment : m_leaf_editing->boundary_segments(pieces)) {
            const auto base = unsigned(lines.vertices_count());
            lines.add_vertex(segment.a+offset*segment.normal,segment.normal);
            lines.add_vertex(segment.b+offset*segment.normal,segment.normal);
            lines.add_line(base,base+1);
        }
        else for (size_t face = 0; face < pieces.size(); ++face) {
            const auto& triangle = mesh.indices[face];
            Vec3f normal = (mesh.vertices[triangle[1]] - mesh.vertices[triangle[0]])
                .cross(mesh.vertices[triangle[2]] - mesh.vertices[triangle[0]]);
            if (normal.squaredNorm() < 1e-12f) continue;
            normal.normalize();
            for (size_t edge = 0; edge < 3; ++edge) {
                const int32_t neighbor = edge < neighbors[face].size() ? neighbors[face][edge] : -1;
                if (neighbor < 0 || size_t(neighbor) <= face || pieces[face] == pieces[size_t(neighbor)]) continue;
                const unsigned int base = static_cast<unsigned int>(lines.vertices_count());
                lines.add_vertex(mesh.vertices[triangle[edge]] + offset * normal, normal);
                lines.add_vertex(mesh.vertices[triangle[(edge + 1) % 3]] + offset * normal, normal);
                lines.add_line(base, base + 1);
            }
        }
        if (!lines.is_empty()) {
            m_partition_model = std::make_unique<GLModel>();
            m_partition_model->init_from(std::move(lines));
            m_partition_model->set_color(ColorRGBA(0.14f, 0.85f, 0.38f, 1.f));
        }
        m_canvas->Refresh(false);
    }
    void set_beauty_lighting(bool enabled) {
        if (m_beauty_lighting == enabled) return;
        m_beauty_lighting = enabled;
        if (m_canvas) m_canvas->Refresh(false);
    }
    bool beauty_lighting() const { return m_beauty_lighting; }
    bool original_evidence_available() const {
        return m_has_model && m_has_source_appearance;
    }
    bool original_comparison_available() const {
        return original_evidence_available() &&
            ((m_direct_original_reuses_current && (m_texture_model || !m_models.empty())) ||
             m_direct_original_texture_model || m_direct_original_model);
    }
    const std::string& direct_original_sha256() const { return m_direct_original_sha256; }
    const std::string& direct_original_geometry_id() const { return m_direct_original_geometry_id; }
    const OriginalAppearanceReference& original_appearance_reference() const { return m_original_appearance; }
    const std::string& original_appearance_error() const {
        return m_original_appearance_error.empty() ? m_original_comparison_error : m_original_appearance_error;
    }
    void set_workbench_palette_hint(const wxString& hint) {
        m_color_trial->set_workbench_palette_hint(hint);
    }
    nlohmann::json original_appearance_metadata(const boost::filesystem::path& root) const {
        return m_original_appearance.valid() ? m_original_appearance.encode(root) : nlohmann::json();
    }
    bool original_comparison_enabled() const { return m_original_comparison; }
    void set_comparison_label_top(int canvas_y) {
        canvas_y = std::max(0, canvas_y);
        if (m_comparison_label_top == canvas_y) return;
        m_comparison_label_top = canvas_y;
        if (m_original_comparison) m_canvas->Refresh(false);
    }
    void set_original_comparison(bool enabled) {
        enabled = enabled && original_comparison_available();
        if (m_original_comparison == enabled) return;
        m_original_comparison = enabled;
        m_render_diagnostics_logged = false;
        if (m_canvas) m_canvas->Refresh(false);
    }
    void set_beauty_editing_active(bool active, bool manual_overlay = false) {
        manual_overlay = manual_overlay && active;
        if (m_beauty_editing_active == active && m_beauty_manual_overlay == manual_overlay) return;
        m_beauty_editing_active = active;
        m_beauty_manual_overlay = manual_overlay;
        // Keep partition, paint and history data; only its editing overlay ends.
        if (m_canvas) m_canvas->Refresh(false);
    }
    void set_beauty_view(bool enabled) {
        if (m_beauty_view == enabled) return;
        m_beauty_view = enabled;
        if (m_navigator) m_navigator->reset();
        if (m_navigator) m_navigator->show_surface(enabled && m_has_model);
        const wxColour background = enabled ? wxColour(49, 49, 54) : wxGetApp().get_window_default_clr();
        SetBackgroundColour(background);
        m_splitter->SetBackgroundColour(background);
        m_preview_host->SetBackgroundColour(background);
        m_region_prepare_status->SetBackgroundColour(background);
        m_region_prepare_status->SetForegroundColour(enabled ? wxColour(220, 220, 222) : *wxBLACK);
        Refresh(false);
        m_splitter->Refresh(false);
        m_preview_host->Refresh(false);
        if (m_canvas) m_canvas->Refresh(false);
    }
    void set_workbench_grid_visible(bool visible) {
        if (m_workbench_grid_visible == visible) return;
        m_workbench_grid_visible = visible;
        if (m_canvas) m_canvas->Refresh(false);
    }
    bool workbench_grid_visible() const { return m_workbench_grid_visible; }
    WorkbenchShading workbench_shading() const { return m_workbench_shading; }
    void toggle_workbench_shading(WorkbenchShading shading) {
        m_workbench_shading = m_workbench_shading == shading ? WorkbenchShading::Palette : shading;
        m_canvas->Refresh(false);
    }
    bool workbench_lighting() const { return m_workbench_lighting; }
    void set_workbench_lighting(bool enabled) {
        m_workbench_lighting = enabled;
        m_canvas->Refresh(false);
    }
    bool has_model() const { return m_has_model; }
    bool round_base_preview_available(std::string* reason = nullptr) const {
        return m_round_base_preview.available(m_bounds, reason);
    }
    bool round_base_preview_enabled() const {
        return m_round_base_preview.enabled(m_geometry_id);
    }
    void set_round_base_material_color(std::optional<PreviewPalette::Color> color) {
        if (m_round_base_material_color == color) return;
        m_round_base_material_color = color;
        if (m_canvas) m_canvas->Refresh(false);
    }
    bool set_round_base_preview(bool enabled, std::string& error) {
        if (!m_round_base_preview.set_enabled(enabled, m_bounds, error)) return false;
        if (!enabled) {
            m_round_base_model.reset();
            if (m_canvas) m_canvas->Refresh(false);
            return true;
        }
        const auto layout = m_round_base_preview.layout(m_geometry_id, m_bounds);
        if (!layout || !m_context || !m_canvas || !m_context->IsOK() ||
            !m_canvas->SetCurrent(*m_context) || !wxGetApp().init_opengl()) {
            std::string ignored;
            m_round_base_preview.set_enabled(false, m_bounds, ignored);
            error = "OpenGL 预览暂不可用，底座未开启。";
            return false;
        }
        try {
            auto base = std::make_unique<GLModel>();
            base->init_from(its_make_cylinder(layout->radius, layout->height));
            base->set_color(ColorRGBA(0.72f, 0.72f, 0.74f, 1.0f));
            m_round_base_model = std::move(base);
        } catch (const std::exception& failure) {
            std::string ignored;
            m_round_base_preview.set_enabled(false, m_bounds, ignored);
            error = std::string("底座预览生成失败：") + failure.what();
            return false;
        }
        m_render_diagnostics_logged = false;
        m_canvas->Refresh(false);
        return true;
    }
    size_t triangle_count() const { return m_triangle_count; }
    size_t vertex_count() const { return m_vertex_count; }
    const Vec3d& model_dimensions() const { return m_model_dimensions; }
    Vec3d workbench_display_dimensions() const { return preview_bounds().size(); }
    // Select an already recognized material region for Beauty editing. This
    // only consumes the cached analysis; it never starts recognition. Existing
    // protected faces remain protected so the user can add or subtract detail
    // with the normal brush tools afterward.
    size_t select_semantic_region(const std::string& region, bool record_history = true)
    {
        m_semantic_selection_protected = m_semantic_selection_low_confidence = 0;
        const bool parents=m_leaf_editing && !cell_editing() && m_portrait_shapes && m_portrait_shapes->surface_ownership;
        const bool contour_parents=cell_editing() && m_portrait_shapes && m_portrait_shapes->surface_partition;
        if ((!semantic_regions_ready() && !parents && !contour_parents) || !region_editing_ready()) return 0;
        if (!m_region_editor->ready()) {
            m_deferred_selection = [this, region, record_history] { select_semantic_region(region, record_history); };
            ensure_region_editor();
            return 0;
        }
        auto state = selection_state();
        SemanticRegionEvidence::Match match;
        if (semantic_regions_ready()) match = m_region_evidence->select(region,m_leaf_editing ? m_leaf_editing->collapse(state) : state);
        else { match.selection=state; match.selection.selected.assign(state.selected.size(),0); }
        if (!match.selected) {
            if ((!parents && !contour_parents) || (region!="skin" && region!="clothes")) return 0;
            match.selection=state;
            match.selection.selected.assign(state.selected.size(),0);
            match.selection.foreground.assign(state.selected.size(),0);
            match.selection.domain.assign(state.selected.size(),0);
        }
        if (m_leaf_editing && match.selection.selected.size() != m_leaf_editing->size()) {
            match.selection = m_leaf_editing->expand(match.selection);
            match.selection.protected_faces = state.protected_faces;
            for (size_t i = 0; i < match.selection.selected.size(); ++i)
                if (i < state.protected_faces.size() && state.protected_faces[i]) match.selection.selected[i] = 0;
        }
        if (parents) {
            if (match.selection.selected.size()!=m_leaf_editing->size()) {
                match.selection=state;match.selection.selected.assign(state.selected.size(),0);
            }
            m_portrait_shapes->surface_ownership->overlay_selection(region,m_leaf_editing->keys,match.selection);
        }
        if (contour_parents) m_portrait_shapes->overlay_parent_selection(region,*m_leaf_editing,match.selection);
        m_semantic_selection_protected = match.protected_count;
        m_semantic_selection_low_confidence = match.low_confidence;
        constrain_shape_selection(match.selection, true);
        match.selected = size_t(std::count(match.selection.selected.begin(), match.selection.selected.end(), uint8_t(1)));
        if (!match.selected) return 0;
        if (record_history) push_selection_history(state.selected);
        m_selection_preview_suppressed = false;
        m_selection_overlay_visible = true;
        set_selection_enabled(true);
        restore_selection_state(std::move(match.selection));
        return match.selected;
    }
    // Re-run the existing semantic request only after an explicit user action.
    bool request_semantic_reoptimization() {
        if (!semantic_reoptimization_available()) {
            m_semantic_error = semantic_reoptimization_reason();
            return false;
        }
        m_semantic_error.clear();
        m_color_trial->activate_for_beauty_semantics();
        m_color_trial_enabled = m_color_trial->enabled();
        m_trial_palette = m_color_trial->colors();
        // A completed request is normally de-duplicated by the worker. An
        // explicit Beauty action must still create a fresh candidate, while
        // allowing the worker to reuse its analysis cache.
        if (m_semantic_controller) m_semantic_controller->cancel();
        update_semantic_coloring();
        return m_semantic_controller && m_semantic_controller->busy();
    }
    bool request_partition_semantics(std::function<void()> completion) {
        if (semantic_regions_ready() || !portrait_recognition_enabled() || !m_has_model ||
            !m_semantic_source || !m_color_trial || semantic_processing()) return false;
        if (!m_semantic_controller) {
            const auto executable = std::filesystem::path(wxStandardPaths::Get().GetExecutablePath().ToStdWstring());
            m_semantic_controller = std::make_unique<ModelSemanticColoring>(
                executable.parent_path() / "ai" / "portrait_semantics",
                std::filesystem::u8path(Slic3r::data_dir()) / "cache" / "portrait_semantics");
        }
        m_semantic_completion = [completion = std::move(completion)](bool) {
            if (completion) completion();
        };
        const bool started = m_semantic_controller->request(m_semantic_source,
            m_color_trial->mapping_colors(), m_color_trial->colors(), {}, {},
            std::filesystem::path(m_model_path.native()), {}, {}, false, {}, {}, {},
            size_t(std::clamp(m_color_trial->automatic_count(), 1, int(PreviewPalette::max_preview_colors))), true);
        if (!started) {
            m_semantic_completion = {};
            return false;
        }
        m_semantic_submission_edit_revision = m_leaf_edit_revision;
        m_semantic_submission_manual = m_face_color_overrides;
        m_semantic_submission_unlocked = m_shapes_unlocked;
        m_color_trial->set_semantic_status(_L("正在按需识别区域标签；原生配色和区域边界保持不变……"), true);
        m_semantic_timer.Start(100);
        return true;
    }
    void cancel_honor_suite_semantic_request(const std::string& request_context, const std::string& geometry_id) {
        if (request_context.empty() || request_context != m_semantic_submission_context ||
            geometry_id.empty() || geometry_id != m_semantic_submission_geometry ||
            geometry_id != m_geometry_id || !m_has_model || !m_color_trial ||
            !m_color_trial->honor_suite_request_pending() ||
            request_context != m_color_trial->honor_suite_request_context()) return;
        cancel_semantic_request();
    }
    void cancel_semantic_request() {
        const bool honor_request = m_color_trial && m_color_trial->honor_suite_request_pending();
        m_semantic_error = _L("用户已取消自动划区语义识别。");
        const std::string request_context = m_semantic_submission_context;
        const std::string geometry_id = m_semantic_submission_geometry;
        if (m_semantic_controller) m_semantic_controller->cancel();
        m_semantic_timer.Stop();
        m_color_trial->set_semantic_status(m_semantic_error, false);
        publish_honor_suite_semantic_progress(false, 0, m_semantic_error,
            request_context, geometry_id);
        m_semantic_submission_context.clear();
        m_semantic_submission_geometry.clear();
        if (m_semantic_completion) {
            auto callback = std::move(m_semantic_completion);
            callback(false);
        }
        if (honor_request) reject_honor_suite_application(m_semantic_error);
    }
    void set_semantic_completion_callback(std::function<void(bool)> callback) {
        m_semantic_completion = std::move(callback);
    }
    void restore_manual_face_colors(FaceColorOverrides colors) { m_face_color_overrides = std::move(colors); }
    const FaceColorOverrides& face_color_overrides() const { return m_face_color_overrides; }
    bool has_native_portrait_partition_conflict() const {
        return !m_face_color_overrides.empty() || !m_manual_leaf_colors.empty() ||
            !m_manual_cell_colors.empty() || m_shapes_unlocked ||
            (!m_pending_leaf_edits.is_null() && !m_pending_leaf_edits.empty());
    }
    struct BeautyPaintResult {
        size_t changed {0};
        std::vector<size_t> faces;
        std::vector<AI::ModelSubfaceSlot> subfaces;
    };
    BeautyPaintResult paint_beauty_faces(const std::vector<size_t>& faces, const RGBA& color,
                                        size_t native_slot, const AI::ModelMatchedColors& matched);
    BeautyPaintResult restore_beauty_region(const std::vector<size_t>& faces,
        const FaceColorOverrides& baseline_faces, const nlohmann::json& baseline_leaf_edits,
        const AI::ModelMatchedColors& matched, const AI::ModelMatchedColors& baseline_slots);
    bool restore_beauty_face_colors(const FaceColorOverrides& colors);
    void set_paint_commit_callback(std::function<void(const std::vector<size_t>&, bool)> callback) { m_paint_commit = std::move(callback); }
    using BeautyPaintRestore = std::function<bool()>;
    void set_beauty_paint_history_callback(std::function<void(BeautyPaintRestore, BeautyPaintRestore)> callback) {
        m_beauty_paint_history_commit = std::move(callback);
    }
    void set_eyedropper_callback(std::function<void(size_t)> callback) { m_eyedropper = std::move(callback); }
    void prepare_beauty_surface_paint(const AI::ModelMatchedColors& entry);
    void end_beauty_surface_paint();
    std::vector<PrinterFilamentPreview::NativeColorSlot> beauty_surface_palette() const;
    void set_beauty_surface_slot(std::optional<size_t> slot) { m_beauty_paint_slot = slot; }
    bool beauty_surface_paint_dirty() const;
    bool baked_surface_paint() const { return m_baked_surface_paint; }
    std::shared_ptr<const BeautyPaintGeometry> beauty_paint_geometry() const;
    void set_beauty_history_callback(std::function<void(bool)> callback) { m_beauty_history = std::move(callback); }
    std::shared_ptr<const PortraitColorBlocks::Result> portrait_color_blocks() const {return m_color_blocks;}
    std::shared_ptr<const NativePortrait::NativePortraitPartition> native_portrait_partition() const {
        return m_native_portrait_partition;
    }
    const nlohmann::json& native_workbench_partition_reference() const {
        return m_native_workbench_partition_reference;
    }
    const std::shared_ptr<const NativeWorkbenchCheckpoint>& native_workbench_checkpoint() const {
        return m_native_workbench_checkpoint;
    }
    bool restore_native_portrait_partition(
        std::shared_ptr<const NativePortrait::NativePortraitPartition> partition) {
        if (!partition) {
            m_native_portrait_partition.reset();
            return true;
        }
        if (!partition->valid() || partition->geometry_id != m_geometry_id ||
            partition->painted.indices.size() != m_triangle_count)
            return false;
        m_native_portrait_partition = std::move(partition);
        return true;
    }
    bool restore_portrait_color_blocks(std::shared_ptr<const PortraitColorBlocks::Result>, bool refresh=true);
    bool switch_portrait_color_track(PortraitColorBlocks::Track);
    bool select_portrait_color_block(uint32_t);
    bool recolor_portrait_color_block(uint32_t,const std::array<float,3>&);
    nlohmann::json portrait_color_blocks_metadata() const;
    std::optional<PrinterFilamentRestoreSnapshot> printer_restore_snapshot() const {return m_printer_filament_restore;}
    void restore_printer_restore_snapshot(std::optional<PrinterFilamentRestoreSnapshot> state) {
        m_printer_filament_restore = std::move(state);
        // Undo/redo and rollback may restore the bound trial before its source.
        if (m_color_trial && m_color_trial->current_source() == 1)
            refresh_region_color_inputs();
    }
    bool has_portrait_color_block_contract() const {return bool(m_color_blocks) || (m_printer_filament_restore && bool(m_printer_filament_restore->color_blocks));}
    FaceColorOverrides import_face_color_overrides(bool use_current_trial = true) const {
        (void)use_current_trial;
        const bool suite_v2 = honor_suite_v2_appearance_active();
        auto result = AI::SemanticColoring::compose(
            m_automatic_face_colors, m_face_color_overrides, suite_v2);
        auto children = SubfaceColorOverrides {};
        AI::compose_leaf_colors(result, children, m_manual_leaf_colors);
        return implicit_cell_colors(std::move(result));
    }
    SubfaceColorOverrides import_subface_color_overrides(bool use_current_trial = true) const {
        (void)use_current_trial;
        const bool suite_v2 = honor_suite_v2_appearance_active();
        auto roots = AI::SemanticColoring::compose(
            m_automatic_face_colors, m_face_color_overrides, suite_v2);
        auto result = AI::SemanticColoring::compose_subfaces(
            m_automatic_subface_colors, m_face_color_overrides, suite_v2);
        AI::compose_leaf_colors(roots, result, m_manual_leaf_colors);
        return contour_subfaces(std::move(result));
    }
    nlohmann::json semantic_color_metadata() const {
        if (!m_semantic_analysis) return nlohmann::json::object();
        return {{"schema", "orca.semantic-color-provenance/v1"}, {"signature", m_semantic_analysis->signature},
            {"content_sha256", m_semantic_analysis->content_id}, {"body", m_semantic_analysis->body_identity},
            {"face", m_semantic_analysis->face_identity}};
    }
    nlohmann::json semantic_result_metadata() const {
        if (m_saved_semantic_faces.empty() && m_saved_semantic_subfaces.empty()) return nlohmann::json::object();
        nlohmann::json result = {{"schema", "orca.semantic-result/v1"}, {"geometry_id", m_geometry_id},
            {"face_count", m_triangle_count}, {"faces", nlohmann::json::array()},
            {"subfaces", nlohmann::json::array()}};
        for (const auto& item : m_saved_semantic_faces) result["faces"].push_back({item.first, item.second});
        for (const auto& item : m_saved_semantic_subfaces)
            result["subfaces"].push_back({item.face_id, item.path.depth, item.path.value, item.color});
        return result;
    }
    BeautySourceSnapshot beauty_source() const {
        if(m_region_editor->ready())
            return BeautySourceSnapshot::share(m_region_editor,m_region_editor->mesh(),m_region_editor->vertex_colors());
        if(!m_region_prepare_failed && current_region_preparation())
            return BeautySourceSnapshot::share(m_region_preparation,m_region_preparation->mesh,m_region_preparation->colors);
        return {};
    }
    bool region_selection_failed() const { return m_region_prepare_failed; }
    bool set_saved_semantic_result(FaceColorOverrides faces, SubfaceColorOverrides subfaces) {
        if (!m_semantic_source) return false;
        for (const auto& item : faces) if (item.first >= m_triangle_count) return false;
        for (const auto& item : subfaces) if (item.face_id >= m_triangle_count) return false;
        m_saved_semantic_faces = std::move(faces);
        m_saved_semantic_subfaces = std::move(subfaces);
        m_semantic_model.reset();
        m_semantic_ready = false;
        if (m_canvas) m_canvas->Refresh(false);
        return true;
    }
    nlohmann::json selection_metadata() const {
        return AI::SurfaceSelectionPersistence::encode(m_leaf_editing ? m_leaf_editing->collapse(selection_state()) : selection_state(), m_triangle_count, m_geometry_id);
    }
    nlohmann::json face_color_metadata() const {
        return AI::SurfaceSelectionPersistence::encode_colors(m_face_color_overrides, m_triangle_count, m_geometry_id);
    }
    void restore_selection_state(SelectionState state)
    {
        if (!ensure_region_editor()) {
            m_deferred_selection = [this, state = std::move(state)]() mutable { restore_selection_state(std::move(state)); };
            return;
        }
        if (m_leaf_editing && state.selected.size() == m_triangle_count) state = m_leaf_editing->expand(state);
        if (!m_region_editor->restore_selection(state.selected)) return;
        m_protected_faces = std::move(state.protected_faces);
        if (m_protected_faces.size() != state.selected.size()) m_protected_faces.assign(state.selected.size(), 0);
        m_foreground_faces = std::move(state.foreground); m_selection_domain = std::move(state.domain);
        if (m_foreground_faces.size() != state.selected.size()) m_foreground_faces.assign(state.selected.size(), 0);
        if (m_selection_domain.size() != state.selected.size()) m_selection_domain = state.selected;
        rebuild_selection_model(); notify_selection_changed(); m_canvas->Refresh(false);
    }
    size_t protected_face_count() const { return std::count(m_protected_faces.begin(), m_protected_faces.end(), uint8_t(1)); }
    bool selection_busy() const { return m_surface_task && !m_surface_task->canceled; }
    bool cancel_selection_calculation()
    {
        if (!selection_busy()) return false;
        cancel_surface_selection();
        notify_selection_changed();
        return true;
    }
    void refine_selection_boundary()
    {
        if (!m_region_editor->ready() || selection_busy()) return;
        if (m_surface_worker.joinable()) {
            if (m_surface_task && !m_surface_task->done) return;
            finish_surface_selection();
        }
        auto task = std::make_shared<SurfaceTask>();
        task->generation = m_region_generation; task->refinement = true;
        task->editor = m_region_editor;
        task->started = std::chrono::steady_clock::now();
        m_surface_task = task;
        auto indices = [](const std::vector<uint8_t>& mask) {
            std::vector<size_t> result;
            for (size_t i=0; i<mask.size(); ++i) if (mask[i]) result.push_back(i);
            return result;
        };
        auto editor = m_region_editor;
        auto roi = indices(m_selection_domain), foreground = indices(m_foreground_faces), background = indices(m_protected_faces);
        try {
        m_surface_worker = std::thread([task, editor, roi = std::move(roi), foreground = std::move(foreground), background = std::move(background)] {
            try {
                auto result = AI::SurfaceSelectionRefinement::refine(editor->mesh(), editor->vertex_colors(), roi,
                    foreground, background, [task] { return task->canceled.load(); });
                task->result.faces = std::move(result.faces); task->result.canceled = result.canceled;
                task->error = result.error;
            } catch (const std::exception& e) { task->error = e.what(); }
            task->done = true;
        });
        } catch (const std::exception& e) {
            task->error = e.what(); task->done = true;
            finish_surface_selection(); return;
        }
        m_surface_timer.Start(40);
        show_region_preparation_status(_L("正在贴合选区边界，可按 Esc 取消……")); notify_selection_changed();
    }

    void set_selection_operation(AI::RegionSelectionOperation operation)
    {
        m_selection_operation = operation;
    }

    void set_selection_settings(const AI::RegionSelectionSettings& settings)
    {
        m_selection_settings = settings;
    }

    void set_selection_preview_color(const ColorRGBA& color)
    {
        m_selection_preview_color = color;
        if (m_selection_model != nullptr)
            m_selection_model->set_color(m_selection_preview_color);
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
    }

    void set_selection_changed_callback(std::function<void(size_t)> callback)
    {
        m_selection_changed = std::move(callback);
    }
    void set_color_trial_changed_callback(std::function<void(size_t)> callback)
    {
        m_color_trial_changed = std::move(callback);
    }
    void set_honor_suite_semantic_progress_callback(
        std::function<void(const HonorSuiteSemanticPresentation&)> callback)
    {
        m_honor_suite_semantic_progress = std::move(callback);
    }
    void set_honor_suite_application_callbacks(std::function<bool(const HonorFilamentSuite&)> check,
                                               std::function<void()> begin, std::function<void(bool)> complete) {
        m_color_trial->on_honor_suite_selection = std::move(check);
        m_color_trial->on_honor_suite_begin = std::move(begin);
        m_honor_suite_application_complete = std::move(complete);
    }
    void set_selection_commit_callback(std::function<void(const SelectionState&, const SelectionState&)> callback)
    {
        m_selection_commit = std::move(callback);
    }

    void clear_selection(bool record_history = true)
    {
        cancel_surface_selection();
        const bool canceled_click = bool(m_deferred_selection);
        m_deferred_selection = {};
        if (canceled_click && m_selection_enabled && current_region_preparation())
            show_region_preparation_status(_L("已清空等待中的点选；正在准备局部选择，可继续旋转模型。"));
        if (record_history && (m_region_editor->selected_face_count() > 0 || protected_face_count() > 0))
            push_selection_history(m_region_editor->selected_faces());
        m_protected_faces.assign(m_region_editor->selected_faces().size(), 0);
        m_foreground_faces.assign(m_region_editor->selected_faces().size(), 0);
        m_selection_domain.assign(m_region_editor->selected_faces().size(), 0);
        m_region_editor->clear_selection();
        rebuild_selection_model();
        notify_selection_changed();
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
    }

    size_t selected_face_count() const { return selection_busy() ? 0 : m_region_editor->selected_face_count(); }
    std::vector<size_t> selected_face_indices() const {
        std::vector<size_t> result;
        const auto& selected = m_region_editor->selected_faces();
        for (size_t i = 0; i < selected.size(); ++i) if (selected[i]) result.push_back(i);
        return result;
    }
    bool gray_view() const {return m_gray_view;}
    bool wireframe_view() const {return m_wireframe_view;}
    bool auto_rotation() const {return m_rotation_timer.IsRunning();}
    void set_wireframe_view(bool enabled) {m_wireframe_view=enabled;m_canvas->Refresh(false);}
    void set_auto_rotation_changed_callback(std::function<void(bool)> changed) {
        m_auto_rotation_changed = std::move(changed);
    }
    void set_auto_rotation(bool enabled) {
        const bool should_rotate = enabled && m_has_model && IsShownOnScreen() && !m_workbench_input_locked;
        const bool was_rotating = auto_rotation();
        if (should_rotate == was_rotating) return;
        if (should_rotate) {
            m_rotation_tick = std::chrono::steady_clock::now();
            m_rotation_timer.Start(33);
        } else {
            m_rotation_timer.Stop();
        }
        if (m_auto_rotation_changed && auto_rotation() != was_rotating)
            m_auto_rotation_changed(auto_rotation());
    }
    void set_gray_view(bool enabled) { m_gray_view = enabled; m_canvas->Refresh(false); }
    void set_selection_overlay_visible(bool visible) { m_selection_overlay_visible = visible; m_canvas->Refresh(false); }
    void set_selection_preview_suppressed(bool suppressed) {
        if (m_selection_preview_suppressed == suppressed) return;
        m_selection_preview_suppressed = suppressed;
        m_canvas->Refresh(false);
    }
    bool focus_selection() {
        if (!m_region_editor->ready() || !m_region_editor->selected_face_count()) return false;
        const auto& mesh = m_region_editor->mesh();
        const auto& selected = m_region_editor->selected_faces();
        BoundingBoxf3 bounds;
        for (size_t i = 0; i < selected.size(); ++i) if (selected[i])
            for (int k = 0; k < 3; ++k) bounds.merge(mesh.vertices[mesh.indices[i][k]].cast<double>());
        const auto base = m_round_base_preview.layout(m_geometry_id, m_bounds);
        const auto& visible_bounds = base ? base->bounds : m_bounds;
        if (base) bounds.translate(base->body_transform.translation());
        const auto rotation = view_rotation();
        const Vec3d offset = rotation.linear() * (bounds.center() - visible_bounds.center());
        const double radius = std::max(0.001, 0.5 * visible_bounds.size().norm());
        m_pan_x = -offset.x() / radius; m_pan_y = -offset.y() / radius;
        const double aspect = double(std::max(1, m_canvas->GetClientSize().x)) / std::max(1, m_canvas->GetClientSize().y);
        const Vec3d full = rotation.linear().cwiseAbs() * (0.5 * visible_bounds.size());
        const Vec3d patch = rotation.linear().cwiseAbs() * (0.5 * bounds.size().cast<double>());
        m_zoom = std::clamp(std::max(full.y(), full.x() / aspect) /
            std::max(0.001, 1.25 * std::max(patch.y(), patch.x() / aspect)), 0.45, 12.0);
        m_canvas->Refresh(false);
        return true;
    }
    bool showing_model(const boost::filesystem::path& path) const { return m_has_model && path == m_model_path && same_stamp(m_model_stamp, file_stamp(path)); }
    const boost::filesystem::path& model_path() const { return m_model_path; }
    const std::string& model_sha256() const { return m_model_sha256; }
    ModelPreviewColorControls::State color_trial_state() const { return m_color_trial->state(); }
    std::uint64_t color_trial_revision() const { return m_color_trial_revision; }
    void remember_initial_color_trial(bool default_ai_palette = false) {
        m_color_trial->remember_initial_trial(default_ai_palette);
    }
    std::shared_ptr<const ModelPreviewInitialColorState> initial_color_trial_snapshot() const {
        return m_color_trial->initial_trial_snapshot();
    }
    bool uses_default_workbench_palette() const {
        return m_color_trial->uses_default_workbench_palette();
    }
    void restore_initial_color_trial_snapshot(const std::shared_ptr<const ModelPreviewInitialColorState>& initial) {
        m_color_trial->set_initial_trial_snapshot(initial);
    }
    size_t workbench_palette_color_count() const { return m_color_trial->workbench_palette_colors().size(); }
    bool keeps_original_history_colors() const { return m_history_colors.has_value(); }
    const PreviewPalette::AutomaticColorBasis& automatic_color_basis() const {
        static const PreviewPalette::AutomaticColorBasis empty;
        return m_color_trial ? m_color_trial->automatic_color_basis() : empty;
    }
    static std::optional<PreviewPalette::AutomaticColorBasis>
    native_workbench_automatic_basis(const NativePortrait::NativePortraitPartition& partition,
        const std::string& geometry, size_t triangles, size_t requested_count) {
        if (!partition.valid() || partition.geometry_id != geometry ||
            requested_count < NativePortrait::minimum_color_count ||
            requested_count > NativePortrait::maximum_color_count)
            return std::nullopt;
        const auto reduction = NativePortrait::reduce_workbench_automatic_palette(partition, requested_count);
        PreviewPalette::AutomaticColorBasis basis;
        basis.geometry_id = geometry;
        basis.source_color_signature = partition.partition_digest + ":" + reduction.mapping_digest;
        basis.requested_count = requested_count;
        basis.source_palette.reserve(reduction.group_cluster_ids.size());
        for (size_t cluster : reduction.group_cluster_ids) {
            const auto& color = partition.painted.cluster_colors[cluster];
            basis.source_palette.push_back({float(color[0]) / 255.f, float(color[1]) / 255.f,
                float(color[2]) / 255.f});
        }
        basis.unit_source_slots.resize(triangles);
        basis.unit_area.resize(triangles);
        basis.source_area.assign(reduction.actual_color_count, 0.);
        for (size_t region = 0; region < partition.region_members.size(); ++region) {
            const size_t group = reduction.region_color_groups[region];
            const auto& members = partition.region_members[region];
            const double face_area = partition.region_areas[region] / double(members.size());
            basis.source_area[group] += partition.region_areas[region];
            for (uint32_t face : members) {
                basis.unit_source_slots[face] = group;
                basis.unit_area[face] = face_area;
            }
        }
        basis.basis_signature = PreviewPalette::automatic_basis_signature(basis);
        return basis.valid() ? std::optional<PreviewPalette::AutomaticColorBasis>(std::move(basis))
                             : std::nullopt;
    }
    std::string automatic_color_basis_signature() const {
        return m_color_trial ? m_color_trial->automatic_basis_signature() : std::string{};
    }
    const std::vector<PreviewPalette::Color>& project_colors() const { return m_color_trial->project_colors(); }
    std::vector<FilamentColorPack> configuration_color_sources() const { return m_color_trial->configuration_color_sources(); }
    std::optional<FilamentColorPack> current_color_pack() const { return m_color_trial->current_color_pack(); }
    const HonorFilamentSuite* active_honor_filament_suite() const {
        return m_color_trial ? m_color_trial->active_honor_suite() : nullptr;
    }
    bool honor_suite_v2_appearance_active() const {
        if (!m_color_blocks || !m_semantic_ready ||
            !m_native_portrait_partition ||
            m_color_blocks->strategy != PortraitColorBlocks::Strategy::ColorRegionMajorityV2 ||
            m_color_blocks->algorithm_version != PortraitColorBlocks::portrait_postprocess_algorithm_version) return false;
        if (active_honor_filament_suite()) return true;
        return m_color_trial && m_color_trial->state().source == 1 && m_printer_filament_restore &&
            m_printer_filament_restore->geometry_id == m_geometry_id &&
            find_honor_filament_suite(m_printer_filament_restore->color_trial.suite_id,
                m_printer_filament_restore->color_trial.suite_revision) != nullptr;
    }
    size_t honor_suite_used_color_count() const {
        if (!active_honor_filament_suite()) return 0;
        if (m_honor_mix) return m_honor_mix->used_colors;
        std::set<size_t> used;
        if (m_color_blocks && m_color_blocks->strategy == PortraitColorBlocks::Strategy::ColorRegionMajorityV2) {
            const auto slots = PortraitColorBlocks::used_display_slots(*m_color_blocks);
            used.insert(slots.begin(), slots.end());
        }
        const auto* suite = active_honor_filament_suite();
        if (suite && m_portrait_shapes) {
            for (const auto& item : m_portrait_shapes->cell_colors) {
                for (size_t slot = 0; slot < suite->physical_slots.size(); ++slot) {
                    const wxColour color(wxString::FromUTF8(suite->physical_slots[slot].color));
                    const PreviewPalette::Color expected {color.Red() / 255.f, color.Green() / 255.f,
                        color.Blue() / 255.f};
                    if (PrinterFilamentPreview::rgb8(item.second) == PrinterFilamentPreview::rgb8(expected)) {
                        used.insert(slot);
                        break;
                    }
                }
            }
        }
        return used.empty() && m_color_trial ? m_color_trial->honor_suite_used_color_count() : used.size();
    }
    std::optional<FilamentColorPack> model_color_pack_for_filament_import() const {
        if (!m_color_trial) return std::nullopt;
        const auto current = m_color_trial->state();
        if (current.source != 1)
            return PrinterFilamentPreview::model_color_pack(current);
        if (!m_printer_filament_restore ||
            m_printer_filament_restore->geometry_id != m_geometry_id)
            return std::nullopt;
        return PrinterFilamentPreview::model_color_pack(
            m_printer_filament_restore->color_trial);
    }
    WorkbenchSurfacePalette workbench_surface_palette(bool include_honor_mix = true, bool staged_honor_mix = false) const;
    static std::set<size_t> project_filament_references(bool protect_support = false);
    void request_honor_mix_preview(int count);
    void clear_honor_mix();
    bool install_honor_mix(std::shared_ptr<const HonorSuiteMix> appearance);
    bool restore_applied_honor_mix(std::shared_ptr<const HonorSuiteMix> appearance);
    void accept_honor_mix();
    bool honor_mix_pending() const { return m_honor_mix && m_honor_mix != m_applied_honor_mix; }
    bool honor_mix_busy() const { return m_honor_mix_busy; }
    bool rebind_unchanged_project_colors() { return m_color_trial->rebind_unchanged_project_colors(); }
    std::shared_ptr<const HonorSuiteMix> honor_mix_preview() const { return m_honor_mix; }
    std::shared_ptr<const HonorSuiteMix> applied_honor_mix() const { return m_applied_honor_mix; }
    const wxString& honor_mix_notice() const { return m_honor_mix_notice; }
    void refresh_saved_color_packs() { m_color_trial->refresh_saved_color_packs(); }
    void set_project_filament_edit_handler(std::function<void(size_t)> handler) {
        m_color_trial->on_project_color_edit = std::move(handler);
    }
    void capture_printer_filament_restore_snapshot();
    // Restore the pre-printer color source before rebuilding a match. This is
    // used when the user applies the native printer palette a second time;
    // otherwise the previous printer colors would become the new input.
    bool restore_printer_filament_input_source();
    bool restore_printer_filament_preview_source();
    bool exit_printer_filament_trial();
    nlohmann::json printer_filament_restore_metadata() const;
    bool apply_project_filament_palette(const std::vector<size_t>* bindings = nullptr);
    bool apply_project_filament_basis(bool physical_only = false);
    void set_project_configuration_override(std::shared_ptr<const PresetBundle> bundle) { m_color_trial->set_project_configuration_override(std::move(bundle)); }
    bool project_matching_valid() const { return m_color_trial->project_matching_valid(); }
    FaceColorOverrides printer_filament_export_faces() const;
    wxWindow* build_workbench_palette(wxWindow* parent) { return m_color_trial->build_workbench_palette(parent); }
    bool activate_current_ai_palette(int count = 0) {
        return m_has_model && m_color_trial && m_color_trial->activate_current_ai_palette(count);
    }
    bool request_honor_people_suite() {
        return m_has_model && m_color_trial && m_color_trial->request_honor_suite("honor.people.six");
    }
    bool apply_portrait_suite_binding(const PortraitSuite::Binding& binding) {
        if (!m_has_model || !m_color_trial) return false;
        m_suppress_semantic_change = true;
        const bool applied = m_color_trial->apply_portrait_suite_binding(binding);
        m_suppress_semantic_change = false;
        m_color_trial_enabled = m_color_trial->enabled();
        m_trial_palette = m_color_trial->colors();
        m_canvas->Refresh(false);
        return applied;
    }
    bool restored_persisted_color_trial() const { return m_restored_persisted_color_trial; }
    wxWindow* build_workbench_mode(wxWindow* parent, std::function<void(bool)> mode, std::function<void()> cancel) {
        m_color_trial->on_semantic_mode = std::move(mode); m_color_trial->on_semantic_cancel = std::move(cancel);
        return m_color_trial->build_workbench_mode(parent);
    }
    void set_portrait_mode(bool enabled) { m_color_trial->set_semantic_mode(enabled); m_canvas->Refresh(false); }
    bool has_saved_portrait_result() const { return bool(m_portrait_shapes) || !m_saved_semantic_faces.empty() || m_semantic_ready; }
    void set_portrait_progress(std::shared_ptr<PortraitOptimizationTask> task) { m_portrait_progress = std::move(task); }
    void set_portrait_input_changed(std::function<void()> fn) { m_portrait_input_changed = std::move(fn); }
    void after_next_preview_frame(std::function<void()> fn) {
        ++m_after_preview_sequence;
        m_after_preview_frame = std::move(fn);
        m_canvas->Refresh(false);
    }
    void after_model_installation_frame(std::function<void(bool)> callback) {
        m_installation_frame_completion.request(m_model_sha256, std::move(callback));
        if (m_installation_frame_completion.pending()) m_canvas->Refresh(false);
    }
    void cancel_model_installation_frame() { m_installation_frame_completion.cancel(); }
    bool model_installation_frame_pending() const { return m_installation_frame_completion.pending(); }
    void fail_model_installation_frame() {
        if (!m_installation_frame_completion.pending()) return;
        const auto token = m_installation_frame_completion.token();
        const auto identity = m_model_sha256;
        wxWeakRef<ModelPreview3D> weak(this);
        CallAfter([weak, token, identity] {
            if (weak) weak->m_installation_frame_completion.complete(token, identity, false);
        });
    }
    // Independent of the portrait workflow's one-shot frame callback.
    Presentation::PresentationStamp presentation_stamp(std::uint64_t page, std::uint64_t layout) const {
        const auto frame = m_preview_frame.begin(m_canvas->GetClientSize(), m_canvas->GetDPIScaleFactor());
        return {page, frame.generation, layout, frame.size.x, frame.size.y,
            int(std::lround(frame.dpi_scale * 1000.))};
    }
    void observe_presentation_frame(std::function<void(bool)> observer) {
        ++m_presentation_observer_sequence;
        m_presentation_frame_observer = std::move(observer);
        if (m_presentation_frame_observer) {
            m_preview_frame.invalidate();
            m_canvas->Refresh(false);
        }
    }
    // Independent one-shot diagnostics; neither existing workflow observer is replaced.
    void observe_diagnostic_frame(std::function<void()> observer) {
        ++m_diagnostic_frame_sequence;
        m_diagnostic_frame_observer = std::move(observer);
        if (m_diagnostic_frame_observer) m_canvas->Refresh(false);
    }
    void observe_overlay_frame(std::function<void()> observer) {
        m_overlay_frame_completion.request(std::move(observer));
        if (m_overlay_frame_completion.pending()) m_canvas->Refresh(false);
    }
    bool workbench_input_locked() const { return m_workbench_input_locked; }
    void cancel_view_navigation() {
        if (m_navigator) m_navigator->reset();
        finish_drag();
    }
    void set_workbench_input_locked(bool locked) {
        if (m_workbench_input_locked == locked) return;
        m_workbench_input_locked = locked;
        if (locked) {
            close_workbench_palette_popups();
            cancel_beauty_paint_drag();
            if (m_navigator) m_navigator->reset();
            set_auto_rotation(false);
            if (m_canvas && m_canvas->HasCapture()) m_canvas->ReleaseMouse();
            m_dragging = false;
            m_drawing_selection = false;
            m_stroke.clear();
            if (m_canvas) m_canvas->Refresh(false);
        }
    }
    void synchronize_project_colors(bool activate = false) {
        if (m_project_color_sync_suspended) return;
        const auto* suite = active_honor_filament_suite();
        const int count = suite ? std::max(int(suite->model_slot_count), m_color_trial->honor_mix_count()) : 0;
        const auto* bundle = wxGetApp().preset_bundle;
        const bool stale_mix = m_honor_mix && bundle &&
            (PrinterFilamentConfig::capture(*bundle).signature != m_honor_mix->configuration_signature ||
             (honor_mix_pending() && project_filament_references() != m_honor_mix->project_references) ||
             m_honor_mix->leaf_revision != leaf_edit_revision());
        if (stale_mix) {
            clear_honor_mix();
            if (m_canvas) m_canvas->Refresh(false);
        }
        const auto before = m_color_trial->state();
        m_suppress_semantic_change = true;
        const bool changed = m_color_trial->synchronize_project_colors(activate);
        m_suppress_semantic_change = false;
        m_color_trial_enabled = m_color_trial->enabled();
        m_trial_palette = m_color_trial->colors();
        if (changed && m_portrait_input_changed) m_portrait_input_changed();
        if (changed) synchronize_project_bound_semantics(before, m_color_trial->state());
        if (changed) m_canvas->Refresh(false);
        if (count && (stale_mix || changed) && before.source == 1 && project_matching_valid())
            request_honor_mix_preview(count);
        else if (stale_mix && m_color_trial_changed)
            m_color_trial_changed(workbench_palette_color_count());
    }
    void set_project_color_sync_suspended(bool suspended) { m_project_color_sync_suspended = suspended; }
    void synchronize_project_bound_semantics(const ModelPreviewColorControls::State& before,
        const ModelPreviewColorControls::State& after) {
        if (before.semantic_palette == after.semantic_palette) return;
        if (honor_suite_v2_appearance_active() && !after.semantic_palette.empty()) {
            auto blocks = std::make_shared<PortraitColorBlocks::Result>(*m_color_blocks);
            if (PortraitColorBlocks::remap_to_palette(*blocks, after.semantic_palette, true,
                    blocks->role_slot_locks))
                m_color_blocks = std::move(blocks);
        }
        auto recolor = [&before, &after](auto& color) {
            const auto replacement = AI::ColorTrialPersistence::project_target_replacement(before, after,
                {color[0], color[1], color[2]});
            if (replacement) for (size_t i = 0; i < 3; ++i) color[i] = (*replacement)[i];
        };
        for (auto& item : m_automatic_face_colors) recolor(item.second);
        for (auto& item : m_automatic_subface_colors) recolor(item.color);
        std::unordered_set<size_t> manual_faces;
        for (const auto& item : m_face_color_overrides) manual_faces.insert(item.first);
        if (m_portrait_shapes && m_portrait_shapes->surface_partition) {
            auto shapes = std::make_shared<PortraitShapeDetails>(*m_portrait_shapes);
            for (const auto& row : shapes->surface_partition->at("faces")) {
                const auto face = row.at("source_face_id").get<size_t>();
                if (manual_faces.count(face)) continue;
                for (const auto& cell : row.at("cells")) {
                    const auto id = cell.at("id").get<std::string>();
                    if (m_manual_cell_colors.count(id)) continue;
                    if (auto color = shapes->cell_colors.find(id); color != shapes->cell_colors.end()) recolor(color->second);
                }
            }
            m_portrait_shapes = std::move(shapes);
        }
        rebuild_semantic_preview_from_cached_result();
    }
    void set_external_workbench_colors(bool external, bool has_texture) {
        clear_external_3mf_filament_preview();
        m_external_workbench = external;
        m_color_trial->set_external_workbench_colors(external, has_texture);
    }
    bool show_external_3mf_filament_preview(const nlohmann::json& runs, const External3mfFilamentDraft& draft);
    void clear_external_3mf_filament_preview();
    void set_workbench_palette_editable(bool editable) { m_color_trial->set_workbench_editable(editable); }
    bool workbench_palette_details_available() const {
        return m_has_model && m_color_trial->workbench_palette_details_available();
    }
    void set_workbench_palette_details_button(wxWindow* button) {
        m_color_trial->set_workbench_palette_details_button(button, this);
    }
    void show_workbench_palette_details(const WorkbenchPopupOrigin& origin) {
        if (!m_workbench_input_locked && workbench_palette_details_available())
            m_color_trial->show_workbench_palette_details(this, origin);
    }
    void present_workbench_palette_details() {
        if (m_color_trial) m_color_trial->present_workbench_palette_details();
    }
    void close_workbench_palette_popups() {
        if (m_color_trial) m_color_trial->close_workbench_palette_popups();
    }
    nlohmann::json color_trial_metadata() const {
        const auto saved = m_color_trial->state();
        return saved.colors.empty() ? nlohmann::json{} :
            AI::ColorTrialPersistence::encode_workbench_trial(saved, m_triangle_count, m_geometry_id);
    }
    void restore_color_trial(const ModelPreviewColorControls::State& state) { m_color_trial->restore(state); }
    void restore_color_trial_without_recognition(const ModelPreviewColorControls::State& state) {
        m_suppress_semantic_change = true;
        m_color_trial->restore(state);
        m_suppress_semantic_change = false;
        m_color_trial_enabled = m_color_trial->enabled();
        m_trial_palette = m_color_trial->colors();
        m_canvas->Refresh(false);
    }
    void set_color_controls_visible(bool visible) {
        const bool show = visible && m_has_model;
        m_color_trial->Show(show);
        m_controls_scroll->Show(show);
        if (show && !m_splitter->IsSplit())
            m_splitter->SplitHorizontally(m_preview_host, m_controls_scroll, m_saved_splitter_sash);
        else if (!show && m_splitter->IsSplit())
            m_splitter->Unsplit(m_controls_scroll);
        Layout();
    }
    // Capture on the UI thread; callers own the copy and cannot mutate preview
    // controls, project slots or the source mesh through this snapshot.
    PreviewPalette::ColorTrialMapping color_trial_mapping() const {
        return {m_color_trial_enabled, m_color_trial->mapping_colors(), m_trial_palette};
    }
    PreviewPalette::ColorTrialMapping import_color_mapping(bool use_current_trial = true) const {
        // Original-color viewing must not silently commit the six-color trial.
        // Native matching chooses its target count independently of feed slots.
        return use_current_trial && m_color_trial_enabled ? color_trial_mapping()
                                                        : PreviewPalette::ColorTrialMapping {};
    }
    bool region_selection_preparing() const { return region_editing_ready() && current_region_preparation(); }
    bool region_editing_ready() const {
        return !m_region_prepare_failed && (m_region_editor->ready() || current_region_preparation() || (!m_pending_mesh.indices.empty() &&
            m_pending_vertex_colors.size() == m_pending_mesh.vertices.size()));
    }
    bool can_undo_selection() const { return selection_busy() || bool(m_deferred_selection) || !m_selection_history.empty(); }
    bool can_redo_selection() const { return !selection_busy() && !m_selection_redo.empty(); }

    bool selection_matches_face_evidence(const std::vector<size_t>& face_indices) const
    {
        if (!m_region_editor->ready() || face_indices.empty())
            return false;
        std::vector<uint8_t> expected(m_region_editor->selected_faces().size(), 0);
        if (m_leaf_editing) {
            const std::set<size_t> roots(face_indices.begin(),face_indices.end());
            for (size_t i=0;i<m_leaf_editing->size();++i)
                expected[i]=roots.count(m_leaf_editing->source_face(i))?1:0;
            return std::any_of(expected.begin(),expected.end(),[](auto value){return value!=0;}) && expected==m_region_editor->selected_faces();
        }
        bool has_valid_face = false;
        for (size_t face_index : face_indices) {
            if (face_index >= expected.size())
                continue;
            expected[face_index] = 1;
            has_valid_face = true;
        }
        return has_valid_face && expected == m_region_editor->selected_faces();
    }

    bool undo_selection()
    {
        if (selection_busy()) { cancel_surface_selection(); notify_selection_changed(); return true; }
        if (m_deferred_selection) {
            m_deferred_selection = {};
            if (current_region_preparation())
                show_region_preparation_status(_L("已撤销等待中的点选；正在准备局部选择，可继续旋转模型。"));
            return true;
        }
        if (m_selection_history.empty())
            return false;
        m_selection_redo.push_back(selection_state());
        SelectionState previous = std::move(m_selection_history.back());
        m_selection_history.pop_back();
        if (!m_region_editor->restore_selection(previous.selected))
            return false;
        m_protected_faces = std::move(previous.protected_faces);
        m_foreground_faces = std::move(previous.foreground); m_selection_domain = std::move(previous.domain);
        rebuild_selection_model();
        notify_selection_changed();
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
        return true;
    }

    bool redo_selection()
    {
        if (selection_busy() || m_selection_redo.empty()) return false;
        m_selection_history.push_back(selection_state());
        auto state = std::move(m_selection_redo.back()); m_selection_redo.pop_back();
        restore_selection_state(std::move(state));
        return true;
    }

    bool apply_selection_color(const RGBA& color, const boost::filesystem::path& source,
                               const boost::filesystem::path& destination, std::string& error)
    {
        if (source != m_model_path || !same_stamp(m_model_stamp, file_stamp(source))) {
            error = "The source model changed while recoloring. Please reload it.";
            return false;
        }
        if (m_leaf_editing) { error = "Subface edits require the texture-safe Beauty appearance path."; return false; }
        return m_region_editor->apply_color_to_obj_copy(color, source, destination, error);
    }

    bool select_palette_material(size_t palette_index)
    {
        std::vector<ColorRGBA> decoded;
        decode_colors(m_palette, decoded);
        if (decoded.empty() || palette_index >= decoded.size())
            return false;
        if (!ensure_region_editor()) {
            if (region_editing_ready()) m_deferred_selection = [this, palette_index] { select_palette_material(palette_index); };
            return false;
        }
        std::vector<RGBA> palette;
        palette.reserve(decoded.size());
        for (const ColorRGBA& color : decoded)
            palette.push_back({color.r(), color.g(), color.b(), color.a()});

        const std::vector<uint8_t> previous = m_region_editor->selected_faces();
        m_region_editor->select_palette_material(palette, palette_index);
        if (previous != m_region_editor->selected_faces())
            push_selection_history(previous);
        rebuild_selection_model();
        notify_selection_changed();
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
        return true;
    }

    size_t select_elevated_overhang_regions()
    {
        if (!ensure_region_editor(true)) {
            if (region_editing_ready()) m_deferred_selection = [this] { select_elevated_overhang_regions(); };
            return 0;
        }
        const std::vector<uint8_t> previous = m_region_editor->selected_faces();
        const size_t localized = m_region_editor->select_elevated_overhang_regions();
        if (localized == 0)
            return 0;
        if (previous != m_region_editor->selected_faces())
            push_selection_history(previous);
        rebuild_selection_model();
        notify_selection_changed();
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
        return localized;
    }

    size_t select_face_evidence(const std::vector<size_t>& face_indices)
    {
        if (face_indices.empty())
            return 0;
        if (!ensure_region_editor()) {
            if (region_editing_ready()) m_deferred_selection = [this, face_indices] { select_face_evidence(face_indices); };
            return 0;
        }
        const std::vector<uint8_t> previous = m_region_editor->selected_faces();
        std::vector<size_t> editing_indices;
        if (m_leaf_editing) {
            std::set<size_t> roots(face_indices.begin(),face_indices.end());
            for (size_t i = 0; i < m_leaf_editing->size(); ++i)
                if (roots.count(m_leaf_editing->source_face(i))) editing_indices.push_back(i);
        }
        const size_t localized = m_region_editor->select_faces(m_leaf_editing ? editing_indices : face_indices);
        if (localized == 0)
            return 0;
        if (previous != m_region_editor->selected_faces())
            push_selection_history(previous);
        rebuild_selection_model();
        notify_selection_changed();
        if (m_canvas != nullptr)
            m_canvas->Refresh(false);
        return localized;
    }

    void show_workbench_issue_faces(const std::vector<size_t>& face_indices)
    {
        if (!m_has_model || !m_context || !m_canvas->SetCurrent(*m_context)) return;
        const auto& canonical = m_leaf_editing ? m_leaf_editing->canonical_editor : m_region_editor;
        const auto& mesh = canonical->ready() ? canonical->mesh()
            : current_region_preparation() ? m_region_preparation->mesh : m_pending_mesh;
        GLModel::Geometry geometry;
        geometry.format = {GLModel::Geometry::EPrimitiveType::Triangles, GLModel::Geometry::EVertexLayout::P3N3};
        const std::set<size_t> unique_faces(face_indices.begin(), face_indices.end());
        for (size_t face_index : unique_faces)
            if (face_index < mesh.indices.size())
                append_mask_triangle(geometry, mesh, face_index);
        m_workbench_issue_model.reset();
        if (!geometry.is_empty()) {
            m_workbench_issue_model = std::make_unique<GLModel>();
            m_workbench_issue_model->init_from(std::move(geometry));
            m_workbench_issue_model->set_color(ColorRGBA(1.f, .7f, .1f, 1.f));
        }
        m_canvas->Refresh(false);
    }

private:
    struct CachedPreview {
        std::vector<std::unique_ptr<GLModel>> models;
        std::unique_ptr<ModelPreviewTexture> texture_model;
        std::unique_ptr<GLModel> current_appearance_model;
        std::unique_ptr<ModelPreviewTexture> current_appearance_texture_model;
        std::unique_ptr<GLModel> direct_original_model;
        std::unique_ptr<ModelPreviewTexture> direct_original_texture_model;
        std::unique_ptr<GLModel> manual_color_model;
        std::shared_ptr<const WorkbenchRegionColors> region_colors;
        std::vector<Vec3f> manual_corner_normals;
        indexed_triangle_set mesh;
        std::vector<RGBA> vertex_colors;
        BoundingBoxf3 bounds;
        Vec3d dimensions {Vec3d::Zero()};
        boost::filesystem::path path;
        FileStamp stamp;
        size_t triangles {0};
        size_t vertices {0};
        size_t colors {0};
        std::vector<PreviewPalette::Color> trial_palette;
        std::shared_ptr<const PreviewPalette::Histogram> trial_histogram;
        std::shared_ptr<const PreviewPalette::AutomaticColorUnits> automatic_color_units;
        std::string geometry_id;
        std::string artifact_sha256;
        FaceColorOverrides face_color_overrides;
        std::optional<SelectionState> selection;
        std::optional<ModelPreviewColorControls::State> color_trial;
        std::optional<std::vector<PreviewPalette::Color>> history_colors;
        std::shared_ptr<const ModelHistoryScene> history_scene;
        std::shared_ptr<const ModelPreviewInitialColorState> initial_trial;
        std::optional<PrinterFilamentRestoreSnapshot> printer_filament_restore;
        std::shared_ptr<const PortraitColorBlocks::Result> color_blocks;
        std::shared_ptr<const NativePortrait::NativePortraitPartition> native_portrait_partition;
        nlohmann::json native_workbench_partition_reference;
        std::shared_ptr<const NativeWorkbenchCheckpoint> native_workbench_checkpoint;
        std::shared_ptr<const AI::SemanticColoring::MeshSnapshot> semantic_source;
        FaceColorOverrides saved_semantic_faces;
        SubfaceColorOverrides saved_semantic_subfaces;
        std::shared_ptr<const SemanticRegionEvidence> region_evidence;
        std::string region_runtime_identity, region_evidence_error;
        std::shared_ptr<const SecondaryRegionEvidence> secondary_region_evidence;
        std::string secondary_region_evidence_error;
        std::shared_ptr<const PortraitShapeDetails> shape_details;
        bool shapes_unlocked {false};
        bool has_source_appearance {false};
        bool baked_surface_paint {false};
        OriginalAppearanceReference original_appearance;
        std::string original_appearance_error;
        std::string original_comparison_error;
        std::string direct_original_sha256;
        std::string direct_original_geometry_id;
        bool direct_original_reuses_current {false};
        bool restored_persisted_color_trial {false};
        bool round_base_enabled {false};
        nlohmann::json leaf_edits;
    };

    static FileStamp file_stamp(const boost::filesystem::path& path)
    {
        FileStamp stamp;
        std::error_code error;
        const std::filesystem::path native_path(path.native());
        stamp.bytes = std::filesystem::file_size(native_path, error);
        if (error)
            return stamp;
        stamp.modified = std::filesystem::last_write_time(native_path, error);
        stamp.valid = !error;
        return stamp;
    }

    static bool same_stamp(const FileStamp& first, const FileStamp& second)
    {
        return first.valid && second.valid && first.bytes == second.bytes && first.modified == second.modified;
    }

    bool history_scene_reusable() const
    {
        return m_history_scene && m_color_trial->initial_trial_snapshot() && !m_retain_surface_attributes &&
            !m_gpu_upload_pending && !m_gpu_upload_failed && !m_leaf_editing &&
            !m_color_blocks && !m_printer_filament_restore && !m_semantic_model && !m_semantic_ready &&
            m_face_color_overrides.empty() && !round_base_preview_enabled() &&
            m_saved_semantic_faces.empty() && m_saved_semantic_subfaces.empty();
    }

    void restore_initial_color_trial_without_recognition() {
        const bool suppressed = std::exchange(m_suppress_semantic_change, true);
        m_color_trial->restore_initial_trial();
        m_suppress_semantic_change = suppressed;
    }

    void cache_current_preview()
    {
        m_cached_preview.reset();
        if (m_retain_surface_attributes) return;
        // A/B review needs one prior model. Never retain the much larger selection
        // adjacency/BVH or let large artifacts accumulate through version browsing.
        if (!m_has_model || !m_model_stamp.valid || m_gpu_upload_pending || m_gpu_upload_failed)
            return;
        const auto canonical = m_leaf_editing ? m_leaf_editing->canonical_editor : m_region_editor;
        const auto& mesh = canonical->ready() ? canonical->mesh()
            : current_region_preparation() ? m_region_preparation->mesh : m_pending_mesh;
        const auto& colors = canonical->ready() ? canonical->vertex_colors()
            : current_region_preparation() ? m_region_preparation->colors : m_pending_vertex_colors;
        size_t bytes = mesh.vertices.capacity() * sizeof(Vec3f) +
                       mesh.indices.capacity() * sizeof(stl_triangle_vertex_indices) +
                       colors.capacity() * sizeof(RGBA);
        if (m_region_evidence) bytes += m_region_evidence->labels.capacity() * sizeof(AI::SemanticColoring::Label) +
            m_region_evidence->confidence.capacity() * sizeof(float);
        for (const auto& model : m_models)
            bytes += model->cpu_memory_used() + model->gpu_memory_used();
        if (m_texture_model) bytes += m_texture_model->memory_used();
        if (m_current_appearance_model)
            bytes += m_current_appearance_model->cpu_memory_used() + m_current_appearance_model->gpu_memory_used();
        if (m_current_appearance_texture_model)
            bytes += m_current_appearance_texture_model->memory_used();
        if (m_direct_original_model)
            bytes += m_direct_original_model->cpu_memory_used() + m_direct_original_model->gpu_memory_used();
        if (m_direct_original_texture_model)
            bytes += m_direct_original_texture_model->memory_used();
        if (m_manual_color_model) bytes += m_manual_color_model->cpu_memory_used() + m_manual_color_model->gpu_memory_used();
        bytes += m_manual_corner_normals.capacity() * sizeof(Vec3f);
        constexpr size_t cache_limit = size_t(384) * 1024 * 1024;
        if(m_color_blocks) bytes+=m_color_blocks->memory_bytes();
        // A history transition owns one rollback scene only until its first
        // frame commits. Retain that already loaded scene even above the normal
        // browsing-cache budget, so timeout/failure never reveals the new asset.
        if (bytes > cache_limit && !m_history_rollback_retained)
            return;
        m_cached_preview = std::make_unique<CachedPreview>();
        m_cached_preview->geometry_id = m_geometry_id;
        m_cached_preview->artifact_sha256 = m_model_sha256;
        m_cached_preview->has_source_appearance = m_has_source_appearance;
        m_cached_preview->original_appearance = m_original_appearance;
        m_cached_preview->original_appearance_error = m_original_appearance_error;
        m_cached_preview->original_comparison_error = m_original_comparison_error;
        m_cached_preview->direct_original_reuses_current = m_direct_original_reuses_current;
        m_cached_preview->direct_original_sha256 = m_direct_original_sha256;
        m_cached_preview->direct_original_geometry_id = m_direct_original_geometry_id;
        m_cached_preview->restored_persisted_color_trial = m_restored_persisted_color_trial;
        m_cached_preview->history_colors = m_history_colors;
        m_cached_preview->initial_trial = initial_color_trial_snapshot();
        if (bytes <= cache_limit && history_scene_reusable())
            m_cached_preview->history_scene = m_history_scene;
        m_cached_preview->round_base_enabled = round_base_preview_enabled();
        m_cached_preview->face_color_overrides = m_face_color_overrides;
        m_cached_preview->printer_filament_restore = m_printer_filament_restore;
        m_cached_preview->color_blocks=m_color_blocks;
        m_cached_preview->native_portrait_partition=m_native_portrait_partition;
        m_cached_preview->region_colors = m_region_colors;
        m_cached_preview->native_workbench_partition_reference =
            m_native_workbench_partition_reference;
        m_cached_preview->native_workbench_checkpoint = m_native_workbench_checkpoint;
        m_cached_preview->manual_color_model = std::move(m_manual_color_model);
        m_cached_preview->manual_corner_normals = std::move(m_manual_corner_normals);
        m_cached_preview->semantic_source = m_semantic_source;
        m_cached_preview->baked_surface_paint = m_baked_surface_paint;
        m_cached_preview->region_evidence = m_region_evidence;
        m_cached_preview->region_runtime_identity = m_region_runtime_identity;
        m_cached_preview->region_evidence_error = m_region_evidence_error;
        m_cached_preview->secondary_region_evidence = m_secondary_region_evidence;
        m_cached_preview->secondary_region_evidence_error = m_secondary_region_evidence_error;
        m_cached_preview->shape_details = m_portrait_shapes;
        m_cached_preview->shapes_unlocked = m_shapes_unlocked;
        m_cached_preview->leaf_edits=leaf_edit_metadata();
        m_cached_preview->saved_semantic_faces = m_saved_semantic_faces;
        m_cached_preview->saved_semantic_subfaces = m_saved_semantic_subfaces;
        m_cached_preview->selection = m_leaf_editing ? m_leaf_editing->collapse(selection_state()) : selection_state();
        m_cached_preview->color_trial = m_color_trial->state();
        m_cached_preview->models = std::move(m_models);
        m_cached_preview->texture_model = std::move(m_texture_model);
        m_cached_preview->current_appearance_model = std::move(m_current_appearance_model);
        m_cached_preview->current_appearance_texture_model = std::move(m_current_appearance_texture_model);
        m_cached_preview->direct_original_model = std::move(m_direct_original_model);
        m_cached_preview->direct_original_texture_model = std::move(m_direct_original_texture_model);
        if (canonical->ready()) {
            // Retain only compact source arrays, never the adjacency/BVH. This
            // keeps the first local before/after comparison free of OBJ parsing.
            m_cached_preview->mesh = canonical->mesh();
            m_cached_preview->vertex_colors = canonical->vertex_colors();
        } else if (current_region_preparation()) {
            m_cached_preview->mesh = m_region_preparation->mesh;
            m_cached_preview->vertex_colors = m_region_preparation->colors;
        } else {
            m_cached_preview->mesh = std::move(m_pending_mesh);
            m_cached_preview->vertex_colors = std::move(m_pending_vertex_colors);
        }
        m_cached_preview->bounds = m_bounds;
        m_cached_preview->dimensions = m_model_dimensions;
        m_cached_preview->path = m_model_path;
        m_cached_preview->stamp = m_model_stamp;
        m_cached_preview->triangles = m_triangle_count;
        m_cached_preview->vertices = m_vertex_count;
        m_cached_preview->colors = m_color_count;
        m_cached_preview->trial_histogram = m_trial_histogram;
        m_cached_preview->automatic_color_units = m_color_trial->automatic_color_units();
        // New model loads reset the trial; never relabel a previous custom or
        // project palette as a fresh automatic suggestion on a cache hit.
        const size_t preview_color_count = std::clamp(m_color_count, size_t(1), PreviewPalette::max_preview_colors);
        m_cached_preview->trial_palette = m_trial_histogram
            ? m_trial_histogram->palette(preview_color_count, {}, true) : m_trial_palette;
    }

    struct RegionPreparation {
        uint64_t generation {0};
        // These compact source arrays stay immutable while the worker builds its
        // private editor, so switching models can still cache the source safely.
        indexed_triangle_set mesh;
        std::vector<RGBA> colors;
        AI::VertexColorRegionEditor editor;
        // Upgrade only the tolerant legacy graph. Read-only source ownership
        // keeps geometry alive without copying it on the UI thread.
        std::shared_ptr<const AI::VertexColorRegionEditor> source_editor;
        std::unique_ptr<AI::VertexColorRegionEditor::RegionTopology> topology;
        bool regions {true};
        std::atomic<bool> canceled {false}, done {false};
        std::shared_ptr<const PortraitShapeDetails> shapes;
        std::shared_ptr<AI::BeautyLeafEditing> leaves;
        bool success {false};
        std::string error;
        std::chrono::steady_clock::time_point started;
    };

    bool current_region_preparation() const {
        return m_region_preparation && m_region_preparation->generation == m_region_generation;
    }

    int edit_view_width() const
    {
        const int width = m_canvas ? std::max(1, m_canvas->GetClientSize().x) : 1;
        return m_original_comparison ? std::max(1, width / 2) : width;
    }

    bool point_in_edit_view(const wxPoint& point) const
    {
        return point.x >= 0 && point.y >= 0 && m_canvas &&
            point.x < edit_view_width() && point.y < m_canvas->GetClientSize().y;
    }

    wxPoint edit_view_point(const wxPoint& point) const
    {
        return wxPoint(std::clamp(point.x, 0, edit_view_width() - 1),
                       std::clamp(point.y, 0, std::max(0, m_canvas->GetClientSize().y - 1)));
    }

    void show_region_preparation_status(const wxString& message) {
        m_region_prepare_status->SetLabel(message);
        m_region_prepare_status->SetBackgroundColour(m_beauty_view ? wxColour(49, 49, 54) : *wxWHITE);
        m_region_prepare_status->SetForegroundColour(m_beauty_view ? wxColour(220, 220, 222) : *wxBLACK);
        m_region_prepare_status->Show();
        Layout();
    }

    bool ensure_region_editor(bool require_regions = true)
    {
        // Leaf editing and native region selection share the prepared topology.
        const bool regions = require_regions;
        if (m_region_editor->ready() && (!regions || m_region_editor->region_selection_ready()))
            return true;
        if (!region_editing_ready())
            return false;
        show_region_preparation_status(_L("正在准备局部选择，可继续旋转模型；点选会在准备完成后执行。"));
        // An invalidated worker is allowed to finish without blocking navigation.
        // The timer starts the latest model only after that worker has exited.
        if (m_region_preparation) return false;
        auto task = std::make_shared<RegionPreparation>();
        task->generation = m_region_generation;
        task->regions = regions;
        if (m_region_editor->ready()) task->source_editor = m_region_editor;
        else {
            task->mesh = std::move(m_pending_mesh);
            task->colors = std::move(m_pending_vertex_colors);
        }
        task->shapes = m_portrait_shapes;
        task->started = std::chrono::steady_clock::now();
        m_region_preparation = task;
        try {
            m_region_prepare_worker = std::thread([task] {
                try {
                    const auto canceled = [task] { return task->canceled.load(); };
                    if (task->canceled.load()) task->error = "Local selection preparation canceled.";
                    else if (task->source_editor) {
                        task->topology = task->source_editor->prepare_region_topology(task->error, canceled);
                        task->success = bool(task->topology);
                    } else if (task->regions)
                        task->success = task->editor.initialize(task->mesh, task->colors, task->error, canceled);
                    else task->success = task->editor.initialize_for_picking(task->mesh, task->colors, task->error, canceled);
                    if (task->success && task->shapes && (task->shapes->locks.leaf_domain ||
                        (task->shapes->surface_partition && task->shapes->contour_locks))) {
                        auto leaf_editor = std::make_shared<AI::VertexColorRegionEditor>();
                        if (task->source_editor)
                            task->success = leaf_editor->initialize(task->source_editor->mesh(), task->source_editor->vertex_colors(), task->error, canceled);
                        else
                            *leaf_editor = std::move(task->editor);
                        if (task->success && task->shapes->surface_partition && task->shapes->contour_locks)
                            task->leaves = AI::BeautyLeafEditing::build_cells(*task->shapes->contour_locks,
                                *task->shapes->surface_partition, std::move(leaf_editor), task->shapes->base_colors);
                        else if (task->success)
                            task->leaves = AI::BeautyLeafEditing::build(task->shapes->locks, std::move(leaf_editor), task->shapes->base_colors,
                                task->shapes->surface_ownership ? &task->shapes->surface_ownership->editing_domain : nullptr);
                    }
                }
                catch (const std::exception& error) { task->error = error.what(); }
                catch (...) { task->error = "Unknown region preparation failure"; }
                task->done.store(true, std::memory_order_release);
            });
            m_region_prepare_timer.Start(50);
        } catch (const std::exception& error) {
            m_pending_mesh = std::move(task->mesh);
            m_pending_vertex_colors = std::move(task->colors);
            m_region_preparation.reset();
            m_region_prepare_failed = !task->source_editor;
            show_region_preparation_status(_L("局部选择准备失败，请重新加载模型后重试。"));
            BOOST_LOG_TRIVIAL(warning) << "AI model preview selection worker failed: " << error.what();
            if (m_region_prepare_failed) set_selection_enabled(false);
        }
        return false;
    }

    void finish_region_preparation()
    {
        if (!m_region_preparation || !m_region_preparation->done.load(std::memory_order_acquire)) return;
        Presentation::background_tasks().retire(m_region_prepare_worker);
        auto task = std::move(m_region_preparation);
        m_region_prepare_timer.Stop();
        if (task->generation != m_region_generation || task->shapes != m_portrait_shapes) {
            if (task->generation == m_region_generation) {
                m_pending_mesh = std::move(task->mesh); m_pending_vertex_colors = std::move(task->colors);
            }
            if (m_selection_enabled || m_deferred_selection) ensure_region_editor();
            return;
        }
        BOOST_LOG_TRIVIAL(info) << "AI model preview selection prepare: elapsed_ms="
            << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - task->started).count()
            << ", background=true, region_topology=" << task->regions
            << ", upgrade=" << bool(task->source_editor) << ", success=" << task->success;
        if (task->success && task->source_editor)
            task->success = task->source_editor == m_region_editor &&
                m_region_editor->install_region_topology(std::move(task->topology));
        if (!task->success) {
            m_region_prepare_failed = !task->source_editor;
            m_deferred_selection = {};
            show_region_preparation_status(_L("局部选择准备失败，请重新加载模型后重试。"));
            BOOST_LOG_TRIVIAL(warning) << "AI model preview selection initialization failed: " << task->error;
            if (m_region_prepare_failed) set_selection_enabled(false);
            return;
        }
        m_leaf_editing = std::move(task->leaves);
        if (m_leaf_editing) m_region_editor = m_leaf_editing->editor;
        else if (!task->source_editor) m_region_editor = std::make_shared<AI::VertexColorRegionEditor>(std::move(task->editor));
        if (m_pending_selection) {
            auto state = std::move(*m_pending_selection); m_pending_selection.reset();
            if (m_leaf_editing && state.selected.size() == m_triangle_count) state = m_leaf_editing->expand(state);
            m_region_editor->restore_selection(state.selected);
            m_protected_faces = std::move(state.protected_faces);
            m_foreground_faces = std::move(state.foreground); m_selection_domain = std::move(state.domain);
            rebuild_selection_model();
        }
        if (!m_pending_leaf_edits.is_null() && !restore_leaf_edits(m_pending_leaf_edits)) {
            m_region_prepare_failed = true;
            m_deferred_selection = {};
            show_region_preparation_status(_L("裁切编辑数据恢复失败，保存候选尚未就绪。"));
            return;
        }
        else if(m_leaf_editing) refresh_leaf_colors();
        m_region_prepare_status->Hide();
        Layout();
        auto deferred = std::move(m_deferred_selection);
        m_deferred_selection = {};
        if (deferred) deferred();
        else if (m_selection_enabled || m_beauty_view) notify_selection_changed();
    }

    void push_selection_history(const std::vector<uint8_t>& selected_faces)
    {
        const size_t bytes = std::max(size_t(1), selected_faces.size() + m_protected_faces.size() +
            m_foreground_faces.size() + m_selection_domain.size());
        const size_t max_history = std::max(size_t(1), std::min(size_t(20), (size_t(64)*1024*1024)/bytes));
        if (m_selection_history.size() >= max_history)
            m_selection_history.erase(m_selection_history.begin());
        m_selection_redo.clear();
        m_selection_history.push_back({selected_faces, m_protected_faces, m_foreground_faces, m_selection_domain});
    }

    void finish_drag()
    {
        cancel_beauty_paint_drag();
        m_dragging = false;
        m_drawing_selection = false;
        m_stroke.clear();
        if (m_canvas) m_canvas->Refresh(false);
        if (m_canvas != nullptr && m_canvas->HasCapture())
            m_canvas->ReleaseMouse();
    }

    void notify_selection_changed()
    {
        if (m_selection_changed)
            m_selection_changed(selected_face_count());
    }

    struct SurfaceTask {
        std::atomic<bool> canceled {false}, done {false};
        uint64_t generation {0};
        std::shared_ptr<const AI::VertexColorRegionEditor> editor;
        SelectionGesture gesture {SelectionGesture::Lasso};
        bool refinement {false};
        AI::SurfaceSelection::Result result;
        std::string error;
        std::chrono::steady_clock::time_point started;
    };

    static bool lasso_gesture(SelectionGesture gesture) {
        return gesture == SelectionGesture::Lasso || gesture == SelectionGesture::LassoPaint ||
               gesture == SelectionGesture::LassoErase;
    }
    static bool beauty_color_stroke(SelectionGesture gesture) {
        return gesture == SelectionGesture::Paint || gesture == SelectionGesture::LassoPaint ||
               gesture == SelectionGesture::LassoErase || gesture == SelectionGesture::BrushErase;
    }
    void update_selection_cursor() {
        if (m_canvas)
            m_canvas->SetCursor(wxCursor(!m_selection_enabled ? wxCURSOR_ARROW :
                m_selection_gesture == SelectionGesture::Eyedropper ? wxCURSOR_BULLSEYE : wxCURSOR_CROSS));
    }
    static std::optional<AI::VertexColorRegionEditor::SurfaceHit> pick_edit_surface(
        const AI::VertexColorRegionEditor& editor, const Vec3d& origin, const Vec3d& direction,
        const std::optional<WorkbenchRoundBaseLayout>& base);

    void cancel_surface_selection()
    {
        cancel_beauty_paint_drag();
        if (m_surface_task) m_surface_task->canceled = true;
        m_drawing_selection = false;
        m_stroke.clear();
    }

    void submit_surface_selection()
    {
        if (m_stroke.empty()) return;
        if (m_surface_task && !m_surface_task->done) {
            show_region_preparation_status(_L("正在计算选区；可按 Esc 取消，完成后继续补选。"));
            return;
        }
        const int width = edit_view_width();
        const int height = std::max(1, m_canvas->GetClientSize().y);
        const auto base = m_round_base_preview.layout(m_geometry_id, m_bounds);
        const auto& bounds = base ? base->bounds : m_bounds;
        const double radius = std::max(0.001, 0.5 * bounds.size().norm());
        const double half_height = fitted_half_height(bounds, width, height);
        Transform3d view = Geometry::translation_transform(Vec3d(m_pan_x * radius, m_pan_y * radius, -3.0 * radius)) *
            view_rotation() * Geometry::translation_transform(-bounds.center());
        if (base)
            view = view * base->body_transform;
        auto request = [this, stroke = selection_outline(), gesture = m_selection_gesture,
                        brush_radius = m_brush_radius, view, half_height, width, height, base] {
            if (lasso_gesture(gesture) && beauty_color_stroke(gesture) && stroke.size() < 3) return;
            start_surface_selection(stroke, gesture, brush_radius, view, half_height, width, height, base);
        };
        if (!ensure_region_editor()) {
            m_deferred_selection = std::move(request);
            show_region_preparation_status(_L("已记住本次范围，模型准备好后自动选择；可按 Esc 取消。"));
            notify_selection_changed();
        } else request();
    }

    std::vector<Vec2d> selection_outline() const
    {
        if (!lasso_gesture(m_selection_gesture) || m_stroke.size() < 2) return m_stroke;
        if (beauty_color_stroke(m_selection_gesture)) {
            const auto& first = m_stroke.front();
            const auto& last = m_stroke.back();
            const Vec2d size = (last - first).cwiseAbs();
            const double tolerance = FromDIP(2);
            if (size.minCoeff() > tolerance && std::all_of(m_stroke.begin(), m_stroke.end(),
                    [&](const Vec2d& p) {
                        return (AI::SurfaceSelection::detail::closest(p, first, last) - p).norm() <= tolerance;
                    })) {
                const Vec2d lo = first.cwiseMin(last), hi = first.cwiseMax(last);
                return {lo, Vec2d(hi.x(), lo.y()), hi, Vec2d(lo.x(), hi.y())};
            }
            return m_stroke;
        }
        Vec2d lo = m_stroke.front(), hi = lo;
        double area = 0;
        for (size_t i=0; i<m_stroke.size(); ++i) {
            lo = lo.cwiseMin(m_stroke[i]); hi = hi.cwiseMax(m_stroke[i]);
            const auto& a = m_stroke[i]; const auto& b = m_stroke[(i+1)%m_stroke.size()];
            area += a.x()*b.y()-a.y()*b.x();
        }
        // A diagonal drag is a rectangle; a curved path is a freehand lasso.
        // This also makes short coarse selections useful without a precision loop.
        if ((hi-lo).squaredNorm() > 36 && std::abs(area) < 0.08 * (hi-lo).squaredNorm())
            return {lo, Vec2d(hi.x(),lo.y()), hi, Vec2d(lo.x(),hi.y())};
        return m_stroke;
    }

    void start_surface_selection(const std::vector<Vec2d>& stroke, SelectionGesture gesture, double brush_radius,
                                 const Transform3d& view, double half_height, int width, int height,
                                 const std::optional<WorkbenchRoundBaseLayout>& base)
    {
        if (m_surface_worker.joinable()) {
            if (m_surface_task && !m_surface_task->done) return;
            finish_surface_selection();
        }
        auto task = std::make_shared<SurfaceTask>();
        task->generation = m_region_generation; task->gesture = gesture;
        task->editor = m_region_editor;
        task->started = std::chrono::steady_clock::now();
        m_surface_task = task;
        auto editor = m_region_editor; // A model switch leaves the worker's immutable geometry alive.
        const Transform3d inverse = view.inverse();
        const double half_width = half_height * double(width) / height;
        try {
        m_surface_worker = std::thread([task, editor, stroke, brush_radius, view, inverse, half_width, half_height, width, height, base] {
            try {
                auto project = [=](const Vec3f& point) -> std::optional<Vec2d> {
                    const Vec3d p = view * point.cast<double>();
                    if (p.z() >= 0) return std::nullopt;
                    return Vec2d((p.x() / half_width + 1) * width / 2.0, (1 - p.y() / half_height) * height / 2.0);
                };
                auto pick = [=](const Vec2d& point) -> std::optional<size_t> {
                    const Vec3d origin = inverse * Vec3d((2 * point.x() / width - 1) * half_width,
                        (1 - 2 * point.y() / height) * half_height, 0);
                    const auto hit = pick_edit_surface(*editor, origin, inverse.linear() * Vec3d(0, 0, -1), base);
                    return hit ? std::optional<size_t>(hit->face) : std::nullopt;
                };
                auto canceled = [task] { return task->canceled.load(); };
                task->result = lasso_gesture(task->gesture) && stroke.size() >= 3
                    ? AI::SurfaceSelection::visible_polygon_faces(editor->mesh(), stroke, project, pick, canceled)
                    : AI::SurfaceSelection::visible_brush_faces(editor->mesh(), stroke, brush_radius, project, pick, canceled);
            } catch (const std::exception& e) { task->error = e.what(); }
            task->done = true;
        });
        } catch (const std::exception& e) {
            task->error = e.what(); task->done = true;
            finish_surface_selection(); return;
        }
        m_surface_timer.Start(40);
        show_region_preparation_status(_L("正在选择可见表面，模型可继续转动；Esc 取消。"));
        notify_selection_changed();
    }

    void finish_surface_selection()
    {
        if (!m_surface_task || !m_surface_task->done) return;
        Presentation::background_tasks().retire(m_surface_worker);
        m_surface_timer.Stop();
        auto task = std::move(m_surface_task);
        if (task->generation != m_region_generation || task->editor != m_region_editor) return;
        if (task->canceled || task->result.canceled) {
            m_region_prepare_status->Hide(); notify_selection_changed(); return;
        }
        if (!task->error.empty()) {
            show_region_preparation_status(task->refinement
                ? _L("请先圈选局部范围，在要修改处涂抹补选、在不要修改处涂抹保护，再贴合边界。范围过大时请缩小重试。")
                : _L("本次选区未完成，请缩小范围重试；当前模型保持原样。"));
            BOOST_LOG_TRIVIAL(warning) << "Surface selection failed: " << task->error;
            notify_selection_changed(); return;
        }
        if (beauty_color_stroke(task->gesture)) {
            // Paint only this stroke, not a previously selected whole partition.
            if (m_beauty_editing_active && m_selection_enabled && m_selection_gesture == task->gesture && m_paint_commit)
                m_paint_commit(task->result.faces, task->gesture == SelectionGesture::LassoErase ||
                    task->gesture == SelectionGesture::BrushErase);
            m_region_prepare_status->Hide();
            notify_selection_changed(); m_canvas->Refresh(false); return;
        }
        const auto before = selection_state();
        auto selected = m_region_editor->selected_faces();
        if (m_protected_faces.size() != selected.size()) m_protected_faces.assign(selected.size(), 0);
        if (m_foreground_faces.size() != selected.size()) m_foreground_faces.assign(selected.size(), 0);
        if (m_selection_domain.size() != selected.size()) m_selection_domain = selected;
        push_selection_history(selected);
        if (task->refinement) std::fill(selected.begin(), selected.end(), 0);
        for (size_t face : task->result.faces) {
            if (face >= selected.size()) continue;
            if (task->gesture == SelectionGesture::Protect) {
                m_selection_domain[face] = 1;
                m_protected_faces[face] = 1; m_foreground_faces[face] = 0; selected[face] = 0;
            } else if (task->gesture == SelectionGesture::Brush) {
                // Explicitly painting here can reverse a mistaken protection stroke.
                m_protected_faces[face] = 0; m_foreground_faces[face] = 1; m_selection_domain[face] = 1; selected[face] = 1;
            } else if (!m_protected_faces[face]) { selected[face] = 1; m_selection_domain[face] = 1; }
        }
        m_region_editor->restore_selection(selected);
        rebuild_selection_model();
        const auto after = selection_state();
        if (m_selection_commit && (before.selected != after.selected ||
            before.protected_faces != after.protected_faces || before.foreground != after.foreground ||
            before.domain != after.domain)) m_selection_commit(before, after);
        show_region_preparation_status(task->result.faces.empty()
            ? _L("范围内未选到可见表面；可放大模型或用涂抹补选。")
            : _L("范围已更新。圈选会保留保护区；涂抹补选可重新纳入误保护的地方。"));
        BOOST_LOG_TRIVIAL(info) << "Surface selection: elapsed_ms=" <<
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - task->started).count()
            << ", hit_faces=" << task->result.faces.size() << ", selected_faces=" << selected_face_count();
        notify_selection_changed(); m_canvas->Refresh(false);
    }

    void select_at(const wxPoint& point)
    {
        if (m_canvas == nullptr)
            return;
        int width = 0;
        int height = 0;
        m_canvas->GetClientSize(&width, &height);
        width = edit_view_width();
        if (width <= 0 || height <= 0)
            return;
        const auto base = m_round_base_preview.layout(m_geometry_id, m_bounds);
        const auto& bounds = base ? base->bounds : m_bounds;
        const double radius = std::max(0.001, 0.5 * bounds.size().norm());
        const double half_height = fitted_half_height(bounds, width, height);
        const double half_width = half_height * double(width) / double(height);
        const double screen_x = 2.0 * double(point.x) / double(width) - 1.0;
        const double screen_y = 1.0 - 2.0 * double(point.y) / double(height);
        const Vec3d center = bounds.center();
        Transform3d view_model =
            Geometry::translation_transform(Vec3d(m_pan_x * radius, m_pan_y * radius, -3.0 * radius)) *
            view_rotation() *
            Geometry::translation_transform(-center);
        if (base)
            view_model = view_model * base->body_transform;
        const Transform3d inverse = view_model.inverse();
        const Vec3d origin = inverse * Vec3d(screen_x * half_width, screen_y * half_height, 0.0);
        const Vec3d direction = inverse.linear() * Vec3d(0.0, 0.0, -1.0);
        if (m_selection_gesture == SelectionGesture::Eyedropper) {
            sample_beauty_surface(origin, direction, base);
            return;
        }
        if (!ensure_region_editor()) {
            if (region_editing_ready()) {
                // Save the model-space ray, not screen coordinates: users may
                // continue orbiting while the editor is being prepared.
                m_deferred_selection = [this, origin, direction, operation = m_selection_operation, settings = m_selection_settings] {
                    select_ray(origin, direction, operation, settings);
                };
                show_region_preparation_status(_L("已记住最近一次点选；准备完成后自动选中，可继续旋转模型。"));
            }
            return;
        }
        select_ray(origin, direction, m_selection_operation, m_selection_settings);
    }

    void select_ray(const Vec3d& origin, const Vec3d& direction,
                    AI::RegionSelectionOperation operation, const AI::RegionSelectionSettings& settings)
    {
        if (selection_busy()) return;
        const auto hit = m_region_editor->pick_surface(origin,direction);
        const std::optional<size_t> face = hit ? std::optional<size_t>(hit->face) : std::nullopt;
        if(hit && cell_editing()) {
            Vec3d bary=Vec3d::Zero();
            const auto& triangle=m_leaf_editing->cells->triangles.at(hit->face);
            for(size_t k=0;k<3;++k) bary+=hit->barycentric[k]*triangle.corners[k];
            const auto mapped=m_leaf_editing->cells->locate(triangle.source_face_id,bary);
            (void)mapped;
        } else if (hit && m_leaf_editing && !(m_leaf_editing->hit_key(*hit) == m_leaf_editing->keys[hit->face])) return;
        if (!face)
            return;
        if (!ensure_region_editor(true)) {
            m_deferred_selection = [this, origin, direction, operation, settings] { select_ray(origin, direction, operation, settings); };
            return;
        }
        if (m_beauty_view && m_beauty_editing_active && !m_beauty_manual_overlay &&
            m_beauty_pick && m_selection_gesture == SelectionGesture::Similar) {
            m_beauty_pick(*face);
            return;
        }
        const auto before = selection_state();
        const std::vector<uint8_t> previous = m_region_editor->selected_faces();
        m_region_editor->update_selection(*face, operation, settings);
        auto mask = m_region_editor->selected_faces();
        for (size_t i = 0; i < std::min(mask.size(), m_protected_faces.size()); ++i)
            if (m_protected_faces[i]) mask[i] = 0;
        m_region_editor->restore_selection(mask);
        if (previous != m_region_editor->selected_faces())
            push_selection_history(previous);
        rebuild_selection_model();
        const auto after = selection_state();
        if (m_selection_commit && (before.selected != after.selected ||
            before.protected_faces != after.protected_faces || before.foreground != after.foreground ||
            before.domain != after.domain)) m_selection_commit(before, after);
        notify_selection_changed();
        m_canvas->Refresh(false);
    }

    void rebuild_selection_model()
    {
        m_selection_model.reset();
        m_protection_model.reset();
        if (!m_region_editor->ready())
            return;
        build_mask_model(m_region_editor->selected_faces(), m_selection_preview_color, m_selection_model);
        build_mask_model(m_protected_faces, ColorRGBA(0.3f, 0.5f, 0.95f, 1.0f), m_protection_model);
    }

    static void append_mask_triangle(GLModel::Geometry& geometry, const indexed_triangle_set& mesh, size_t face_index)
    {
        const auto& face = mesh.indices[face_index];
        const Vec3f& first = mesh.vertices[face[0]];
        const Vec3f& second = mesh.vertices[face[1]];
        const Vec3f& third = mesh.vertices[face[2]];
        Vec3f normal = (second - first).cross(third - first);
        if (normal.squaredNorm() > 1e-12f)
            normal.normalize();
        else
            normal = Vec3f::UnitZ();
        const auto vertex_offset = static_cast<unsigned int>(geometry.vertices_count());
        geometry.add_vertex(first, normal);
        geometry.add_vertex(second, normal);
        geometry.add_vertex(third, normal);
        geometry.add_triangle(vertex_offset, vertex_offset + 1, vertex_offset + 2);
    }

    void build_mask_model(const std::vector<uint8_t>& selected, const ColorRGBA& color, std::unique_ptr<GLModel>& target)
    {
        if (selected.size() != m_region_editor->mesh().indices.size()) return;
        GLModel::Geometry geometry;
        geometry.format = {GLModel::Geometry::EPrimitiveType::Triangles, GLModel::Geometry::EVertexLayout::P3N3};
        const indexed_triangle_set& mesh = m_region_editor->mesh();
        for (size_t face_index = 0; face_index < mesh.indices.size(); ++face_index)
            if (selected[face_index])
                append_mask_triangle(geometry, mesh, face_index);
        if (!geometry.is_empty()) {
            target = std::make_unique<GLModel>();
            target->init_from(std::move(geometry));
            target->set_color(color);
        }
    }

    // One derived frame per CPU-loaded source, using this existing GL context
    // and model buffers. No thumbnail canvases, geometry copies or UI camera
    // changes are created while the user scrolls the library.
    void cache_library_model_thumbnail(const std::string& sha)
    {
        if (m_library_thumbnail_root.empty() || !library_model_thumbnail_sha(sha) ||
            !same_stamp(m_model_stamp, file_stamp(m_model_path)) ||
            OpenGLManager::get_framebuffers_type() != OpenGLManager::EFramebufferType::Arb ||
            !wxGetApp().init_opengl()) return;
        if (!library_model_thumbnail_image(m_library_thumbnail_root, m_model_path).empty()) return;
        try {
            if (!m_color_shader) {
                m_color_shader = std::make_unique<GLShaderProgram>();
                if (!initialize_model_color_shader(*m_color_shader)) { m_color_shader.reset(); return; }
            }
            constexpr int width = 640, height = 480;
            GLuint fbo = 0, color = 0, depth = 0;
            GLint draw_fbo = 0, read_fbo = 0, renderbuffer = 0, viewport[4] {}, program = 0;
            GLint alignment = 0, row_length = 0, skip_rows = 0, skip_pixels = 0, pack_buffer = 0;
            GLint depth_func = 0, polygon[2] {};
            GLboolean depth_write = GL_TRUE, color_write[4] {};
            GLfloat clear_color[4] {}; GLdouble clear_depth = 1;
            const bool depth_test = ::glIsEnabled(GL_DEPTH_TEST), cull = ::glIsEnabled(GL_CULL_FACE);
            const bool blend = ::glIsEnabled(GL_BLEND), scissor = ::glIsEnabled(GL_SCISSOR_TEST);
            ::glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo); ::glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
            ::glGetIntegerv(GL_RENDERBUFFER_BINDING, &renderbuffer); ::glGetIntegerv(GL_VIEWPORT, viewport);
            ::glGetIntegerv(GL_CURRENT_PROGRAM, &program); ::glGetIntegerv(GL_DEPTH_FUNC, &depth_func);
            ::glGetIntegerv(GL_POLYGON_MODE, polygon); ::glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_write);
            ::glGetBooleanv(GL_COLOR_WRITEMASK, color_write); ::glGetFloatv(GL_COLOR_CLEAR_VALUE, clear_color);
            ::glGetDoublev(GL_DEPTH_CLEAR_VALUE, &clear_depth);
            ::glGetIntegerv(GL_PACK_ALIGNMENT, &alignment); ::glGetIntegerv(GL_PACK_ROW_LENGTH, &row_length);
            ::glGetIntegerv(GL_PACK_SKIP_ROWS, &skip_rows); ::glGetIntegerv(GL_PACK_SKIP_PIXELS, &skip_pixels);
            ::glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &pack_buffer);
            Slic3r::ScopeGuard restore([&] {
                ::glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw_fbo); ::glBindFramebuffer(GL_READ_FRAMEBUFFER, read_fbo);
                ::glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer); ::glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
                ::glUseProgram(program); ::glDepthFunc(depth_func); ::glDepthMask(depth_write);
                ::glColorMask(color_write[0],color_write[1],color_write[2],color_write[3]);
                ::glClearColor(clear_color[0],clear_color[1],clear_color[2],clear_color[3]); ::glClearDepth(clear_depth);
                ::glPolygonMode(GL_FRONT_AND_BACK, polygon[0]);
                (depth_test ? ::glEnable : ::glDisable)(GL_DEPTH_TEST);
                (cull ? ::glEnable : ::glDisable)(GL_CULL_FACE); (blend ? ::glEnable : ::glDisable)(GL_BLEND);
                (scissor ? ::glEnable : ::glDisable)(GL_SCISSOR_TEST);
                ::glPixelStorei(GL_PACK_ALIGNMENT, alignment); ::glPixelStorei(GL_PACK_ROW_LENGTH, row_length);
                ::glPixelStorei(GL_PACK_SKIP_ROWS, skip_rows); ::glPixelStorei(GL_PACK_SKIP_PIXELS, skip_pixels);
                ::glBindBuffer(GL_PIXEL_PACK_BUFFER, pack_buffer);
                if (depth) ::glDeleteRenderbuffers(1, &depth); if (color) ::glDeleteRenderbuffers(1, &color);
                if (fbo) ::glDeleteFramebuffers(1, &fbo);
            });
            (void)restore;
            ::glGenFramebuffers(1, &fbo); ::glBindFramebuffer(GL_FRAMEBUFFER, fbo);
            ::glGenRenderbuffers(1, &color); ::glBindRenderbuffer(GL_RENDERBUFFER, color);
            ::glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, width, height);
            ::glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, color);
            ::glGenRenderbuffers(1, &depth); ::glBindRenderbuffer(GL_RENDERBUFFER, depth);
            ::glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
            ::glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
            if (::glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return;
            ::glViewport(0, 0, width, height); ::glDisable(GL_SCISSOR_TEST); ::glDisable(GL_CULL_FACE);
            ::glDisable(GL_BLEND); ::glEnable(GL_DEPTH_TEST); ::glDepthFunc(GL_LESS); ::glDepthMask(GL_TRUE);
            ::glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE); ::glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            ::glClearColor(49.f/255,49.f/255,54.f/255,1); ::glClearDepth(1);
            ::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            const Vec3d size = m_bounds.size().cast<double>();
            const double radius = std::max(0.001, 0.5 * size.norm()), near_z = 0.01 * radius, far_z = 8.0 * radius;
            const auto angles = initial_view_angles(size);
            const Transform3d rotation = Geometry::rotation_transform(angles.second * Vec3d::UnitX()) *
                Geometry::rotation_transform(angles.first * Vec3d::UnitZ());
            const Vec3d extents = rotation.linear().cwiseAbs() * (0.5 * size);
            const double aspect = double(width) / height;
            const double hh = std::max(0.001, std::max(extents.y(), extents.x()/aspect)*1.08);
            Transform3d projection = Transform3d::Identity(); projection.matrix().setZero();
            projection.matrix()(0,0)=1/(hh*aspect); projection.matrix()(1,1)=1/hh;
            projection.matrix()(2,2)=-2/(far_z-near_z); projection.matrix()(2,3)=-(far_z+near_z)/(far_z-near_z);
            projection.matrix()(3,3)=1;
            const Transform3d view = Geometry::translation_transform(Vec3d(0,0,-3*radius)) * rotation *
                Geometry::translation_transform(-m_bounds.center().cast<double>());
            auto* shader = m_color_shader.get(); shader->start_using();
            shader->set_uniform("view_model_matrix", view); shader->set_uniform("projection_matrix", projection);
            shader->set_uniform("view_normal_matrix", Matrix3d(view.matrix().block(0,0,3,3).inverse().transpose()));
            shader->set_uniform("use_uniform_color", false); shader->set_uniform("preview_texture_enabled", false);
            shader->set_uniform("preview_unlit_overlay", false); shader->set_uniform("preview_boundary_stroke", false);
            shader->set_uniform("gray_view", false); shader->set_uniform("exact_surface_colors", false);
            shader->set_uniform("preview_lighting", true); shader->set_uniform("preview_lightness_weight", PreviewPalette::lightness_weight);
            shader->set_uniform("preview_color_count", 0);
            if (m_texture_model) m_texture_model->render(shader, view);
            else for (const auto& model : m_models) model->render(shader);
            shader->stop_using();
            ::glBindBuffer(GL_PIXEL_PACK_BUFFER, 0); ::glPixelStorei(GL_PACK_ALIGNMENT, 1);
            ::glPixelStorei(GL_PACK_ROW_LENGTH, 0); ::glPixelStorei(GL_PACK_SKIP_ROWS, 0); ::glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
            ::glReadBuffer(GL_COLOR_ATTACHMENT0);
            std::vector<unsigned char> pixels(size_t(width)*height*3);
            ::glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
            if (::glGetError() != GL_NO_ERROR || !same_stamp(m_model_stamp, file_stamp(m_model_path))) return;
            publish_library_model_thumbnail(m_library_thumbnail_root, m_model_path,
                {sha, m_model_stamp.bytes, static_cast<int64_t>(m_model_stamp.modified.time_since_epoch().count())}, width, height, pixels);
            if (m_library_thumbnail_published) {
                const auto callback = m_library_thumbnail_published;
                CallAfter([callback] { callback(); });
            }
        } catch (const std::exception& error) {
            BOOST_LOG_TRIVIAL(warning) << "Model library thumbnail unavailable: " << error.what();
        }
    }

    void request_viewport_refresh()
    {
        if (m_preview_frame.invalidate_viewport()) wxWakeUpIdle();
    }

    bool viewport_layout_pending() const
    {
        return m_preview_frame.viewport_refresh_pending() || window_dpi_layout_pending(m_canvas);
    }

    bool viewport_shown() const
    {
        if (!m_canvas || m_canvas->IsBeingDeleted() || !m_canvas->IsShownOnScreen()) return false;
        const auto* owner = dynamic_cast<const wxTopLevelWindow*>(wxGetTopLevelParent(m_canvas));
        return !owner || !owner->IsIconized();
    }

    bool preview_frame_current(const ModelPreviewFrameState::Frame& frame) const
    {
        return !window_dpi_layout_pending(m_canvas) &&
            m_preview_frame.current(frame, m_canvas->GetClientSize(), m_canvas->GetDPIScaleFactor(), viewport_shown());
    }

    void render_workbench_backdrop()
    {
        if (!m_workbench_backdrop || m_beauty_editing_active || m_preview_background.IsOk()) return;
        if (!m_workbench_backdrop_shader) {
            auto shader = std::make_unique<GLShaderProgram>();
            if (!initialize_workbench_backdrop_shader(*shader)) return;
            m_workbench_backdrop_shader = std::move(shader);
            GLModel::Geometry triangle;
            triangle.format = {GLModel::Geometry::EPrimitiveType::Triangles, GLModel::Geometry::EVertexLayout::P2};
            triangle.add_vertex(Vec2f(-1.f, -1.f));
            triangle.add_vertex(Vec2f(3.f, -1.f));
            triangle.add_vertex(Vec2f(-1.f, 3.f));
            triangle.add_triangle(0, 1, 2);
            m_workbench_backdrop_geometry.init_from(std::move(triangle));
        }
        glsafe(::glDisable(GL_DEPTH_TEST));
        glsafe(::glDisable(GL_CULL_FACE));
        auto* shader = m_workbench_backdrop_shader.get();
        shader->start_using();
        shader->set_uniform("history_open", *m_workbench_backdrop);
        m_workbench_backdrop_geometry.render(shader);
        shader->stop_using();
    }

    void render_comparison_labels(int width, int height, int split_x, double pixel_scale)
    {
        const int top = int(std::lround(m_comparison_label_top * pixel_scale));
        if (top >= height || split_x >= width) return;

        glsafe(::glViewport(0, 0, width, height));
        glsafe(::glDisable(GL_DEPTH_TEST));
        glsafe(::glActiveTexture(GL_TEXTURE0));
        const int font_height = std::max(1, int(std::lround(m_canvas->FromDIP(16) * pixel_scale)));
        if (m_comparison_label_font_height != font_height) {
            wxFont font = wxGetApp().bold_font();
            font.SetPixelSize(wxSize(0, font_height));
            const std::array<wxString, 2> titles {_L("当前模型"), _L("原贴图")};
            for (size_t i = 0; i < titles.size(); ++i) {
                auto& label = m_comparison_label_textures[i];
                label.reset();
                label.generate_from_text_string(titles[i].ToUTF8().data(), font, *wxBLACK, wxColour(235, 235, 238));
            }
            m_comparison_label_font_height = font_height;
        }

        const std::array<int, 3> edges {0, split_x, width};
        const int margin = int(std::lround(m_canvas->FromDIP(8) * pixel_scale));
        const float clip_top = 1.f - 2.f * top / height;
        for (size_t i = 0; i < m_comparison_label_textures.size(); ++i) {
            const auto& label = m_comparison_label_textures[i];
            const int view_width = edges[i + 1] - edges[i];
            const int available_width = view_width - 2 * margin;
            if (!label.get_id() || available_width <= 0) continue;

            const int text_width = label.get_original_width(), text_height = label.m_original_height;
            const float scale = std::min(1.f, float(available_width) / text_width);
            const float center = 2.f * (edges[i] + view_width / 2.f) / width - 1.f;
            const float half_width = text_width * scale / width;
            const float clip_bottom = clip_top - 2.f * text_height * scale / height;
            // The text occupies the top left of the padded texture.
            const float u = float(text_width) / label.get_width();
            const float v = float(text_height) / label.get_height();
            GLTexture::render_sub_texture(label.get_id(), center - half_width, center + half_width,
                clip_bottom, clip_top, {{0.f, v}, {u, v}, {u, 0.f}, {0.f, 0.f}});
        }
    }

    // Only called from paint while the viewport's context is current.
    void present_resize_frame(const ModelPreviewFrameState::Frame& frame, const wxSize& pixels)
    {
        if (!m_resize_frame_valid || !m_has_model || !preview_frame_current(frame)) return;
        const auto extents = preview_frame_extents(
            wxSize(int(m_resize_frame_size[0]), int(m_resize_frame_size[1])), pixels);
        if (!extents || !wxGetApp().get_shader("flat_texture")) return;
        glsafe(::glBindFramebuffer(GL_FRAMEBUFFER, 0));
        glsafe(::glViewport(0, 0, pixels.x, pixels.y));
        glsafe(::glDisable(GL_SCISSOR_TEST));
        glsafe(::glDisable(GL_STENCIL_TEST));
        glsafe(::glDisable(GL_DEPTH_TEST));
        glsafe(::glDisable(GL_CULL_FACE));
        glsafe(::glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE));
        const wxColour background = m_preview_background.IsOk() ? m_preview_background :
            m_beauty_editing_active ? wxColour(32, 32, 37) :
            m_beauty_view ? wxColour(49, 49, 54) : wxGetApp().get_window_default_clr();
        glsafe(::glClearColor(background.Red() / 255.f, background.Green() / 255.f,
                             background.Blue() / 255.f, 1.f));
        glsafe(::glClear(GL_COLOR_BUFFER_BIT));
        render_workbench_backdrop();
        glsafe(::glActiveTexture(GL_TEXTURE0));
        // Framebuffer texture rows already run bottom to top.
        const GLTexture::Quad_UVs uvs {{0.f, 0.f}, {1.f, 0.f}, {1.f, 1.f}, {0.f, 1.f}};
        GLTexture::render_sub_texture(m_resize_frame_texture, -(*extents)[0], (*extents)[0],
                                     -(*extents)[1], (*extents)[1], uvs);
        if (preview_frame_current(frame))
            m_canvas->SwapBuffers();
        // This transition must neither complete a model waiter nor replace the
        // cached full frame. The already queued paint owns both operations.
    }

    void notify_presentation_frame(const ModelPreviewFrameState::Frame& frame, bool rendered)
    {
        if (!m_presentation_frame_observer || !m_has_model) return;
        const auto sequence = m_presentation_observer_sequence;
        const auto identity = m_model_sha256;
        wxWeakRef<ModelPreview3D> weak(this);
        CallAfter([weak, frame, sequence, identity, rendered] {
            if (!weak || sequence != weak->m_presentation_observer_sequence ||
                !weak->m_presentation_frame_observer || !weak->m_has_model ||
                identity != weak->m_model_sha256 || !weak->preview_frame_current(frame)) return;
            auto observer = weak->m_presentation_frame_observer;
            observer(rendered);
        });
    }

    void on_paint(wxPaintEvent&)
    {
        wxPaintDC dc(m_canvas);
        // Match the native Orca canvas: nested paints must not render or swap
        // the same context while a frame is already being submitted.
        if (viewport_layout_pending()) {
            if (!m_preview_frame.viewport_refresh_pending()) request_viewport_refresh();
            return;
        }
        if (m_in_paint) {
            m_canvas->Refresh(false);
            return;
        }
        const wxSize drawable_size = m_canvas->GetClientSize();
        const auto frame = m_preview_frame.begin(drawable_size, m_canvas->GetDPIScaleFactor());
        if (!preview_frame_current(frame)) return;
        const auto restore_generation = RedesignRestoreFrameObserver::begin_frame();
        m_in_paint = true;
        const Slic3r::ScopeGuard paint_guard([this] { m_in_paint = false; });
        const auto fail_frame = [this, &frame] {
            fail_model_installation_frame();
            notify_presentation_frame(frame, false);
        };
        const bool context_ok = m_context != nullptr && m_context->IsOK();
        const bool current_ok = context_ok && m_canvas->SetCurrent(*m_context);
        if (!m_paint_diagnostics_logged) {
            BOOST_LOG_TRIVIAL(info) << "AI model preview paint: has_model=" << m_has_model
                                    << ", context_ok=" << context_ok
                                    << ", current_ok=" << current_ok
                                    << ", shown=" << m_canvas->IsShownOnScreen();
            m_paint_diagnostics_logged = true;
        }
        if (!preview_frame_current(frame)) {
            request_viewport_refresh();
            return;
        }
        if (!current_ok || !wxGetApp().init_opengl()) {
            fail_frame();
            return;
        }

        int width = drawable_size.x;
        int height = drawable_size.y;
#if defined(__APPLE__)
        width = std::max(1, int(std::lround(width * frame.dpi_scale)));
        height = std::max(1, int(std::lround(height * frame.dpi_scale)));
#endif
        if (m_gpu_upload_pending) {
            const auto step = [this] {
                for (auto& model : m_models) if (model && !model->upload_step()) return false;
                for (auto* model : {m_current_appearance_model.get(), m_direct_original_model.get(), m_region_color_model.get(), m_manual_color_model.get()})
                    if (model && !model->upload_step()) return false;
                for (auto* texture : {m_texture_model.get(), m_current_appearance_texture_model.get(), m_direct_original_texture_model.get()})
                    if (texture && !texture->upload_step()) return false;
                return true;
            };
            const auto started = std::chrono::steady_clock::now();
            if (!m_gpu_upload_failed) {
                try { m_gpu_upload_pending = !step(); }
                catch (const std::exception& error) {
                    m_gpu_upload_failed = true;
                    BOOST_LOG_TRIVIAL(error) << "[UiUpload] failed: " << error.what();
                }
            }
            const double elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now()-started).count();
            if (elapsed > 50.) BOOST_LOG_TRIVIAL(info) << "[UiUpload] slow_driver_step_ms=" << elapsed;
            if (m_gpu_upload_driver_ms && !m_gpu_upload_failed) {
                *m_gpu_upload_driver_ms += elapsed;
                if (!m_gpu_upload_pending) {
                    BOOST_LOG_TRIVIAL(info) << "[UiUpload] completed driver_ms=" << *m_gpu_upload_driver_ms;
                    m_gpu_upload_driver_ms.reset();
                }
            }
            if (m_gpu_upload_pending) {
                present_resize_frame(frame, wxSize(width, height));
                if (m_gpu_upload_failed) fail_frame();
                else m_canvas->Refresh(false);
                return;
            }
        }
        if (!preview_frame_current(frame)) {
            request_viewport_refresh();
            return;
        }
        while (::glGetError() != GL_NO_ERROR) {}
        glsafe(::glBindFramebuffer(GL_FRAMEBUFFER, 0));
        glsafe(::glDisable(GL_SCISSOR_TEST));
        glsafe(::glDisable(GL_BLEND));
        glsafe(::glDisable(GL_STENCIL_TEST));
        glsafe(::glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE));
        glsafe(::glDepthMask(GL_TRUE));
        glsafe(::glDepthFunc(GL_LESS));
        glsafe(::glViewport(0, 0, width, height));
        const wxColour background = m_preview_background.IsOk() ? m_preview_background :
            m_beauty_editing_active ? wxColour(32, 32, 37) :
            m_beauty_view ? wxColour(49, 49, 54) : wxGetApp().get_window_default_clr();
        glsafe(::glClearColor(background.Red() / 255.0f, background.Green() / 255.0f, background.Blue() / 255.0f, 1.0f));
        glsafe(::glClearDepth(1.0));
        glsafe(::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
        render_workbench_backdrop();

        int comparison_split_x = 0;
        bool navigation_animating = false;
        if (m_beauty_view && m_has_model && (!m_navigator || !m_navigator->has_surface())) {
            if (!m_navigator) m_navigator = std::make_unique<WorkbenchViewNavigator>();
            auto rotation = view_rotation();
            navigation_animating = m_navigator->begin(rotation, drawable_size, frame.dpi_scale, true,
                !m_workbench_input_locked && !m_drawing_selection && !m_dragging);
            if (navigation_animating) {
                set_auto_rotation(false);
                invalidate_beauty_paint_view();
                m_camera_rotation.set(rotation);
            }
        }
        if (m_has_model) {
            if (!m_color_shader) {
                m_color_shader = std::make_unique<GLShaderProgram>();
                if (!initialize_model_color_shader(*m_color_shader)) {
                    BOOST_LOG_TRIVIAL(error) << "AI model vertex-color shader could not be initialized";
                    m_color_shader.reset();
                    fail_frame();
                }
            }
            GLShaderProgram* shader = m_color_shader.get();
            if (shader != nullptr) {
                glsafe(::glEnable(GL_DEPTH_TEST));
                glsafe(::glDisable(GL_CULL_FACE));
                const auto round_base = m_round_base_preview.layout(m_geometry_id, m_bounds);
                const auto& bounds = round_base ? round_base->bounds : m_bounds;
                const double radius = std::max(0.001, 0.5 * bounds.size().norm());
                const double near_z = 0.01 * radius;
                const double far_z = 8.0 * radius;
                const Vec3d center = bounds.center();
                const Transform3d view_model =
                    Geometry::translation_transform(Vec3d(m_pan_x * radius, m_pan_y * radius, -3.0 * radius)) *
                    view_rotation() *
                    Geometry::translation_transform(-center);
                const Matrix3d normal_matrix = view_model.matrix().block(0, 0, 3, 3).inverse().transpose();
                if (round_base && m_round_base_model) {
                    const auto color = m_round_base_material_color.value_or(!m_trial_palette.empty()
                        ? m_trial_palette.front() : PreviewPalette::Color {0.72f, 0.72f, 0.74f});
                    m_round_base_model->set_color(ColorRGBA(color[0], color[1], color[2], 1.0f));
                }
                if (m_beauty_view && m_workbench_grid_visible) {
                    if (!m_workbench_grid || m_workbench_grid_geometry != m_geometry_id) {
                        GLModel::Geometry grid;
                        grid.format = {GLModel::Geometry::EPrimitiveType::Lines, GLModel::Geometry::EVertexLayout::P3N3};
                        const double grid_radius = std::max(0.001, 0.5 * m_bounds.size().norm());
                        const float extent = float(grid_radius * 1.8);
                        const float z = m_bounds.min.z() - float(grid_radius * 0.01);
                        for (unsigned int i = 0; i <= 18; ++i) {
                            const float offset = -extent + 2.f * extent * float(i) / 18.f;
                            const unsigned int base = unsigned(grid.vertices_count());
                            grid.add_vertex(Vec3f(float(center.x()) - extent, float(center.y()) + offset, z), Vec3f(0, 0, 1));
                            grid.add_vertex(Vec3f(float(center.x()) + extent, float(center.y()) + offset, z), Vec3f(0, 0, 1));
                            grid.add_vertex(Vec3f(float(center.x()) + offset, float(center.y()) - extent, z), Vec3f(0, 0, 1));
                            grid.add_vertex(Vec3f(float(center.x()) + offset, float(center.y()) + extent, z), Vec3f(0, 0, 1));
                            grid.add_line(base, base + 1); grid.add_line(base + 2, base + 3);
                        }
                        m_workbench_grid = std::make_unique<GLModel>();
                        m_workbench_grid->init_from(std::move(grid));
                        m_workbench_grid->set_color(ColorRGBA(0.30f, 0.30f, 0.32f, 1.f));
                        m_workbench_grid_geometry = m_geometry_id;
                    }
                }

                const bool comparing = m_original_comparison && m_has_source_appearance;
                const int current_width = comparing ? std::max(1, width / 2) : width;
                const int source_width = std::max(1, width - current_width);
                const auto projection_for = [&](int viewport_width) {
                    const double aspect = double(std::max(1, viewport_width)) / double(height);
                    const double half_height = fitted_half_height(bounds, viewport_width, height);
                    const double half_width = half_height * aspect;
                    Transform3d projection = Transform3d::Identity();
                    projection.matrix().setZero();
                    projection.matrix()(0, 0) = 1.0 / half_width;
                    projection.matrix()(1, 1) = 1.0 / half_height;
                    projection.matrix()(2, 2) = -2.0 / (far_z - near_z);
                    projection.matrix()(2, 3) = -(far_z + near_z) / (far_z - near_z);
                    projection.matrix()(3, 3) = 1.0;
                    return projection;
                };
                const auto render_view = [&](int x, int viewport_width, bool source_view) {
                    glsafe(::glViewport(x, 0, viewport_width, height));
                    shader->set_uniform("view_model_matrix", view_model);
                    shader->set_uniform("projection_matrix", projection_for(viewport_width));
                    shader->set_uniform("view_normal_matrix", normal_matrix);
                    shader->set_uniform("preview_normals", false);
                    shader->set_uniform("preview_material", false);
                    const bool overview = m_beauty_view && !m_beauty_editing_active;
                    const bool lighting = overview ? m_workbench_lighting :
                        m_beauty_view ? m_beauty_lighting : m_color_trial->lighting();
                    if (m_beauty_view && m_workbench_grid_visible && m_workbench_grid) {
                        shader->set_uniform("use_uniform_color", true);
                        shader->set_uniform("preview_texture_enabled", false);
                        shader->set_uniform("preview_color_count", 0);
                        shader->set_uniform("preview_lighting", false);
                        shader->set_uniform("beauty_unlit", true);
                        shader->set_uniform("gray_view", false);
                        m_workbench_grid->render(shader);
                    }

                    if (!source_view && round_base && m_round_base_model) {
                        const Transform3d base_view = view_model * round_base->base_transform;
                        shader->set_uniform("view_model_matrix", base_view);
                        shader->set_uniform("view_normal_matrix",
                            Matrix3d(base_view.matrix().block(0, 0, 3, 3).inverse().transpose()));
                        shader->set_uniform("use_uniform_color", true);
                        shader->set_uniform("preview_texture_enabled", false);
                        shader->set_uniform("preview_unlit_overlay", false);
                        shader->set_uniform("preview_boundary_stroke", false);
                        shader->set_uniform("preview_color_count", 0);
                        shader->set_uniform("preview_lighting", lighting);
                        shader->set_uniform("beauty_unlit", m_beauty_view && !lighting);
                        shader->set_uniform("gray_view", false);
                        shader->set_uniform("exact_surface_colors", false);
                        m_round_base_model->render(shader);
                    }

                    const Transform3d body_view = !source_view && round_base
                        ? view_model * round_base->body_transform : view_model;
                    shader->set_uniform("view_model_matrix", body_view);
                    shader->set_uniform("view_normal_matrix",
                        Matrix3d(body_view.matrix().block(0, 0, 3, 3).inverse().transpose()));

                    const auto shading = overview && !source_view ? m_workbench_shading : WorkbenchShading::Palette;
                    const bool gray_view = !source_view && (m_gray_view || shading == WorkbenchShading::White);
                    const bool normals = shading == WorkbenchShading::Normals;
                    const bool material = shading == WorkbenchShading::Material;
                    const bool diagnostic = gray_view || normals;
                    const bool wireframe = !source_view && m_wireframe_view && !m_beauty_editing_active;
                    shader->set_uniform("use_uniform_color", false);
                    shader->set_uniform("preview_texture_enabled", false);
                    shader->set_uniform("preview_unlit_overlay", false);
                    shader->set_uniform("preview_boundary_stroke", false);
                    shader->set_uniform("exact_surface_colors", !source_view && m_exact_surface_display);
                    shader->set_uniform("gray_view", gray_view);
                    shader->set_uniform("preview_lighting", lighting);
                    shader->set_uniform("beauty_unlit", m_beauty_view && !lighting);
                    shader->set_uniform("preview_normals", normals);
                    shader->set_uniform("preview_material", material);
                    shader->set_uniform("preview_lightness_weight", PreviewPalette::lightness_weight);
                    const int palette_count = !source_view && m_color_trial_enabled && !diagnostic
                        ? int(m_trial_palette.size()) : 0;
                    shader->set_uniform("preview_color_count", palette_count);
                    if (palette_count > 0) for (size_t i = 0; i < m_trial_palette.size(); ++i) {
                        shader->set_uniform(("preview_rgb[" + std::to_string(i) + "]").c_str(), m_trial_palette[i]);
                        shader->set_uniform(("preview_lab[" + std::to_string(i) + "]").c_str(),
                                            PreviewPalette::to_lab(m_color_trial->mapping_colors()[i]));
                    }

                    const bool pure_separation = !source_view && m_color_trial_enabled && !diagnostic && !lighting;
                    const bool restore_dither = pure_separation && ::glIsEnabled(GL_DITHER);
                    if (pure_separation) glsafe(::glDisable(GL_DITHER));
                    GLint polygon_mode[2] = {GL_FILL, GL_FILL};
                    ::glGetIntegerv(GL_POLYGON_MODE, polygon_mode);
                    if (wireframe)
                        glsafe(::glPolygonMode(GL_FRONT_AND_BACK, GL_LINE));
                    if (source_view) {
                        if (m_direct_original_reuses_current) {
                            if (m_texture_model) m_texture_model->render(shader, body_view);
                            else for (const std::unique_ptr<GLModel>& model : m_models) model->render(shader);
                        } else if (m_direct_original_texture_model) {
                            m_direct_original_texture_model->render(shader, body_view);
                        } else if (m_direct_original_model) {
                            m_direct_original_model->render(shader);
                        }
                    } else if (m_semantic_ready && m_semantic_model && !diagnostic &&
                               (honor_suite_v2_appearance_active() || (m_leaf_editing &&
                                (!m_manual_leaf_colors.empty() || !m_manual_cell_colors.empty())))) {
                        m_semantic_model->render(shader);
                    } else if (!m_color_trial_enabled && m_current_appearance_model && !diagnostic && !m_exact_surface_display) {
                        if (m_current_appearance_texture_model)
                            m_current_appearance_texture_model->render(shader, body_view);
                        else
                            m_current_appearance_model->render(shader);
                    } else if (m_texture_model && !diagnostic && !m_exact_surface_display) {
                        m_texture_model->render(shader, body_view);
                    } else {
                        for (const std::unique_ptr<GLModel>& model : m_models) model->render(shader);
                    }
                    const bool regions = !source_view && !diagnostic && region_colors_active();
                    const bool draft = !source_view && !diagnostic && !m_color_trial_enabled &&
                        m_external_filament_model && m_external_filament_geometry == m_geometry_id;
                    if (regions || draft || (!source_view && (m_honor_mix_model || m_manual_color_model) && !diagnostic)) {
                        shader->set_uniform("preview_texture_enabled", false);
                        GLint depth_func = GL_LESS;
                        glsafe(::glGetIntegerv(GL_DEPTH_FUNC, &depth_func));
                        glsafe(::glDepthFunc(GL_LEQUAL));
                        if (regions) m_region_color_model->render(shader);
                        if (draft) m_external_filament_model->render(shader);
                        if (m_honor_mix_model) m_honor_mix_model->render(shader);
                        if (m_manual_color_model) m_manual_color_model->render(shader);
                        glsafe(::glDepthFunc(depth_func));
                    }
                    if (wireframe)
                        glsafe(::glPolygonMode(GL_FRONT_AND_BACK, polygon_mode[0]));
                    shader->set_uniform("preview_normals", false);
                    shader->set_uniform("preview_material", false);
                    if (!source_view && m_beauty_editing_active && !diagnostic)
                        render_beauty_surface_paint(shader);
                    if (restore_dither) glsafe(::glEnable(GL_DITHER));

                    if (!source_view && !m_beauty_manual_overlay && (!m_beauty_view || m_beauty_editing_active) &&
                        (m_selection_model || m_protection_model) && m_selection_enabled &&
                        m_selection_overlay_visible && !m_selection_preview_suppressed) {
                        shader->set_uniform("gray_view", false);
                        shader->set_uniform("use_uniform_color", true);
                        shader->set_uniform("preview_color_count", 0);
                        glsafe(::glEnable(GL_POLYGON_OFFSET_FILL));
                        glsafe(::glPolygonOffset(-1.0f, -1.0f));
                        if (m_selection_model) m_selection_model->render(shader);
                        if (m_protection_model) m_protection_model->render(shader);
                        glsafe(::glDisable(GL_POLYGON_OFFSET_FILL));
                    }
                    if (!source_view && m_beauty_view && m_beauty_editing_active && !m_beauty_manual_overlay &&
                        m_partition_model && !m_selection_preview_suppressed) {
                        shader->set_uniform("gray_view", false);
                        shader->set_uniform("use_uniform_color", true);
                        shader->set_uniform("preview_color_count", 0);
                        shader->set_uniform("preview_lighting", false);
                        m_partition_model->render(shader);
                    }
                    if (!source_view && !m_beauty_manual_overlay && m_workbench_issue_model) {
                        shader->set_uniform("gray_view", false);
                        shader->set_uniform("use_uniform_color", true);
                        shader->set_uniform("preview_color_count", 0);
                        shader->set_uniform("preview_texture_enabled", false);
                        shader->set_uniform("preview_unlit_overlay", true);
                        glsafe(::glEnable(GL_POLYGON_OFFSET_FILL));
                        glsafe(::glPolygonOffset(-1.0f, -1.0f));
                        m_workbench_issue_model->render(shader);
                        glsafe(::glDisable(GL_POLYGON_OFFSET_FILL));
                    }
                };

                shader->start_using();
                render_view(0, current_width, false);
                if (comparing) render_view(current_width, source_width, true);
                if (!m_render_diagnostics_logged || m_render_diagnostics_size != wxSize(width,height) ||
                    m_render_diagnostics_zoom != m_zoom) {
                    const GLenum error = ::glGetError();
                    GLint viewport[4]{};
                    ::glGetIntegerv(GL_VIEWPORT,viewport);
                    BOOST_LOG_TRIVIAL(info) << "AI model preview render: groups=" << m_models.size()
                                            << ", viewport=" << width << "x" << height
                                            << ", shader=" << shader->get_id()
                                            << ", gl_error=" << error
                                            << ", client=" << drawable_size.x << "x" << drawable_size.y
                                            << ", dpi=" << m_canvas->GetDPIScaleFactor()
                                            << ", content_scale=" << m_canvas->GetContentScaleFactor()
                                            << ", gl_viewport=" << viewport[2] << "x" << viewport[3]
                                            << ", comparison=" << comparing
                                            << ", round_base=" << bool(round_base)
                                            << ", zoom=" << m_zoom;
                    m_render_diagnostics_logged = true;
                    m_render_diagnostics_size = wxSize(width,height);
                    m_render_diagnostics_zoom = m_zoom;
                }
                shader->stop_using();
                glsafe(::glDisable(GL_DEPTH_TEST));
                if (m_drawing_selection && !m_stroke.empty() && m_beauty_paint_entry &&
                    beauty_color_stroke(m_selection_gesture)) {
                    glsafe(::glViewport(0, 0, current_width, height));
                    render_beauty_paint_feedback(shader);
                } else if (m_drawing_selection && !m_stroke.empty()) {
                    glsafe(::glViewport(0, 0, current_width, height));
                    GLModel::Geometry line;
                    line.format = {GLModel::Geometry::EPrimitiveType::Lines, GLModel::Geometry::EVertexLayout::P3N3};
                    const double cw = edit_view_width(), ch = std::max(1, m_canvas->GetClientSize().y);
                    auto add_point = [&](const Vec2d& p) {
                        line.add_vertex(Vec3f(float(2*p.x()/cw-1), float(1-2*p.y()/ch), 0), Vec3f(0, 0, 1));
                    };
                    const auto outline = selection_outline();
                    for (const auto& p : outline) add_point(p);
                    for (unsigned int i = 1; i < outline.size(); ++i) line.add_line(i-1, i);
                    if (lasso_gesture(m_selection_gesture) && outline.size() > 2)
                        line.add_line(unsigned(outline.size()-1), 0);
                    else {
                        const unsigned int base = unsigned(line.vertices_count());
                        for (unsigned int i = 0; i < 32; ++i) {
                            const double a = i * 6.283185307179586 / 32;
                            add_point(m_stroke.back() + m_brush_radius * Vec2d(std::cos(a), std::sin(a)));
                        }
                        for (unsigned int i = 0; i < 32; ++i) line.add_line(base+i, base+(i+1)%32);
                    }
                    if (!line.is_empty()) {
                        GLModel feedback; feedback.init_from(std::move(line));
                        feedback.set_color(m_selection_gesture == SelectionGesture::Protect
                            ? ColorRGBA(0.3f,0.5f,0.95f,1) : ColorRGBA(1,0.55f,0,1));
                        shader->start_using();
                        shader->set_uniform("view_model_matrix", Transform3d::Identity());
                        shader->set_uniform("projection_matrix", Transform3d::Identity());
                        shader->set_uniform("use_uniform_color", true);
                        shader->set_uniform("preview_color_count", 0);
                        shader->set_uniform("preview_lighting", false);
                        feedback.render(shader); shader->stop_using();
                    }
                }
                if (comparing) {
                    glsafe(::glViewport(0, 0, width, height));
                    if (!m_comparison_divider) {
                        GLModel::Geometry divider;
                        divider.format = {GLModel::Geometry::EPrimitiveType::Lines, GLModel::Geometry::EVertexLayout::P3N3};
                        divider.add_vertex(Vec3f(0.f, -1.f, 0.f), Vec3f(0, 0, 1));
                        divider.add_vertex(Vec3f(0.f, 1.f, 0.f), Vec3f(0, 0, 1));
                        divider.add_line(0, 1);
                        m_comparison_divider = std::make_unique<GLModel>();
                        m_comparison_divider->init_from(std::move(divider));
                        m_comparison_divider->set_color(ColorRGBA(0.48f, 0.48f, 0.52f, 1.f));
                    }
                    shader->start_using();
                    shader->set_uniform("view_model_matrix", Transform3d::Identity());
                    shader->set_uniform("projection_matrix", Transform3d::Identity());
                    shader->set_uniform("use_uniform_color", true);
                    shader->set_uniform("preview_texture_enabled", false);
                    shader->set_uniform("preview_color_count", 0);
                    shader->set_uniform("preview_lighting", false);
                    shader->set_uniform("gray_view", false);
                    m_comparison_divider->render(shader);
                    shader->stop_using();
                    comparison_split_x = current_width;
                }
            } else if (!m_render_diagnostics_logged) {
                BOOST_LOG_TRIVIAL(error) << "AI model preview render: vertex-color shader is unavailable";
                m_render_diagnostics_logged = true;
            }
        }
        if (m_beauty_view && m_has_model && m_navigator && !m_navigator->has_surface()) m_navigator->render();
        bool resize_frame_captured = false;
        if (m_has_model && m_color_shader) {
            glsafe(::glReadBuffer(GL_BACK));
            GLTexture::copy_from_framebuffer(m_resize_frame_texture, m_resize_frame_size,
                                           unsigned(width), unsigned(height), GL_LINEAR);
            resize_frame_captured = ::glGetError() == GL_NO_ERROR;
        }
        // Place titles at the current viewport size, outside the resize frame cache.
        if (comparison_split_x > 0)
            render_comparison_labels(width, height, comparison_split_x, double(height) / drawable_size.y);
        // Native messages may change visibility or size while GL work finishes.
        // A rejected capture must not become the next resize transition.
        if (!preview_frame_current(frame)) {
            m_resize_frame_valid = false;
            request_viewport_refresh();
            return;
        }
        const bool frame_submitted = m_canvas->SwapBuffers();
        m_resize_frame_valid = frame_submitted && resize_frame_captured;
        if (!preview_frame_current(frame)) {
            m_resize_frame_valid = false;
            request_viewport_refresh();
            return;
        }
        // Reuse the complete GPU frame beneath the navigation surface. Native
        // GL children are opaque, so clearing that surface alone masks a zoomed
        // model with a rectangle even when the navigator itself is transparent.
        if (m_navigator) m_navigator->set_preview_frame(m_resize_frame_valid ? m_resize_frame_texture : 0, m_canvas);
        bool navigation_submitted;
        try {
            navigation_submitted = !m_navigator || m_navigator->present_surface(
                m_beauty_view && m_has_model, !m_workbench_input_locked && !m_drawing_selection && !m_dragging);
        } catch (const std::exception& failure) {
            BOOST_LOG_TRIVIAL(error) << "Model installation navigation frame failed: " << failure.what();
            if (m_context && preview_frame_current(frame)) m_canvas->SetCurrent(*m_context);
            fail_frame();
            return;
        }
        if (!preview_frame_current(frame)) {
            request_viewport_refresh();
            return;
        }
        if (m_context) m_canvas->SetCurrent(*m_context);
        const bool frame_failed = !frame_submitted || (m_navigator && m_navigator->presentation_failed());
        if (frame_failed) fail_frame();
        if (frame_submitted && navigation_submitted && m_has_model && m_color_shader &&
            !m_gpu_upload_pending && !m_gpu_upload_failed && m_installation_frame_completion.pending()) {
            const auto token = m_installation_frame_completion.token();
            const auto identity = m_model_sha256;
            wxWeakRef<ModelPreview3D> weak(this);
            CallAfter([weak, frame, token, identity] {
                if (!weak) return;
                const bool current = weak->preview_frame_current(frame);
                const bool uploaded = weak->m_has_model && weak->m_color_shader &&
                    !weak->m_gpu_upload_pending && !weak->m_gpu_upload_failed;
                weak->m_installation_frame_completion.complete(token, weak->m_model_sha256, true,
                    current && identity == weak->m_model_sha256, uploaded);
                if (!current && weak->m_canvas->IsShownOnScreen()) weak->m_canvas->Refresh(false);
            });
        }
        if (frame_submitted && navigation_submitted && m_overlay_frame_completion.pending()) {
            const auto token = m_overlay_frame_completion.token();
            wxWeakRef<ModelPreview3D> weak(this);
            CallAfter([weak, frame, token] {
                if (!weak || !weak->preview_frame_current(frame)) return;
                weak->m_overlay_frame_completion.complete(token);
            });
        }
        if (!frame_failed && navigation_submitted && !m_gpu_upload_pending && !m_gpu_upload_failed &&
            (!m_has_model || m_color_shader)) {
            RedesignRestoreFrameObserver::submitted(restore_generation, *m_canvas);
            if (m_color_shader) notify_presentation_frame(frame, true);
        }
        if (frame_submitted && navigation_submitted && m_has_model && m_color_shader &&
            !m_gpu_upload_pending && !m_gpu_upload_failed && m_diagnostic_frame_observer) {
            const auto sequence = m_diagnostic_frame_sequence;
            const auto identity = m_model_sha256;
            wxWeakRef<ModelPreview3D> weak(this);
            CallAfter([weak, frame, sequence, identity] {
                if (!weak || sequence != weak->m_diagnostic_frame_sequence ||
                    !weak->m_diagnostic_frame_observer || identity != weak->m_model_sha256 ||
                    !weak->m_has_model || weak->m_gpu_upload_pending || weak->m_gpu_upload_failed) return;
                if (!weak->preview_frame_current(frame)) return;
                auto observer = std::move(weak->m_diagnostic_frame_observer);
                ++weak->m_diagnostic_frame_sequence;
                observer();
            });
        }
        if (frame_submitted && navigation_submitted && m_has_model && m_color_shader &&
            !m_gpu_upload_pending && !m_gpu_upload_failed && !m_pending_library_thumbnail_sha.empty()) {
            // The page commit and first-frame observers run before this work.
            auto sha = std::exchange(m_pending_library_thumbnail_sha, {});
            wxWeakRef<ModelPreview3D> weak(this);
            CallAfter([weak, frame, sha = std::move(sha), path = m_model_path] {
                if (!weak || weak->m_model_path != path || weak->m_model_sha256 != sha ||
                    weak->m_gpu_upload_pending || !weak->m_context) return;
                if (!weak->preview_frame_current(frame)) {
                    if (weak->m_pending_library_thumbnail_sha.empty()) weak->m_pending_library_thumbnail_sha = sha;
                    weak->m_canvas->Refresh(false);
                    return;
                }
                if (!weak->m_canvas->SetCurrent(*weak->m_context)) return;
                weak->cache_library_model_thumbnail(sha);
            });
        }
        if (navigation_animating || !navigation_submitted) m_canvas->Refresh(false);
        if (frame_submitted && m_after_preview_frame) {
            const auto sequence = m_after_preview_sequence;
            wxWeakRef<ModelPreview3D> weak(this);
            CallAfter([weak, frame, sequence] {
                if (!weak || sequence != weak->m_after_preview_sequence || !weak->m_after_preview_frame) return;
                if (!weak->preview_frame_current(frame)) {
                    // Keep this waiter until a complete frame at the latest
                    // size is presented; a resize must not lose completion.
                    weak->m_canvas->Refresh(false);
                    return;
                }
                auto completed = std::move(weak->m_after_preview_frame);
                ++weak->m_after_preview_sequence;
                completed();
            });
        }
        if (m_trial_toggle_started) {
            BOOST_LOG_TRIVIAL(info) << "AI color trial frame submitted: enabled=" << m_color_trial_enabled
                << ", elapsed_ms=" << std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - *m_trial_toggle_started).count();
            m_trial_toggle_started.reset();
        }
    }

    boost::filesystem::path m_library_thumbnail_root;
    std::string m_pending_library_thumbnail_sha;
    std::function<void()> m_library_thumbnail_published;
    wxGLCanvas* m_canvas {nullptr};
    ModelPreviewFrameState m_preview_frame;
    unsigned int m_resize_frame_texture {0};
    bool m_gpu_upload_pending {false}, m_gpu_upload_failed {false};
    std::optional<double> m_gpu_upload_driver_ms;
    std::array<unsigned int, 2> m_resize_frame_size {0, 0};
    bool m_resize_frame_valid {false};
    std::uint64_t m_after_preview_sequence {0};
    std::function<void(bool)> m_presentation_frame_observer;
    ModelPreviewOverlayCompletion m_overlay_frame_completion;
    ModelPreviewInstallationCompletion m_installation_frame_completion;
    std::uint64_t m_presentation_observer_sequence {0};
    std::function<void()> m_diagnostic_frame_observer;
    std::uint64_t m_diagnostic_frame_sequence {0};
    int m_comparison_label_top {0};
    int m_comparison_label_font_height {0};
    std::array<GLTexture, 2> m_comparison_label_textures;
    bool m_retain_surface_attributes {false};
    const InitialView m_initial_view;
    bool m_history_rollback_retained {false};
    bool m_exact_surface_display {false};
    std::vector<float> m_surface_vertices;
    std::vector<Vec2f> m_original_surface_colors;
    wxSplitterWindow* m_splitter {nullptr};
    wxPanel* m_preview_host {nullptr};
    wxScrolledWindow* m_controls_scroll {nullptr};
    int m_saved_splitter_sash {360};
    void update_semantic_coloring();
    void finish_semantic_coloring();
    void rebuild_semantic_preview_from_cached_result();
    bool rebuild_semantic_preview_from_color_blocks();
    bool reject_honor_suite_application(const wxString& reason);
    bool fallback_honor_people_suite(const wxString& reason);
    void publish_honor_suite_semantic_progress(bool active, int progress,
        const wxString& message, const std::string& request_context = {},
        const std::string& geometry_id = {})
    {
        if (!m_honor_suite_semantic_progress) return;
        const std::string& context = request_context.empty()
            ? m_semantic_submission_context : request_context;
        if (context.empty()) return;
        const std::string& geometry = geometry_id.empty()
            ? m_semantic_submission_geometry : geometry_id;
        m_honor_suite_semantic_progress({active, std::clamp(progress, 0, 100),
            geometry, context, message});
    }
    wxTimer m_semantic_timer;
    std::unique_ptr<ModelSemanticColoring> m_semantic_controller;
    std::function<void(bool)> m_semantic_completion;
    std::function<void(const HonorSuiteSemanticPresentation&)> m_honor_suite_semantic_progress;
    std::function<void(bool)> m_honor_suite_application_complete;
    std::shared_ptr<PortraitOptimizationTask> m_portrait_progress;
    std::function<void()> m_portrait_input_changed, m_after_preview_frame;
    std::function<void(bool)> m_auto_rotation_changed;
    std::shared_ptr<const AI::SemanticColoring::MeshSnapshot> m_semantic_source;
    Presentation::TaskScope m_honor_mix_tasks;
    std::shared_ptr<const HonorSuiteMix> m_honor_mix, m_applied_honor_mix;
    std::unique_ptr<GLModel> m_honor_mix_model;
    std::unique_ptr<GLModel> m_external_filament_model;
    std::string m_external_filament_geometry;
    std::vector<uint8_t> m_external_filament_faces;
    std::vector<PreviewPalette::Color> m_external_filament_colors;
    wxString m_honor_mix_notice;
    bool m_honor_mix_busy {false};
    std::shared_ptr<const PortraitShapeDetails> m_portrait_shapes;
    std::shared_ptr<AI::BeautyLeafEditing> m_leaf_editing;
    std::map<AI::BeautyLeafKey,AI::SemanticColoring::Color> m_manual_leaf_colors;
    std::map<std::string,AI::SemanticColoring::Color> m_manual_cell_colors;
    nlohmann::json m_pending_leaf_edits;
    uint64_t m_leaf_edit_revision{0};
    uint64_t m_semantic_submission_edit_revision{0};
    FaceColorOverrides m_semantic_submission_manual;
    bool m_semantic_submission_unlocked{false};
    std::string m_semantic_submission_context;
    std::string m_semantic_submission_geometry;
    bool m_shapes_unlocked {false};
    std::shared_ptr<const AI::SemanticColoring::Analysis> m_semantic_analysis;
    std::shared_ptr<const SemanticRegionEvidence> m_region_evidence;
    std::string m_region_runtime_identity, m_region_evidence_error;
    std::shared_ptr<const SecondaryRegionEvidence> m_secondary_region_evidence;
    std::string m_secondary_region_evidence_error;
    size_t m_semantic_selection_protected {0}, m_semantic_selection_low_confidence {0};
    std::unique_ptr<GLModel> m_semantic_model;
    std::shared_ptr<const PortraitColorBlocks::Result> m_color_blocks;
    std::shared_ptr<const NativePortrait::NativePortraitPartition> m_native_portrait_partition;
    nlohmann::json m_native_workbench_partition_reference;
    std::shared_ptr<const NativeWorkbenchCheckpoint> m_native_workbench_checkpoint;
    std::optional<uint32_t> m_selected_color_block;
    bool m_semantic_ready {false};
    bool m_person_detected {false};
    wxString m_semantic_error;
    FaceColorOverrides m_automatic_face_colors;
    SubfaceColorOverrides m_automatic_subface_colors;
    FaceColorOverrides m_saved_semantic_faces;
    SubfaceColorOverrides m_saved_semantic_subfaces;
    bool m_suppress_semantic_change {false};
    bool m_restoring_printer_input {false};
    bool m_project_color_sync_suspended {false};
    ModelPreviewColorControls* m_color_trial {nullptr};
    std::vector<PreviewPalette::Color> m_trial_palette;
    std::shared_ptr<const PreviewPalette::Histogram> m_trial_histogram;
    bool m_color_trial_enabled {false};
    bool m_beauty_view {false};
    bool m_beauty_editing_active {false};
    bool m_beauty_manual_overlay {false};
    wxColour m_preview_background;
    std::optional<bool> m_workbench_backdrop;
    std::unique_ptr<GLShaderProgram> m_workbench_backdrop_shader;
    GLModel m_workbench_backdrop_geometry;
    bool m_workbench_grid_visible {true};
    WorkbenchShading m_workbench_shading {WorkbenchShading::Palette};
    bool m_workbench_lighting {true};
    std::unique_ptr<GLModel> m_workbench_grid;
    std::string m_workbench_grid_geometry;
    WorkbenchRoundBasePreviewState m_round_base_preview;
    std::unique_ptr<GLModel> m_round_base_model;
    std::optional<PreviewPalette::Color> m_round_base_material_color;
    std::uint64_t m_color_trial_revision {0};
    bool m_beauty_lighting {true};
    bool m_original_comparison {false};
    bool m_external_workbench {false};
    bool m_has_source_appearance {false};
    std::unique_ptr<GLModel> m_comparison_divider;
    bool m_gray_view {false};
    bool m_wireframe_view {false};
    wxTimer m_rotation_timer;
    std::chrono::steady_clock::time_point m_rotation_tick;
    double m_pan_x {0.0}, m_pan_y {0.0};
    std::optional<std::chrono::steady_clock::time_point> m_trial_toggle_started;
    wxGLContext* m_context {nullptr};
    std::vector<std::unique_ptr<GLModel>> m_models;
    std::unique_ptr<ModelPreviewTexture> m_texture_model;
    std::unique_ptr<GLModel> m_current_appearance_model;
    std::unique_ptr<ModelPreviewTexture> m_current_appearance_texture_model;
    std::unique_ptr<GLModel> m_direct_original_model;
    std::unique_ptr<ModelPreviewTexture> m_direct_original_texture_model;
    bool m_direct_original_reuses_current {false};
    std::unique_ptr<GLModel> m_selection_model;
    std::unique_ptr<GLModel> m_workbench_issue_model;
    void refresh_region_colors();
    void refresh_region_color_inputs();
    bool region_colors_active() const;
    std::shared_ptr<const WorkbenchRegionColors> m_region_colors;
    std::unique_ptr<GLModel> m_region_color_model;
    std::unique_ptr<GLModel> m_manual_color_model;
    std::vector<Vec3f> m_manual_corner_normals;
    std::function<void(const std::vector<size_t>&, bool)> m_paint_commit;
    struct BeautyPaintInput;
    std::shared_ptr<BeautyPaintInput> m_beauty_paint_input;
    bool m_baked_surface_paint {false};
    std::optional<AI::ModelMatchedColors> m_beauty_paint_entry;
    std::optional<size_t> m_beauty_paint_slot;
    std::function<void(size_t)> m_eyedropper;
    std::function<void(BeautyPaintRestore, BeautyPaintRestore)> m_beauty_paint_history_commit;
    bool ensure_beauty_surface_paint();
    bool begin_beauty_paint_drag();
    void advance_beauty_paint_drag();
    void commit_beauty_paint_drag();
    void cancel_beauty_paint_drag();
    void invalidate_beauty_paint_view();
    void sample_beauty_surface(const Vec3d& origin, const Vec3d& direction,
                               const std::optional<WorkbenchRoundBaseLayout>& base);
    void render_beauty_surface_paint(GLShaderProgram* shader);
    void render_beauty_paint_feedback(GLShaderProgram* shader);
    std::function<void(bool)> m_beauty_history;
    std::unique_ptr<GLModel> m_protection_model;
    std::unique_ptr<GLModel> m_partition_model;
    std::function<void(size_t)> m_beauty_pick;
    std::unique_ptr<GLShaderProgram> m_color_shader;
    std::shared_ptr<AI::VertexColorRegionEditor> m_region_editor = std::make_shared<AI::VertexColorRegionEditor>();
    wxStaticText* m_region_prepare_status {nullptr};
    wxTimer m_region_prepare_timer;
    std::thread m_region_prepare_worker;
    std::shared_ptr<RegionPreparation> m_region_preparation;
    uint64_t m_region_generation {0};
    bool m_region_prepare_failed {false};
    std::function<void()> m_deferred_selection;
    indexed_triangle_set m_pending_mesh;
    std::vector<RGBA> m_pending_vertex_colors;
    std::unique_ptr<CachedPreview> m_cached_preview;
    boost::filesystem::path m_model_path;
    std::string m_model_sha256;
    FileStamp m_model_stamp;
    size_t m_triangle_count {0};
    size_t m_vertex_count {0};
    size_t m_color_count {0};
    bool m_restored_persisted_color_trial {false};
    std::optional<std::vector<PreviewPalette::Color>> m_history_colors;
    std::shared_ptr<const ModelHistoryScene> m_history_scene;
    std::optional<ModelPreviewColorControls::State> m_retained_history_palette;
    OriginalAppearanceReference m_original_appearance;
    std::string m_original_appearance_error;
    std::string m_original_comparison_error;
    std::string m_direct_original_sha256;
    std::string m_direct_original_geometry_id;
    std::vector<SelectionState> m_selection_history, m_selection_redo;
    std::vector<uint8_t> m_protected_faces;
    std::vector<uint8_t> m_foreground_faces, m_selection_domain;
    std::optional<SelectionState> m_pending_selection;
    std::string m_geometry_id;
    FaceColorOverrides m_face_color_overrides;
    std::optional<PrinterFilamentRestoreSnapshot> m_printer_filament_restore;
    SelectionGesture m_selection_gesture {SelectionGesture::Lasso};
    std::vector<Vec2d> m_stroke;
    double m_brush_radius {18.0};
    bool m_drawing_selection {false};
    wxTimer m_surface_timer;
    std::thread m_surface_worker;
    std::shared_ptr<SurfaceTask> m_surface_task;
    std::vector<std::string> m_palette;
    BoundingBoxf3 m_bounds;
    Vec3d m_model_dimensions {Vec3d::Zero()};
    wxPoint m_last_mouse;
    wxPoint m_drag_start;
    std::function<void(size_t)> m_selection_changed;
    std::function<void(size_t)> m_color_trial_changed;
    std::function<void(const SelectionState&, const SelectionState&)> m_selection_commit;
    AI::RegionSelectionSettings m_selection_settings;
    AI::RegionSelectionOperation m_selection_operation {AI::RegionSelectionOperation::Replace};
    ColorRGBA m_selection_preview_color {1.0f, 0.55f, 0.0f, 1.0f};
    bool handle_navigator_mouse(wxMouseEvent& event) {
        if (!m_beauty_view || !m_navigator || m_navigator->has_surface() || m_dragging || m_drawing_selection ||
            !m_navigator->mouse(event)) return false;
        set_auto_rotation(false);
        if (event.LeftDown()) {
            if (!m_canvas->HasCapture()) m_canvas->CaptureMouse();
            m_canvas->SetFocus();
        }
        if (event.LeftUp() && m_canvas->HasCapture()) m_canvas->ReleaseMouse();
        m_canvas->Refresh(false);
        return true;
    }
    Transform3d view_rotation() const
    {
        // Generated and imported OBJ files use OrcaSlicer's Z-up convention.
        // Orbit around Z first, then tilt the camera so the build plate stays
        // horizontal instead of presenting portrait bases sideways.
        return m_camera_rotation.transform();
    }

    BoundingBoxf3 preview_bounds() const
    {
        const auto base = m_round_base_preview.layout(m_geometry_id, m_bounds);
        return base ? base->bounds : m_bounds;
    }

    double fitted_half_height(const BoundingBoxf3& bounds, int width, int height) const
    {
        const double aspect = double(std::max(1, width)) / double(std::max(1, height));
        const Vec3d half_extents = 0.5 * bounds.size();
        const Vec3d view_extents = view_rotation().linear().cwiseAbs() * half_extents;
        constexpr double fit_margin = 1.08;
        return std::max(0.001, std::max(view_extents.y(), view_extents.x() / aspect) * fit_margin / m_zoom);
    }

    ModelPreviewCameraRotation m_camera_rotation;
    std::unique_ptr<WorkbenchViewNavigator> m_navigator;
    double m_zoom {1.0};
    bool m_dragging {false};
    bool m_drag_moved {false};
    bool m_workbench_input_locked {false};
    bool m_selection_enabled {false};
    bool m_selection_overlay_visible {true};
    bool m_selection_preview_suppressed {false};
    bool m_has_model {false};
    bool m_in_paint {false};
    bool m_paint_diagnostics_logged {false};
    bool m_render_diagnostics_logged {false};
    wxSize m_render_diagnostics_size {0,0};
    double m_render_diagnostics_zoom {0.0};
};

} // namespace Slic3r::GUI
