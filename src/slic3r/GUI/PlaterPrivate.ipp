// Plater / private
struct Plater::priv
{
    // PIMPL back pointer ("Q-Pointer")
    Plater *q;
    Sidebar *  sidebar;
    AIAssistantPanel* ai_assistant_panel { nullptr };
    MainFrame *main_frame;
    wxWeakRef<wxWindow> tabpanel_event_source;

    MenuFactory menus;

    SelectMachineDialog* m_select_machine_dlg = nullptr;
    SendMultiMachinePage* m_send_multi_dlg = nullptr;
    SendToPrinterDialog* m_send_to_sdcard_dlg = nullptr;

    // Session-level stash of the last published selection. Written on publish and on
    // loading a published 3MF; read when the Publish dialog is opened.
    bool                                        m_has_pending_published{false};
    std::vector<std::string>                    m_pending_published_keys;
    std::vector<Slic3r::PublishedMaterialEntry> m_pending_material_keys;
    // The pending keys come from a file published before per-extruder process keys were exported:
    // a "key#N" process entry then stands for the whole vector.
    bool                                        m_pending_published_legacy_process{false};

    // Data
    Slic3r::DynamicPrintConfig *config;        // FIXME: leak?
    Slic3r::Print               fff_print;
    Slic3r::SLAPrint            sla_print;
    Slic3r::Model               model;
    PrinterTechnology           printer_technology = ptFFF;
    Slic3r::GCodeProcessorResult gcode_result;

    // GUI elements
    AuiMgr m_aui_mgr;
    std::unique_ptr<SmartSlicingFeatureHost> smart_slicing_host;
    // Live dock panes. `on_close` runs when the user closes one from its close button; `shown` is
    // what the owner asked for.
    struct DockPane
    {
        std::function<void()> on_close;
        bool                  shown{true};
    };
    std::map<wxWindow*, DockPane> m_dock_panes;
    wxString m_default_window_layout;
    wxPanel* current_panel{ nullptr };
    std::vector<wxPanel*> panels;

    struct SidebarLayout
    {
        bool                  is_enabled{false};
        bool                  is_collapsed{false};
        bool                  show{false};
    } sidebar_layout;
    Bed3D bed;
    Camera camera;
    //BBS: partplate related structure
    PartPlateList partplate_list;
    //BBS: add a flag to ignore cancel event
    bool m_ignore_event{false};
    bool m_slice_all{false};
    bool m_is_slicing {false};
    // Missing-plugin set signatures (sorted full refs joined by '\n'), one per notification. They
    // gate plugin-load re-validation and avoid needlessly recreating the notification when the set
    // is unchanged. PluginResolver determines whether a missing dependency blocks slicing.
    std::string m_local_missing_shown_sig;
    std::string m_cloud_missing_shown_sig;
    std::string m_inactive_shown_sig;
    std::string m_broken_shown_sig;
    bool auto_reslice_pending {false};
    bool auto_reslice_after_cancel {false};
    int m_is_RightClickInLeftUI{-1};
    int m_cur_slice_plate;
    //BBS: m_slice_all in .gcode.3mf file case, set true when slice all
    bool m_slice_all_only_has_gcode{ false };

    bool m_need_update{false};
    //BBS: add popup object table logic
    //ObjectTableDialog* m_popup_table{ nullptr };

#if ENABLE_ENVIRONMENT_MAP
    GLTexture environment_texture;
#endif // ENABLE_ENVIRONMENT_MAP
    Mouse3DController mouse3d_controller;
    View3D* view3D;
    // BBS
    //GLToolbar view_toolbar;
    GLToolbar collapse_toolbar;
    Preview *preview;
    AssembleView* assemble_view { nullptr };
    // Docked/resizable 2D pane showing GLGizmoTextureDisplacement's LSCM unwrap of a painted
    // patch; a sibling AUI pane alongside "sidebar"/"main", not part of the view3D/preview/
    // assemble_view sizer - see make_uv_editor() and Plater::get_uv_editor_canvas(). The
    // pane hosts the panel (toolbar + canvas + status line). Built by the first
    // show_uv_editor(true), never prebuilt.
    Lazy<UVEditorPanel> uv_editor{ "uv_editor", -1, [this] { return make_uv_editor(); } };
    // Builds the pane hidden and adds it to m_aui_mgr at its saved place.
    UVEditorPanel* make_uv_editor();
    bool first_enter_assemble{ true };
    std::unique_ptr<NotificationManager> notification_manager;

    ProjectDirtyStateManager dirty_state;

    BackgroundSlicingProcess    background_process;
    bool suppressed_backround_processing_update { false };

    // TODO: A mechanism would be useful for blocking the plater interactions:
    // objects would be frozen for the user. In case of arrange, an animation
    // could be shown, or with the optimize orientations, partial results
    // could be displayed.
    //
    // UIThreadWorker can be used as a replacement for BoostThreadWorker if
    // no additional worker threads are desired (useful for debugging or profiling)
    PlaterWorker<BoostThreadWorker> m_worker;
    // Built on the first import, never prebuilt.
    Lazy<SLAImportDialog>           m_sla_import_dlg{ "sla_import_dialog", -1, [this] { return new SLAImportDialog{ q }; } };

    int                         m_job_prepare_state;

    bool                        delayed_scene_refresh;
    std::string                 delayed_error_message;

    wxTimer                     background_process_timer;
    wxTimer                     auto_reslice_timer;
    wxTimer                     ai_workflow_stability_timer;

    std::string                 label_btn_export;
    std::string                 label_btn_send;

    bool                        show_render_statistic_dialog{ false };
    bool                        show_wireframe{ false };
    bool                        wireframe_enabled{ true };
    bool                        show_xray{ false };

    static const std::regex pattern_bundle;
    static const std::regex pattern_3mf;
    static const std::regex pattern_zip_amf;
    static const std::regex pattern_any_amf;
    static const std::regex pattern_prusa;

    bool m_is_dark = false;

    priv(Plater *q, MainFrame *main_frame);
    ~priv();


    bool need_update() const { return m_need_update; }
    void set_need_update(bool need_update) { m_need_update = need_update; }

    void set_plater_dirty(bool is_dirty) { dirty_state.set_plater_dirty(is_dirty); }
    bool is_project_dirty() const { return dirty_state.is_dirty(); }
    bool is_presets_dirty() const { return dirty_state.is_presets_dirty(); }
    void update_project_dirty_from_presets()
    {
        // BBS: backup
        Slic3r::put_other_changes();
        dirty_state.update_from_presets();
    }
    int save_project_if_dirty(const wxString& reason) {
        int res = wxID_NO;
        if (dirty_state.is_dirty()) {
            MainFrame* mainframe = wxGetApp().mainframe;
            if (mainframe->can_save_as()) {
                wxString suggested_project_name;
                wxString project_name = suggested_project_name = get_project_filename(".3mf");
                if (suggested_project_name.IsEmpty()) {
                    fs::path output_file = get_export_file_path(FT_3MF);
                    suggested_project_name = output_file.empty() ? _L("Untitled") : from_u8(output_file.stem().string());
                }
                res = MessageDialog(mainframe, reason + "\n" + format_wxstr(_L("Do you want to save changes to \"%1%\"?"), suggested_project_name),
                                    wxString(SLIC3R_APP_FULL_NAME), wxYES_NO | wxCANCEL).ShowModal();
                if (res == wxID_YES)
                    if (!mainframe->save_project_as(project_name))
                        res = wxID_CANCEL;
            }
        }
        return res;
    }
    void reset_project_dirty_after_save() { m_undo_redo_stack_main.mark_current_as_saved(); dirty_state.reset_after_save(); }
    void reset_project_dirty_initial_presets() { dirty_state.reset_initial_presets(); }

#if ENABLE_PROJECT_DIRTY_STATE_DEBUG_WINDOW
    void render_project_state_debug_window() const { dirty_state.render_debug_window(); }
#endif // ENABLE_PROJECT_DIRTY_STATE_DEBUG_WINDOW

    enum class UpdateParams {
        FORCE_FULL_SCREEN_REFRESH          = 1,
        FORCE_BACKGROUND_PROCESSING_UPDATE = 2,
        POSTPONE_VALIDATION_ERROR_MESSAGE  = 4,
    };
    void update(unsigned int flags = 0);
    void select_view(const std::string& direction);
    //BBS: add no_slice option
    void select_view_3D(const std::string& name, bool no_slice = true);
    void select_next_view_3D();

    bool is_preview_shown() const { return current_panel == preview; }
    bool is_preview_loaded() const { return preview->is_loaded(); }
    bool is_view3D_shown() const { return current_panel == view3D; }
    bool is_assemble_view_show() const { return current_panel == assemble_view; }

    bool are_view3D_labels_shown() const { return (current_panel == view3D) && view3D->get_canvas3d()->are_labels_shown(); }
    void show_view3D_labels(bool show)
    {
        if (current_panel == view3D) {
            view3D->get_canvas3d()->show_labels(show);
            wxGetApp().app_config->set_bool("show_labels", show);
        }
    }

    bool is_view3D_overhang_shown() const { return (current_panel == view3D) && view3D->get_canvas3d()->is_overhang_shown(); }
    void show_view3D_overhang(bool show)
    {
        if (current_panel == view3D) {
            view3D->get_canvas3d()->show_overhang(show);
            wxGetApp().app_config->set_bool("show_overhang", show);
        }
    }

    void enable_sidebar(bool enabled);
    void collapse_sidebar(bool collapse);
    void apply_color_mode();
    void update_sidebar(bool force_update = false);
    // The sidebar shows the selected presets, which a G-code previewed without its own settings has nothing to do
    // with, so it stays hidden then. With the file's settings loaded it shows them, as for a .gcode.3mf.
    bool gcode_preview_without_settings() const { return q->m_only_gcode && !q->m_gcode_settings_loaded; }
    void reset_window_layout();
    Sidebar::DockingState get_sidebar_docking_state();
    void add_dock_pane(wxWindow* window, const std::string& name, const wxString& caption, const std::string& dock,
                       const wxSize& size, std::function<void()> on_close);
    void remove_dock_pane(wxWindow* window);
    void show_dock_pane(wxWindow* window, bool show);
    bool dock_pane_visible(const DockPane& dock_pane, const wxAuiPaneInfo& pane) const;

    bool is_view3D_layers_editing_enabled() const { return (current_panel == view3D) && view3D->get_canvas3d()->is_layers_editing_enabled(); }

    void set_current_canvas_as_dirty();
    GLCanvas3D* get_current_canvas3D(bool exclude_preview = false);
    void unbind_canvas_event_handlers();
    void reset_canvas_volumes();
    bool check_ams_status_impl(bool is_slice_all);  // Check whether the printer and ams status are consistent, for grouping algorithm
    bool get_machine_sync_status(); // check whether the printer is linked and the printer type is same as selected profile

    // BBS
    bool init_collapse_toolbar();

    // BBS
    void hide_select_machine_dlg()
    {
        if (m_select_machine_dlg && !m_select_machine_dlg->is_redesign_presentation())
            m_select_machine_dlg->EndModal(wxID_OK);
    }

    void enter_prepare_mode()
    {
        if (m_select_machine_dlg && !m_select_machine_dlg->is_redesign_presentation())
            m_select_machine_dlg->prepare_mode();
    }

    void hide_send_to_printer_dlg()
    {
        if (m_send_to_sdcard_dlg && m_send_to_sdcard_dlg->IsModal() && !m_send_to_sdcard_dlg->is_redesign_presentation())
            m_send_to_sdcard_dlg->EndModal(wxID_OK);
    }

    bool request_printer_transfer_shutdown()
    {
        return !m_send_to_sdcard_dlg || m_send_to_sdcard_dlg->request_app_shutdown();
    }

    bool poll_printer_transfer_shutdown()
    {
        return !m_send_to_sdcard_dlg || m_send_to_sdcard_dlg->poll_app_shutdown();
    }

    void update_preview_bottom_toolbar();

    void reset_gcode_toolpaths();

    void reset_all_gizmos();
    void apply_free_camera_correction(bool apply = true);
    void update_ui_from_settings();
    // BBS
    std::shared_ptr<BBLStatusBar> statusbar();
    std::string get_config(const std::string &key) const;
    BoundingBoxf bed_shape_bb() const;
    BoundingBox scaled_bed_shape_bb() const;

    // BBS: backup & restore
    using LoadProgressCallback = std::function<bool(int, const wxString&)>;
    std::vector<size_t> load_files(const std::vector<fs::path>& input_files,
                                   LoadStrategy strategy,
                                   bool ask_multi = false,
                                   ObjImportColorFn obj_color_fn = nullptr,
                                   ModelColorImportResult* color_result = nullptr,
                                   const TextureImportOptions* texture_options = nullptr,
                                   bool* published_out = nullptr,
                                   bool* config_loaded_out = nullptr,
                                   // Runs once the import dialogs were answered and the files read, before the model changes.
                                   const std::function<void()>& before_publish = nullptr,
                                   const std::function<bool(int)>& library_progress = {},
                                   wxString* restore_error = nullptr,
                                   StagedGeometryFile* prepared = nullptr);
    ModelImportPlacement::Target model_import_target(PartPlate* plate = nullptr);
    bool import_external_3mf(const fs::path& path);
    bool commit_external_3mf(StagedGeometryFile& prepared, const std::function<bool(int)>& progress,
        wxString* import_error, UndoRedo::ActionSnapshotIdentity* import_snapshot = nullptr);
    struct ExternalWorkbenchSource;
    enum class Workbench3mfChoice { Geometry, Restore, Cancel };
    Workbench3mfChoice choose_workbench_3mf(Desktop3mfIdentity identity,
        const StagedGeometryFile* prepared, const std::string& read_error);
    static std::unique_ptr<ExternalWorkbenchSource> prepare_external_workbench_source(
        const AI::ModelImportRequest& request, const fs::path& root, const std::vector<std::string>& colors,
        const Vec2d& position, const std::function<bool()>& canceled,
        const std::function<Workbench3mfChoice(Desktop3mfIdentity, const StagedGeometryFile*, const std::string&)>& choose);
    AI::ModelImportResult commit_external_workbench_source(ExternalWorkbenchSource& prepared,
        const std::function<bool(int)>& progress, UndoRedo::ActionSnapshotIdentity* import_snapshot = nullptr);
    bool has_pending_3mf_colors(bool all_plates) const;
    bool resolve_pending_3mf_colors();
    std::vector<size_t> load_model_objects(const ModelObjectPtrs& model_objects, bool allow_negative_z = false, bool split_object = false,
        bool auto_drop = true, const std::map<ObjectID, bool>* import_display_options = nullptr, bool new_import = false);

    // Texture-to-color import: a mesh loaded with UVs + a texture map gets its faces clustered
    // into printable colours, which are then matched against (or added to) the filament list.
    struct TextureImportResult {
        bool matched_colors = false;
        Slic3r::PaintedMesh                  painted;
        std::vector<Slic3r::FilamentMatch>   matches;
        std::vector<std::array<float, 4>>    new_filament_colors;
        std::vector<std::string>             new_filament_preset_names;
        std::vector<TextureNewMixedFilament> new_mixed_filaments;
        std::vector<TextureFilamentEntry>    filament_entries;
        size_t                               existing_filament_count = 0;
        bool                                 skipped = false;
        bool                                 fallback_to_geometry_only = false;
        wxString                             fallback_warning;
    };

    bool run_textured_mesh_import_dialog(Slic3r::Model& loaded_model, TextureImportResult& result,
                                         std::function<bool()> cancel_callback = {},
                                         std::function<bool(int)> progress_callback = {},
                                         const TextureImportOptions* texture_options = nullptr, ModelColorImportResult* color_result = nullptr);
    void apply_textured_mesh_import_result(Slic3r::Model& loaded_model, const std::vector<size_t>& obj_idxs,
                                           const TextureImportResult& result,
                                           LoadProgressCallback progress_callback = {}, bool update_scene = true);
    void handle_textured_mesh_import(Slic3r::Model& model, const std::vector<size_t>& obj_idxs,
                                     std::function<bool()> cancel_callback = {});

    fs::path get_export_file_path(GUI::FileType file_type);
    wxString get_export_file(GUI::FileType file_type, const wxString& title = {}, bool published = false);

    // BBS
    void load_auxiliary_files();

    const Selection& get_selection() const;
    Selection& get_selection();
    Selection& get_curr_selection();

    int get_selected_object_idx() const;
    int get_selected_volume_idx() const;
    void selection_changed();
    void object_list_changed();

    // BBS
    void select_curr_plate_all();
    void remove_curr_plate_all();

    void select_all();
    void deselect_all();
    void exit_gizmo();
    void remove(size_t obj_idx);
    bool delete_object_from_model(size_t obj_idx, bool refresh_immediately = true); //BBS
    // ORCA-Belt: keep the auto-generated belt purge prism in sync with the
    // config and plate contents (thin wrapper over GUI::ensure_belt_purge_tower
    // in BeltPurgeTower.cpp). Returns true when the model was mutated.
    bool ensure_belt_purge_tower();
    std::vector<BeltPurgeSignature> m_belt_purge_sigs;
    void delete_all_objects_from_model();
    void reset(bool apply_presets_change = false, bool reload_presets = true);
    void center_selection();
    void drop_selection();
    void mirror(Axis axis);
    void split_object(bool auto_drop = true);
    void split_object(int obj_idx, bool auto_drop = true);
    void split_volume();
    void scale_selection_to_fit_print_volume();

    // Return the active Undo/Redo stack. It may be either the main stack or the Gimzo stack.
    Slic3r::UndoRedo::Stack& undo_redo_stack() { assert(m_undo_redo_stack_active != nullptr); return *m_undo_redo_stack_active; }
    Slic3r::UndoRedo::Stack& undo_redo_stack_main() { return m_undo_redo_stack_main; }
    void enter_gizmos_stack();
    bool leave_gizmos_stack();

    void take_snapshot(const std::string& snapshot_name, UndoRedo::SnapshotType snapshot_type = UndoRedo::SnapshotType::Action);
    /*void take_snapshot(const wxString& snapshot_name, UndoRedo::SnapshotType snapshot_type = UndoRedo::SnapshotType::Action)
        { this->take_snapshot(std::string(snapshot_name.ToUTF8().data()), snapshot_type); }*/
    int  get_active_snapshot_index();

    void undo();
    void redo();
    // True, and tells the user, while a background job is working on the model - see the definition.
    bool undo_redo_blocked_by_job();
    bool undo_redo_to(size_t time_to_load);

    // BBS: backup
    bool up_to_date(bool saved, bool backup);
    size_t project_saved_timestamp() const { return m_saved_timestamp; }
    void set_project_saved_timestamp(size_t timestamp) { m_saved_timestamp = timestamp; }

    void suppress_snapshots()   { m_prevent_snapshots++; }
    void allow_snapshots()      { m_prevent_snapshots--; }
    // BBS: single snapshot
    void single_snapshots_enter(SingleSnapshot *single)
    {
        if (m_single == nullptr) m_single = single;
    }
    void single_snapshots_leave(SingleSnapshot *single)
    {
        if (m_single == single) m_single = nullptr;
    }

    void process_validation_warning(StringObjectException const &warning) const;
    void process_validation_warnings(const std::vector<StringObjectException> &warnings) const;

    bool background_processing_enabled() const {
#ifdef SUPPORT_BACKGROUND_PROCESSING
        return this->get_config("background_processing") == "1";
#else
        return false;
#endif
    }
    std::vector<std::vector<DynamicPrintConfig>> get_extruder_filament_info();
    void update_print_volume_state();
    void schedule_background_process();
    void schedule_auto_reslice_if_needed();
    void trigger_auto_reslice_now();
    void confirm_ai_workflow_stability();
    int  auto_slice_delay_seconds() const;
    // Update background processing thread from the current config and Model.
    enum UpdateBackgroundProcessReturnState {
        // update_background_process() reports, that the Print / SLAPrint was updated in a way,
        // that the background process was invalidated and it needs to be re-run.
        UPDATE_BACKGROUND_PROCESS_RESTART = 1,
        // update_background_process() reports, that the Print / SLAPrint was updated in a way,
        // that a scene needs to be refreshed (you should call _3DScene::reload_scene(canvas3Dwidget, false))
        UPDATE_BACKGROUND_PROCESS_REFRESH_SCENE = 2,
        // update_background_process() reports, that the Print / SLAPrint is invalid, and the error message
        // was sent to the status line.
        UPDATE_BACKGROUND_PROCESS_INVALID = 4,
        // Restart even if the background processing is disabled.
        UPDATE_BACKGROUND_PROCESS_FORCE_RESTART = 8,
        // Restart for G-code (or SLA zip) export or upload.
        UPDATE_BACKGROUND_PROCESS_FORCE_EXPORT = 16,
    };
    // returns bit mask of UpdateBackgroundProcessReturnState
    void fix_loaded_wipe_tower_positions();
    Print::ApplyStatus apply_native_plate_settings(bool was_running, bool force_validation, unsigned int& state, StringObjectException& error);
    unsigned int update_background_process(bool force_validation = false, bool postpone_error_messages = false, bool switch_print = true);
    // Restart background processing thread based on a bitmask of UpdateBackgroundProcessReturnState.
    bool restart_background_process(unsigned int state);
    // returns bit mask of UpdateBackgroundProcessReturnState
    unsigned int update_restart_background_process(bool force_scene_update, bool force_preview_update);
    void show_delayed_error_message() {
        if (!this->delayed_error_message.empty()) {
            std::string msg = std::move(this->delayed_error_message);
            this->delayed_error_message.clear();
            GUI::show_error(this->q, msg);
        }
    }
    bool export_gcode(fs::path output_path, bool output_path_on_removable_media,
                      const std::function<bool()>& result_is_current);
    void export_gcode(fs::path output_path, bool output_path_on_removable_media, PrintHostJob upload_job);

    void reload_from_disk();
    bool replace_volume_with_stl(int object_idx, int volume_idx, const fs::path& new_path, const std::string& snapshot = "");
    void replace_with_stl();
    void replace_all_with_stl();
    void reload_all_from_disk();

    //BBS: add no_slice option
    void set_current_panel(wxPanel* panel, bool no_slice = true);

    void on_combobox_select(wxCommandEvent&);
    void on_select_bed_type(wxCommandEvent&);
    void on_select_preset(wxCommandEvent&);
    void on_slicing_update(SlicingStatusEvent&);
    bool finish_workbench_slice_attempt(SlicingProcessCompletedEvent& evt, bool is_finished);
    void publish_workbench_slice_completion(SlicingProcessCompletedEvent& evt, bool publish, bool has_error);
    void on_slicing_completed(wxCommandEvent&);
    void on_process_completed(SlicingProcessCompletedEvent&);
    void on_export_began(wxCommandEvent&);
    void on_export_finished(wxCommandEvent&);
    void on_slicing_began();

    void clear_warnings();
    void add_warning(const Slic3r::PrintStateBase::Warning &warning, size_t oid);
    // Update notification manager with the current state of warnings produced by the background process (slicing).
    void actualize_slicing_warnings(const PrintBase &print);
    void actualize_object_warnings(const PrintBase& print);
    // Displays dialog window with list of warnings.
    // Returns true if user clicks OK.
    // Returns true if current_warnings vector is empty without showning the dialog
    bool warnings_dialog();

    void on_action_add(SimpleEvent&);
    void on_action_add_plate(SimpleEvent&);
    void on_action_del_plate(SimpleEvent&);
    void on_action_split_objects(SimpleEvent&);
    void on_action_split_volumes(SimpleEvent&);
    void on_action_layersediting(SimpleEvent&);
    void on_create_filament(SimpleEvent &);
    void on_modify_filament(SimpleEvent &);
    void on_add_filament(SimpleEvent &);
    void on_delete_filament(SimpleEvent &);
    void on_add_custom_filament(ColorEvent &);

    void on_object_select(SimpleEvent&);
    void show_right_click_menu(Vec2d mouse_position, wxMenu *menu);
    void on_right_click(RBtnEvent&);
    //BBS: add model repair
    void on_repair_model(wxCommandEvent &event);
    void on_filament_color_changed(wxCommandEvent &event);
    void show_install_plugin_hint(wxCommandEvent &event);
    void install_network_plugin(wxCommandEvent &event);
    void show_preview_only_hint(wxCommandEvent &event);
    //BBS: add part plate related logic
    void on_plate_right_click(RBtnPlateEvent&);
    void on_plate_selected(SimpleEvent&);
    void on_action_request_model_id(wxCommandEvent& evt);
    void on_action_download_project(wxCommandEvent& evt);
    void on_slice_button_status(bool enable);
    //BBS: GUI refactor: GLToolbar
    void on_action_open_project(SimpleEvent&);
    void on_action_slice_plate(SimpleEvent&);
    void on_action_slice_all(SimpleEvent&);
    void on_action_print_plate(SimpleEvent&);
    void open_machine_select_dialog(int plate_idx, PrintFromType print_type = PrintFromType::FROM_NORMAL,
                                    const PrinterTransferPresentationContext* presentation = nullptr);
    void on_action_print_all(SimpleEvent&);
    void on_action_export_gcode(SimpleEvent&);
    void on_action_send_gcode(SimpleEvent&);
    void on_action_export_sliced_file(SimpleEvent&);
    void on_action_export_all_sliced_file(SimpleEvent&);
    void on_action_select_sliced_plate(wxCommandEvent& evt);
    //BBS: change dark/light mode
    void on_change_color_mode(SimpleEvent& evt);
    void on_apple_change_color_mode(wxSysColourChangedEvent& evt);
    void on_update_geometry(Vec3dsEvent<2>&);
    void on_3dcanvas_mouse_dragging_started(SimpleEvent&);
    void on_3dcanvas_mouse_dragging_finished(SimpleEvent&);

    //void show_action_buttons(const bool is_ready_to_slice) const;
    void on_action_print_plate_from_sdcard(SimpleEvent&);

    void on_tab_selection_changing(wxBookCtrlEvent&);

    // Set the bed shape to a single closed 2D polygon(array of two element arrays),
    // triangulate the bed and store the triangles into m_bed.m_triangles,
    // fills the m_bed.m_grid_lines and sets m_bed.m_origin.
    // Sets m_bed.m_polygon to limit the object placement.
    //BBS: add bed exclude area
    void set_bed_shape(const Pointfs       &shape,
                       const Pointfs       &exclude_areas,
                       const Pointfs       &wrapping_exclude_areas,
                       const double         printable_height,
                       std::vector<Pointfs> extruder_areas,
                       std::vector<double>  extruder_heights,
                       const std::string   &custom_texture,
                       const std::string   &custom_model,
                       bool                 force_as_custom = false);

    bool can_delete() const;
    bool can_delete_all() const;
    bool can_add_plate() const;
    bool can_delete_plate() const;
    bool can_increase_instances() const;
    bool can_decrease_instances() const;
    bool can_split_to_objects() const;
    bool can_split_to_volumes() const;
    bool can_arrange() const;
    bool can_layers_editing() const;
    bool can_fix_through_cgal() const;
    bool can_simplify() const;
    bool can_smooth_mesh() const;
    bool can_set_instance_to_object() const;
    bool can_mirror() const;
    bool can_reload_from_disk() const;
    //BBS:
    bool can_fillcolor() const;
    bool has_assemble_view() const;
    bool can_replace_with_stl() const;
    bool can_replace_all_with_stl() const;
    bool can_split(bool to_objects) const;
#if ENABLE_ENHANCED_PRINT_VOLUME_FIT
    bool can_scale_to_print_volume() const;
#endif // ENABLE_ENHANCED_PRINT_VOLUME_FIT

    //BBS: add plate_id for thumbnail
    void generate_thumbnail(ThumbnailData& data, unsigned int w, unsigned int h, const ThumbnailsParams& thumbnail_params,
                                      Camera::EType           camera_type,
                                      Camera::ViewAngleType   camera_view_angle_type = Camera::ViewAngleType::Iso,
                                      bool                    for_picking            = false,
                                      bool                    ban_light              = false);
    ThumbnailsList generate_thumbnails(const ThumbnailsParams& params, Camera::EType camera_type);
    PlateBBoxData generate_first_layer_bbox();

    void bring_instance_forward() const;

    // returns the path to project file with the given extension (none if extension == wxEmptyString)
    // extension should contain the leading dot, i.e.: ".3mf"
    wxString get_project_filename(const wxString& extension = wxEmptyString) const;
    wxString get_export_gcode_filename(const wxString& extension = wxEmptyString, bool only_filename = false, bool export_all = false) const;
    void set_project_filename(const wxString& filename);

    //BBS store bbs project name
    wxString get_project_name();
    void set_project_name(const wxString& project_name);
    void update_title_dirty_status();

    // Call after plater and Canvas#D is initialized
    void init_notification_manager();

    void update_objects_position_when_select_preset(const std::function<void()>& select_prest);

    // Caching last value of show_action_buttons parameter for show_action_buttons(), so that a callback which does not know this state will not override it.
    //mutable bool    			ready_to_slice = { false };
    // Flag indicating that the G-code export targets a removable device, therefore the show_action_buttons() needs to be called at any case when the background processing finishes.
    ExportingStatus             exporting_status { NOT_EXPORTING };
    std::string                 last_output_path;
    std::string                 last_output_dir_path;
    //BBS store machine_sn and 3mf_path for PrintJob
    PrintPrepareData            m_print_job_data;
    bool                        inside_snapshot_capture() { return m_prevent_snapshots != 0; }
    bool can_begin_project_config_change() const;
    int                         process_completed_with_error { -1 }; //-1 means no error

    //BBS: project
    BBLProject                  project;

    //BBS: add print project related logic
    void update_fff_scene_only_shells(bool only_shells = true);
    //BBS: add popup object table logic
    bool PopupObjectTable(int object_id, int volume_id, const wxPoint& position);
    void on_action_send_to_printer(bool isall = false,
                                   const PrinterTransferPresentationContext* presentation = nullptr);
    void on_action_send_to_multi_machine(SimpleEvent&);
    int update_print_required_data(Slic3r::DynamicPrintConfig config, Slic3r::Model model, Slic3r::PlateDataPtrs plate_data_list, std::string file_name, std::string file_path);
private:
    bool layers_height_allowed() const;

    void update_fff_scene();
    void update_sla_scene();

    bool undo_redo_to(std::vector<UndoRedo::Snapshot>::const_iterator it_snapshot);
    void update_after_undo_redo(const UndoRedo::Snapshot& snapshot, bool temp_snapshot_was_taken = false);
    void on_action_export_to_sdcard(SimpleEvent&);
    void on_action_export_to_sdcard_all(SimpleEvent&);
    void update_plugin_when_launch(wxCommandEvent& event);
    // path to project folder stored with no extension
    boost::filesystem::path     m_project_folder;

    /* display project name */
    wxString                    m_project_name;

    Slic3r::UndoRedo::Stack 	m_undo_redo_stack_main;
    Slic3r::UndoRedo::Stack 	m_undo_redo_stack_gizmos;
    Slic3r::UndoRedo::Stack    *m_undo_redo_stack_active = &m_undo_redo_stack_main;
    int                         m_prevent_snapshots = 0;     /* Used for avoid of excess "snapshoting".
                                                              * Like for "delete selected" or "set numbers of copies"
                                                              * we should call tack_snapshot just ones
                                                              * instead of calls for each action separately
                                                              * */
    // BBS: single snapshot
    Plater::SingleSnapshot     *m_single = nullptr;
    // BBS: backup
    size_t m_saved_timestamp = 0;
    size_t m_backup_timestamp = 0;
    std::string 				m_last_fff_printer_profile_name;
    std::string 				m_last_sla_printer_profile_name;

    // vector of all warnings generated by last slicing
    std::vector<std::pair<Slic3r::PrintStateBase::Warning, size_t>> current_warnings;
    bool show_warning_dialog { false };
};
