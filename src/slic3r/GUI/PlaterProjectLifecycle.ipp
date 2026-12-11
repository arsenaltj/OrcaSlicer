int Plater::new_project(bool skip_confirm, bool silent, const wxString& project_name, bool reload_presets)
{
    bool transfer_preset_changes = false;
    // BBS: save confirm
    auto check = [this,&transfer_preset_changes](bool yes_or_no) {
        m_new_project_and_check_state = true;
        wxString header = _L("Some presets are modified.") + "\n" +
            (yes_or_no ? _L("You can keep the modified presets for the new project or discard them") :
                _L("You can keep the modified presets for the new project, discard, or save changes as new presets."));
        int act_buttons = ActionButtons::KEEP | ActionButtons::REMEMBER_CHOISE;
        if (!yes_or_no)
            act_buttons |= ActionButtons::SAVE;
        if (m_exported_file) { //.gcode.3mf ignore presets modify
            m_exported_file = false;
        }
        bool result = wxGetApp().check_and_keep_current_preset_changes(_L("Creating a new project"), header, act_buttons, &transfer_preset_changes);
        m_new_project_and_check_state = false;
        return result;
    };
    int result;
    if (!skip_confirm && (result = close_with_confirm(check)) == wxID_CANCEL)
        return wxID_CANCEL;

    m_only_gcode = false;
    m_exported_file = false;
    m_loading_project = false;
    get_notification_manager()->clear_all();

    if (!silent)
        wxGetApp().mainframe->select_tab(TAB_ID_PREPARE);

    //get_partplate_list().reinit();
    //get_partplate_list().update_slice_context_to_current_plate(p->background_process);
    //p->preview->update_gcode_result(p->partplate_list.get_current_slice_result());
    if (!silent) {
        Slic3r::LifecycleEventContext ctx;
        ctx.code = Slic3r::LifecycleEvtCode::Ok;
        Slic3r::fire_lifecycle_event(Slic3r::LifecycleEvent::NewProject, ctx);
    }
    {
        // Same rationale as in Plater::priv::reset(): the whole reset + preset-reload +
        // baseline-reset sequence below settles into its final dirty state only once it
        // completes, so hold notifications until then to avoid firing on transient flips.
        ProjectDirtyStateManager::NotificationSuppressor dirty_notify_suppressor(p->dirty_state);

        reset(transfer_preset_changes, reload_presets);
        reset_project_dirty_after_save();
        reset_project_dirty_initial_presets();
        wxGetApp().update_saved_preset_from_current_preset();
        update_project_dirty_from_presets();

        //reset project
        p->project.reset();
        //set project name
        if (project_name.empty())
            p->set_project_name(_L("Untitled"));
        else
            p->set_project_name(project_name);

        Plater::TakeSnapshot snapshot(this, "New Project", UndoRedo::SnapshotType::ProjectSeparator);
    }

    Model m;
    model().load_from(m); // new id avoid same path name

    //select first plate
    get_partplate_list().select_plate(0);
    SimpleEvent event(EVT_GLCANVAS_PLATE_SELECT);
    p->on_plate_selected(event);

    p->load_auxiliary_files();
    wxGetApp().app_config->update_last_backup_dir(model().get_backup_path());

    // BBS set default view and zoom
    p->select_view_3D("3D");
    p->select_view("topfront");
    p->camera.requires_zoom_to_bed = true;
    enable_sidebar(!m_only_gcode);

    up_to_date(true, false);
    up_to_date(true, true);
    // clear_all() above also removed the missing-plugin notices; show them again for the current presets.
    refresh_missing_plugin_notifications();
    return wxID_YES;
}

LoadType determine_load_type(std::string filename, std::string override_setting = "");

bool Plater::load_project(const wxString& filename, const wxString& originfile, wxString* restore_error)
{
    return load_project_impl(filename, originfile, {}, {}, restore_error);
}

bool Plater::load_project_impl(const wxString& filename2, const wxString& originfile,
    StagedGeometryFile* prepared,
    const std::function<bool(int)>& progress, wxString* restore_error, UndoRedo::ActionSnapshotIdentity* import_snapshot)
{
    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << "filename is: " << filename2 << "and originfile is: " << originfile;
    BOOST_LOG_TRIVIAL(info) << __FUNCTION__;
    auto filename = filename2;
    if (originfile == "-") {
        if (filename.empty()) wxGetApp().load_project(this, filename);
        if (filename.empty()) return false;
        if (boost::iends_with(into_u8(filename), ".3mf"))
            return open_3mf_file(into_path(filename));
    }
    const bool desktop_project = originfile == "<desktop>";
    auto check = [&filename, this] (bool yes_or_no) {
        if (!yes_or_no && !wxGetApp().check_and_save_current_preset_changes(_L("Load project"),
                _L("Some presets are modified.")))
            return false;
        if (filename.empty()) {
            // Ask user for a project file name.
            wxGetApp().load_project(this, filename);
        }
        return !filename.empty();
    };

    // BSS: save project, force close
    // Desktop project opening waits until the archive and its settings have been staged.
    std::function<void()> close_project;
    if (!desktop_project && close_with_confirm(check, &close_project) == wxID_CANCEL) {
        if (prepared)
            throw ProjectOpenCancelled{};
        return false;
    }

    // BBS
    if (m_loading_project) {
        //some error cases happens
        //return directly
        BOOST_LOG_TRIVIAL(warning) << __FUNCTION__ << boost::format(": current loading other project, return directly");
        return false;
    }

    m_loading_project = true;
    ScopeGuard loading_project_sc([this]() { m_loading_project = false; }); // Make sure state restored on any early return

    auto path     = into_path(filename);

    auto strategy = LoadStrategy::LoadModel | LoadStrategy::LoadConfig;
    if (originfile == "<silence>") {
        strategy = strategy | LoadStrategy::Silence;
    } else if (desktop_project) {
        strategy = strategy | LoadStrategy::DesktopProject;
    } else if (originfile == "<loadall>") {
        // Do nothing
    } else if (originfile != "-") {
        strategy = strategy | LoadStrategy::Restore;
    } else {
        switch (determine_load_type(filename.ToStdString())) {
            case LoadType::OpenProject: break; // Do nothing
            case LoadType::LoadGeometry:; strategy = LoadStrategy::LoadModel; break;
            default: return false; // User cancelled
        }
    }
    if (prepared) strategy = strategy | LoadStrategy::PreserveMesh;
    const bool load_restore = strategy & LoadStrategy::Restore;

    std::optional<Plater::TakeSnapshot> snapshot;
    auto replace_project = [&]() {
        if (desktop_project && close_with_confirm(check, &close_project) == wxID_CANCEL)
            throw ProjectOpenCancelled{};
        if (prepared && progress && !progress(99))
            throw ProjectOpenCancelled{};
        // A workbench handoff can still fail while preparing the target frame.
        // Retain the source project as one undo action before replacing it.
        if (prepared) {
            const auto before = undo_redo_stack_main().active_snapshot_time();
            snapshot.emplace(this, "Load Project", import_snapshot
                ? UndoRedo::SnapshotType::Action : UndoRedo::SnapshotType::ProjectSeparator);
            if (import_snapshot && (undo_redo_stack_main().active_snapshot_time() == before ||
                !latest_main_snapshot_identity("Load Project", *import_snapshot)))
                throw std::runtime_error("Unable to identify the project replacement history entry.");
        }
        // close_with_confirm() sets it on every path that does not cancel.
        assert(close_project);
        if (import_snapshot)
            model().set_backup_path("");
        else
            close_project();
        get_notification_manager()->bbl_close_plateinfo_notification();
        get_notification_manager()->bbl_close_preview_only_notification();
        get_notification_manager()->bbl_close_3mf_warn_notification();
        get_notification_manager()->close_notification_of_type(NotificationType::PlaterError);
        get_notification_manager()->close_notification_of_type(NotificationType::PlaterWarning);
        get_notification_manager()->close_notification_of_type(NotificationType::SlicingError);
        get_notification_manager()->close_notification_of_type(NotificationType::SlicingSeriousWarning);
        get_notification_manager()->close_notification_of_type(NotificationType::SlicingWarning);
        model().calib_pa_pattern.reset(nullptr);
        model().plates_custom_gcodes.clear();
        m_only_gcode = false;
        m_exported_file = false;
        reset();
        // Take the Undo / Redo snapshot.
        if (!snapshot)
            snapshot.emplace(this, "Load Project", UndoRedo::SnapshotType::ProjectSeparator);
    };
    // A CAD 3MF passes its import dialogs first: the project is replaced only once the file is ready,
    // so a Cancel there keeps the current project.
    const bool replace_when_ready = desktop_project || bool(prepared) || (!load_restore && is_geometry_only_3mf(path.string()));
    if (!replace_when_ready)
        replace_project();

    std::vector<fs::path> input_paths;
    input_paths.push_back(path);
    if (strategy & LoadStrategy::Restore)
        input_paths.push_back(into_u8(originfile));

    bool loaded_published   = false;
    std::vector<size_t> res;
    try {
        const auto publish = replace_when_ready ? std::function<void()>(replace_project) : std::function<void()>();
        res = prepared
            ? p->load_files(input_paths, strategy, false, {}, nullptr, nullptr, &loaded_published, nullptr,
                publish, progress, restore_error, prepared)
            : load_files(input_paths, strategy, false, &loaded_published, publish, restore_error);
    } catch (const ProjectOpenCancelled&) {
        return false;
    }
    // The import was cancelled or failed before the project was replaced.
    if (!snapshot)
        return false;

    if (!import_snapshot) reset_project_dirty_initial_presets();
    update_project_dirty_from_presets();
    wxGetApp().preset_bundle->export_selections(*wxGetApp().app_config);

    // if res is empty no data has been loaded
    if (!prepared && !res.empty() && !loaded_published && (load_restore || !(strategy & LoadStrategy::Silence))) {
        BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << __LINE__ << " call set_project_filename: " << (load_restore ? originfile : filename);
        p->set_project_filename(load_restore ? originfile : filename);
        if (load_restore && originfile.IsEmpty()) {
        p->set_project_name(_L("Untitled"));
        }

        {
            Slic3r::LifecycleEventContext ctx;
            ctx.name = into_u8(load_restore ? originfile : filename);
            ctx.code = Slic3r::LifecycleEvtCode::Ok;
            Slic3r::fire_lifecycle_event(Slic3r::LifecycleEvent::ProjectOpened, ctx);
        }

    } else {
        if (using_exported_file()) {
            BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << __LINE__ << " using ecported set project filename: " << filename;
            p->set_project_filename(filename);
        } else if (loaded_published && !res.empty()) {
            // A "published" 3MF loads as a new project: its path must not become the project
            // filename (Save/Ctrl-S prompts for a destination instead of overwriting it);
            // reset() already cleared the project name, so restore the default title and keep
            // the file in recents. Only on a successful load (res not empty): a failed or
            // cancelled load must not pollute "Recently opened".
            p->set_project_name(_L("Untitled"));
            if (!filename.IsEmpty())
                wxGetApp().mainframe->add_to_recent_projects(filename);
        }

    }

    // BBS set default 3D view and direction after loading project
    //p->select_view_3D("3D");
    if (!m_exported_file) {
        p->select_view("topfront");
        p->camera.requires_zoom_to_plate = REQUIRES_ZOOM_TO_ALL_PLATE;
        if (!prepared) wxGetApp().mainframe->select_tab(TAB_ID_PREPARE);
    }
    else {
        p->partplate_list.select_plate_view();
    }

    enable_sidebar(!m_only_gcode);

    wxGetApp().app_config->update_last_backup_dir(model().get_backup_path());
    if (load_restore && !originfile.empty()) {
        wxGetApp().app_config->update_skein_dir(into_path(originfile).parent_path().string());
        wxGetApp().app_config->update_config_dir(into_path(originfile).parent_path().string());
    }

    if (!import_snapshot) {
        if (!load_restore)
            up_to_date(true, false);
        else
            p->dirty_state.update_from_undo_redo_stack(true);
        up_to_date(true, true);
    }

    // Clear plate overrides that are incompatible with the selected printer.
    normalize_bed_types(false);

    wxGetApp().params_panel()->switch_to_object_if_has_object_configs();

    auto       has_modify = is_flush_config_modified();
    sidebar().set_flushing_volume_warning(has_modify);

    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << __LINE__ << " load project done";
    if (prepared && !res.empty()) {
        p->set_project_filename(_L("Untitled"));
        if (!import_snapshot) reset_project_dirty_initial_presets();
    }
    return !res.empty() || (prepared && using_exported_file());
}

// BBS: save logic
int Plater::save_project(bool saveAs)
{
    if (p->has_pending_3mf_colors(true)) {
        show_info(this, _L("Map the external 3MF colors in Filament Mapping before saving the project."), _L("Save project"));
        return wxID_CANCEL;
    }
    //if (up_to_date(false, false)) // should we always save
    //    return;
    auto filename = get_project_filename(".3mf");
    if (!saveAs && filename.IsEmpty())
        saveAs = true;
    if (saveAs)
        filename = p->get_export_file(FT_3MF);
    if (filename.empty())
        return wxID_NO;
    if (filename == "<cancel>")
        return wxID_CANCEL;

    // The project file records "name;uuid;capability" references for its plugin-backed settings. A
    // value the resolver cannot map loses its reference when written. Ask before writing; Cancel
    // leaves the project file, its dirty state and its lifecycle events untouched.
    const DynamicPrintConfig full_config = wxGetApp().preset_bundle->full_config_secure();
    if (!confirm_save_with_unresolved_plugins(this, full_config, SaveSubject::Project))
        return wxID_CANCEL;

    //BBS export 3mf without gcode
    auto save_strategy = SaveStrategy::SplitModel | SaveStrategy::ShareMesh | SaveStrategy::DesktopProject;
    bool full_pathnames = wxGetApp().app_config->get_bool("export_sources_full_pathnames");
    if (full_pathnames) {
        save_strategy = save_strategy | SaveStrategy::FullPathSources;
    }
    {
        Slic3r::LifecycleEventContext ctx;
        ctx.name = into_u8(filename);
        ctx.code = Slic3r::LifecycleEvtCode::Ok;
        Slic3r::fire_lifecycle_event(Slic3r::LifecycleEvent::ProjectBeforeSave, ctx);
    }
    if (export_3mf(into_path(filename), save_strategy) < 0) {
        MessageDialog(this, _L("Failed to save the project.\nPlease check whether the folder exists online or if other programs have the project file open."),
            _L("Save project"), wxOK | wxICON_WARNING).ShowModal();
        return wxID_CANCEL;
    }
    {
        Slic3r::LifecycleEventContext ctx;
        ctx.name = into_u8(filename);
        ctx.code = Slic3r::LifecycleEvtCode::Ok;
        Slic3r::fire_lifecycle_event(Slic3r::LifecycleEvent::ProjectAfterSave, ctx);
    }

    Slic3r::remove_backup(model(), false);

    p->set_project_filename(filename);
    BOOST_LOG_TRIVIAL(trace) << __FUNCTION__ << __LINE__ << " call set_project_filename: " << filename;

    up_to_date(true, false);
    up_to_date(true, true);

    wxGetApp().update_saved_preset_from_current_preset();
    reset_project_dirty_after_save();
    try {
        json j;
        boost::uintmax_t size = boost::filesystem::file_size(into_path(filename));
        j["file_size"] = size;
        j["file_name"] = std::string(filename.mb_str());

        NetworkAgent* agent = wxGetApp().getAgent();
    }
    catch (...) {}

    update_title_dirty_status();
    return wxID_YES;
}
