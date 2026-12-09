#pragma once

#include "OrcaPrinterAdapter.hpp"
#include "../AI/AIWindowAppearance.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <functional>
#include <map>
#include <memory>
#include <boost/shared_ptr.hpp>
#include <wx/bitmap.h>
#include <wx/panel.h>
#include <wx/timer.h>
#include <wx/webrequest.h>

class wxBoxSizer;
class wxScrolledWindow;
class wxStaticText;
class wxMediaCtrl3;
class wxMediaCtrl;
class wxWebRequestEvent;
class wxWebView;
class PrinterFileSystem;

namespace Slic3r { class HonorForgePrinterAgent; }

namespace Slic3r::GUI {

class MediaPlayCtrl;
class WebMediaController;
class PrinterToggle;
class PrinterProgress;
class PrinterImage;
class RoundedActionButton;

class PrinterWorkspace final : public wxPanel, public AIThemeOwner
{
public:
    PrinterWorkspace(wxWindow* parent, Plater* plater);
    ~PrinterWorkspace() override;
    void set_active(bool active);
    void show_prepare();
    void show_monitor();
    void show_media();
    void refresh_state();
    void set_slice_navigation(std::function<void()> handler, std::function<bool()> current_result);
    wxPanel* preview_host() const { return m_interactive_host; }
    void set_interactive_preview_handler(std::function<bool(bool, bool, bool)> handler);
    void set_preparation_notice(const wxString& notice);
    bool monitoring() const;
    void apply_ai_theme(bool update_fonts) override;

private:
    enum class View { Prepare, Monitor, Media };
    enum class Filter { All, Video, Image };
    struct MediaEntry
    {
        std::string name;
        wxString path;
        wxBitmap thumbnail;
        std::time_t time { 0 };
        bool video { false };
        int filesystem { -1 };
        size_t remote_index { 0 };
        std::string scope;
    };

    void build_workspace();
    void update_compact_layout();
    void set_view(View view);
    void apply_state(const PrinterWorkspaceSnapshot& state);
    void request_discovery(PrinterDiscoveryTrigger trigger);
    void choose_printer();
    void select_printer_after_discovery();
    void request_start();
    void request_task_action(PrinterTaskAction action);
    void request_detection(bool value);
    void show_camera_settings();
    void request_snapshot();
    void cancel_snapshot_request();
    void on_snapshot_request_state(wxWebRequestEvent& event);
    void update_camera_view();
    void schedule_camera_autoplay(const PrinterWorkspaceSnapshot& state);
    void set_error(const wxString& message);
    void update_preview();
    wxString media_directory() const;
    void rebuild_media();
    void open_media(const MediaEntry& entry);
    void open_local_video(const wxString& path);
    void export_media(const MediaEntry& entry);
    void connect_media();
    void disconnect_media();
    void fetch_media_url(int index);

    OrcaPrinterAdapter m_adapter;
    std::unique_ptr<HonorForgePrinterAgent> m_honor_discovery;
    struct PendingPrinterSelection {
        std::string id;
        std::uint64_t request_id;
        std::function<bool()> project_current;
        std::chrono::steady_clock::time_point deadline;
    };
    std::optional<PendingPrinterSelection> m_pending_printer_selection;
    PrinterWorkspaceSnapshot m_state;
    wxTimer m_timer;
    bool m_active { false };
    bool m_modal { false };
    bool m_ever_printing { false };
    bool m_media_dirty { true };
    bool m_destroying { false };
    bool m_file_media_requested { false };
    bool m_auto_discovery_requested { false };
    size_t m_media_limit { 100 };
    std::uint64_t m_discovery_sequence { 0 };
    View m_view { View::Prepare };
    Filter m_filter { Filter::All };
    std::optional<PrinterTaskAction> m_pending;
    std::optional<bool> m_pending_detection;
    std::chrono::steady_clock::time_point m_detection_since;
    PrinterCommandTarget m_pending_target;
    std::chrono::steady_clock::time_point m_pending_since;
    std::string m_media_device;
    std::string m_snapshot_request_device;
    std::string m_camera_autoplay_scope;
    std::string m_preview_key;
    std::string m_open_after_download;
    wxString m_snapshot_request_path;
    wxString m_media_message;
    wxString m_preparation_notice, m_action_error;
    wxString m_shown_error;
    std::map<wxString, std::pair<std::time_t, wxBitmap>> m_local_thumbnails;
    wxWebRequest m_snapshot_request;
    wxWindowIDRef m_snapshot_request_id;
    bool m_camera_autoplay_scheduled { false };

    wxPanel* m_settings { nullptr };
    wxScrolledWindow* m_settings_scroll { nullptr };
    wxPanel* m_prepare { nullptr };
    wxPanel* m_monitor { nullptr };
    wxPanel* m_stage { nullptr };
    wxPanel* m_video_panel { nullptr };
    wxPanel* m_prepare_visual { nullptr };
    wxPanel* m_interactive_host { nullptr };
    wxPanel* m_preview_controls { nullptr };
    bool m_layer_preview {false}, m_show_support {true};
    std::function<bool(bool, bool, bool)> m_interactive_preview;
    wxPanel* m_media_visual { nullptr };
    wxPanel* m_gallery { nullptr };
    wxScrolledWindow* m_gallery_scroll { nullptr };
    wxBoxSizer* m_gallery_items { nullptr };
    wxStaticText* m_gallery_status { nullptr };
    wxStaticText* m_device_status { nullptr };
    wxStaticText* m_gcode { nullptr };
    wxStaticText* m_estimate { nullptr };
    wxStaticText* m_error { nullptr };
    wxStaticText* m_task_status { nullptr };
    std::array<wxStaticText*, 3> m_telemetry {};
    std::array<wxStaticText*, 3> m_telemetry_details {};
    std::array<wxStaticText*, 2> m_health_details {};
    std::array<wxStaticText*, 2> m_health_status {};
    wxPanel* m_device_print_options { nullptr };
    PrinterToggle* m_detection_option { nullptr };
    wxStaticText* m_detection_status { nullptr };
    std::array<RoundedActionButton*, 3> m_filter_buttons {};
    PrinterProgress* m_progress { nullptr };
    PrinterImage* m_model_image { nullptr };
    PrinterImage* m_media_image { nullptr };
    RoundedActionButton* m_printer_choice { nullptr };
    RoundedActionButton* m_printer_refresh { nullptr };
    RoundedActionButton* m_start { nullptr };
    RoundedActionButton* m_import { nullptr };
    RoundedActionButton* m_prepare_back { nullptr };
    RoundedActionButton* m_preview_back { nullptr };
    std::function<void()> m_return_to_preview;
    std::function<bool()> m_slice_result_current;
    RoundedActionButton* m_file_toggle { nullptr };
    RoundedActionButton* m_pause { nullptr };
    RoundedActionButton* m_stop { nullptr };
    wxWindow* m_camera { nullptr };
    wxStaticText* m_snapshot_mode_label { nullptr };
    wxMediaCtrl3* m_media_ctrl { nullptr };
    wxWebView* m_camera_view { nullptr };
    MediaPlayCtrl* m_media_play { nullptr };
    std::unique_ptr<WebMediaController> m_web_media_controller;
    wxMediaCtrl* m_file_media { nullptr };
    std::string m_file_media_device;
    std::array<boost::shared_ptr<PrinterFileSystem>, 2> m_filesystems;
};

} // namespace Slic3r::GUI
